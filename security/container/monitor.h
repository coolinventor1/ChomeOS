/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
/*
 * Container Security Monitor module
 *
 * Copyright (c) 2018 Google, Inc
 */

#define pr_fmt(fmt)	"container-security-monitor: " fmt

#include <linux/kernel.h>
#include <linux/security.h>
#include <linux/fs.h>
#include <linux/rwsem.h>
#include <linux/binfmts.h>
#include <event.pb.h>
#include <pb_encode.h>
#include <pb_decode.h>

#include "monitoring_protocol.h"

/* protects csm_enabled, csm_host_port, and csm_vsocket */
extern struct rw_semaphore csm_rwsem;

/*
 * Is monitoring enabled? Defaults to disabled.
 * This variable might be used without locking csm_rwsem to check if an LSM hook
 * can bail quickly. The semaphore is taken later to ensure CSM is still
 * enabled.
 */
extern bool csm_enabled;

/* Streams file numbers are unknown from the kernel */
#define STDIN_FILENO	0
#define STDOUT_FILENO	1
#define STDERR_FILENO	2

/* monitor functions */
bool is_csm_enabled(void);

/* vsock functions */
int vsock_initialize(void);
void vsock_enable(void);
void vsock_disable(void);
int vsock_setup_securityfs(struct dentry *csm_dir);
struct socket *csm_create_socket(void);
void csm_destroy_socket(void);
int csm_sendeventproto(gfp_t gfp_mask, const pb_field_t fields[],
		       const void *src_struct);

/* process events functions */
int process_initialize(void);
int csm_bprm_check_security(struct linux_binprm *bprm);
void csm_task_free(struct task_struct *task);
int get_process_uuid_by_pid(pid_t pid_nr, char *buffer, size_t size);

/* nano functions */
bool pb_encode_string_field(pb_ostream_t *stream, const pb_field_t *field,
			    void * const *arg);
bool pb_decode_string_field(pb_istream_t *stream, const pb_field_t *field,
		      void **arg);
bool pb_encode_string_array(pb_ostream_t *stream, const pb_field_t *field,
			    void * const *arg);
bool pb_decode_string_array(pb_istream_t *stream, const pb_field_t *field,
			    void **arg);


