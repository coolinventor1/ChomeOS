// SPDX-License-Identifier: GPL-2.0
/*
 * KUnit test for cam ringbuffer
 */

#include <kunit/test.h>

static void ringbuffer_alloc(struct kunit *test)
{
	struct cam_ringbuffer *rb = NULL;
	int ret;

	/* Buffer size is not a power of 2 */
	ret = cam_ringbuffer_init(rb, 128, PAGE_SIZE - 1);
	KUNIT_EXPECT_EQ(test, ret, -EINVAL);

	/* Buffer size is too small */
	ret = cam_ringbuffer_init(rb, PAGE_SIZE, PAGE_SIZE);
	KUNIT_EXPECT_EQ(test, ret, -EINVAL);

	ret = cam_ringbuffer_init(rb, 128, PAGE_SIZE);
	KUNIT_EXPECT_EQ(test, ret, 0);

	cam_ringbuffer_release(rb);
}

static struct kunit_case cam_ringbuffer_test_cases[] = {
	KUNIT_CASE(ringbuffer_alloc),
	{}
};

static struct kunit_suite cam_ringbuffer_test_suite = {
	.name = "cam_ringbuffer_test",
	.test_cases = cam_ringbuffer_test_cases,
};

kunit_test_suites(&cam_ringbuffer_test_suite);

MODULE_LICENSE("GPL v2");
