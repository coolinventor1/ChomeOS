// SPDX-License-Identifier: GPL-2.0
/*
 * Event handling for Wilco Embedded Controller
 *
 * Copyright 2019 Google LLC
 *
 * The Wilco Embedded Controller can return extended events that
 * are not handled by standard ACPI objects. These events can
 * contain information about EC controlled features like the
 * charger or battery.
 *
 * These events are triggered with an ACPI Notify(0x90) and the
 * event data buffer is read through an ACPI method provided by
 * the BIOS which reads the event buffer from EC RAM.
 *
 * These events are put into a queue which can be read by a userspace daemon
 * via a char device that implements ioctl() and poll().
 *
 * To test, run the simple python script from
 * https://gist.github.com/b93b03d2a78628d36653a77d383afbc9
 * to poll() and ioctl() the node. You can generate events
 * in many ways, the easiest are to press fn+Esc or to
 * plug/unplug the battery (with the AC in).
 */

#include <linux/acpi.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/io.h>
#include <linux/ioctl.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/poll.h>
#include <linux/wait.h>
#include "event.h"

#define DRV_NAME "wilco_ec_event"

/* ACPI Notify event code indicating event data is available */
#define EC_ACPI_NOTIFY_EVENT		0x90
/* ACPI Method to execute to retrieve event data buffer from the EC */
#define EC_ACPI_GET_EVENT		"QSET"
/* Maximum number of words in event data returned by the EC */
#define EC_ACPI_MAX_EVENT_DATA		6

/* Node will appear in /dev/DEVICE_NAME and /sys/class/CLASS_NAME/DEVICE_NAME */
#define DEVICE_NAME	"wilco_ec"
#define CLASS_NAME	"wilco"

static struct class *wilco_ec_class;
static struct cdev wilco_ec_cdev;
static dev_t dev_num;

/* Declare wait queue for poll()ing the event node */
static DECLARE_WAIT_QUEUE_HEAD(event_wait);

/**
 * struct wilco_ec_events - EC extended events.
 * @lock: Mutex to guard the list of events.
 * @list: Queue of EC events to be provided to userspace.
 * @count: Count of events in the queue.
 */
struct wilco_ec_events {
	struct mutex lock;
	struct list_head list;
	size_t count;
};
struct wilco_ec_events *wilco_ec_events;

/**
 * struct ec_event - Extended event returned by the EC.
 * @size: Number of words in structure after the size word.
 * @type: Extended event type from &enum ec_event_type.
 * @event: Event data words.  Max count is %EC_ACPI_MAX_EVENT_DATA.
 */
struct ec_event {
	u16 size;
	u16 type;
	u16 event[0];
} __packed;

/**
 * struct ec_event_entry - Event queue entry.
 * @list: List node.
 * @size: Number of bytes in event structure.
 * @event: Extended event returned by the EC.  This should be the last
 *         element because &struct ec_event includes a zero length array.
 */
struct ec_event_entry {
	struct list_head list;
	size_t size;
	struct ec_event event;
};

/**
 * enqueue_events() - Place EC events in queue to be read by userspace.
 * @adev: Device the events came from, just used for logging errors.
 * @buf: Buffer of event data.
 * @length: Length of event data buffer.
 *
 * Return: Number of events in queue or negative error code on failure.
 */
static int enqueue_events(struct acpi_device *adev, u8 *buf, u32 length)
{
	struct ec_event *event;
	struct ec_event_entry *entry;
	size_t event_size, num_words, word_size;
	u32 offset = 0;
	int ret = 0;

	while (offset < length) {
		event = (struct ec_event *)(buf + offset);
		if (!event)
			return -EINVAL;

		/* Number of 16bit event data words is size - 1 */
		num_words = event->size - 1;
		word_size = num_words * sizeof(u16);
		event_size = sizeof(*event) + word_size;
		if (num_words > EC_ACPI_MAX_EVENT_DATA) {
			dev_err(&adev->dev, "Too many event words: %d > %d\n",
				num_words, EC_ACPI_MAX_EVENT_DATA);
			return -EOVERFLOW;
		};

		/* Ensure event does not overflow the available buffer */
		if ((offset + event_size) > length) {
			dev_err(&adev->dev, "Event exceeds buffer: %d > %d\n",
				offset + event_size, length);
			return -EOVERFLOW;
		}

		/* Point to the next event in the buffer */
		offset += event_size;

		/* Create event entry for the queue */
		entry = kzalloc(sizeof(struct ec_event_entry) + word_size,
				GFP_KERNEL);
		if (!entry)
			return -ENOMEM;
		entry->size = event_size;
		memcpy(&entry->event, event, entry->size);

		/* Add this event to the queue */
		mutex_lock(&wilco_ec_events->lock);
		list_add_tail(&entry->list, &wilco_ec_events->list);
		wilco_ec_events->count++;
		ret = wilco_ec_events->count;
		mutex_unlock(&wilco_ec_events->lock);
	}

	return ret;
}

/**
 * wilco_event_notify() - Callback when EC generates an event.
 * @adev: The device that the event is coming from.
 * @value:  Value passed to Notify() in ACPI.
 *
 * This function will read the events from the device and enqueue them.
 */
static void wilco_event_notify(struct acpi_device *adev, u32 value)
{
	struct acpi_buffer event_buffer = { ACPI_ALLOCATE_BUFFER, NULL };
	union acpi_object *obj;
	acpi_status status;
	int count;

	/* Currently only handle event notifications */
	if (value != EC_ACPI_NOTIFY_EVENT) {
		dev_err(&adev->dev, "Invalid event: 0x%08x\n", value);
		return;
	}

	/* Execute ACPI method to get event data buffer */
	status = acpi_evaluate_object(adev->handle, EC_ACPI_GET_EVENT,
				      NULL, &event_buffer);
	if (ACPI_FAILURE(status)) {
		dev_err(&adev->dev, "Error executing ACPI method %s()\n",
			 EC_ACPI_GET_EVENT);
		return;
	}

	obj = (union acpi_object *)event_buffer.pointer;
	if (!obj) {
		dev_err(&adev->dev, "Nothing returned from %s()\n",
			EC_ACPI_GET_EVENT);
		return;
	}
	if (obj->type != ACPI_TYPE_BUFFER) {
		dev_err(&adev->dev, "Invalid object returned from %s()\n",
			EC_ACPI_GET_EVENT);
		kfree(obj);
		return;
	}
	if (obj->buffer.length < sizeof(struct ec_event)) {
		dev_err(&adev->dev, "Invalid buffer length %d from %s()\n",
			obj->buffer.length, EC_ACPI_GET_EVENT);
		kfree(obj);
		return;
	}

	/* Handle events and notify awaiting poll() requests */
	count = enqueue_events(adev, obj->buffer.pointer, obj->buffer.length);
	if (count > 0)
		wake_up_interruptible(&event_wait);

	kfree(obj);
}

static __poll_t event_poll(struct file *file, poll_table *wait)
{
	__poll_t mask = 0;

	poll_wait(file, &event_wait, wait);
	mutex_lock(&wilco_ec_events->lock);
	if (wilco_ec_events->count)
		mask |= EPOLLIN | EPOLLRDNORM;
	mutex_unlock(&wilco_ec_events->lock);
	return mask;
}

/**
 * event_ioctl() - Callback for passing event data to userspace via ioctl()
 * @file: The file we are reading from.
 * @cmd: Command code sent via ioctl().
 * @buf: Pointer to userspace buffer to fill with one event.
 *
 * Fills the passed buffer with the data from the first event in the queue,
 * and removes that event from the queue.
 *
 * Return: Number of bytes placed in buffer, negative error code on failure.
 */
static long event_ioctl(struct file *file, unsigned int cmd,
			unsigned long buf)
{
	struct ec_event_entry *entry;
	long n_bytes_written = 0;

	switch (cmd) {
	case WILCO_EVENT_IOCTL_CMD:
		mutex_lock(&wilco_ec_events->lock);
		entry = list_first_entry_or_null(&wilco_ec_events->list,
						 struct ec_event_entry, list);
		if (entry) {
			n_bytes_written = entry->size;
			if (copy_to_user((void __user *)buf, &entry->event,
					 n_bytes_written))
				return -EFAULT;

			/* remove event from list */
			list_del(&entry->list);
			kfree(entry);
			wilco_ec_events->count--;
		}
		mutex_unlock(&wilco_ec_events->lock);
		break;
	default:
		return -ENOTTY;
	}

	return n_bytes_written;
}

static const struct file_operations event_fops = {
	.poll  = event_poll,
	.unlocked_ioctl = event_ioctl,
	.llseek = noop_llseek,
};

static void wilco_ec_clear_events(void)
{
	struct ec_event_entry *entry, *next;

	mutex_lock(&wilco_ec_events->lock);
	list_for_each_entry_safe(entry, next, &wilco_ec_events->list, list) {
		list_del(&entry->list);
		kfree(entry);
		wilco_ec_events->count--;
	}
	mutex_unlock(&wilco_ec_events->lock);
}

/**
 * wilco_event_add() - Initialize the event queue and create event node
 * @adev: ACPI device that we will be receiving events from.
 *
 * Return: 0 on success, negative error code on failure.
 */
static int wilco_event_add(struct acpi_device *adev)
{
	struct device *dev;
	int ret;

	/* Initialize event queue */
	wilco_ec_events = devm_kzalloc(&adev->dev, sizeof(*wilco_ec_events),
				       GFP_KERNEL);
	if (!wilco_ec_events)
		return -ENOMEM;
	INIT_LIST_HEAD(&wilco_ec_events->list);
	mutex_init(&wilco_ec_events->lock);

	/* Request the kernel for 1 device number, starting with minor=0 */
	ret = alloc_chrdev_region(&dev_num, 0, 1, DRV_NAME);
	if (ret) {
		dev_err(&adev->dev, "Failed making char device node: %d", ret);
		return ret;
	}
	wilco_ec_class = class_create(THIS_MODULE, CLASS_NAME);
	if (IS_ERR(wilco_ec_class)) {
		ret = PTR_ERR(wilco_ec_class);
		dev_err(&adev->dev, "Failed making class " CLASS_NAME ": %d",
			ret);
		goto unregister_dev_num;
	}
	/* Nodes will be at /dev/DEVICE_NAME and /sys/class/CLASS_NAME/ */
	dev = device_create(wilco_ec_class, NULL, dev_num, NULL, DEVICE_NAME);
	if (IS_ERR(dev)) {
		ret = PTR_ERR(dev);
		dev_err(&adev->dev, "Failed creating wilco ec device: %d", ret);
		goto destroy_class;
	}
	/* If this fails we still need to call cdev_del() */
	cdev_init(&wilco_ec_cdev, &event_fops);
	/* Make the one device node live for users */
	ret = cdev_add(&wilco_ec_cdev, dev_num, 1);
	if (ret) {
		dev_err(&adev->dev, "Failed making char device node: %d", ret);
		goto del_cdev;
	}

	return 0;

del_cdev:
	cdev_del(&wilco_ec_cdev);
	device_destroy(wilco_ec_class, dev_num);
destroy_class:
	class_destroy(wilco_ec_class);
unregister_dev_num:
	unregister_chrdev_region(dev_num, 1); /* free 1 device number */
	wilco_ec_clear_events();
	return ret;
}

static int wilco_event_remove(struct acpi_device *adev)
{
	cdev_del(&wilco_ec_cdev);
	device_destroy(wilco_ec_class, dev_num);
	class_destroy(wilco_ec_class);
	unregister_chrdev_region(dev_num, 1); /* free 1 device number */
	wilco_ec_clear_events();

	return 0;
}

static const struct acpi_device_id wilco_event_acpi_ids[] = {
	{ "GOOG000D", 0 },
	{ }
};
MODULE_DEVICE_TABLE(acpi, wilco_event_acpi_ids);

static struct acpi_driver wilco_event_driver = {
	.name = DRV_NAME,
	.class = DRV_NAME,
	.ids = wilco_event_acpi_ids,
	.ops = {
		.add = wilco_event_add,
		.notify = wilco_event_notify,
		.remove = wilco_event_remove,
	},
	.owner = THIS_MODULE,
};
module_acpi_driver(wilco_event_driver);

MODULE_AUTHOR("Nick Crews <ncrews@chromium.org>");
MODULE_DESCRIPTION("Wilco EC ACPI event driver");
MODULE_LICENSE("GPL v2");
MODULE_ALIAS("platform:" DRV_NAME);
