/*
 * USB driver for ChromeOS touchpad passthrough protocol.
 */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/usb.h>


#define CROS_TP_VID 0x18d1
#define CROS_TP_PID 0x502b

#define PRINTK(level, msg...) printk(level "cros_tp: " msg)


struct cros_tp_device {
	struct usb_interface *intf;

	__u8 interface_number;
};


int cros_tp_probe(struct usb_interface *intf, const struct usb_device_id *id)
{
	// struct usb_device *udev = interface_to_usbdev(intf);
	struct cros_tp_device *cros_tp_dev;
	struct usb_interface_descriptor *desc = &intf->cur_altsetting->desc;
	int i;

	PRINTK(KERN_INFO, "num_altsetting: %d", intf->num_altsetting);
	PRINTK(KERN_INFO, "cur_altsetting: %d",
			intf->cur_altsetting->desc.bAlternateSetting);

	return -ENODEV;
	/**
	 * TODO
	 * 1. find interface with name "Touchpad"
	 */
	cros_tp_dev = devm_kzalloc(&intf->dev, sizeof(*cros_tp_dev),
				   GFP_KERNEL);
	if (!cros_tp_dev)
		return -ENOMEM;

	usb_set_intfdata(intf, cros_tp_dev);

	cros_tp_dev->intf = intf;
	cros_tp_dev->interface_number = desc->bInterfaceNumber;

	/* 1. We should switch to bAlternateSetting=1
	 * 2. Initialize v4l2 video ndoe
	 */

	for (i = 0; i < intf->num_altsetting; i++)
		if (intf->altsetting[i].desc.bAlternateSetting == 1)
			break;
	if (i == intf->num_altsetting) // cannot find the alternate setting
		goto NOT_OUR_DEVICE;

NOT_OUR_DEVICE:
	/* Not our device */
	return -ENODEV;
}

void cros_tp_disconnect(struct usb_interface *intf)
{
	return;
}

static struct usb_device_id cros_tp_id_table[] = {
	{ USB_DEVICE(CROS_TP_VID, CROS_TP_PID) },
	{},  /* Terminating entry */
};

struct usb_driver cros_tp_driver = {
	.name = "cros_tp",
	.probe = cros_tp_probe,
	.disconnect = cros_tp_disconnect,
	.unlocked_ioctl = NULL,
	.suspend = NULL,
	.resume = NULL,
	.reset_resume = NULL,
	.pre_reset = NULL,
	.post_reset = NULL,
	.id_table = cros_tp_id_table,
	.no_dynamic_id = 1,
	.supports_autosuspend = 1,
};






static int __init cros_tp_init(void)
{
	int result;

	result = usb_register(&cros_tp_driver);
	if (result < 0) {
		pr_err("%s: usb_register failed\n", __func__);
		goto exit_usb_register;
	}

	return 0;

exit_usb_register:
	return result;
}

static void __exit cros_tp_exit(void)
{
	usb_deregister(&cros_tp_driver);
}

module_init(cros_tp_init);
module_exit(cros_tp_exit);

MODULE_AUTHOR("Stimim Chen <stimim@google.com>");
MODULE_DESCRIPTION("ChromeOS touchpad passthrough USB driver");
MODULE_LICENSE("GPL");
