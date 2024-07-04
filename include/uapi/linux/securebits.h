/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
#ifndef _UAPI_LINUX_SECUREBITS_H
#define _UAPI_LINUX_SECUREBITS_H

/* Each securesetting is implemented using two bits. One bit specifies
   whether the setting is on or off. The other bit specify whether the
   setting is locked or not. A setting which is locked cannot be
   changed from user-level. */
#define issecure_mask(X)	(1 << (X))

#define SECUREBITS_DEFAULT 0x00000000

/* When set UID 0 has no special privileges. When unset, we support
   inheritance of root-permissions and suid-root executable under
   compatibility mode. We raise the effective and inheritable bitmasks
   *of the executable file* if the effective uid of the new process is
   0. If the real uid is 0, we raise the effective (legacy) bit of the
   executable file. */
#define SECURE_NOROOT			0
#define SECURE_NOROOT_LOCKED		1  /* make bit-0 immutable */

#define SECBIT_NOROOT		(issecure_mask(SECURE_NOROOT))
#define SECBIT_NOROOT_LOCKED	(issecure_mask(SECURE_NOROOT_LOCKED))

/* When set, setuid to/from uid 0 does not trigger capability-"fixup".
   When unset, to provide compatiblility with old programs relying on
   set*uid to gain/lose privilege, transitions to/from uid 0 cause
   capabilities to be gained/lost. */
#define SECURE_NO_SETUID_FIXUP		2
#define SECURE_NO_SETUID_FIXUP_LOCKED	3  /* make bit-2 immutable */

#define SECBIT_NO_SETUID_FIXUP	(issecure_mask(SECURE_NO_SETUID_FIXUP))
#define SECBIT_NO_SETUID_FIXUP_LOCKED \
			(issecure_mask(SECURE_NO_SETUID_FIXUP_LOCKED))

/* When set, a process can retain its capabilities even after
   transitioning to a non-root user (the set-uid fixup suppressed by
   bit 2). Bit-4 is cleared when a process calls exec(); setting both
   bit 4 and 5 will create a barrier through exec that no exec()'d
   child can use this feature again. */
#define SECURE_KEEP_CAPS		4
#define SECURE_KEEP_CAPS_LOCKED		5  /* make bit-4 immutable */

#define SECBIT_KEEP_CAPS	(issecure_mask(SECURE_KEEP_CAPS))
#define SECBIT_KEEP_CAPS_LOCKED (issecure_mask(SECURE_KEEP_CAPS_LOCKED))

/* When set, a process cannot add new capabilities to its ambient set. */
#define SECURE_NO_CAP_AMBIENT_RAISE		6
#define SECURE_NO_CAP_AMBIENT_RAISE_LOCKED	7  /* make bit-6 immutable */

#define SECBIT_NO_CAP_AMBIENT_RAISE (issecure_mask(SECURE_NO_CAP_AMBIENT_RAISE))
#define SECBIT_NO_CAP_AMBIENT_RAISE_LOCKED \
			(issecure_mask(SECURE_NO_CAP_AMBIENT_RAISE_LOCKED))

/*
 * When SECBIT_SHOULD_EXEC_CHECK is set, a process should check all executable
 * files with execveat(2) + AT_CHECK.  However, such check should only be
 * performed if all to-be-executed code only comes from regular files.  For
 * instance, if a script interpreter is called with both a script snipped as
 * argument and a regular file, the interpreter should not check any file.
 * Doing otherwise would mislead the kernel to think that only the script file
 * is being executed, which could for instance lead to unexpected permission
 * change and break current use cases.
 *
 * This secure bit may be set by user session managers, service managers,
 * container runtimes, sandboxer tools...  Except for test environments, the
 * related SECBIT_SHOULD_EXEC_CHECK_LOCKED bit should also be set.
 *
 * Ptracing another process is deny if the tracer has SECBIT_SHOULD_EXEC_CHECK
 * but not the tracee.  SECBIT_SHOULD_EXEC_CHECK_LOCKED also checked.
 */
#define SECURE_SHOULD_EXEC_CHECK		8
#define SECURE_SHOULD_EXEC_CHECK_LOCKED		9  /* make bit-8 immutable */

#define SECBIT_SHOULD_EXEC_CHECK (issecure_mask(SECURE_SHOULD_EXEC_CHECK))
#define SECBIT_SHOULD_EXEC_CHECK_LOCKED \
			(issecure_mask(SECURE_SHOULD_EXEC_CHECK_LOCKED))

/*
 * When SECBIT_SHOULD_EXEC_RESTRICT is set, a process should only allow
 * execution of approved files, if any (see SECBIT_SHOULD_EXEC_CHECK).  For
 * instance, script interpreters called with a script snippet as argument
 * should always deny such execution if SECBIT_SHOULD_EXEC_RESTRICT is set.
 * However, if a script interpreter is called with both
 * SECBIT_SHOULD_EXEC_CHECK and SECBIT_SHOULD_EXEC_RESTRICT, they should
 * interpret the provided script files if no unchecked code is also provided
 * (e.g. directly as argument).
 *
 * This secure bit may be set by user session managers, service managers,
 * container runtimes, sandboxer tools...  Except for test environments, the
 * related SECBIT_SHOULD_EXEC_RESTRICT_LOCKED bit should also be set.
 *
 * Ptracing another process is deny if the tracer has
 * SECBIT_SHOULD_EXEC_RESTRICT but not the tracee.
 * SECBIT_SHOULD_EXEC_RESTRICT_LOCKED is also checked.
 */
#define SECURE_SHOULD_EXEC_RESTRICT		10
#define SECURE_SHOULD_EXEC_RESTRICT_LOCKED	11  /* make bit-8 immutable */

#define SECBIT_SHOULD_EXEC_RESTRICT (issecure_mask(SECURE_SHOULD_EXEC_RESTRICT))
#define SECBIT_SHOULD_EXEC_RESTRICT_LOCKED \
			(issecure_mask(SECURE_SHOULD_EXEC_RESTRICT_LOCKED))

#define SECURE_ALL_BITS		(issecure_mask(SECURE_NOROOT) | \
				 issecure_mask(SECURE_NO_SETUID_FIXUP) | \
				 issecure_mask(SECURE_KEEP_CAPS) | \
				 issecure_mask(SECURE_NO_CAP_AMBIENT_RAISE) | \
				 issecure_mask(SECURE_SHOULD_EXEC_CHECK) | \
				 issecure_mask(SECURE_SHOULD_EXEC_RESTRICT))
#define SECURE_ALL_LOCKS	(SECURE_ALL_BITS << 1)

#define SECURE_ALL_UNPRIVILEGED (issecure_mask(SECURE_SHOULD_EXEC_CHECK) | \
				 issecure_mask(SECURE_SHOULD_EXEC_RESTRICT))

#endif /* _UAPI_LINUX_SECUREBITS_H */
