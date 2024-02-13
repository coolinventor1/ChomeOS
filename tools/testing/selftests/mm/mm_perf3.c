// SPDX-License-Identifier: GPL-2.0
#define _GNU_SOURCE
#include <sys/mman.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <stdbool.h>
#include "../kselftest.h"
#include <syscall.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <fcntl.h>
#include <assert.h>
#include <sys/ioctl.h>
#include <sys/vfs.h>
#include <sys/stat.h>
#include <time.h>
#include <math.h>
#include <linux/perf_event.h>

/*
 * need those definition for manually build using gcc.
 * gcc -I ../../../../usr/include   -DDEBUG -O3  -DDEBUG -O3 mm_perf.c -o mm_perf -lm
 */
#define FAIL_TEST_IF_FALSE(c) do {\
		if (!(c)) {\
			ksft_test_result_fail("%s, line:%d\n", __func__, __LINE__);\
			goto test_end;\
		} \
	} \
	while (0)

#define SKIP_TEST_IF_FALSE(c) do {\
		if (!(c)) {\
			ksft_test_result_skip("%s, line:%d\n", __func__, __LINE__);\
			goto test_end;\
		} \
	} \
	while (0)


#define TEST_END_CHECK() {\
		ksft_test_result_pass("%s\n", __func__);\
		return;\
test_end:\
		return;\
}

#ifndef u64
#define u64 unsigned long long
#endif

static void *sys_mmap(void *addr, unsigned long len, unsigned long prot,
	unsigned long flags, unsigned long fd, unsigned long offset)
{
	void *sret;

	errno = 0;
	sret = (void *) syscall(__NR_mmap, addr, len, prot,
		flags, fd, offset);
	return sret;
}

static int sys_munmap(void *ptr, size_t size)
{
	int sret;

	errno = 0;
	sret = syscall(__NR_munmap, ptr, size);
	return sret;
}

static int sys_madvise(void *start, size_t len, int types)
{
	int sret;

	errno = 0;
	sret = syscall(__NR_madvise, start, len, types);
	return sret;
}

static int sys_mprotect(void *ptr, size_t size, unsigned long prot)
{
	int sret;

	errno = 0;
	sret = syscall(__NR_mprotect, ptr, size, prot);
	return sret;
}

static int sys_mprotect_pkey(void *ptr, size_t size, unsigned long orig_prot,
		unsigned long pkey)
{
	int sret;

	errno = 0;
	sret = syscall(__NR_pkey_mprotect, ptr, size, orig_prot, pkey);
	return sret;
}

static int sys_mlock(void *ptr, size_t size)
{
	int sret;

	errno = 0;
	sret = syscall(__NR_mlock, ptr, size);
	return sret;
}


static int sys_perf_event_open(struct perf_event_attr *hw_event, pid_t pid, int cpu, int group_fd, unsigned long flags)
{
	int sret;

	errno = 0;
	sret = syscall(__NR_perf_event_open, hw_event, pid, cpu, group_fd, flags);
	return sret;
}


#define GET_DURATION(start,end) ((end.tv_sec - start.tv_sec) * 1000000000L + (end.tv_nsec - start.tv_nsec))
#define NUM_TESTS 1000

static unsigned long get_vma_size(void *addr)
{
	FILE *maps;
	char line[512];
	int size = 0;
	uintptr_t  addr_start, addr_end;

	maps = fopen("/proc/self/maps", "r");
	if (!maps)
		return 0;

	while (fgets(line, sizeof(line), maps)) {
		if (sscanf(line, "%lx-%lx", &addr_start, &addr_end) == 2) {
			if (addr_start == (uintptr_t) addr) {
				size = addr_end - addr_start;
				break;
			}
		}
	}
	fclose(maps);
	return size;
}

static void calculate_stats(long long counts[], int n, double *mean, double *stddev, double *stderr)
{
	double sum = 0;
	for (int i = 0; i < n; i ++) {
		sum += counts[i];
	}
	*mean = sum / n;

	double variance = 0;
	for (int i = 0; i < n; i++) {
		variance += pow(counts[i] - *mean, 2);
	}
	variance /= n;
	*stddev = sqrt(variance);
	*stderr = *stddev / sqrt(n);
}

static void* create_map(unsigned int numVma) 
{
	void * ptr;
	unsigned long page_size = getpagesize();
	ptr = sys_mmap(NULL, numVma * page_size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
	assert(ptr != (void *)-1);

	for (int j = 0; j < numVma; j++) {
		if (j%2 == 0)
			sys_mprotect(ptr, numVma* page_size, PROT_NONE);
	}

	return ptr;
}

static void test_munmap(int numVma)
{
	unsigned long mapflags = MAP_ANONYMOUS | MAP_PRIVATE;
	unsigned int prot[2] = {PROT_READ, PROT_READ|PROT_WRITE};
	struct timespec startT, endT;
	unsigned long page_size = getpagesize();
	unsigned long size;
	unsigned long long munmap_counts[NUM_TESTS];
	int currVma = 1;
	unsigned long long duration;
	void *ptr[1000];
	struct perf_event_attr pe;
	int fd;
	long long count;

	clock_gettime(CLOCK_MONOTONIC, &startT);
	for (int r = 0; r < NUM_TESTS; r++) {
		for (int i = 0; i < 1000; i++)
			ptr[i] = create_map(numVma);

		memset(&pe, 0, sizeof(struct perf_event_attr));
		pe.type = PERF_TYPE_HARDWARE;
		pe.size = sizeof(struct perf_event_attr);
		pe.config = PERF_COUNT_HW_REF_CPU_CYCLES;
		pe.disabled = 1;
		pe.exclude_user = 1;
		fd = sys_perf_event_open(&pe, 0, -1, -1, 0);
		assert(fd != -1);

		ioctl(fd, PERF_EVENT_IOC_RESET,0);
		ioctl(fd, PERF_EVENT_IOC_ENABLE,0);

		for (int i = 0; i < 1000; i++) {
			sys_munmap(ptr[i], numVma * page_size);
		}

		ioctl(fd, PERF_EVENT_IOC_DISABLE,0);
		read(fd, &count, sizeof(long long));
		close(fd);
		munmap_counts[r] = count;
	}
	clock_gettime(CLOCK_MONOTONIC, &endT);
	double mean, stddev, stderr;
	calculate_stats(munmap_counts, NUM_TESTS, &mean, &stddev, &stderr);
	duration = GET_DURATION(startT,endT);
	ksft_print_msg("vma=%d, munmap: mean:%.2f, stdDev:%.2f, stdErr:%.2f, test_duration:%.2f(s)\n", numVma, mean, stddev, stderr, (double) duration/1000000000L);
}

static void test_mprotect(int numVma)
{
	unsigned long mapflags = MAP_ANONYMOUS | MAP_PRIVATE;
	unsigned int prot[2] = {PROT_READ, PROT_READ|PROT_WRITE};
	struct timespec startT, endT;
	unsigned long page_size = getpagesize();
	unsigned long size;
	unsigned long long counts[NUM_TESTS];
	int currVma = 1;
	unsigned long long duration;
	void *ptr[1000];
	struct perf_event_attr pe;
	int fd;
	long long count;

	clock_gettime(CLOCK_MONOTONIC, &startT);
	for (int r = 0; r < NUM_TESTS; r++) {
		for (int i = 0; i < 1000; i++)
			ptr[i] = create_map(numVma);
		
		memset(&pe, 0, sizeof(struct perf_event_attr));
		pe.type = PERF_TYPE_HARDWARE;
		pe.size = sizeof(struct perf_event_attr);
		pe.config = PERF_COUNT_HW_REF_CPU_CYCLES;
		pe.disabled = 1;
		pe.exclude_user = 1;
		fd = sys_perf_event_open(&pe, 0, -1, -1, 0);
		assert(fd != -1);

		ioctl(fd, PERF_EVENT_IOC_RESET,0);
		ioctl(fd, PERF_EVENT_IOC_ENABLE,0);

		for (int i = 0; i < 1000; i++) {
			sys_mprotect(ptr[i], numVma* page_size, PROT_READ|PROT_WRITE);
		}

		ioctl(fd, PERF_EVENT_IOC_DISABLE,0);
		read(fd, &count, sizeof(long long));
		close(fd);
		counts[r] = count;

		for (int i = 0; i < 1000; i++) {
			sys_munmap(ptr[i], numVma * page_size);
		}
	}
	clock_gettime(CLOCK_MONOTONIC, &endT);
	double mean, stddev, stderr;
	calculate_stats(counts, NUM_TESTS, &mean, &stddev, &stderr);
	duration = GET_DURATION(startT,endT);
	ksft_print_msg("vma=%d, mprotect: mean:%.2f, stdDev:%.2f, stdErr:%.2f, test_duration:%.2f(s)\n", numVma, mean, stddev, stderr, (double) duration/1000000000L);
}

static void test_madvise(int numVma)
{
	unsigned long mapflags = MAP_ANONYMOUS | MAP_PRIVATE;
	unsigned int prot[2] = {PROT_READ, PROT_READ|PROT_WRITE};
	struct timespec startT, endT;
	unsigned long page_size = getpagesize();
	unsigned long size;
	unsigned long long counts[NUM_TESTS];
	int currVma = 1;
	unsigned long long duration;
	void *ptr[1000];
	struct perf_event_attr pe;
	int fd;
	long long count;

	clock_gettime(CLOCK_MONOTONIC, &startT);
	for (int r = 0; r < NUM_TESTS; r++) {
		for (int i = 0; i < 1000; i++)
			ptr[i] = create_map(numVma);
		
		memset(&pe, 0, sizeof(struct perf_event_attr));
		pe.type = PERF_TYPE_HARDWARE;
		pe.size = sizeof(struct perf_event_attr);
		pe.config = PERF_COUNT_HW_REF_CPU_CYCLES;
		pe.disabled = 1;
		pe.exclude_user = 1;
		fd = sys_perf_event_open(&pe, 0, -1, -1, 0);
		assert(fd != -1);

		ioctl(fd, PERF_EVENT_IOC_RESET,0);
		ioctl(fd, PERF_EVENT_IOC_ENABLE,0);

		for (int i = 0; i < 1000; i++) {
			sys_madvise(ptr[i], numVma* page_size, MADV_DONTNEED);
		}

		ioctl(fd, PERF_EVENT_IOC_DISABLE,0);
		read(fd, &count, sizeof(long long));
		close(fd);
		counts[r] = count;

		for (int i = 0; i < 1000; i++) {
			sys_munmap(ptr[i], numVma * page_size);
		}
	}
	clock_gettime(CLOCK_MONOTONIC, &endT);
	double mean, stddev, stderr;
	calculate_stats(counts, NUM_TESTS, &mean, &stddev, &stderr);
	duration = GET_DURATION(startT,endT);
	ksft_print_msg("vma=%d, madvise: mean:%.2f, stdDev:%.2f, stdErr:%.2f, test_duration:%.2f(s)\n", numVma, mean, stddev, stderr, (double) duration/1000000000L);
}

int main(int argc, char **argv)
{
	ksft_print_header();
	ksft_print_msg("pid=%d\n", getpid());

	//ksft_set_plan(1);

	test_munmap(1);
	test_munmap(2);
	test_munmap(4);
	test_munmap(8);
	test_munmap(16);
	test_munmap(32);

	test_mprotect(1);
	test_mprotect(2);
	test_mprotect(4);
	test_mprotect(8);
	test_mprotect(16);
	test_mprotect(32);

	test_madvise(1);
	test_madvise(2);
	test_madvise(4);
	test_madvise(8);
	test_madvise(16);
	test_madvise(32);

	//ksft_finished();
	return 0;
}
