/**
 * Imagination Technologies Pulse Density Modulator driver
 *
 * Copyright (C) 2014 Imagination Technologies Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/capability.h>
#include <linux/ctype.h>
#include <linux/of_platform.h>
#include <linux/list.h>
#include <linux/sysfs.h>
#include <linux/kobject.h>
#include <linux/device.h>
#include <linux/errno.h>
#include <linux/clk.h>

/* Registers */
#define	IMG_PWM_PDM_CTRL	0X0140	/* PWM & PDM output ctrl register */
#define	IMG_PDM_VAL_OFFSET	0x0144	/* PDM source data register offset */

#define	IMG_PDM_STRIDE	4
#define	PDM_CHANNEL_CTRL	0x1	/* PDM channel control */
#define	PDM_SRC_DATA_MASK	0xFFF	/* 12 bit source data mask */
#define	PDM_CHANNEL_ENABLE	1	/* Enable PDM channel */
#define	PDM_CHANNEL_DISABLE	0	/* Disable PDM channel */
#define	NUM_PDM			4

struct img_pdm_device {
	struct clk *clk;
	struct kobject **pdm_kobj;
	unsigned int max_channels;
	unsigned int channel_map;
	unsigned int ch_mapped[NUM_PDM];
	unsigned long ch_enable;
};

/*===========================================================================*/

/* Export the following functions from Peripheral driver */

static void __iomem *perip_base;

static inline void perip_writel(unsigned int val, unsigned int reg)
{
	writel(val, perip_base + reg);
}

static inline unsigned long perip_readl(unsigned int reg)
{
	return readl(perip_base + reg);
}

/*===========================================================================*/

static inline unsigned int img_pdm_channel_enable_get(unsigned int ch_num)
{
	return perip_readl(IMG_PWM_PDM_CTRL) >> ((ch_num * IMG_PDM_STRIDE)
							& PDM_CHANNEL_CTRL);
}

static inline unsigned int img_pdm_pulse_in_get(unsigned int ch_num)
{
	return perip_readl((IMG_PDM_VAL_OFFSET +
			(ch_num * IMG_PDM_STRIDE))) & PDM_SRC_DATA_MASK;
}

static inline void img_pdm_channel_enable_set(unsigned int ch_num,
							unsigned int val)
{
	unsigned int value;

	value =  perip_readl(IMG_PWM_PDM_CTRL);
	perip_writel(IMG_PWM_PDM_CTRL,
			(value | (val << (ch_num * IMG_PDM_STRIDE))));
}

static inline void img_pdm_pulse_in_set(unsigned int ch_num, unsigned int val)
{
	perip_writel((IMG_PDM_VAL_OFFSET + (ch_num * IMG_PDM_STRIDE)),
									val);
}

static ssize_t img_pdm_read(struct kobject *kobj, struct kobj_attribute *attr,
								char *buf)
{
	int ret;
	unsigned int val = 0;
	unsigned int ch_num = 0;
	unsigned char kobj_name[2];
	struct platform_device *pdev;
	struct img_pdm_device *pdm_dev;

	pdev = to_platform_device(kobj_to_dev(kobj->parent));
	pdm_dev = platform_get_drvdata(pdev);
	kobj_name[0] = *(kobj->name+3);
	kobj_name[1] = '\0';
	ret = kstrtou32(kobj_name, 10, &ch_num);
	if (ret) {
		dev_err(&pdev->dev, "could not parse channel number string\n");
		return ret;
	}

	if (strcmp(attr->attr.name, "enable") == 0)
		val = img_pdm_channel_enable_get(pdm_dev->ch_mapped[ch_num]);
	else if (strcmp(attr->attr.name, "pulse_in") == 0)
		val = img_pdm_pulse_in_get(pdm_dev->ch_mapped[ch_num]);

	return sprintf(buf, "%d\n", val);
}

static ssize_t img_pdm_write(struct kobject *kobj, struct kobj_attribute *attr,
						const char *buf, size_t size)
{
	int ret;
	unsigned int pulse_in;
	unsigned int enable = 0;
	unsigned int ch_num = 0;
	unsigned char kobj_name[2];
	struct platform_device *pdev;
	struct img_pdm_device *pdm_dev;

	pdev = to_platform_device(kobj_to_dev(kobj->parent));
	pdm_dev = platform_get_drvdata(pdev);
	kobj_name[0] = *(kobj->name+3);
	kobj_name[1] = '\0';
	ret = kstrtou32(kobj_name, 10, &ch_num);
	if (ret) {
		dev_err(&pdev->dev, "could not parse channel number string\n");
		return ret;
	}

	if (strcmp(attr->attr.name, "enable") == 0) {
		ret = kstrtou32(buf, 10, &enable);
		if (ret) {
			dev_err(&pdev->dev,
				"could not parse enable attr value\n");
			return ret;
		}
		if (enable > PDM_CHANNEL_ENABLE) {
			dev_err(&pdev->dev,
				"invalid attr value for enable string\n");
			return -EINVAL;
		}
		if (enable) {
			if (!test_bit(ch_num, &pdm_dev->ch_enable)) {
				ret = clk_prepare_enable(pdm_dev->clk);
				if (ret)
					return ret;
			} else {
				dev_err(&pdev->dev,
						"channel already enabled\n");
				return -EBUSY;
			}
			set_bit(ch_num, &pdm_dev->ch_enable);
		}
		img_pdm_channel_enable_set(pdm_dev->ch_mapped[ch_num],
									enable);
		if (!enable) {
			if (test_bit(ch_num, &pdm_dev->ch_enable)) {
				clk_disable_unprepare(pdm_dev->clk);
				clear_bit(ch_num, &pdm_dev->ch_enable);
			}
		}
	} else if (strcmp(attr->attr.name, "pulse_in") == 0) {
		ret = kstrtouint(buf, 16, &pulse_in);
		if (ret) {
			dev_err(&pdev->dev,
				"could not parse pulse_in attr value\n");
			return ret;
		}
		if (pulse_in > PDM_SRC_DATA_MASK) {
			dev_err(&pdev->dev,
				"invalid attr value for pulse_in string\n");
			return -EINVAL;
		}
		img_pdm_pulse_in_set(pdm_dev->ch_mapped[ch_num], pulse_in);
	}

	return size;
}

#define PDM_ATTR(_name, _mode, _show, _store) \
struct kobj_attribute pdm_attr_##_name = { \
	.attr = {.name = __stringify(_name), .mode = _mode}, \
	.show = _show, \
	.store = _store, \
}

/* The sysfs attributes. */
static PDM_ATTR(enable, S_IRUGO | S_IWUSR, img_pdm_read, img_pdm_write);
static PDM_ATTR(pulse_in, S_IRUGO | S_IWUSR, img_pdm_read, img_pdm_write);

static struct attribute *pdm_sysfs_attrs[] = {
	&pdm_attr_enable.attr,
	&pdm_attr_pulse_in.attr,
	NULL,
};

static const struct attribute_group pdm_attr_group = {
	.attrs = pdm_sysfs_attrs,
};

static int img_pdm_dt_parse(struct platform_device *pdev,
					struct img_pdm_device *pdm_dev)
{
	struct device_node *node = pdev->dev.of_node;

	if (of_property_read_u32(node, "img,pdm-channel-map",
					&pdm_dev->channel_map)) {
		dev_err(&pdev->dev,
			"pdm-channel-map property is missing in DT");
		return -EINVAL;
	}

	return 0;
}

static int img_pdm_probe(struct platform_device *pdev)
{
	unsigned char buf[5];
	int i = 0, j = 0, ret;
	struct img_pdm_device *pdm_dev;

	pdm_dev = devm_kzalloc(&pdev->dev,
			sizeof(struct img_pdm_device), GFP_KERNEL);
	if (!pdm_dev)
		return -ENOMEM;

	pdm_dev->pdm_kobj = devm_kzalloc(&pdev->dev,
					sizeof(struct img_pdm_device *),
					GFP_KERNEL);
	if (!pdm_dev->pdm_kobj)
		return -ENOMEM;

	ret = img_pdm_dt_parse(pdev, pdm_dev);
	if (ret)
		return -EINVAL;

	pdm_dev->clk = devm_clk_get(&pdev->dev, "pdm_clk");
	if (IS_ERR(pdm_dev->clk))
		return PTR_ERR(pdm_dev->clk);

	for_each_set_bit(i, (unsigned long *)&pdm_dev->channel_map, NUM_PDM)
		pdm_dev->ch_mapped[j++] = i;

	pdm_dev->max_channels = j;

	for (i = 0; i < pdm_dev->max_channels; i++) {
		memset(buf, 0, sizeof(buf));
		sprintf(buf, "pdm%d", i);
		pdm_dev->pdm_kobj[i] = kobject_create_and_add(buf,
							&pdev->dev.kobj);
		if (!pdm_dev->pdm_kobj[i])
			return -ENOMEM;
		ret = sysfs_create_group(pdm_dev->pdm_kobj[i], &pdm_attr_group);
		if (ret) {
			kobject_del(pdm_dev->pdm_kobj[i]);
			dev_err(&pdev->dev, "unable to create sysfs files\n");
			return ret;
		}
		clear_bit(i, &pdm_dev->ch_enable);
	}
	platform_set_drvdata(pdev, pdm_dev);

	return 0;
}

static int img_pdm_remove(struct platform_device *pdev)
{
	int i;
	struct img_pdm_device *pdm_dev;

	pdm_dev = platform_get_drvdata(pdev);

	for (i = 0; i < pdm_dev->max_channels; i++) {
		if (test_bit(i, &pdm_dev->ch_enable)) {
			img_pdm_channel_enable_set(pdm_dev->ch_mapped[i],
							PDM_CHANNEL_DISABLE);
			clk_disable_unprepare(pdm_dev->clk);
			clear_bit(i, &pdm_dev->ch_enable);
		}
		sysfs_remove_group(pdm_dev->pdm_kobj[i], &pdm_attr_group);
		kobject_del(pdm_dev->pdm_kobj[i]);
	}

	return 0;
}

static const struct of_device_id img_pdm_of_match[] = {
	{ .compatible = "img,pdm", },
	{ }
};
MODULE_DEVICE_TABLE(of, img_pdm_of_match);

static struct platform_driver img_pdm_driver = {
	.driver = {
		.name = "imgtec-pdm",
		.owner = THIS_MODULE,
		.of_match_table = img_pdm_of_match,
	},
	.probe = img_pdm_probe,
	.remove = img_pdm_remove,
};

module_platform_driver(img_pdm_driver);

MODULE_AUTHOR("Arul Ramasamy <Arul.Ramasamy@imgtec.com>");
MODULE_DESCRIPTION("Imagination Technologies PDM driver");
MODULE_LICENSE("GPL v2");
