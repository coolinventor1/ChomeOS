/*
 * slt_test/soc_interface/slt_spi.c
 *
 * SLT Spi Test for Rockchip
 *
 * Copyright (C) 2016 ROCKCHIP, Inc.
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

#include <linux/interrupt.h>
#include <linux/slab.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/workqueue.h>
#include <linux/interrupt.h>
#include <linux/delay.h>
#include <linux/clk.h>
#include <linux/fs.h>
#include <linux/dma-mapping.h>
#include <linux/dmaengine.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/spi/spi.h>
#include <linux/gpio.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/miscdevice.h>
#include <linux/hrtimer.h>
//#include <linux/platform_data/spi-rockchip.h>
#include <asm/uaccess.h>
#include <linux/types.h>

#if defined(CONFIG_RK_SLT_MAIN)
#include "../common.h"
#include "../slt_main.h"
#endif

#define slt_spi_printk(fmt, arg...) \
	printk(KERN_INFO fmt, ##arg)

#define MAX_SPI_DEV_NUM 16
#define SLT_SPI_EN 1

static struct spi_device *g_spi[MAX_SPI_DEV_NUM];

int spi_write_slt(int id, const void *txbuf, size_t n)
{
	int ret = -1;
	struct spi_device *spi = NULL;

	if (id >= MAX_SPI_DEV_NUM)
		return -1;
	if(g_spi[id] == NULL) {
		pr_err("g_spi.%d is NULL\n", id);
		return -1;
	} else {
		spi = g_spi[id];
	}

	ret = spi_write(spi, txbuf, n);
	return ret;
}

int spi_read_slt(int id, void *rxbuf, size_t n)
{
	int ret = -1;
	struct spi_device *spi = NULL;

	if (id >= MAX_SPI_DEV_NUM)
		return ret;
	if(g_spi[id] == NULL) {
		pr_err("g_spi.%d is NULL\n", id);
		return ret;
	} else {
		spi = g_spi[id];
	}

	ret = spi_read(spi, rxbuf, n);
	return ret;
}

int spi_write_then_read_slt(int id, const void *txbuf, unsigned n_tx,
		void *rxbuf, unsigned n_rx)
{
	int ret = -1;
	struct spi_device *spi = NULL;

	if (id >= MAX_SPI_DEV_NUM)
		return ret;
	if(g_spi[id] == NULL) {
		pr_err("g_spi.%d is NULL\n", id);
		return ret;
	} else {
		spi = g_spi[id];
	}

	ret = spi_write_then_read(spi, txbuf, n_tx, rxbuf, n_rx);
	return ret;
}

int spi_write_and_read_slt(int id, const void *tx_buf,
                    void *rx_buf, size_t len)
{
	int ret = -1;
	struct spi_device *spi = NULL;
        struct spi_transfer     t = {
                        .tx_buf         = tx_buf,
                        .rx_buf         = rx_buf,
                        .len            = len,
                };
        struct spi_message      m;

	if (id >= MAX_SPI_DEV_NUM)
		return ret;
	if(g_spi[id] == NULL) {
		pr_err("g_spi.%d is NULL\n", id);
		return ret;
	} else {
		spi = g_spi[id];
	}

        spi_message_init(&m);
        spi_message_add_tail(&t, &m);
        return spi_sync(spi, &m);
}

int slt_spi_thread(void *data)
{
	/*struct slt_ip *ip = (struct slt_ip *)data;*/

	return 0;
}

ssize_t spi_store(struct kobject *kobj, struct kobj_attribute *attr,
		const char *buf, size_t n)
{
	int argc = 0, i;
	char tmp[64];
	char *argv[16];
	char *cmd, *data;
	unsigned int id = 0, times = 0, size = 0;
	unsigned long us = 0, bytes = 0;
	char *txbuf = NULL, *rxbuf = NULL;
	ktime_t start_time;
	ktime_t end_time;
	ktime_t cost_time;

	memset(tmp, 0, sizeof(tmp));
	memcpy(tmp, buf, n);
	cmd = tmp;
	data = tmp;

	while(data < (tmp + n)) {
		data = strstr(data, " ");
		if(!data)
			break;
		*data = 0;
		argv[argc] = ++data;
		argc++;
		if(argc >= 16)
			break;
	}
	tmp[n - 1] = 0;

	if (!strcmp(cmd, "setspeed")) {
		int id = 0, val;
		struct spi_device *spi = NULL;
		sscanf(argv[0], "%d", &id);
		sscanf(argv[1], "%d", &val);

		if (id >= MAX_SPI_DEV_NUM)
			return n;
		if(g_spi[id] == NULL) {
			pr_err("g_spi.%d is NULL\n", id);
			return n;
		} else {
			spi = g_spi[id];
		}
		spi->max_speed_hz = val;
	} else if (!strcmp(cmd, "write")) {
		sscanf(argv[0], "%d", &id);
		sscanf(argv[1], "%d", &times);
		sscanf(argv[2], "0x%x", &size);

		txbuf = kzalloc(size, GFP_KERNEL);
		if (!txbuf) {
			slt_spi_printk("spi write alloc buf size %d fail\n", size);
			return n;
		}

		for (i = 0; i < size; i++)
			txbuf[i] = i % 256;

		start_time = ktime_get();
		for (i = 0; i < times; i++) {
			spi_write_slt(id, txbuf, size);
		}
		end_time = ktime_get();
		cost_time = ktime_sub(end_time, start_time);
		us = ktime_to_us(cost_time);

		bytes = size * times * 1;
		bytes = bytes * 1000 / us;
		slt_spi_printk("spi write %d*%d cost %ldus speed:%ldKB/S\n", size, times, us, bytes);

		kfree(txbuf);
	} else if (!strcmp(cmd, "read")) {
		sscanf(argv[0], "%d", &id);
		sscanf(argv[1], "%d", &times);
		sscanf(argv[2], "0x%x", &size);

		rxbuf = kzalloc(size, GFP_KERNEL);
		if (!rxbuf) {
			slt_spi_printk("spi read alloc buf size %d fail\n", size);
			return n;
		}

		for (i = 0; i < size; i++)
			rxbuf[i] = i % 256;

		start_time = ktime_get();
		for (i = 0; i < times; i++) {
			spi_read_slt(id, rxbuf, size);
		}
		end_time = ktime_get();
		cost_time = ktime_sub(end_time, start_time);
		us = ktime_to_us(cost_time);

		bytes = size * times * 1;
		bytes = bytes * 1000 / us;
		slt_spi_printk("spi read %d*%d cost %ldus speed:%ldKB/S\n", size, times, us, bytes);

		kfree(rxbuf);
	} else if (!strcmp(cmd, "loop")) {
		sscanf(argv[0], "%d", &id);
		sscanf(argv[1], "%d", &times);
		sscanf(argv[2], "0x%x", &size);

		txbuf = kzalloc(size, GFP_KERNEL);
		if (!buf) {
			slt_spi_printk("spi tx alloc buf size %d fail\n", size);
			return n;
		}

		rxbuf = kzalloc(size, GFP_KERNEL);
		if (!buf) {
			slt_spi_printk("spi rx alloc buf size %d fail\n", size);
			return n;
		}

		for (i = 0; i < size; i++)
			txbuf[i] = i % 256;

		start_time = ktime_get();
		for (i = 0; i < times; i++) {
			spi_write_and_read_slt(id, txbuf, rxbuf, size);
		}
		end_time = ktime_get();
		cost_time = ktime_sub(end_time, start_time);
		us = ktime_to_us(cost_time);

		if (memcmp(txbuf, rxbuf, size))
			slt_spi_printk("spi loop test fail\n");

		bytes = size * times;
		bytes = bytes * 1000 / us;
		slt_spi_printk("spi loop %d*%d cost %ldus speed:%ldKB/S\n", size, times, us, bytes);

		kfree(txbuf);
		kfree(rxbuf);
	}

	return n;
}

#if !defined(CONFIG_RK_SLT_MAIN)
static void init_spi_node(int id)
{
	int ret = 0;
	struct kobject *kobj;
	struct kobj_attribute *kattr = kzalloc(sizeof(*kattr), GFP_KERNEL);
	char buf[32];

	sprintf(buf, "spi.%d", id);

	kobj = kobject_create_and_add(buf, NULL);
	kattr->attr.name = "spi";
	kattr->attr.mode = S_IRUGO | S_IWUSR | S_IWUGO;
	kattr->store = spi_store;
	ret = sysfs_create_file(kobj, &kattr->attr);
}
#endif

static int slt_spi_test_probe(struct spi_device *spi)
{
	int ret;
	static int id = 0;

        pr_info("%s-------spi test-\n",__func__);
	if (!spi)
		return -ENOMEM;

	spi->bits_per_word = 8;

	ret = spi_setup(spi);
	if (ret < 0) {
		dev_err(&spi->dev, "ERR: fail to setup spi\n");
		return -1;
	}

	//id = spi->master->bus_num * 2 + spi->chip_select;

	slt_spi_printk("spi bus_num %d chip_select %d\n", spi->master->bus_num, spi->chip_select);
	//id = 0;
	if (id < MAX_SPI_DEV_NUM) {
		g_spi[id] = spi;
	} else {
		slt_spi_printk("spi id %d is larger than MAX_SPI_DEV_NUM\n", id);
		return -1;
	}

#if defined(CONFIG_RK_SLT_MAIN) && defined(SLT_SPI_EN)
	rk_slt_register_ip_test_attr(id, "SPI", slt_spi_thread, spi_store);
#else
	init_spi_node(id);
#endif

	id++;
	return ret;
}

static int slt_spi_test_remove(struct spi_device *spi)
{
	slt_spi_printk("%s\n", __func__);
	return 0;
}

static const struct of_device_id slt_spi_test_dt_match[] = {
	{ .compatible = "slt,spi_test_bus0_cs0", },
	{ .compatible = "slt,spi_test_bus0_cs1", },
	{ .compatible = "slt,spi_test_bus1_cs0", },
	{ .compatible = "slt,spi_test_bus1_cs1", },
	{ .compatible = "slt,spi_test_bus2_cs0", },
	{ .compatible = "slt,spi_test_bus2_cs1", },
	{ .compatible = "slt,spi_test_bus3_cs0", },
	{ .compatible = "slt,spi_test_bus3_cs1", },
	{ .compatible = "slt,spi_test_bus4_cs0", },
	{ .compatible = "slt,spi_test_bus4_cs1", },
	{ .compatible = "slt,spi_test_bus5_cs0", },
	{ .compatible = "slt,spi_test_bus5_cs1", },
	{},
};
MODULE_DEVICE_TABLE(of, slt_spi_test_dt_match);

static struct spi_driver slt_spi_test_driver = {
	.driver = {
		.name	= "slt_spi_test",
		.owner = THIS_MODULE,
		.of_match_table = of_match_ptr(slt_spi_test_dt_match),
	},
	.probe = slt_spi_test_probe,
	.remove = slt_spi_test_remove,
};

static int __init slt_spi_test_init(void)
{
	int ret= 0;
	ret = spi_register_driver(&slt_spi_test_driver);
	return ret;
}
device_initcall(slt_spi_test_init);

static void __exit slt_spi_test_exit(void)
{
	return spi_unregister_driver(&slt_spi_test_driver);
}
module_exit(slt_spi_test_exit);

MODULE_DESCRIPTION("Rockchip slt spi driver");
MODULE_LICENSE("GPL v2");
