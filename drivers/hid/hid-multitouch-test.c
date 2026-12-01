// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * KUnit tests for hid-multitouch sticky-finger and pen handling
 *
 * Copyright 2026 Google LLC
 */

#include <kunit/test.h>
#include <linux/bitops.h>
#include <linux/bits.h>
#include <linux/delay.h>
#include <linux/hid.h>
#include <linux/input.h>
#include <linux/input/mt.h>
#include <linux/list.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/types.h>

#include "hid-ids.h"

/* Single finger logical collection (8 bytes: flags, ID, X, Y, W, H). */
static const u8 mt_test_finger_slot_rdesc[] = {
	0x05, 0x0d, 0x09, 0x22, 0xa1, 0x02,	/* Usage (Finger), Logical */
	0x09, 0x42, 0x09, 0x32, 0x09, 0x47,	/*   Tip, InRange, Confidence */
	0x15, 0x00, 0x25, 0x01,
	0x75, 0x01, 0x95, 0x03, 0x81, 0x02,
	0x95, 0x05, 0x81, 0x03,			/*   5-bit padding */
	0x09, 0x51, 0x26, 0xff, 0x00, 0x75, 0x08, 0x95, 0x01, 0x81, 0x02,
	0x05, 0x01, 0x09, 0x30, 0x09, 0x31,	/*   Generic Desktop X, Y */
	0x26, 0x00, 0x10, 0x75, 0x10, 0x95, 0x02, 0x81, 0x02,
	0x05, 0x0d, 0x09, 0x48, 0x09, 0x49,	/*   Digitizer Width, Height */
	0x26, 0xff, 0x00, 0x75, 0x08, 0x95, 0x02, 0x81, 0x02,
	0xc0,
};

/* Pen / Stylus Application Collection (Report ID 3). */
static const u8 mt_test_pen_rdesc[] = {
	0x05, 0x0d, 0x09, 0x02, 0xa1, 0x01,
	0x85, 0x03,
	0x09, 0x20, 0xa1, 0x00,
	0x09, 0x42, 0x09, 0x44, 0x09, 0x3c, 0x09, 0x45, 0x09, 0x32,
	0x15, 0x00, 0x25, 0x01,
	0x75, 0x01, 0x95, 0x05, 0x81, 0x02,
	0x95, 0x03, 0x81, 0x03,
	0x05, 0x01, 0x09, 0x30, 0x09, 0x31,
	0x26, 0x00, 0x10, 0x75, 0x10, 0x95, 0x02, 0x81, 0x02,
	0x05, 0x0d, 0x09, 0x30,
	0x26, 0xff, 0x0f, 0x75, 0x10, 0x95, 0x01, 0x81, 0x02,
	0xc0,
	0xc0,
};

/* Append one Win8 MT Application Collection (2 slots/pkt, 10 contacts). */
static ssize_t mt_test_append_win8_mt(u8 *dst, size_t dst_size, u8 usage,
				      u8 in_id, u8 max_id, u8 blob_id,
				      bool has_scantime)
{
	const u8 hdr[] = {
		0x05, 0x0d, 0x09, usage, 0xa1, 0x01,
		0x85, in_id,
	};
	const u8 scantime[] = {
		0x05, 0x0d,
		0x09, 0x56,
		0x27, 0xff, 0xff, 0x00, 0x00,
		0x75, 0x10, 0x95, 0x01, 0x81, 0x02,
	};
	const u8 tail[] = {
		0x05, 0x0d,
		0x09, 0x54,
		0x26, 0x0a, 0x00, 0x75, 0x08, 0x95, 0x01, 0x81, 0x02,
		0x85, max_id, 0x09, 0x55,
		0x15, 0x00, 0x26, 0x0a, 0x00, 0x75, 0x08, 0x95, 0x01,
		0xb1, 0x02,
		0x85, blob_id, 0x06, 0x00, 0xff, 0x09, 0xc5,
		0x15, 0x00, 0x26, 0xff, 0x00, 0x75, 0x08, 0x96, 0x00, 0x01,
		0xb1, 0x02,
		0xc0,
	};
	size_t needed = sizeof(hdr) + 2 * sizeof(mt_test_finger_slot_rdesc) +
			(has_scantime ? sizeof(scantime) : 0) + sizeof(tail);
	size_t n = 0;

	if (needed > dst_size)
		return -ENOSPC;

	memcpy(dst + n, hdr, sizeof(hdr));
	n += sizeof(hdr);
	memcpy(dst + n, mt_test_finger_slot_rdesc,
	       sizeof(mt_test_finger_slot_rdesc));
	n += sizeof(mt_test_finger_slot_rdesc);
	memcpy(dst + n, mt_test_finger_slot_rdesc,
	       sizeof(mt_test_finger_slot_rdesc));
	n += sizeof(mt_test_finger_slot_rdesc);
	if (has_scantime) {
		memcpy(dst + n, scantime, sizeof(scantime));
		n += sizeof(scantime);
	}
	memcpy(dst + n, tail, sizeof(tail));
	n += sizeof(tail);

	return n;
}

#define MT_TEST_RDESC_BUF_SIZE	512

struct mt_test_recorded_ev {
	bool is_stylus;
	unsigned int type;
	unsigned int code;
	int value;
};

#define MT_TEST_MAX_EVENTS	256
#define MT_TEST_POLL_MS		10
#define MT_TEST_POLL_ITERS	40	/* poll for at least 400 ms */
#define MT_TEST_REFRESH_ITERS	80	/* report for at least 400 ms */

struct mt_test_fixture {
	struct hid_device *hdev;
	struct input_dev *touch_input;
	struct input_dev *touch_input2;
	struct input_dev *stylus_input;
	struct input_handler handler;
	spinlock_t event_lock;	/* protects events[] and num_events */
	struct mt_test_recorded_ev *events;
	unsigned int num_events;
};

static int mt_test_ll_parse_combo(struct hid_device *hdev)
{
	u8 *rdesc;
	ssize_t n;
	size_t len = 0;
	int ret;

	rdesc = kmalloc(MT_TEST_RDESC_BUF_SIZE, GFP_KERNEL);
	if (!rdesc)
		return -ENOMEM;

	n = mt_test_append_win8_mt(rdesc, MT_TEST_RDESC_BUF_SIZE,
				   0x04, 1, 2, 5, true);
	if (n < 0) {
		kfree(rdesc);
		return n;
	}
	len += n;
	if (len + sizeof(mt_test_pen_rdesc) > MT_TEST_RDESC_BUF_SIZE) {
		kfree(rdesc);
		return -ENOSPC;
	}
	memcpy(rdesc + len, mt_test_pen_rdesc, sizeof(mt_test_pen_rdesc));
	len += sizeof(mt_test_pen_rdesc);

	ret = hid_parse_report(hdev, rdesc, len);
	kfree(rdesc);
	return ret;
}

static int mt_test_ll_parse_dual_mt(struct hid_device *hdev)
{
	u8 *rdesc;
	ssize_t n;
	size_t len = 0;
	int ret;

	rdesc = kmalloc(MT_TEST_RDESC_BUF_SIZE, GFP_KERNEL);
	if (!rdesc)
		return -ENOMEM;

	n = mt_test_append_win8_mt(rdesc, MT_TEST_RDESC_BUF_SIZE,
				   0x04, 8, 2, 5, false);
	if (n < 0) {
		kfree(rdesc);
		return n;
	}
	len += n;
	n = mt_test_append_win8_mt(rdesc + len, MT_TEST_RDESC_BUF_SIZE - len,
				   0x05, 4, 6, 7, true);
	if (n < 0) {
		kfree(rdesc);
		return n;
	}
	len += n;

	ret = hid_parse_report(hdev, rdesc, len);
	kfree(rdesc);
	return ret;
}

static int mt_test_ll_start(struct hid_device *hdev)
{
	return 0;
}

static void mt_test_ll_stop(struct hid_device *hdev)
{
}

static int mt_test_ll_open(struct hid_device *hdev)
{
	return 0;
}

static void mt_test_ll_close(struct hid_device *hdev)
{
}

static int mt_test_ll_raw_request(struct hid_device *hdev,
				  unsigned char reportnum, u8 *buf,
				  size_t len, unsigned char rtype, int reqtype)
{
	/* Feature reports read as 0, so ContactMax uses its logical maximum. */
	if (reqtype == HID_REQ_GET_REPORT && len)
		buf[0] = reportnum;
	return len;
}

static const struct hid_ll_driver mt_test_combo_ll_driver = {
	.parse = mt_test_ll_parse_combo,
	.start = mt_test_ll_start,
	.stop = mt_test_ll_stop,
	.open = mt_test_ll_open,
	.close = mt_test_ll_close,
	.raw_request = mt_test_ll_raw_request,
};

static const struct hid_ll_driver mt_test_dual_mt_ll_driver = {
	.parse = mt_test_ll_parse_dual_mt,
	.start = mt_test_ll_start,
	.stop = mt_test_ll_stop,
	.open = mt_test_ll_open,
	.close = mt_test_ll_close,
	.raw_request = mt_test_ll_raw_request,
};

static void mt_test_reset_events(struct mt_test_fixture *fix)
{
	unsigned long flags;

	spin_lock_irqsave(&fix->event_lock, flags);
	fix->num_events = 0;
	spin_unlock_irqrestore(&fix->event_lock, flags);
}

static void mt_test_input_event(struct input_handle *handle,
				unsigned int type, unsigned int code, int value)
{
	struct mt_test_fixture *fix = handle->handler->private;
	unsigned long flags;

	spin_lock_irqsave(&fix->event_lock, flags);
	if (fix->num_events < MT_TEST_MAX_EVENTS) {
		fix->events[fix->num_events++] = (struct mt_test_recorded_ev){
			.is_stylus = (handle->dev == fix->stylus_input),
			.type = type,
			.code = code,
			.value = value,
		};
	}
	spin_unlock_irqrestore(&fix->event_lock, flags);
}

static int mt_test_input_connect(struct input_handler *handler,
				 struct input_dev *dev,
				 const struct input_device_id *id)
{
	struct mt_test_fixture *fix = handler->private;
	struct input_handle *handle;
	int ret;

	if (dev != fix->touch_input && dev != fix->touch_input2 &&
	    dev != fix->stylus_input)
		return -ENODEV;

	handle = kzalloc_obj(*handle);
	if (!handle)
		return -ENOMEM;

	handle->dev = dev;
	handle->handler = handler;
	handle->name = "mt-kunit-handle";

	ret = input_register_handle(handle);
	if (ret) {
		kfree(handle);
		return ret;
	}

	ret = input_open_device(handle);
	if (ret) {
		input_unregister_handle(handle);
		kfree(handle);
		return ret;
	}

	return 0;
}

static void mt_test_input_disconnect(struct input_handle *handle)
{
	input_close_device(handle);
	input_unregister_handle(handle);
	kfree(handle);
}

static const struct input_device_id mt_test_input_ids[] = {
	{
		.flags = INPUT_DEVICE_ID_MATCH_BUS,
		.bustype = BUS_I2C,
	},
	{},
};

struct mt_test_contact {
	u8 flags;
	u8 id;
	u16 x;
	u16 y;
	u8 w;
	u8 h;
};

#define MT_FLAG_TIP		BIT(0)
#define MT_FLAG_INRANGE		BIT(1)
#define MT_FLAG_CONFIDENCE	BIT(2)

#define PEN_FLAG_TIP		BIT(0)
#define PEN_FLAG_INVERT		BIT(2)
#define PEN_FLAG_ERASER		BIT(3)
#define PEN_FLAG_INRANGE	BIT(4)

static void mt_test_pack_contact(u8 *dst, const struct mt_test_contact *c)
{
	dst[0] = c->flags;
	dst[1] = c->id;
	dst[2] = c->x & 0xff;
	dst[3] = c->x >> 8;
	dst[4] = c->y & 0xff;
	dst[5] = c->y >> 8;
	dst[6] = c->w;
	dst[7] = c->h;
}

static void mt_test_send_touch_report(struct kunit *test,
				      struct hid_device *hdev, u8 report_id,
				      const struct mt_test_contact *c0,
				      const struct mt_test_contact *c1,
				      u16 scantime, u8 contact_count)
{
	u8 pkt[20] = { 0 };
	size_t len = sizeof(pkt);
	int ret;

	pkt[0] = report_id;
	if (c0)
		mt_test_pack_contact(&pkt[1], c0);
	if (c1)
		mt_test_pack_contact(&pkt[9], c1);
	if (report_id == 8) {
		pkt[17] = contact_count;
		len = 18;
	} else {
		pkt[17] = scantime & 0xff;
		pkt[18] = scantime >> 8;
		pkt[19] = contact_count;
	}

	ret = hid_input_report(hdev, HID_INPUT_REPORT, pkt, len, 1);
	KUNIT_ASSERT_EQ(test, ret, 0);
}

static void mt_test_send_touch(struct kunit *test, struct hid_device *hdev,
			       const struct mt_test_contact *c0,
			       const struct mt_test_contact *c1,
			       u16 scantime, u8 contact_count)
{
	mt_test_send_touch_report(test, hdev, 1, c0, c1, scantime,
				  contact_count);
}

static void mt_test_send_pen(struct kunit *test, struct hid_device *hdev,
			     u8 flags, u16 x, u16 y, u16 pressure)
{
	u8 pkt[8] = {
		3,
		flags,
		x & 0xff, x >> 8,
		y & 0xff, y >> 8,
		pressure & 0xff, pressure >> 8,
	};
	int ret;

	ret = hid_input_report(hdev, HID_INPUT_REPORT, pkt, sizeof(pkt), 1);
	KUNIT_ASSERT_EQ(test, ret, 0);
}

static bool mt_test_slot_active(struct input_dev *touch_input, int slotnum)
{
	unsigned long flags;
	bool active;

	spin_lock_irqsave(&touch_input->event_lock, flags);
	active = input_mt_is_active(&touch_input->mt->slots[slotnum]);
	spin_unlock_irqrestore(&touch_input->event_lock, flags);

	return active;
}

static int mt_test_slot_tracking_id(struct input_dev *touch_input, int slotnum)
{
	unsigned long flags;
	int tid;

	spin_lock_irqsave(&touch_input->event_lock, flags);
	tid = input_mt_get_value(&touch_input->mt->slots[slotnum],
				 ABS_MT_TRACKING_ID);
	spin_unlock_irqrestore(&touch_input->event_lock, flags);

	return tid;
}

static bool mt_test_key_pressed(struct input_dev *dev, unsigned int code)
{
	unsigned long flags;
	bool pressed;

	spin_lock_irqsave(&dev->event_lock, flags);
	pressed = test_bit(code, dev->key);
	spin_unlock_irqrestore(&dev->event_lock, flags);

	return pressed;
}

/* Wait until release_timer has released the slot. */
static bool mt_test_wait_released(struct input_dev *touch_input, int slotnum)
{
	struct input_mt *mt = touch_input->mt;
	int i;

	for (i = 0; i < MT_TEST_POLL_ITERS; i++) {
		unsigned long flags;
		bool released;

		msleep(MT_TEST_POLL_MS);
		spin_lock_irqsave(&touch_input->event_lock, flags);
		released = !input_mt_is_active(&mt->slots[slotnum]) &&
			   !test_bit(BTN_TOUCH, touch_input->key);
		spin_unlock_irqrestore(&touch_input->event_lock, flags);
		if (released)
			return true;
	}

	return false;
}

static void mt_test_find_first_syns(struct mt_test_fixture *fix,
				    int *touch_syn_idx, int *stylus_syn_idx)
{
	unsigned long flags;
	unsigned int i;

	*touch_syn_idx = -1;
	*stylus_syn_idx = -1;

	spin_lock_irqsave(&fix->event_lock, flags);
	for (i = 0; i < fix->num_events; i++) {
		if (fix->events[i].type != EV_SYN ||
		    fix->events[i].code != SYN_REPORT)
			continue;
		if (!fix->events[i].is_stylus && *touch_syn_idx < 0)
			*touch_syn_idx = i;
		if (fix->events[i].is_stylus && *stylus_syn_idx < 0)
			*stylus_syn_idx = i;
	}
	spin_unlock_irqrestore(&fix->event_lock, flags);
}

static void mt_test_destroy_hid(void *ctx)
{
	hid_destroy_device(ctx);
}

static void mt_test_unregister_handler(void *ctx)
{
	input_unregister_handler(ctx);
}

static struct mt_test_fixture *
mt_test_create_fixture_ll(struct kunit *test, u32 vendor, u32 product,
			  const char *name,
			  const struct hid_ll_driver *ll_driver,
			  bool record_events)
{
	struct mt_test_fixture *fix;
	struct hid_device *hdev;
	struct hid_input *hi;
	int ret;

	fix = kunit_kzalloc(test, sizeof(*fix), GFP_KERNEL);
	KUNIT_ASSERT_NOT_ERR_OR_NULL(test, fix);
	spin_lock_init(&fix->event_lock);

	hdev = hid_allocate_device();
	KUNIT_ASSERT_NOT_ERR_OR_NULL(test, hdev);
	ret = kunit_add_action_or_reset(test, mt_test_destroy_hid, hdev);
	KUNIT_ASSERT_EQ(test, ret, 0);

	hdev->ll_driver = ll_driver;
	hdev->bus = BUS_I2C;
	hdev->vendor = vendor;
	hdev->product = product;
	strscpy(hdev->name, name, sizeof(hdev->name));

	ret = hid_add_device(hdev);
	KUNIT_ASSERT_EQ(test, ret, 0);
	KUNIT_ASSERT_EQ(test, hdev->group, HID_GROUP_MULTITOUCH_WIN_8);
	KUNIT_ASSERT_NOT_ERR_OR_NULL(test, hdev->driver);
	KUNIT_ASSERT_STREQ(test, hdev->driver->name, "hid-multitouch");

	fix->hdev = hdev;
	list_for_each_entry(hi, &hdev->inputs, list) {
		if (!hi->input->mt)
			fix->stylus_input = hi->input;
		else if (test_bit(INPUT_PROP_POINTER, hi->input->propbit))
			fix->touch_input2 = hi->input;
		else
			fix->touch_input = hi->input;
	}
	KUNIT_ASSERT_NOT_ERR_OR_NULL(test, fix->touch_input);
	if (ll_driver == &mt_test_dual_mt_ll_driver)
		KUNIT_ASSERT_NOT_ERR_OR_NULL(test, fix->touch_input2);
	else
		KUNIT_ASSERT_NOT_ERR_OR_NULL(test, fix->stylus_input);

	if (record_events) {
		fix->events = kunit_kcalloc(test, MT_TEST_MAX_EVENTS,
					    sizeof(*fix->events), GFP_KERNEL);
		KUNIT_ASSERT_NOT_ERR_OR_NULL(test, fix->events);

		fix->handler.event = mt_test_input_event;
		fix->handler.connect = mt_test_input_connect;
		fix->handler.disconnect = mt_test_input_disconnect;
		fix->handler.name = "mt-kunit-handler";
		fix->handler.id_table = mt_test_input_ids;
		fix->handler.private = fix;

		ret = input_register_handler(&fix->handler);
		KUNIT_ASSERT_EQ(test, ret, 0);
		ret = kunit_add_action_or_reset(test,
						mt_test_unregister_handler,
						&fix->handler);
		KUNIT_ASSERT_EQ(test, ret, 0);
	}

	return fix;
}

static struct mt_test_fixture *mt_test_create_fixture(struct kunit *test,
						      u32 vendor, u32 product,
						      const char *name,
						      bool record_events)
{
	return mt_test_create_fixture_ll(test, vendor, product, name,
					 &mt_test_combo_ll_driver,
					 record_events);
}

static void hid_test_mt_omitted_secondary_slot_expires(struct kunit *test)
{
	struct mt_test_fixture *fix;
	struct mt_test_contact f0_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 0, .x = 100, .y = 200, .w = 20, .h = 20,
	};
	struct mt_test_contact f1_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 1, .x = 500, .y = 600, .w = 25, .h = 25,
	};
	int orig_tid;
	int i;

	fix = mt_test_create_fixture(test, 0x1234, 0x5678,
				     "Generic Win8 Combo 1234:5678", false);

	mt_test_send_touch(test, fix->hdev, &f0_down, &f1_down, 100, 2);
	KUNIT_ASSERT_TRUE(test, mt_test_slot_active(fix->touch_input, 0));
	KUNIT_ASSERT_TRUE(test, mt_test_slot_active(fix->touch_input, 1));
	orig_tid = mt_test_slot_tracking_id(fix->touch_input, 0);
	KUNIT_ASSERT_GE(test, orig_tid, 0);

	/* A single omitted frame must not drop slot 1 immediately. */
	f0_down.x += 5;
	mt_test_send_touch(test, fix->hdev, &f0_down, NULL, 150, 1);
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 0));
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 1));

	/* Reporting only slot 0 past 100 ms must expire only slot 1. */
	for (i = 0; i < MT_TEST_REFRESH_ITERS; i++) {
		usleep_range(5000, 10000);
		f0_down.x += 5;
		mt_test_send_touch(test, fix->hdev, &f0_down, NULL,
				   200 + i * 100, 1);
		if (!mt_test_slot_active(fix->touch_input, 1))
			break;
	}

	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 0));
	KUNIT_EXPECT_EQ(test, mt_test_slot_tracking_id(fix->touch_input, 0),
			orig_tid);
	KUNIT_EXPECT_FALSE(test, mt_test_slot_active(fix->touch_input, 1));
	KUNIT_EXPECT_TRUE(test,
			  mt_test_key_pressed(fix->touch_input, BTN_TOUCH));
}

static void hid_test_mt_pen_releases_touch_slots(struct kunit *test)
{
	struct mt_test_fixture *fix;
	struct mt_test_contact f0_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 0, .x = 120, .y = 240, .w = 18, .h = 18,
	};
	struct mt_test_contact f1_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 1, .x = 640, .y = 480, .w = 22, .h = 22,
	};
	struct mt_test_contact f2_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 2, .x = 800, .y = 700, .w = 24, .h = 24,
	};
	int touch_release_syn_idx;
	int stylus_first_syn_idx;

	fix = mt_test_create_fixture(test, USB_VENDOR_ID_ELAN, 0x40fb,
				     "ELAN9004:00 04F3:40FB", true);

	/* Two-packet touch frame activating slots 0, 1, and 2. */
	mt_test_send_touch(test, fix->hdev, &f0_down, &f1_down, 100, 3);
	mt_test_send_touch(test, fix->hdev, &f2_down, NULL, 100, 0);
	KUNIT_ASSERT_TRUE(test, mt_test_slot_active(fix->touch_input, 0));
	KUNIT_ASSERT_TRUE(test, mt_test_slot_active(fix->touch_input, 1));
	KUNIT_ASSERT_TRUE(test, mt_test_slot_active(fix->touch_input, 2));

	/* An out-of-range pen report must not release active touch slots. */
	mt_test_send_pen(test, fix->hdev, 0, 700, 500, 0);
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 0));
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 1));
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 2));

	/*
	 * Start a two-packet frame with a palm liftoff in slot 0 and let the
	 * pen cut it off after the first packet. A hovering pen must not
	 * release touch slots; a pen contact must release them all before its
	 * first SYN_REPORT.
	 */
	f0_down.flags = 0;
	mt_test_send_touch(test, fix->hdev, &f0_down, &f1_down, 200, 3);
	mt_test_send_pen(test, fix->hdev, PEN_FLAG_INRANGE, 700, 500, 0);
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 1));
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 2));

	mt_test_reset_events(fix);
	mt_test_send_pen(test, fix->hdev, PEN_FLAG_INRANGE | PEN_FLAG_TIP,
			 710, 510, 1024);

	KUNIT_EXPECT_FALSE(test, mt_test_slot_active(fix->touch_input, 0));
	KUNIT_EXPECT_FALSE(test, mt_test_slot_active(fix->touch_input, 1));
	KUNIT_EXPECT_FALSE(test, mt_test_slot_active(fix->touch_input, 2));
	KUNIT_EXPECT_FALSE(test,
			   mt_test_key_pressed(fix->touch_input, BTN_TOUCH));
	KUNIT_EXPECT_TRUE(test,
			  mt_test_key_pressed(fix->stylus_input, BTN_TOOL_PEN));
	KUNIT_EXPECT_TRUE(test,
			  mt_test_key_pressed(fix->stylus_input, BTN_TOUCH));

	mt_test_find_first_syns(fix, &touch_release_syn_idx,
				&stylus_first_syn_idx);
	KUNIT_EXPECT_GE(test, touch_release_syn_idx, 0);
	KUNIT_EXPECT_GT(test, stylus_first_syn_idx, touch_release_syn_idx);

	/* The cut-off palm liftoff must not release a new tap in slot 0. */
	mt_test_send_pen(test, fix->hdev, 0, 710, 510, 0);
	f0_down.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE;
	mt_test_send_touch(test, fix->hdev, &f0_down, NULL, 300, 1);
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 0));
	KUNIT_EXPECT_TRUE(test,
			  mt_test_key_pressed(fix->touch_input, BTN_TOUCH));

	/* Inverted hover keeps touch active; eraser contact releases it. */
	mt_test_send_pen(test, fix->hdev, PEN_FLAG_INRANGE | PEN_FLAG_INVERT,
			 710, 510, 0);
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 0));
	mt_test_send_pen(test, fix->hdev,
			 PEN_FLAG_INRANGE | PEN_FLAG_INVERT | PEN_FLAG_ERASER,
			 710, 510, 512);
	KUNIT_EXPECT_FALSE(test, mt_test_slot_active(fix->touch_input, 0));

	/* A cut-off Confidence=1 liftoff packet still flushes BTN_TOUCH on pen. */
	mt_test_send_pen(test, fix->hdev, 0, 710, 510, 0);
	mt_test_send_touch(test, fix->hdev, &f0_down, NULL, 400, 1);
	f0_down.flags = MT_FLAG_CONFIDENCE;
	mt_test_send_touch(test, fix->hdev, &f0_down, NULL, 500, 3);
	KUNIT_ASSERT_TRUE(test,
			  mt_test_key_pressed(fix->touch_input, BTN_TOUCH));
	mt_test_send_pen(test, fix->hdev, PEN_FLAG_INRANGE | PEN_FLAG_TIP,
			 710, 510, 1024);
	KUNIT_EXPECT_FALSE(test,
			   mt_test_key_pressed(fix->touch_input, BTN_TOUCH));
}

static void hid_test_mt_generic_win8_pen_keeps_touch(struct kunit *test)
{
	struct mt_test_fixture *fix;
	struct mt_test_contact f0_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 0, .x = 120, .y = 240, .w = 18, .h = 18,
	};
	struct mt_test_contact f1_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 1, .x = 640, .y = 480, .w = 22, .h = 22,
	};

	fix = mt_test_create_fixture(test, 0x1234, 0x5678,
				     "Generic Win8 Combo 1234:5678", false);

	mt_test_send_touch(test, fix->hdev, &f0_down, &f1_down, 100, 2);
	mt_test_send_pen(test, fix->hdev, PEN_FLAG_INRANGE | PEN_FLAG_TIP,
			 710, 510, 1024);

	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 0));
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 1));
	KUNIT_EXPECT_TRUE(test,
			  mt_test_key_pressed(fix->touch_input, BTN_TOUCH));
	KUNIT_EXPECT_TRUE(test,
			  mt_test_key_pressed(fix->stylus_input, BTN_TOOL_PEN));
	KUNIT_EXPECT_TRUE(test,
			  mt_test_key_pressed(fix->stylus_input, BTN_TOUCH));
}

static void hid_test_mt_palm_confidence_liftoff(struct kunit *test)
{
	struct mt_test_fixture *fix;
	struct mt_test_contact f0_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 0, .x = 300, .y = 400, .w = 30, .h = 30,
	};
	struct mt_test_contact f0_palm_lift = {
		.flags = 0,
		.id = 0, .x = 300, .y = 400, .w = 50, .h = 50,
	};
	int palm_idx = -1;
	int syn1_idx = -1;
	int lift_idx = -1;
	int syn2_idx = -1;
	unsigned long flags;
	unsigned int i;

	fix = mt_test_create_fixture(test, USB_VENDOR_ID_ELAN, 0x40fb,
				     "ELAN9004:00 04F3:40FB", true);

	mt_test_send_touch(test, fix->hdev, &f0_down, NULL, 100, 1);
	KUNIT_ASSERT_TRUE(test, mt_test_slot_active(fix->touch_input, 0));

	mt_test_reset_events(fix);
	mt_test_send_touch(test, fix->hdev, &f0_palm_lift, NULL, 200, 1);

	/* MT_TOOL_PALM and the liftoff must be sent in separate frames. */
	spin_lock_irqsave(&fix->event_lock, flags);
	for (i = 0; i < fix->num_events; i++) {
		const struct mt_test_recorded_ev *ev = &fix->events[i];

		if (ev->is_stylus)
			continue;
		if (ev->type == EV_ABS && ev->code == ABS_MT_TOOL_TYPE &&
		    ev->value == MT_TOOL_PALM && palm_idx < 0)
			palm_idx = i;
		else if (ev->type == EV_ABS &&
			 ev->code == ABS_MT_TRACKING_ID &&
			 ev->value == -1 && lift_idx < 0)
			lift_idx = i;
		else if (ev->type == EV_SYN && ev->code == SYN_REPORT) {
			if (syn1_idx < 0)
				syn1_idx = i;
			else if (syn2_idx < 0)
				syn2_idx = i;
		}
	}
	spin_unlock_irqrestore(&fix->event_lock, flags);

	KUNIT_EXPECT_GE(test, palm_idx, 0);
	KUNIT_EXPECT_GT(test, syn1_idx, palm_idx);
	KUNIT_EXPECT_GT(test, lift_idx, syn1_idx);
	KUNIT_EXPECT_GT(test, syn2_idx, lift_idx);
	KUNIT_EXPECT_FALSE(test, mt_test_slot_active(fix->touch_input, 0));
	KUNIT_EXPECT_FALSE(test,
			   mt_test_key_pressed(fix->touch_input, BTN_TOUCH));
}

static void hid_test_mt_idle_zero_cc_expires(struct kunit *test)
{
	struct mt_test_fixture *fix;
	struct mt_test_contact f0_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 0, .x = 150, .y = 250, .w = 20, .h = 20,
	};
	struct mt_test_contact f1_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 1, .x = 450, .y = 550, .w = 20, .h = 20,
	};
	struct mt_test_contact f2_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 2, .x = 750, .y = 650, .w = 20, .h = 20,
	};
	int i;

	/* Report ID 8 omits ScanTime; Report ID 4 includes ScanTime. */
	fix = mt_test_create_fixture_ll(test, 0x1234, 0x5679,
					"Generic Win8 Dual MT 1234:5679",
					&mt_test_dual_mt_ll_driver, false);

	/* Two-packet frame on Report ID 8 also tests continuation cc=0. */
	mt_test_send_touch_report(test, fix->hdev, 8, &f0_down, &f1_down,
				  0, 3);
	mt_test_send_touch_report(test, fix->hdev, 8, &f2_down, NULL, 0, 0);
	mt_test_send_touch_report(test, fix->hdev, 4, &f0_down, &f1_down,
				  100, 2);
	KUNIT_ASSERT_TRUE(test, mt_test_slot_active(fix->touch_input, 0));
	KUNIT_ASSERT_TRUE(test, mt_test_slot_active(fix->touch_input, 1));
	KUNIT_ASSERT_TRUE(test, mt_test_slot_active(fix->touch_input, 2));
	KUNIT_ASSERT_TRUE(test, mt_test_slot_active(fix->touch_input2, 0));
	KUNIT_ASSERT_TRUE(test, mt_test_slot_active(fix->touch_input2, 1));

	/* A single immediate ContactCount=0 report must not drop slots yet. */
	mt_test_send_touch_report(test, fix->hdev, 8, NULL, NULL, 0, 0);
	mt_test_send_touch_report(test, fix->hdev, 4, NULL, NULL, 150, 0);
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 0));
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 1));
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input, 2));
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input2, 0));
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input2, 1));

	for (i = 0; i < MT_TEST_REFRESH_ITERS; i++) {
		usleep_range(5000, 10000);
		/* Reports keep coming, so release_timer must not fire. */
		KUNIT_ASSERT_TRUE(test,
				  mt_test_slot_active(fix->touch_input, 0) ||
				  mt_test_slot_active(fix->touch_input, 1) ||
				  mt_test_slot_active(fix->touch_input, 2) ||
				  mt_test_slot_active(fix->touch_input2, 0) ||
				  mt_test_slot_active(fix->touch_input2, 1));
		mt_test_send_touch_report(test, fix->hdev, 8, NULL, NULL,
					  0, 0);
		mt_test_send_touch_report(test, fix->hdev, 4, NULL, NULL,
					  200 + i * 100, 0);
		if (!mt_test_slot_active(fix->touch_input, 0) &&
		    !mt_test_slot_active(fix->touch_input, 1) &&
		    !mt_test_slot_active(fix->touch_input, 2) &&
		    !mt_test_slot_active(fix->touch_input2, 0) &&
		    !mt_test_slot_active(fix->touch_input2, 1))
			break;
	}

	KUNIT_EXPECT_FALSE(test, mt_test_slot_active(fix->touch_input, 0));
	KUNIT_EXPECT_FALSE(test, mt_test_slot_active(fix->touch_input, 1));
	KUNIT_EXPECT_FALSE(test, mt_test_slot_active(fix->touch_input, 2));
	KUNIT_EXPECT_FALSE(test,
			   mt_test_key_pressed(fix->touch_input, BTN_TOUCH));
	KUNIT_EXPECT_FALSE(test, mt_test_slot_active(fix->touch_input2, 0));
	KUNIT_EXPECT_FALSE(test, mt_test_slot_active(fix->touch_input2, 1));
	KUNIT_EXPECT_FALSE(test,
			   mt_test_key_pressed(fix->touch_input2, BTN_TOUCH));
}

static void hid_test_mt_multi_app_slot_isolation(struct kunit *test)
{
	struct mt_test_fixture *fix;
	struct mt_test_contact a0_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 0, .x = 100, .y = 200, .w = 20, .h = 20,
	};
	struct mt_test_contact a0_up;
	struct mt_test_contact b0_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 0, .x = 300, .y = 400, .w = 20, .h = 20,
	};
	struct mt_test_contact b1_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 1, .x = 600, .y = 700, .w = 20, .h = 20,
	};
	int a0_tid;
	int b1_tid;
	int i;

	fix = mt_test_create_fixture_ll(test, 0x1234, 0x5679,
					"Generic Win8 Dual MT 1234:5679",
					&mt_test_dual_mt_ll_driver, false);

	mt_test_send_touch_report(test, fix->hdev, 8, &a0_down, NULL, 0, 1);
	mt_test_send_touch_report(test, fix->hdev, 4, &b0_down, &b1_down,
				  100, 2);
	KUNIT_ASSERT_TRUE(test, mt_test_slot_active(fix->touch_input, 0));
	KUNIT_ASSERT_TRUE(test, mt_test_slot_active(fix->touch_input2, 0));
	KUNIT_ASSERT_TRUE(test, mt_test_slot_active(fix->touch_input2, 1));
	a0_tid = mt_test_slot_tracking_id(fix->touch_input, 0);
	b1_tid = mt_test_slot_tracking_id(fix->touch_input2, 1);

	/*
	 * Keep reporting slot 0 on the touchscreen and slot 1 on the touchpad.
	 * Only slot 0 on the touchpad must expire.
	 */
	for (i = 0; i < MT_TEST_REFRESH_ITERS; i++) {
		usleep_range(5000, 10000);
		mt_test_send_touch_report(test, fix->hdev, 8, &a0_down, NULL,
					  0, 1);
		mt_test_send_touch_report(test, fix->hdev, 4, &b1_down, NULL,
					  200 + i * 100, 1);
		if (!mt_test_slot_active(fix->touch_input2, 0))
			break;
	}

	KUNIT_EXPECT_FALSE(test, mt_test_slot_active(fix->touch_input2, 0));
	KUNIT_EXPECT_EQ(test, mt_test_slot_tracking_id(fix->touch_input2, 1),
			b1_tid);
	KUNIT_EXPECT_EQ(test, mt_test_slot_tracking_id(fix->touch_input, 0),
			a0_tid);

	/*
	 * Lifting the last touchscreen contact must not disarm release_timer
	 * while the touchpad still has an active slot.
	 */
	a0_up = a0_down;
	a0_up.flags = MT_FLAG_CONFIDENCE;
	mt_test_send_touch_report(test, fix->hdev, 8, &a0_up, NULL, 0, 1);
	KUNIT_EXPECT_FALSE(test, mt_test_slot_active(fix->touch_input, 0));
	KUNIT_EXPECT_TRUE(test, mt_test_slot_active(fix->touch_input2, 1));
	KUNIT_EXPECT_TRUE(test, mt_test_wait_released(fix->touch_input2, 1));
}

static struct kunit_case hid_multitouch_test_cases[] = {
	KUNIT_CASE_SLOW(hid_test_mt_omitted_secondary_slot_expires),
	KUNIT_CASE(hid_test_mt_pen_releases_touch_slots),
	KUNIT_CASE(hid_test_mt_generic_win8_pen_keeps_touch),
	KUNIT_CASE(hid_test_mt_palm_confidence_liftoff),
	KUNIT_CASE_SLOW(hid_test_mt_idle_zero_cc_expires),
	KUNIT_CASE_SLOW(hid_test_mt_multi_app_slot_isolation),
	{}
};

static struct kunit_suite hid_multitouch_test_suite = {
	.name = "hid_multitouch",
	.test_cases = hid_multitouch_test_cases,
};

kunit_test_suite(hid_multitouch_test_suite);
