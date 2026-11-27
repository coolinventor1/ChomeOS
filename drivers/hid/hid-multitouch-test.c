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
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/types.h>

#include "hid-ids.h"

/*
 * Win8 Multitouch Touchscreen (Report ID 1, 2 contacts/packet, max 10) +
 * Pen / Stylus (Report ID 3) combo HID report descriptor.
 */
static const u8 mt_test_combo_rdesc[] = {
	/* Collection (Application: Touch Screen) */
	0x05, 0x0d, 0x09, 0x04, 0xa1, 0x01,
	0x85, 0x01,
	/* Finger slot 0 */
	0x09, 0x22, 0xa1, 0x02,			/* Usage (Finger), Logical */
	0x09, 0x42, 0x09, 0x32, 0x09, 0x47,	/*   Tip, InRange, Confidence */
	0x15, 0x00, 0x25, 0x01,
	0x75, 0x01, 0x95, 0x03, 0x81, 0x02,
	0x95, 0x05, 0x81, 0x03,			/*   5-bit padding */
	0x09, 0x51,				/*   Contact Identifier */
	0x25, 0x3f, 0x75, 0x08, 0x95, 0x01, 0x81, 0x02,
	0x05, 0x01, 0x09, 0x30, 0x09, 0x31,	/*   Generic Desktop X, Y */
	0x26, 0x00, 0x10, 0x75, 0x10, 0x95, 0x02, 0x81, 0x02,
	0x05, 0x0d, 0x09, 0x48, 0x09, 0x49,	/*   Digitizer Width, Height */
	0x26, 0xff, 0x00, 0x75, 0x08, 0x95, 0x02, 0x81, 0x02,
	0xc0,
	/* Finger slot 1 */
	0x05, 0x0d, 0x09, 0x22, 0xa1, 0x02,
	0x09, 0x42, 0x09, 0x32, 0x09, 0x47,
	0x15, 0x00, 0x25, 0x01,
	0x75, 0x01, 0x95, 0x03, 0x81, 0x02,
	0x95, 0x05, 0x81, 0x03,
	0x09, 0x51, 0x25, 0x3f, 0x75, 0x08, 0x95, 0x01, 0x81, 0x02,
	0x05, 0x01, 0x09, 0x30, 0x09, 0x31,
	0x26, 0x00, 0x10, 0x75, 0x10, 0x95, 0x02, 0x81, 0x02,
	0x05, 0x0d, 0x09, 0x48, 0x09, 0x49,
	0x26, 0xff, 0x00, 0x75, 0x08, 0x95, 0x02, 0x81, 0x02,
	0xc0,
	/* Scan Time + Contact Count */
	0x05, 0x0d,
	0x09, 0x56,
	0x27, 0xff, 0xff, 0x00, 0x00,
	0x75, 0x10, 0x95, 0x01, 0x81, 0x02,
	0x09, 0x54,
	0x25, 0x0a, 0x75, 0x08, 0x95, 0x01, 0x81, 0x02,
	/* Feature Report ID 2: Contact Count Maximum (10) */
	0x85, 0x02, 0x09, 0x55,
	0x15, 0x00, 0x25, 0x0a, 0x75, 0x08, 0x95, 0x01, 0xb1, 0x02,
	/* Feature Report ID 5: Win8 Certification Blob (0xff00:0x00c5) */
	0x85, 0x05, 0x06, 0x00, 0xff, 0x09, 0xc5,
	0x15, 0x00, 0x26, 0xff, 0x00, 0x75, 0x08, 0x96, 0x00, 0x01, 0xb1, 0x02,
	0xc0,
	/* Collection (Application: Pen, Report ID 3) */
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

struct mt_test_recorded_ev {
	bool is_stylus;
	unsigned int type;
	unsigned int code;
	int value;
};

#define MT_TEST_MAX_EVENTS 256

struct mt_test_fixture {
	struct hid_device *hdev;
	struct input_dev *touch_input;
	struct input_dev *stylus_input;
	struct input_handler handler;
	spinlock_t event_lock;	/* protects events[] and num_events */
	struct mt_test_recorded_ev events[MT_TEST_MAX_EVENTS];
	unsigned int num_events;
};

static int mt_test_ll_parse(struct hid_device *hdev)
{
	return hid_parse_report(hdev, (u8 *)mt_test_combo_rdesc,
				sizeof(mt_test_combo_rdesc));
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
	if (reqtype == HID_REQ_GET_REPORT && len >= 1) {
		buf[0] = reportnum;
		if (reportnum == 2 && len >= 2) {
			buf[1] = 10;
			return 2;
		}
	}
	return len;
}

static const struct hid_ll_driver mt_test_ll_driver = {
	.parse = mt_test_ll_parse,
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

	if (dev != fix->touch_input && dev != fix->stylus_input)
		return -ENODEV;

	handle = kzalloc(sizeof(*handle), GFP_KERNEL);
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
	u8 flags;	/* bit0=Tip, bit1=InRange, bit2=Confidence */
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

static void mt_test_send_touch(struct kunit *test, struct hid_device *hdev,
			       const struct mt_test_contact *c0,
			       const struct mt_test_contact *c1,
			       u16 scantime, u8 contact_count)
{
	u8 pkt[20] = { 0 };
	int ret;

	pkt[0] = 1;
	if (c0)
		mt_test_pack_contact(&pkt[1], c0);
	if (c1)
		mt_test_pack_contact(&pkt[9], c1);
	pkt[17] = scantime & 0xff;
	pkt[18] = scantime >> 8;
	pkt[19] = contact_count;

	ret = hid_input_report(hdev, HID_INPUT_REPORT, pkt, sizeof(pkt), 1);
	KUNIT_ASSERT_EQ(test, ret, 0);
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

static struct mt_test_fixture *mt_test_create_fixture(struct kunit *test,
						      u32 vendor, u32 product,
						      const char *name,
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

	hdev->ll_driver = &mt_test_ll_driver;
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
		if (hi->input->mt)
			fix->touch_input = hi->input;
		else
			fix->stylus_input = hi->input;
	}
	KUNIT_ASSERT_NOT_ERR_OR_NULL(test, fix->touch_input);
	KUNIT_ASSERT_NOT_ERR_OR_NULL(test, fix->stylus_input);

	if (record_events) {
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

static void hid_test_mt_omitted_secondary_slot_expires(struct kunit *test)
{
	struct mt_test_fixture *fix;
	struct input_mt *mt;
	struct mt_test_contact f0_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 0, .x = 100, .y = 200, .w = 20, .h = 20,
	};
	struct mt_test_contact f1_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 1, .x = 500, .y = 600, .w = 25, .h = 25,
	};
	int i;

	fix = mt_test_create_fixture(test, USB_VENDOR_ID_ELAN, 0x40fb,
				     "ELAN9004:00 04F3:40FB", false);
	mt = fix->touch_input->mt;

	mt_test_send_touch(test, fix->hdev, &f0_down, &f1_down, 100, 2);
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[1]));

	/* A single omitted frame must not drop slot 1 immediately. */
	f0_down.x += 5;
	mt_test_send_touch(test, fix->hdev, &f0_down, NULL, 150, 1);
	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&mt->slots[1]));

	/* Reporting only slot 0 past 100 ms must expire only slot 1. */
	for (i = 0; i < 8; i++) {
		msleep(25);
		f0_down.x += 5;
		mt_test_send_touch(test, fix->hdev, &f0_down, NULL,
				   200 + i * 250, 1);
	}

	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_EXPECT_FALSE(test, input_mt_is_active(&mt->slots[1]));
	KUNIT_EXPECT_TRUE(test, test_bit(BTN_TOUCH, fix->touch_input->key));
}

static void hid_test_mt_pen_releases_touch_slots(struct kunit *test)
{
	struct mt_test_fixture *fix;
	struct input_mt *mt;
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
	mt = fix->touch_input->mt;

	/* Two-packet touch frame activating slots 0, 1, and 2. */
	mt_test_send_touch(test, fix->hdev, &f0_down, &f1_down, 100, 3);
	mt_test_send_touch(test, fix->hdev, &f2_down, NULL, 100, 0);
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[1]));
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[2]));

	/* An out-of-range pen report must not release active touch slots. */
	mt_test_send_pen(test, fix->hdev, 0, 700, 500, 0);
	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&mt->slots[1]));
	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&mt->slots[2]));

	/*
	 * Start a multi-packet frame with a palm liftoff in slot 0 and let pen
	 * proximity preempt packet 2; all touch slots and pending_palm_slots
	 * must clear before the pen SYN_REPORT.
	 */
	f0_down.flags = 0;
	mt_test_send_touch(test, fix->hdev, &f0_down, &f1_down, 200, 3);
	mt_test_reset_events(fix);

	mt_test_send_pen(test, fix->hdev, PEN_FLAG_INRANGE, 700, 500, 0);
	mt_test_send_pen(test, fix->hdev, PEN_FLAG_INRANGE | PEN_FLAG_TIP,
			 710, 510, 1024);

	KUNIT_EXPECT_FALSE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_EXPECT_FALSE(test, input_mt_is_active(&mt->slots[1]));
	KUNIT_EXPECT_FALSE(test, input_mt_is_active(&mt->slots[2]));
	KUNIT_EXPECT_FALSE(test, test_bit(BTN_TOUCH, fix->touch_input->key));
	KUNIT_EXPECT_TRUE(test, test_bit(BTN_TOOL_PEN, fix->stylus_input->key));
	KUNIT_EXPECT_TRUE(test, test_bit(BTN_TOUCH, fix->stylus_input->key));

	mt_test_find_first_syns(fix, &touch_release_syn_idx,
				&stylus_first_syn_idx);
	KUNIT_EXPECT_GE(test, touch_release_syn_idx, 0);
	KUNIT_EXPECT_GT(test, stylus_first_syn_idx, touch_release_syn_idx);

	/* Lift pen and verify a fresh tap in slot 0 is not dropped. */
	mt_test_send_pen(test, fix->hdev, 0, 710, 510, 0);
	f0_down.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE;
	mt_test_send_touch(test, fix->hdev, &f0_down, NULL, 300, 1);
	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_EXPECT_TRUE(test, test_bit(BTN_TOUCH, fix->touch_input->key));

	/*
	 * Verify an incomplete liftoff frame (no active slots while
	 * num_received > 0) flushes on pen entry and resets frame tracking.
	 */
	mt_test_send_touch(test, fix->hdev, &f0_down, &f1_down, 400, 2);
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[1]));

	f0_down.flags = MT_FLAG_CONFIDENCE;
	f1_down.flags = MT_FLAG_CONFIDENCE;
	mt_test_send_touch(test, fix->hdev, &f0_down, &f1_down, 500, 3);
	KUNIT_ASSERT_TRUE(test, test_bit(BTN_TOUCH, fix->touch_input->key));
	mt_test_reset_events(fix);

	mt_test_send_pen(test, fix->hdev, PEN_FLAG_INRANGE, 700, 500, 0);
	KUNIT_EXPECT_FALSE(test, test_bit(BTN_TOUCH, fix->touch_input->key));

	mt_test_find_first_syns(fix, &touch_release_syn_idx,
				&stylus_first_syn_idx);
	KUNIT_EXPECT_GE(test, touch_release_syn_idx, 0);
	KUNIT_EXPECT_GT(test, stylus_first_syn_idx, touch_release_syn_idx);

	mt_test_send_pen(test, fix->hdev, 0, 700, 500, 0);
	f0_down.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE;
	mt_test_send_touch(test, fix->hdev, &f0_down, NULL, 600, 1);
	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_EXPECT_TRUE(test, test_bit(BTN_TOUCH, fix->touch_input->key));
}

static void hid_test_mt_generic_win8_pen_keeps_touch(struct kunit *test)
{
	struct mt_test_fixture *fix;
	struct input_mt *mt;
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
	mt = fix->touch_input->mt;

	mt_test_send_touch(test, fix->hdev, &f0_down, &f1_down, 100, 2);
	mt_test_send_pen(test, fix->hdev, PEN_FLAG_INRANGE | PEN_FLAG_TIP,
			 710, 510, 1024);

	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&mt->slots[1]));
	KUNIT_EXPECT_TRUE(test, test_bit(BTN_TOUCH, fix->touch_input->key));
	KUNIT_EXPECT_TRUE(test, test_bit(BTN_TOOL_PEN, fix->stylus_input->key));
	KUNIT_EXPECT_TRUE(test, test_bit(BTN_TOUCH, fix->stylus_input->key));
}

static void hid_test_mt_palm_confidence_liftoff(struct kunit *test)
{
	struct mt_test_fixture *fix;
	struct input_mt *mt;
	struct mt_test_contact f0_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 0, .x = 300, .y = 400, .w = 30, .h = 30,
	};
	struct mt_test_contact f0_palm_lift = {
		.flags = 0,
		.id = 0, .x = 300, .y = 400, .w = 50, .h = 50,
	};
	bool saw_palm_tool = false;
	unsigned long flags;
	unsigned int i;

	fix = mt_test_create_fixture(test, USB_VENDOR_ID_ELAN, 0x40fb,
				     "ELAN9004:00 04F3:40FB", true);
	mt = fix->touch_input->mt;

	mt_test_send_touch(test, fix->hdev, &f0_down, NULL, 100, 1);
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[0]));

	mt_test_reset_events(fix);
	mt_test_send_touch(test, fix->hdev, &f0_palm_lift, NULL, 200, 1);

	spin_lock_irqsave(&fix->event_lock, flags);
	for (i = 0; i < fix->num_events; i++) {
		if (!fix->events[i].is_stylus &&
		    fix->events[i].type == EV_ABS &&
		    fix->events[i].code == ABS_MT_TOOL_TYPE &&
		    fix->events[i].value == MT_TOOL_PALM)
			saw_palm_tool = true;
	}
	spin_unlock_irqrestore(&fix->event_lock, flags);
	KUNIT_EXPECT_TRUE(test, saw_palm_tool);
	KUNIT_EXPECT_FALSE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_EXPECT_FALSE(test, test_bit(BTN_TOUCH, fix->touch_input->key));
}

static void hid_test_mt_idle_zero_cc_expires(struct kunit *test)
{
	struct mt_test_fixture *fix;
	struct input_mt *mt;
	struct mt_test_contact f0_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 0, .x = 150, .y = 250, .w = 20, .h = 20,
	};
	struct mt_test_contact f1_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 1, .x = 450, .y = 550, .w = 20, .h = 20,
	};
	int i;

	fix = mt_test_create_fixture(test, USB_VENDOR_ID_ELAN, 0x40fb,
				     "ELAN9004:00 04F3:40FB", false);
	mt = fix->touch_input->mt;

	mt_test_send_touch(test, fix->hdev, &f0_down, &f1_down, 100, 2);
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[1]));

	for (i = 0; i < 8; i++) {
		msleep(25);
		mt_test_send_touch(test, fix->hdev, NULL, NULL,
				   200 + i * 250, 0);
	}

	KUNIT_EXPECT_FALSE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_EXPECT_FALSE(test, input_mt_is_active(&mt->slots[1]));
	KUNIT_EXPECT_FALSE(test, test_bit(BTN_TOUCH, fix->touch_input->key));

	/*
	 * Verify an expired slot with no intervening reports is immediately
	 * reusable with a new tracking ID (matching test_mt_release_miss).
	 */
	mt_test_send_touch(test, fix->hdev, &f0_down, NULL, 2500, 1);
	KUNIT_ASSERT_EQ(test,
			input_mt_get_value(&mt->slots[0], ABS_MT_TRACKING_ID),
			2);
	msleep(200);
	KUNIT_ASSERT_FALSE(test, input_mt_is_active(&mt->slots[0]));

	mt_test_send_touch(test, fix->hdev, &f0_down, NULL, 2800, 1);
	KUNIT_EXPECT_EQ(test,
			input_mt_get_value(&mt->slots[0], ABS_MT_TRACKING_ID),
			3);
}

static struct kunit_case hid_multitouch_test_cases[] = {
	KUNIT_CASE(hid_test_mt_omitted_secondary_slot_expires),
	KUNIT_CASE(hid_test_mt_pen_releases_touch_slots),
	KUNIT_CASE(hid_test_mt_generic_win8_pen_keeps_touch),
	KUNIT_CASE(hid_test_mt_palm_confidence_liftoff),
	KUNIT_CASE(hid_test_mt_idle_zero_cc_expires),
	{}
};

static struct kunit_suite hid_multitouch_test_suite = {
	.name = "hid_multitouch",
	.test_cases = hid_multitouch_test_cases,
};

kunit_test_suite(hid_multitouch_test_suite);

MODULE_DESCRIPTION("KUnit tests for hid-multitouch");
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Emilie Roberts <hadrosaur@google.com>");
