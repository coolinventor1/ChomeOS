/*
 * HID driver for primax and similar keyboards with in-band modifiers
 *
 * Copyright 2011 Google Inc. All Rights Reserved
 *
 * Author:
 *	Terry Lambert <tlambert@google.com>
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/device.h>
#include <linux/hid.h>
#include <linux/module.h>

#include "hid-ids.h"

/*
 * Things which can be quirky about these keyboards
 */
#define	Q_INBAND_MOD	0x01	/* modifiers reported as keys */
#define Q_ODD_NUMLOCK	0x02	/* numlock key is omitted/unhappy */
#define Q_NO_NUMLOCK	0x04	/* numpad should send regualar keys */

/*
 * If you are adding a new keyboard ID with larger than 8 byte reports
 * (6 simultaneous key reports), then you may need to increase this...
 */
#define MAXREPORT		8	/* report at most this many bytes */

struct primax_sc {
	unsigned long quirks;		/* device quirks bits */
	u8 numpadkeys[MAXREPORT];	/* numpadkeys last time through */
	u8 xlatekeys[MAXREPORT];	/* what they were translated to */
};

/*
 * Straight key translations of keypad keys to normal keys in order to
 * cause numlock to not be meaningful at a driver level.  Shift state is
 * used to select the map, and then subtracted from the report.  On a
 * subsequent report, if the key is still down, it's reported with the
 * normal modifier state, but still needs to be translated to the code it
 * was translated to on initial key down.
 */
static u8 numpad_remap[2][11] = {
	{	0x1E, 0x1F, 0x20,	/*  1    2    3     */
		0x21, 0x22, 0x23,	/*  4    5    6     */
		0x24, 0x25, 0x26,	/*  7    8    9     */
		0x27, 0x37 },		/*  0    .          */
	{	0x4D, 0x51, 0x4E,	/* Home  Up   PgUp  */
		0X50, 0x5D, 0x4F,	/* Left  KP5  Right */
		0x4D, 0x51, 0x4E,	/* End   Down PgDn  */
		0x49, 0x4C }		/* Ins   Del        */
};

/* Translate a keypad key into a regular key */
static void xlate_map(u8 *zap, int shift)
{
	*zap = numpad_remap[shift ? 1 : 0][*zap - 0x59];
}


static int px_raw_event(struct hid_device *hid, struct hid_report *report,
	 u8 *data, int size)
{
	u8 numpad_data[size];		/* newly pressed numpad keys */
	int numpad_count = 0;
	int normal_count = 0;
	int idx;
	struct primax_sc *hid_data = hid_get_drvdata(hid);
	int xlate = (hid_data->quirks & Q_NO_NUMLOCK);

	memset(numpad_data, 0, sizeof(numpad_data));

	switch (report->id) {
	case 0:		/* keyboard input */
		for (idx = 2; idx < size; idx++) {
			/*
			 * Convert in-band modifier key values into out of
			 * band modifier bits and pull the key strokes from
			 * the report.  Thus a report data set of size 8
			 * which looked like:
			 *
			 *   ,---------- Report ID
			 *   |   ,------ Vendor private; reserved
			 *   |   |   ,-- First byte of keyboard data
			 *   V   V   V
			 * [00][XX][E0][30][00][00][00][00]
			 * (no modifier bits + "Left Shift" key + "1" key)
			 *
			 * Would be converted to:
			 *
			 * [02][00][00][30][00][00][00][00]
			 * (Left Shift modifier bit + "1" key)
			 *
			 * As long as it's in the size range, the upper
			 * level drivers don't particularly care if there
			 * are in-band 0-valued keys, so they don't stop
			 * parsing.
			 */
			if (hid_data->quirks & Q_INBAND_MOD) {
				/* Convert modifiers */
				if (data[idx] >= 0xE0 && data[idx] <= 0xE7) {
					data[0] |= (1 << (data[idx] - 0xE0));
					data[idx] = 0;
					continue;
				}
			}
			/*
			 * Strip new numpad keys from the normal report; this
			 * avoids the chording corner case of newly depressed
			 * numpad keys and non-numpad keys in the same report,
			 * which would otherwise disrupt the modifiers on the
			 * non-numpad keys.
			 */
			if ((hid_data->quirks & Q_ODD_NUMLOCK) &&
			    idx < MAXREPORT) {
				if (data[idx] >= 0x59 && data[idx] <= 0x63) {
					u8 *cp;
					cp = memchr(hid_data->numpadkeys,
						   data[idx], MAXREPORT);
					if (!cp) {
						numpad_data[idx] = data[idx];
						data[idx] = 0;
						numpad_count++;
						continue;
					}
					/*
					 * if we are on a keyboard that needs
					 * translation, it was translated on
					 * key down, so we need to translate
					 * it to the same value in subsequent
					 * reports
					 */
					if (xlate)
						data[idx] =
						hid_data->xlatekeys[
						cp - hid_data->numpadkeys];
				}
			}
			/* saw a normal key we are going to report... */
			if (data[idx])
				normal_count++;
		}

		/*
		 * Report normal events, if any are left.  In the case that
		 * there are no normal events, and there are no numpad events,
		 * report modifiers here.  If there are numpad events and no
		 * normal events, we use the numpad report to report the
		 * modifiers.  This loses chording for a shift modifier key
		 * down after a numpad key down before a numpad key up, which
		 * we think will be atypical key ordering.  There's not much
		 * we can do about this short of getting a keyboard with
		 * different controller firmware.
		 */
		if (normal_count || !numpad_count)
			hid_report_raw_event(hid, HID_INPUT_REPORT,
						data, size, 0);

		/*
		 * Conditionally make an additional report of newly depressed
		 * numpad keys based on the Q_ODD_NUMLOCK quirk.
		 *
		 * If Q_NO_NUMLOCK is also present, we strip the shift keys,
		 * which always works, but reduces the effective total
		 * available keycount.  Multiple keyboards combined with
		 * an affected keyboard will behave as expected with regard
		 * to global modifier bits.
		 *
		 * When Q_NO_NUMLOCK is not also present, the code reports an
		 * inverted shift modifier for numpad keys; this effectively
		 * pretends the numlock state is inverted, based on the
		 * customary interpretation of shifted and unshifted numpad
		 * events.  Multiple keyboards combined with an affected
		 * keyboard will behave inverted for the affected keyboard
		 * relative to a non-affected keyboard.  Homogenoeus keyboards
		 * will behave as expected.
		 */
		if (hid_data->quirks & Q_ODD_NUMLOCK) {
			int shifted;

			/* clamp for future device safety */
			if (size > MAXREPORT)
				size = MAXREPORT;

			/*
			 * If left or right shift, turn off both shift,
			 * otherwise turn on left shift, unless we are fully
			 * translating the numlock for the keypad.  The
			 * choice to use left shift here was arbitrary.
			 */
			shifted = (data[0] & (u8)0x22);
			if (shifted)
				data[0] &= ~(u8)0x22;
			else if (!xlate)
				data[0] |= (u8)0x02;

			for (idx = 2; idx < size; idx++) {
				/*
				 * Put any new numpad keys back in the report
				 * with the updated modifiers so they become
				 * key down events
				 */
				if (numpad_data[idx])
					data[idx] = numpad_data[idx];
				/*
				 * Save off all the numpad keys currently
				 * depressed for the next time through to
				 * avoid re-reporting them; note that there
				 * may be none depressed.  We save off the
				 * actual value we send, since in the case we
				 * are translatind the keycodes, we will need
				 * to send the same keycode for subsequent
				 * reports to avoid false events.
				 */
				if (data[idx] >= 0x59 && data[idx] <= 0x63) {
					hid_data->numpadkeys[idx] = data[idx];
					if (xlate)
						xlate_map(&data[idx], shifted);
					hid_data->xlatekeys[idx] = data[idx];
				} else
					hid_data->numpadkeys[idx] = 0;
			}

			/*
			 * Report all depressed keys including new numpad keys
			 * using the adjusted modifier bits; all keys have to
			 * be reported to avoid generating key up events due
			 * to sending two reports for a single report when
			 * doing modifier separation when both numpad and
			 * non-numpad keys are simultaneously depressed.
			 */
			if (numpad_count)
				hid_report_raw_event(hid, HID_INPUT_REPORT,
							data, size, 0);
		}
		return 1;

	default:	/* unknown report */
		/* Unknown report type; pass upstream */
		hid_info(hid, "unknown report type %d\n", report->id);
		break;
	}

	return 0;
}

static int px_probe(struct hid_device *hid, const struct hid_device_id *id)
{
	struct primax_sc *hid_data;
	int ret;

	hid_data = kzalloc(sizeof(*hid_data), GFP_KERNEL);
	if (hid_data == NULL) {
		hid_err(hid, "can't alloc device descriptor\n");
		return -ENOMEM;
	}

	hid_data->quirks = id->driver_data;
	memset(hid_data->numpadkeys, 0, sizeof(hid_data->numpadkeys));
	memset(hid_data->xlatekeys, 0, sizeof(hid_data->xlatekeys));

	hid_set_drvdata(hid, hid_data);

	ret = hid_parse(hid);
	if (ret) {
		hid_err(hid, "parse failed\n");
		goto fail_free;
	}

	ret = hid_hw_start(hid, HID_CONNECT_DEFAULT);
	if (ret) {
		hid_err(hid, "hw start failed\n");
		goto fail_free;
	}

	return 0;

fail_free:
	kfree(hid_data);
	return ret;
}

static void px_remove(struct hid_device *hid)
{
	struct primax_sc *hid_data = hid_get_drvdata(hid);

	hid_hw_stop(hid);
	kfree(hid_data);	/* may be NULL */
}

static const struct hid_device_id px_devices[] = {
	{ HID_USB_DEVICE(USB_VENDOR_ID_PRIMAX, USB_DEVICE_ID_PRIMAX_KEYBOARD),
		.driver_data = (Q_INBAND_MOD|Q_ODD_NUMLOCK|Q_NO_NUMLOCK) },
	{ }
};
MODULE_DEVICE_TABLE(hid, px_devices);

static struct hid_driver px_driver = {
	.name = "primax",
	.id_table = px_devices,
	.raw_event = px_raw_event,
	.probe = px_probe,
	.remove = px_remove,
};

static int __init px_init(void)
{
	return hid_register_driver(&px_driver);
}

static void __exit px_exit(void)
{
	hid_unregister_driver(&px_driver);
}

module_init(px_init);
module_exit(px_exit);
MODULE_AUTHOR("Terry Lambert <tlambert@google.com>");
MODULE_LICENSE("GPL");
