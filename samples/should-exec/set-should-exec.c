// SPDX-License-Identifier: BSD-3-Clause
/*
 * Simple tool to set SECBIT_SHOULD_EXEC_CHECK,  SECBIT_SHOULD_EXEC_RESTRICT,
 * and their lock counterparts before executing a command.
 *
 * Copyright © 2024 Microsoft Corporation
 */

#define _GNU_SOURCE
#define __SANE_USERSPACE_TYPES__
#include <errno.h>
#include <linux/prctl.h>
#include <linux/securebits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <unistd.h>

static void print_usage(const char *argv0)
{
	fprintf(stderr, "usage: %s -c|-r [-l] -- <cmd> [args]...\n\n", argv0);
	fprintf(stderr, "Execute a command with\n");
	fprintf(stderr, "- SECBIT_SHOULD_EXEC_CHECK set: -c\n");
	fprintf(stderr, "- SECBIT_SHOULD_EXEC_RESTRICT set: -r\n");
	fprintf(stderr, "- SECBIT_SHOULD_EXEC_*_LOCKED set: -l\n");
}

int main(const int argc, char *const argv[], char *const *const envp)
{
	const char *cmd_path;
	char *const *cmd_argv;
	int opt, secbits, err;
	bool has_policy = false;

	secbits = prctl(PR_GET_SECUREBITS);

	while ((opt = getopt(argc, argv, "crl")) != -1) {
		switch (opt) {
		case 'c':
			secbits |= SECBIT_SHOULD_EXEC_CHECK;
			has_policy = true;
			break;
		case 'r':
			secbits |= SECBIT_SHOULD_EXEC_RESTRICT;
			has_policy = true;
			break;
		case 'l':
			secbits |= SECBIT_SHOULD_EXEC_CHECK_LOCKED;
			secbits |= SECBIT_SHOULD_EXEC_RESTRICT_LOCKED;
			break;
		default:
			print_usage(argv[0]);
			return 1;
		}
	}

	if (!argv[optind] || !has_policy) {
		print_usage(argv[0]);
		return 1;
	}

	err = prctl(PR_SET_SECUREBITS, secbits);
	if (err) {
		perror("Failed to set secure bit(s).");
		fprintf(stderr,
			"Hint: The running kernel may not support this feature.\n");
		return 1;
	}

	fprintf(stderr, "SECBIT_SHOULD_EXEC_CHECK: %d\n",
		!!(secbits & SECBIT_SHOULD_EXEC_CHECK));
	fprintf(stderr, "SECBIT_SHOULD_EXEC_CHECK_LOCKED: %d\n",
		!!(secbits & SECBIT_SHOULD_EXEC_CHECK_LOCKED));
	fprintf(stderr, "SECBIT_SHOULD_EXEC_RESTRICT: %d\n",
		!!(secbits & SECBIT_SHOULD_EXEC_RESTRICT));
	fprintf(stderr, "SECBIT_SHOULD_EXEC_RESTRICT_LOCKED: %d\n",
		!!(secbits & SECBIT_SHOULD_EXEC_RESTRICT_LOCKED));

	cmd_path = argv[optind];
	cmd_argv = argv + optind;
	fprintf(stderr, "Executing command...\n");
	execvpe(cmd_path, cmd_argv, envp);
	fprintf(stderr, "Failed to execute \"%s\": %s\n", cmd_path,
		strerror(errno));
	return 1;
}
