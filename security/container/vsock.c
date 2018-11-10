// SPDX-License-Identifier: GPL-2.0
/*
 * Container Security Monitor module
 *
 * Copyright (c) 2018 Google, Inc
 */

#include "monitor.h"

#include <net/net_namespace.h>
#include <net/vsock_addr.h>
#include <linux/mempool.h>
#include <linux/socket.h>
#include <linux/workqueue.h>
#include <linux/jiffies.h>
#include <linux/mutex.h>

/*
 * virtio vsocket over which to send events to the host.
 * NULL if monitoring is disabled, or if the socket was disconnected and we're
 * trying to reconnect to the host.
 */
static struct socket *csm_vsocket;

/* Port to connect to the host on, over virtio-vsock */
static unsigned int csm_host_port = 4444;

/* reconnect work */
#define CSM_RECONNECT_FREQ msecs_to_jiffies(5000)
static void csm_reconnect(struct work_struct *work);
static DECLARE_DELAYED_WORK(csm_reconnect_work, csm_reconnect);

/* heartbeat work */
#define CSM_HEARTBEAT_FREQ msecs_to_jiffies(5000)
static void csm_heartbeat(struct work_struct *work);
static DECLARE_DELAYED_WORK(csm_heartbeat_work, csm_heartbeat);

/* Size of each event entry in the mempool */
static size_t event_pool_size = PAGE_SIZE;

/* Memory pool for fast memory access on event creation */
static mempool_t *event_pool;

/* Mutex to ensure sequential dumping of protos */
static DEFINE_MUTEX(protodump);

struct socket *csm_create_socket(void)
{
	int err;
	struct sockaddr_vm host_addr;
	struct socket *sock;

	err = sock_create_kern(&init_net, AF_VSOCK, SOCK_STREAM, 0,
			       &sock);
	if (err) {
		pr_warn("error creating AF_VSOCK socket: %d\n", err);
		return ERR_PTR(err);
	}

	vsock_addr_init(&host_addr, VMADDR_CID_HYPERVISOR, csm_host_port);

	err = kernel_connect(sock, (struct sockaddr *)&host_addr,
			     sizeof(host_addr), 0);
	if (err) {
		if (err != -ECONNRESET) {
			pr_warn("error connecting AF_VSOCK socket to host port %u: %d\n",
				csm_host_port, err);
		}
		goto error_release;
	}

	return sock;

error_release:
	sock_release(sock);
	return ERR_PTR(err);
}

void csm_destroy_socket(void)
{
	if (csm_vsocket) {
		sock_release(csm_vsocket);
		csm_vsocket = NULL;
	}
}

static void csm_sendmsg(int type, const void *buf, size_t len)
{
	struct msghdr msg = { };
	struct csm_msg_hdr hdr = {
		.msg_type = cpu_to_le32(type),
		.msg_length = cpu_to_le32(sizeof(hdr) + len),
	};
	struct kvec vecs[] = {
		{
			.iov_base = &hdr,
			.iov_len = sizeof(hdr),
		}, {
			.iov_base = (void *)buf,
			.iov_len = len,
		}
	};
	int res;
	bool disconnected = false;

	down_read(&csm_rwsem);
	if (csm_vsocket) {
		res = kernel_sendmsg(csm_vsocket, &msg, vecs, ARRAY_SIZE(vecs),
				     le32_to_cpu(hdr.msg_length));
		if (res == -EPIPE) {
			disconnected = true;
		} else if (res < 0) {
			pr_warn_ratelimited("sendmsg error (msg_type=%d, msg_length=%u): %d\n",
					    type, le32_to_cpu(hdr.msg_length),
					    res);
		}
	}
	up_read(&csm_rwsem);

	if (disconnected) {
		down_write(&csm_rwsem);
		if (csm_vsocket) {
			pr_warn("host end of vsocket was disconnected! Messages will be lost.\n");
			csm_destroy_socket();
			schedule_delayed_work(&csm_reconnect_work,
					      CSM_RECONNECT_FREQ);
		}
		up_write(&csm_rwsem);
	}
}

/*
 * Allocate an event using the best available allocator.
 * The context argument is set for tracking the pool used.
 */
static void *event_alloc(size_t size, gfp_t gfp_mask, mempool_t **context)
{
	if (!context)
		return NULL;

	*context = NULL;

	if (size > event_pool_size)
		return kmalloc(size, gfp_mask);

	*context = event_pool;
	return mempool_alloc(event_pool, gfp_mask);
}

static void event_free(void *ptr, mempool_t *context)
{
	if (context)
		mempool_free(ptr, context);
	else
		kfree(ptr);
}

int csm_sendeventproto(gfp_t gfp_mask, const pb_field_t fields[],
		       const void *src_struct)
{
	int err = 0;
	char *msg;
	mempool_t *ctx;
	pb_ostream_t pos;
	size_t size;

	/* Check with locks that CSM is enabled before sending events. */
	if (!is_csm_enabled())
		return -ENOTSUPP;

	if (!pb_get_encoded_size(&size, fields, src_struct))
		return -EINVAL;

	msg = event_alloc(size, gfp_mask, &ctx);
	if (!msg)
		return -ENOMEM;

	pos = pb_ostream_from_buffer(msg, size);
	if (!pb_encode(&pos, fields, src_struct)) {
		err = -EINVAL;
		goto out_free;
	}

	/*
	 * Nanopb doesn't support dumping protobuf to string. Instead, hexdump
	 * the serialized buffer so test code can unmarshal it.
	 */
	if (IS_ENABLED(CONFIG_SECURITY_CONTAINER_MONITOR_DUMP_PROTOBUF)) {
		mutex_lock(&protodump);
		print_hex_dump(KERN_INFO, "crst-protobuf ", DUMP_PREFIX_OFFSET,
			       16, 1, msg, pos.bytes_written, true);
		mutex_unlock(&protodump);
	}

	csm_sendmsg(CSM_MSG_EVENT_PROTO, msg, pos.bytes_written);
out_free:
	event_free(msg, ctx);
	return err;
}

static void csm_reconnect(struct work_struct *work)
{
	bool reconnect = false;
	struct socket *sock;

	if (!csm_enabled)
		return;

	/*
	 * Once csm_enabled is set to true, the csm_rwsem semaphore should not
	 * be held for csm_create_socket as it leads to a deadlock. The socket
	 * creation tries to create a process (modprobe) and the LSM bprm_check
	 * callback waits on csm_rwsem forever.
	 */
	sock = csm_create_socket();
	if (IS_ERR(sock)) {
		pr_info("unable to connect to host (port %u), will retry in %u ms\n",
			csm_host_port, jiffies_to_msecs(CSM_RECONNECT_FREQ));
		reconnect = true;
		goto end;
	}

	down_write(&csm_rwsem);
	if (!csm_vsocket && csm_enabled) {
		csm_vsocket = sock;
		pr_info("successfully connected to host (port %u)\n",
			csm_host_port);
		schedule_delayed_work(&csm_heartbeat_work, 0);
	} else {
		sock_release(sock);
		reconnect = true;
	}
	up_write(&csm_rwsem);

end:
	/* If we want to try reconnect again, check we are still enabled. */
	if (!reconnect)
		return;

	down_read(&csm_rwsem);
	if (csm_enabled)
		schedule_delayed_work(&csm_reconnect_work, CSM_RECONNECT_FREQ);
	up_read(&csm_rwsem);
}

static void csm_heartbeat(struct work_struct *work)
{
	csm_sendmsg(CSM_MSG_TYPE_HEARTBEAT, NULL, 0);

	down_read(&csm_rwsem);
	if (csm_enabled)
		schedule_delayed_work(&csm_heartbeat_work, CSM_HEARTBEAT_FREQ);
	up_read(&csm_rwsem);
}

int vsock_initialize(void)
{
	/*
	 * Eventually should increase the mempool entities and reduce the
	 * expected size for all events. The current settings should work while
	 * the protobufs are still being defined.
	 */
	event_pool = mempool_create_kmalloc_pool(NR_CPUS, event_pool_size);
	if (!event_pool) {
		pr_err("failed to allocate event memory pool\n");
		return -ENOMEM;
	}

	return 0;
}

void vsock_enable(void)
{
	/* Expect the lock to be held before this call. */
	BUG_ON(!rwsem_is_locked(&csm_rwsem));

	schedule_delayed_work(&csm_reconnect_work, 0);
}

void vsock_disable(void)
{
	/* Expect the lock to be held before this call. */
	BUG_ON(!rwsem_is_locked(&csm_rwsem));

	csm_destroy_socket();

	/*
	 * Clean worker asynchronously to prevent deadlock. Each worker will
	 * check if the feature is enabled before requeuing itself. If the job
	 * is not done by the time the feature is re-enabled, the worker might
	 * be queued multiple times which should still work as expected.
	 */
	cancel_delayed_work(&csm_heartbeat_work);
	cancel_delayed_work(&csm_reconnect_work);
}

static ssize_t csm_host_port_read(struct file *file, char __user *buf,
				  size_t count, loff_t *ppos)
{
	char str[8];
	int len;

	down_read(&csm_rwsem);
	len = snprintf(str, sizeof(str), "%u\n", csm_host_port);
	up_read(&csm_rwsem);

	if (unlikely(len >= sizeof(str)))
		return -ENOMEM;

	return simple_read_from_buffer(buf, count, ppos, str, len);
}

static ssize_t csm_host_port_write(struct file *file, const char __user *buf,
				   size_t count, loff_t *ppos)
{
	unsigned int port;
	ssize_t err;

	/* Check count won't be signed on return. */
	if (count == 0 || count >= LONG_MAX || *ppos)
		return -EINVAL;

	err = kstrtouint_from_user(buf, count, 10, &port);
	if (err)
		return err;

	if (port == 0 || port == VMADDR_PORT_ANY)
		return -EINVAL;

	down_write(&csm_rwsem);

	if (!csm_vsocket) {
		csm_host_port = port;
		err = count;
	} else {
		err = -EBUSY;
	}

	up_write(&csm_rwsem);
	return err;
}

static const struct file_operations csm_host_port_fops = {
	.read = csm_host_port_read,
	.write = csm_host_port_write,
};

static struct dentry *csm_host_port_file;

int vsock_setup_securityfs(struct dentry *csm_dir)
{
	csm_host_port_file = securityfs_create_file("host_port", 0644, csm_dir,
						    NULL, &csm_host_port_fops);
	return PTR_ERR_OR_ZERO(csm_host_port_file);
}
