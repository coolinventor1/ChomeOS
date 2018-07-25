// SPDX-License-Identifier: GPL-2.0
/*
 * Container Security Monitor module
 *
 * Copyright (c) 2018 Google, Inc
 */

#define pr_fmt(fmt)	"container-security-monitor: " fmt

#include <net/net_namespace.h>
#include <net/vsock_addr.h>
#include <linux/binfmts.h>
#include <linux/lsm_hooks.h>
#include <linux/module.h>
#include <linux/net.h>
#include <linux/socket.h>
#include <linux/sysctl.h>
#include <linux/workqueue.h>

#include "monitoring_protocol.h"

/* protects csm_enabled, csm_host_port, and csm_vsocket */
static DECLARE_RWSEM(csm_rwsem);

/*
 * Is monitoring enabled? Defaults to disabled.
 * This variable might be used without locking csm_rwsem to check if an LSM hook
 * can bail quickly. The semaphore is taken later to ensure CSM is still
 * enabled.
 */
static bool csm_enabled;

/* Port to connect to the host on, over virtio-vsock */
static unsigned int csm_host_port = 4444;

/*
 * virtio vsocket over which to send events to the host.
 * NULL if monitoring is disabled, or if the socket was disconnected and we're
 * trying to reconnect to the host.
 */
static struct socket *csm_vsocket;

/* securityfs control files */
static struct dentry *csm_dir;
static struct dentry *csm_enabled_file;
static struct dentry *csm_host_port_file;

/* reconnect work */
static const unsigned int csm_reconnect_freq = 5000; /* ms per reconnect */
static void csm_reconnect(struct work_struct *work);
static DECLARE_DELAYED_WORK(csm_reconnect_work, csm_reconnect);

/* heartbeat work */
static const unsigned int csm_heartbeat_freq = 5000; /* ms per heartbeat */
static void csm_heartbeat(struct work_struct *work);
static DECLARE_DELAYED_WORK(csm_heartbeat_work, csm_heartbeat);

static struct socket *csm_create_socket(void)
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

static void csm_destroy_socket(void)
{
	if (csm_vsocket) {
		sock_release(csm_vsocket);
		csm_vsocket = NULL;
	}
}

static int csm_enable(void)
{
	csm_enabled = true;
	schedule_delayed_work(&csm_reconnect_work, 0);
	return 0;
}

static void csm_disable(void)
{
	csm_destroy_socket();

	/*
	 * Clean worker asynchronously to prevent deadlock. Each worker will
	 * check if the feature is enabled before requeuing itself. If the job
	 * is not done by the time the feature is re-enabled, the worker might
	 * be queued multiple times which should still work as expected.
	 */
	cancel_delayed_work(&csm_heartbeat_work);
	cancel_delayed_work(&csm_reconnect_work);
	csm_enabled = false;
	pr_info("disabled\n");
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
					      csm_reconnect_freq);
		}
		up_write(&csm_rwsem);
	}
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
			csm_host_port, csm_reconnect_freq);
		reconnect = true;
		goto end;
	}

	down_write(&csm_rwsem);
	if (!csm_vsocket && csm_enabled) {
		csm_vsocket = sock;
		schedule_delayed_work(&csm_heartbeat_work, 0);
		pr_info("successfully connected to host (port %u)\n",
			csm_host_port);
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
	if (csm_enabled) {
		schedule_delayed_work(&csm_reconnect_work,
				      msecs_to_jiffies(csm_reconnect_freq));
	}
	up_read(&csm_rwsem);
}

static void csm_heartbeat(struct work_struct *work)
{
	csm_sendmsg(CSM_MSG_TYPE_HEARTBEAT, NULL, 0);

	down_read(&csm_rwsem);
	if (csm_enabled) {
		schedule_delayed_work(&csm_heartbeat_work,
				      msecs_to_jiffies(csm_heartbeat_freq));
	}
	up_read(&csm_rwsem);
}

static ssize_t csm_enabled_read(struct file *file, char __user *buf,
				size_t count, loff_t *ppos)
{
	const char *str = csm_enabled ? "1\n" : "0\n";

	return simple_read_from_buffer(buf, count, ppos, str, 2);
}

static ssize_t csm_enabled_write(struct file *file, const char __user *buf,
				 size_t count, loff_t *ppos)
{
	bool enabled;
	int err;

	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;

	if (count <= 0 || count > PAGE_SIZE || *ppos)
		return -EINVAL;

	err = kstrtobool_from_user(buf, count, &enabled);
	if (err)
		return err;

	down_write(&csm_rwsem);

	if (enabled != csm_enabled) {
		if (enabled) {
			err = csm_enable();
			if (err)
				goto out_unlock;
		} else {
			csm_disable();
		}
	}
	err = 0;
out_unlock:
	up_write(&csm_rwsem);
	return err ?: count;
}

static const struct file_operations csm_enabled_fops = {
	.read = csm_enabled_read,
	.write = csm_enabled_write,
};

static ssize_t csm_host_port_read(struct file *file, char __user *buf,
				  size_t count, loff_t *ppos)
{
	char str[16];
	int len;

	down_read(&csm_rwsem);
	len = sprintf(str, "%u\n", csm_host_port);
	up_read(&csm_rwsem);
	return simple_read_from_buffer(buf, count, ppos, str, len);
}

static ssize_t csm_host_port_write(struct file *file, const char __user *buf,
				   size_t count, loff_t *ppos)
{
	unsigned int port;
	int err;

	if (count <= 0 || count > 16 || *ppos)
		return -EINVAL;

	err = kstrtouint_from_user(buf, count, 10, &port);
	if (err)
		return err;

	if (port <= 0)
		return -EINVAL;

	down_write(&csm_rwsem);

	err = -EBUSY;
	if (csm_vsocket)
		goto out_unlock;

	csm_host_port = port;
	err = 0;
out_unlock:
	up_write(&csm_rwsem);
	return err ?: count;
}

static const struct file_operations csm_host_port_fops = {
	.read = csm_host_port_read,
	.write = csm_host_port_write,
};

static int csm_bprm_check_security(struct linux_binprm *bprm)
{
	char *buf;
	char *path;
	int err;

	if (!csm_enabled)
		return 0;

	buf = (char *)__get_free_page(GFP_KERNEL);
	if (!buf)
		return -ENOMEM;

	path = d_path(&bprm->file->f_path, buf, PAGE_SIZE);
	if (IS_ERR(path)) {
		err = PTR_ERR(path);
		goto out_free_buf;
	}

	csm_sendmsg(CSM_MSG_EXECVE, path, strlen(path));
	err = 0;
out_free_buf:
	free_page((unsigned long)buf);
	return err;
}

static struct security_hook_list csm_hooks[] __lsm_ro_after_init = {
	LSM_HOOK_INIT(bprm_check_security, csm_bprm_check_security),
};

static int __init csm_hooks_init(void)
{
	security_add_hooks(csm_hooks, ARRAY_SIZE(csm_hooks), "csm");
	pr_info("registered hooks\n");
	return 0;
}

static int __init csm_fs_init(void)
{
	int err;

	csm_dir = securityfs_create_dir("container_monitor", NULL);
	if (IS_ERR(csm_dir)) {
		err = PTR_ERR(csm_dir);
		goto error;
	}

	csm_enabled_file = securityfs_create_file("enabled", 0644, csm_dir,
						  NULL, &csm_enabled_fops);
	if (IS_ERR(csm_enabled_file)) {
		err = PTR_ERR(csm_enabled_file);
		goto error_rmdir;
	}

	csm_host_port_file = securityfs_create_file("host_port", 0644, csm_dir,
						    NULL, &csm_host_port_fops);
	if (IS_ERR(csm_host_port_file)) {
		err = PTR_ERR(csm_host_port_file);
		goto error_rm_enabled;
	}

	pr_info("created securityfs control files\n");
	return 0;

error_rm_enabled:
	securityfs_remove(csm_enabled_file);
error_rmdir:
	securityfs_remove(csm_dir);
error:
	pr_warn("fs initialization error: %d", err);
	return err;
}

security_initcall(csm_hooks_init);
late_initcall(csm_fs_init);
