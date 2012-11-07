/*
 *  ChromeOS platform support code. Glue layer between higher level functions
 *  and per-platform firmware interfaces.
 *
 *  Copyright (C) 2011 The Chromium OS Authors
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#define pr_fmt(fmt) "chromeos_arm: " fmt

#include <linux/chromeos_platform.h>
#include <linux/err.h>
#include <linux/gpio.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/platform_device.h>
#include <linux/string.h>

/*
 * TODO(clchiou): Finding vboot context driver is platform independent. Move
 * it to chromeos.c and merge with x86.
 */

#include "../chromeos.h"

static const char *vboot_context_device;

static int _match(struct device *dev, void *data)
{
	/* Match devices that are bound to a driver. */
	return (dev->driver != NULL &&
			!strcmp(dev_name(dev), vboot_context_device));
}

static struct device *find_vboot_context_device(void)
{
	struct device *dev;

	dev = class_find_device(&chromeos_vboot_context_class,
			NULL, NULL, _match);
	if (!dev) {
		pr_err("couldn't find vboot context device\n");
		return ERR_PTR(-ENODEV);
	}

	return dev;
}

static int _acquire_ptr(struct device **dev_ptr,
		struct chromeos_vboot_context_driver **vboot_context_drv_ptr)
{
	struct device *dev;
	struct platform_driver *pdrv;

	dev = find_vboot_context_device();
	if (IS_ERR(dev))
		return PTR_ERR(dev);

	pdrv = container_of(dev->driver, struct platform_driver, driver);
	*dev_ptr = dev;
	*vboot_context_drv_ptr = to_chromeos_vboot_context_driver(pdrv);

	return 0;
}

ssize_t chromeos_platform_read_vboot_context(void *buf, size_t count)
{
	struct device *dev;
	struct chromeos_vboot_context_driver *vboot_context_drv;
	int err;

	err = _acquire_ptr(&dev, &vboot_context_drv);
	if (err)
		return err;
	else
		return vboot_context_drv->read(dev, buf, count);
}

ssize_t chromeos_platform_write_vboot_context(const void *buf, size_t count)
{
	struct device *dev;
	struct chromeos_vboot_context_driver *vboot_context_drv;
	int err;

	err = _acquire_ptr(&dev, &vboot_context_drv);
	if (err)
		return err;
	else
		return vboot_context_drv->write(dev, buf, count);
}

struct class chromeos_vboot_context_class = {
	.name = "chromeos_vboot_context",
};
EXPORT_SYMBOL_GPL(chromeos_vboot_context_class);

static int __devinit chromeos_arm_platform_gpio(struct platform_device *pdev)
{
	int gpio, err, active_low;
	enum of_gpio_flags flags;
	struct device_node *np = pdev->dev.of_node;

	if (!np)
		return -ENODEV;

	gpio = of_get_named_gpio_flags(np, "write-protect-gpio", 0, &flags);
	if (!gpio_is_valid(gpio)) {
		dev_err(&pdev->dev, "invalid write-protect gpio descriptor\n");
		return -EINVAL;
	}

	active_low = !!(flags & OF_GPIO_ACTIVE_LOW);

	err = gpio_request_one(gpio, GPIOF_DIR_IN, "firmware-write-protect");
	if (err)
		return err;
	err = gpio_sysfs_set_active_low(gpio, active_low);
	if (err)
		return err;
	gpio_export(gpio, 0);
	gpio_export_link(&pdev->dev, "write-protect", gpio);

	return 0;
}

static int __devinit chromeos_arm_probe(struct platform_device *pdev)
{
	struct device_node *fw_dn = pdev->dev.of_node;
	int err;

	err = chromeos_arm_platform_gpio(pdev);
	if (err)
		goto err;

	dev_info(&pdev->dev, "chromeos system detected\n");

	err = 0;
err:
	of_node_put(fw_dn);

	return err;
}

static struct platform_driver chromeos_arm_driver = {
	.probe = chromeos_arm_probe,
	.driver = {
		.name = "chromeos_arm",
	},
};

static int __init chromeos_arm_init(void)
{
	struct device_node *fw_dn;
	struct platform_device *pdev;
	const char *prop;
	int err, len;

	fw_dn = of_find_compatible_node(NULL, NULL, "chromeos-firmware");
	if (!fw_dn)
		return -ENODEV;

	/*
	 * Use vboot context blkdev driver if the property is missing (this
	 * indicates that system has older firmware) or the property equals
	 * to "disk".
	 */
	prop = of_get_property(fw_dn, "nonvolatile-context-storage", &len);
	if (!prop || !strcmp(prop, "disk")) {
		vboot_context_device = "chromeos_vboot_context_blkdev";
	} else if (!strcmp(prop, "mkbp")) {
		vboot_context_device = "chromeos_vboot_context_ec";
	} else {
		pr_err("unknown nonvolatile-context-storage string\n");
		err = -ENODEV;
		goto unwind_fw_dn;
	}

	pdev = platform_device_register_simple("chromeos_arm", -1, NULL, 0);
	if (IS_ERR(pdev)) {
		err = PTR_ERR(pdev);
		goto unwind_fw_dn;
	}
	pdev->dev.of_node = of_node_get(fw_dn);

	err = platform_driver_register(&chromeos_arm_driver);
	if (err)
		goto unwind_device;

	err = class_register(&chromeos_vboot_context_class);
	if (err)
		goto unwind_driver;

	of_node_put(fw_dn);
	return 0;

unwind_driver:
	platform_driver_unregister(&chromeos_arm_driver);
unwind_device:
	of_node_put(pdev->dev.of_node);
	platform_device_unregister(pdev);
unwind_fw_dn:
	of_node_put(fw_dn);
	return err;
}

static void __exit chromeos_arm_exit(void)
{
	class_unregister(&chromeos_vboot_context_class);
}

subsys_initcall(chromeos_arm_init);
module_exit(chromeos_arm_exit);
