// SPDX-License-Identifier: GPL-2.0+
/*
 * KUnit tests for hid-multitouch sticky-finger and combo pen handling
 *
 * Simulates a combo I2C-HID Windows 8 certified multitouch touchscreen + USI
 * stylus digitizer (such as ELAN9004:00 04F3:40FB on the Acer Chromebook Spin
 * 512 (R856TN), ChromeOS Nissa/craask).
 */

#include <kunit/test.h>
#include <linux/delay.h>
#include <linux/hid.h>
#include <linux/input.h>
#include <linux/input/mt.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/spinlock.h>

/*
 * Win8 Multitouch Touchscreen (Report ID 1, 2 contacts/packet, max 10) +
 * USI Pen / Stylus (Report ID 3) combo HID report descriptor.
 */
static const u8 mt_test_combo_rdesc[] = {
	/* Collection (Application: Touch Screen) */
	0x05, 0x0d, 0x09, 0x04, 0xa1, 0x01,
	0x85, 0x01,			/*   Report ID (1) */
	/* Finger slot 0 */
	0x09, 0x22, 0xa1, 0x02,		/*   Usage (Finger), Logical */
	0x09, 0x42,			/*     Usage (Tip Switch) */
	0x09, 0x32,			/*     Usage (In Range) */
	0x09, 0x47,			/*     Usage (Confidence) */
	0x15, 0x00, 0x25, 0x01,		/*     Logical Min (0), Max (1) */
	0x75, 0x01, 0x95, 0x03,		/*     Report Size (1), Count (3) */
	0x81, 0x02,			/*     Input (Data,Var,Abs) */
	0x95, 0x05, 0x81, 0x03,		/*     5-bit padding */
	0x09, 0x51,			/*     Usage (Contact Identifier) */
	0x25, 0x3f, 0x75, 0x08, 0x95, 0x01,
	0x81, 0x02,			/*     Input (Data,Var,Abs) */
	0x05, 0x01,			/*     Usage Page (Generic Desktop) */
	0x09, 0x30, 0x09, 0x31,		/*     Usage (X), Usage (Y) */
	0x26, 0x00, 0x10,		/*     Logical Max (4096) */
	0x75, 0x10, 0x95, 0x02,
	0x81, 0x02,			/*     Input (Data,Var,Abs) */
	0x05, 0x0d,			/*     Usage Page (Digitizers) */
	0x09, 0x48, 0x09, 0x49,		/*     Usage (Width), Usage (Height) */
	0x26, 0xff, 0x00,		/*     Logical Max (255) */
	0x75, 0x08, 0x95, 0x02,
	0x81, 0x02,			/*     Input (Data,Var,Abs) */
	0xc0,				/*   End Collection */
	/* Finger slot 1 */
	0x05, 0x0d, 0x09, 0x22, 0xa1, 0x02,
	0x09, 0x42, 0x09, 0x32, 0x09, 0x47,
	0x15, 0x00, 0x25, 0x01,
	0x75, 0x01, 0x95, 0x03, 0x81, 0x02,
	0x95, 0x05, 0x81, 0x03,
	0x09, 0x51,
	0x25, 0x3f, 0x75, 0x08, 0x95, 0x01, 0x81, 0x02,
	0x05, 0x01, 0x09, 0x30, 0x09, 0x31,
	0x26, 0x00, 0x10, 0x75, 0x10, 0x95, 0x02, 0x81, 0x02,
	0x05, 0x0d, 0x09, 0x48, 0x09, 0x49,
	0x26, 0xff, 0x00, 0x75, 0x08, 0x95, 0x02, 0x81, 0x02,
	0xc0,
	/* Scan Time + Contact Count */
	0x05, 0x0d,
	0x09, 0x56,			/*   Usage (Scan Time) */
	0x27, 0xff, 0xff, 0x00, 0x00,
	0x75, 0x10, 0x95, 0x01, 0x81, 0x02,
	0x09, 0x54,			/*   Usage (Contact Count) */
	0x25, 0x0a, 0x75, 0x08, 0x95, 0x01, 0x81, 0x02,
	/* Feature Report ID 2: Contact Count Maximum (10) */
	0x85, 0x02, 0x09, 0x55,
	0x15, 0x00, 0x25, 0x0a, 0x75, 0x08, 0x95, 0x01, 0xb1, 0x02,
	/* Feature Report ID 5: Win8 Certification Blob (0xff00:0x00c5) */
	0x85, 0x05, 0x06, 0x00, 0xff, 0x09, 0xc5,
	0x15, 0x00, 0x26, 0xff, 0x00, 0x75, 0x08, 0x96, 0x00, 0x01, 0xb1, 0x02,
	0xc0,
	/* Collection (Application: Pen / USI Stylus, Report ID 3) */
	0x05, 0x0d, 0x09, 0x02, 0xa1, 0x01,
	0x85, 0x03,
	0x09, 0x20, 0xa1, 0x00,		/*   Usage (Stylus), Physical */
	0x09, 0x42,			/*     Tip Switch */
	0x09, 0x44,			/*     Barrel Switch */
	0x09, 0x3c,			/*     Invert */
	0x09, 0x45,			/*     Eraser */
	0x09, 0x32,			/*     In Range */
	0x15, 0x00, 0x25, 0x01,
	0x75, 0x01, 0x95, 0x05, 0x81, 0x02,
	0x95, 0x03, 0x81, 0x03,
	0x05, 0x01, 0x09, 0x30, 0x09, 0x31,
	0x26, 0x00, 0x10, 0x75, 0x10, 0x95, 0x02, 0x81, 0x02,
	0x05, 0x0d, 0x09, 0x30,		/*     Tip Pressure */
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

static struct hid_ll_driver mt_test_ll_driver = {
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
		.flags = INPUT_DEVICE_ID_MATCH_BUS |
			 INPUT_DEVICE_ID_MATCH_VENDOR |
			 INPUT_DEVICE_ID_MATCH_PRODUCT,
		.bustype = BUS_I2C,
		.vendor = 0x04f3,
		.product = 0x40fb,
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

static void mt_test_send_touch(struct mt_test_fixture *fix,
			       const struct mt_test_contact *c0,
			       const struct mt_test_contact *c1,
			       u16 scantime, u8 contact_count)
{
	u8 pkt[20] = { 0 };

	pkt[0] = 1;
	if (c0)
		mt_test_pack_contact(&pkt[1], c0);
	if (c1)
		mt_test_pack_contact(&pkt[9], c1);
	pkt[17] = scantime & 0xff;
	pkt[18] = scantime >> 8;
	pkt[19] = contact_count;

	hid_input_report(fix->hdev, HID_INPUT_REPORT, pkt, sizeof(pkt), 1);
}

static void mt_test_send_pen_hdev(struct hid_device *hdev,
				  u8 flags, u16 x, u16 y, u16 pressure)
{
	u8 pkt[8] = {
		3,
		flags,
		x & 0xff, x >> 8,
		y & 0xff, y >> 8,
		pressure & 0xff, pressure >> 8,
	};

	hid_input_report(hdev, HID_INPUT_REPORT, pkt, sizeof(pkt), 1);
}

static void mt_test_send_pen(struct mt_test_fixture *fix,
			     u8 flags, u16 x, u16 y, u16 pressure)
{
	mt_test_send_pen_hdev(fix->hdev, flags, x, y, pressure);
}

static void mt_test_destroy_hid(void *ctx)
{
	hid_destroy_device(ctx);
}

static void mt_test_unregister_handler(void *ctx)
{
	input_unregister_handler(ctx);
}

static int mt_test_init(struct kunit *test)
{
	struct mt_test_fixture *fix;
	struct hid_device *hdev;
	struct hid_input *hi;
	int ret;

	fix = kunit_kzalloc(test, sizeof(*fix), GFP_KERNEL);
	KUNIT_ASSERT_NOT_ERR_OR_NULL(test, fix);
	spin_lock_init(&fix->event_lock);
	test->priv = fix;

	hdev = hid_allocate_device();
	KUNIT_ASSERT_FALSE(test, IS_ERR_OR_NULL(hdev));
	ret = kunit_add_action_or_reset(test, mt_test_destroy_hid, hdev);
	KUNIT_ASSERT_EQ(test, ret, 0);
	fix->hdev = hdev;

	hdev->ll_driver = &mt_test_ll_driver;
	hdev->bus = BUS_I2C;
	hdev->vendor = 0x04f3;
	hdev->product = 0x40fb;
	strscpy(hdev->name, "ELAN9004:00 04F3:40FB", sizeof(hdev->name));

	ret = hid_add_device(hdev);
	KUNIT_ASSERT_EQ(test, ret, 0);
	KUNIT_ASSERT_EQ(test, hdev->group, HID_GROUP_MULTITOUCH_WIN_8);
	KUNIT_ASSERT_NOT_ERR_OR_NULL(test, hdev->driver);
	KUNIT_ASSERT_STREQ(test, hdev->driver->name, "hid-multitouch");

	list_for_each_entry(hi, &hdev->inputs, list) {
		if (hi->input->mt)
			fix->touch_input = hi->input;
		else
			fix->stylus_input = hi->input;
	}
	KUNIT_ASSERT_NOT_ERR_OR_NULL(test, fix->touch_input);
	KUNIT_ASSERT_NOT_ERR_OR_NULL(test, fix->stylus_input);

	fix->handler.event = mt_test_input_event;
	fix->handler.connect = mt_test_input_connect;
	fix->handler.disconnect = mt_test_input_disconnect;
	fix->handler.name = "mt-kunit-handler";
	fix->handler.id_table = mt_test_input_ids;
	fix->handler.private = fix;

	ret = input_register_handler(&fix->handler);
	KUNIT_ASSERT_EQ(test, ret, 0);
	ret = kunit_add_action_or_reset(test, mt_test_unregister_handler,
					&fix->handler);
	KUNIT_ASSERT_EQ(test, ret, 0);

	return 0;
}

static void hid_test_multitouch_omitted_secondary_slot_expires(struct kunit *test)
{
	struct mt_test_fixture *fix = test->priv;
	struct input_mt *mt = fix->touch_input->mt;
	struct mt_test_contact f0_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 0, .x = 100, .y = 200, .w = 20, .h = 20,
	};
	struct mt_test_contact f1_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 1, .x = 500, .y = 600, .w = 25, .h = 25,
	};
	int i;

	/* Two fingers touch down in slots 0 and 1. */
	mt_test_send_touch(fix, &f0_down, &f1_down, 100, 2);
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[1]));

	/*
	 * A single frame omitting slot 1 must not immediately drop it, so
	 * transient single-frame omissions do not flicker.
	 */
	f0_down.x += 5;
	mt_test_send_touch(fix, &f0_down, NULL, 150, 1);
	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&mt->slots[1]));

	/*
	 * Continuing to report only slot 0 for >100 ms must expire the
	 * omitted secondary slot 1 without interrupting slot 0.
	 */
	for (i = 0; i < 8; i++) {
		msleep(25);
		f0_down.x += 5;
		mt_test_send_touch(fix, &f0_down, NULL, 200 + i * 250, 1);
	}

	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_EXPECT_FALSE(test, input_mt_is_active(&mt->slots[1]));
	KUNIT_EXPECT_TRUE(test, test_bit(BTN_TOUCH, fix->touch_input->key));
}

static void hid_test_multitouch_pen_releases_touch_slots(struct kunit *test)
{
	struct mt_test_fixture *fix = test->priv;
	struct input_mt *mt = fix->touch_input->mt;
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
	int touch_release_syn_idx = -1;
	int stylus_first_syn_idx = -1;
	unsigned long flags;
	unsigned int i;

	/*
	 * Three contacts touch down across a two-packet frame (slots 0, 1 in
	 * packet 1 with ContactCount=3; secondary slot 2 in continuation
	 * packet 2 with ContactCount=0).
	 */
	mt_test_send_touch(fix, &f0_down, &f1_down, 100, 3);
	mt_test_send_touch(fix, &f2_down, NULL, 100, 0);
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[1]));
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[2]));

	/*
	 * Start a new multi-packet touch frame (ContactCount=3), then let USI
	 * stylus proximity preempt packet 2 within the 100 ms sticky-finger
	 * window on quirked ELAN9004 (04f3:40fb). All lingering touch slots
	 * must be released before pen sync.
	 */
	mt_test_send_touch(fix, &f0_down, &f1_down, 200, 3);
	mt_test_reset_events(fix);

	mt_test_send_pen(fix, PEN_FLAG_INRANGE, 700, 500, 0);
	mt_test_send_pen(fix, PEN_FLAG_INRANGE | PEN_FLAG_TIP, 710, 510, 1024);

	KUNIT_EXPECT_FALSE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_EXPECT_FALSE(test, input_mt_is_active(&mt->slots[1]));
	KUNIT_EXPECT_FALSE(test, input_mt_is_active(&mt->slots[2]));
	KUNIT_EXPECT_FALSE(test, test_bit(BTN_TOUCH, fix->touch_input->key));
	KUNIT_EXPECT_TRUE(test, test_bit(BTN_TOOL_PEN, fix->stylus_input->key));
	KUNIT_EXPECT_TRUE(test, test_bit(BTN_TOUCH, fix->stylus_input->key));

	spin_lock_irqsave(&fix->event_lock, flags);
	for (i = 0; i < fix->num_events; i++) {
		if (fix->events[i].type != EV_SYN ||
		    fix->events[i].code != SYN_REPORT)
			continue;
		if (!fix->events[i].is_stylus && touch_release_syn_idx < 0)
			touch_release_syn_idx = i;
		if (fix->events[i].is_stylus && stylus_first_syn_idx < 0)
			stylus_first_syn_idx = i;
	}
	spin_unlock_irqrestore(&fix->event_lock, flags);
	KUNIT_EXPECT_GE(test, touch_release_syn_idx, 0);
	KUNIT_EXPECT_GT(test, stylus_first_syn_idx, touch_release_syn_idx);
}

static void hid_test_multitouch_generic_win8_pen_preserves_touch(struct kunit *test)
{
	struct hid_device *hdev;
	struct hid_input *hi;
	struct input_dev *touch_input = NULL;
	struct input_dev *stylus_input = NULL;
	struct mt_test_contact f0_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 0, .x = 120, .y = 240, .w = 18, .h = 18,
	};
	struct mt_test_contact f1_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 1, .x = 640, .y = 480, .w = 22, .h = 22,
	};
	u8 pkt[20] = { 0 };
	int ret;

	/*
	 * Generic MT_CLS_WIN_8 devices without MT_QUIRK_RELEASE_TOUCH_ON_PEN
	 * must preserve active touch slots during simultaneous pen input.
	 */
	hdev = hid_allocate_device();
	KUNIT_ASSERT_FALSE(test, IS_ERR_OR_NULL(hdev));
	ret = kunit_add_action_or_reset(test, mt_test_destroy_hid, hdev);
	KUNIT_ASSERT_EQ(test, ret, 0);

	hdev->ll_driver = &mt_test_ll_driver;
	hdev->bus = BUS_I2C;
	hdev->vendor = 0x04f3;
	hdev->product = 0x2a49;
	strscpy(hdev->name, "Generic Win8 Combo 04F3:2A49", sizeof(hdev->name));

	ret = hid_add_device(hdev);
	KUNIT_ASSERT_EQ(test, ret, 0);
	KUNIT_ASSERT_EQ(test, hdev->group, HID_GROUP_MULTITOUCH_WIN_8);

	list_for_each_entry(hi, &hdev->inputs, list) {
		if (hi->input->mt)
			touch_input = hi->input;
		else
			stylus_input = hi->input;
	}
	KUNIT_ASSERT_NOT_ERR_OR_NULL(test, touch_input);
	KUNIT_ASSERT_NOT_ERR_OR_NULL(test, stylus_input);

	pkt[0] = 1;
	mt_test_pack_contact(&pkt[1], &f0_down);
	mt_test_pack_contact(&pkt[9], &f1_down);
	pkt[17] = 100;
	pkt[19] = 2;
	hid_input_report(hdev, HID_INPUT_REPORT, pkt, sizeof(pkt), 1);

	mt_test_send_pen_hdev(hdev, PEN_FLAG_INRANGE | PEN_FLAG_TIP,
			      710, 510, 1024);

	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&touch_input->mt->slots[0]));
	KUNIT_EXPECT_TRUE(test, input_mt_is_active(&touch_input->mt->slots[1]));
	KUNIT_EXPECT_TRUE(test, test_bit(BTN_TOUCH, touch_input->key));
	KUNIT_EXPECT_TRUE(test, test_bit(BTN_TOOL_PEN, stylus_input->key));
	KUNIT_EXPECT_TRUE(test, test_bit(BTN_TOUCH, stylus_input->key));
}

static void hid_test_multitouch_palm_confidence_liftoff(struct kunit *test)
{
	struct mt_test_fixture *fix = test->priv;
	struct input_mt *mt = fix->touch_input->mt;
	struct mt_test_contact f0_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 0, .x = 300, .y = 400, .w = 30, .h = 30,
	};
	struct mt_test_contact f0_palm_lift = {
		.flags = 0, /* Confidence = 0, TipSwitch = 0 */
		.id = 0, .x = 300, .y = 400, .w = 50, .h = 50,
	};
	bool saw_palm_tool = false;
	unsigned long flags;
	unsigned int i;

	mt_test_send_touch(fix, &f0_down, NULL, 100, 1);
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[0]));

	mt_test_reset_events(fix);
	mt_test_send_touch(fix, &f0_palm_lift, NULL, 200, 1);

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

static void hid_test_multitouch_idle_zero_cc_expires(struct kunit *test)
{
	struct mt_test_fixture *fix = test->priv;
	struct input_mt *mt = fix->touch_input->mt;
	struct mt_test_contact f0_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 0, .x = 150, .y = 250, .w = 20, .h = 20,
	};
	struct mt_test_contact f1_down = {
		.flags = MT_FLAG_TIP | MT_FLAG_INRANGE | MT_FLAG_CONFIDENCE,
		.id = 1, .x = 450, .y = 550, .w = 20, .h = 20,
	};
	int i;

	mt_test_send_touch(fix, &f0_down, &f1_down, 100, 2);
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_ASSERT_TRUE(test, input_mt_is_active(&mt->slots[1]));

	/*
	 * Send Contact Count = 0 packets every 25 ms for 200 ms. These contain
	 * no active contacts and must not postpone the 100 ms release_timer.
	 */
	for (i = 0; i < 8; i++) {
		msleep(25);
		mt_test_send_touch(fix, NULL, NULL, 200 + i * 250, 0);
	}

	KUNIT_EXPECT_FALSE(test, input_mt_is_active(&mt->slots[0]));
	KUNIT_EXPECT_FALSE(test, input_mt_is_active(&mt->slots[1]));
	KUNIT_EXPECT_FALSE(test, test_bit(BTN_TOUCH, fix->touch_input->key));
}

static struct kunit_case hid_multitouch_test_cases[] = {
	KUNIT_CASE(hid_test_multitouch_omitted_secondary_slot_expires),
	KUNIT_CASE(hid_test_multitouch_pen_releases_touch_slots),
	KUNIT_CASE(hid_test_multitouch_generic_win8_pen_preserves_touch),
	KUNIT_CASE(hid_test_multitouch_palm_confidence_liftoff),
	KUNIT_CASE(hid_test_multitouch_idle_zero_cc_expires),
	{}
};

static struct kunit_suite hid_multitouch_test_suite = {
	.name = "hid_multitouch_test",
	.init = mt_test_init,
	.test_cases = hid_multitouch_test_cases,
};

kunit_test_suite(hid_multitouch_test_suite);

MODULE_DESCRIPTION("KUnit tests for hid-multitouch");
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Emilie Roberts <hadrosaur@google.com>");
MODULE_SOFTDEP("pre: hid-multitouch");
