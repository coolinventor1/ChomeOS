// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2019 MediaTek Inc.
 */

#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/debugfs.h>
#include <linux/dma-mapping.h>
#include <linux/mailbox_controller.h>
#include <linux/module.h>
#include <linux/of_address.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/sched/clock.h>
#include <linux/timer.h>
#include <linux/uaccess.h>


#include <linux/completion.h>
#include <linux/errno.h>
#include <linux/dma-mapping.h>
#include <linux/module.h>
#include <linux/mailbox_controller.h>
#include <linux/soc/mediatek/mtk-cmdq.h>

#define CMDQ_THR_SPR3(base, id)		((base) + (0x80 * (id)) + 0x16c)
#define CMDQ_GPR_R32(base, id)		((base) + (0x4 * (id)) + 0x80)
#define CMDQ_SYNC_TOKEN_UPD(base)	((base) + 0x68)
#define CMDQ_TPR_MASK(base)		((base) + 0xd0)
#define CMDQ_TPR_TIMEOUT_EN(base)	((base) + 0xdc)

#define	CMDQ_TEST_CNT			8

#define CMDQ_THR_SPR_0	(0)
#define CMDQ_THR_SPR_1	(1)
#define CMDQ_THR_SPR_2	(2)
#define CMDQ_THR_SPR_3	(3)

#define CMDQ_ADDR_HIGH(addr) ((u32)(((addr) >> 16) & GENMASK(31, 0)))

#define CMDQ_ADDR_LOW(addr)	 ((u16)(addr & 0xFFFF) | BIT(1))

/* CMDQ: P7: debug */
#define GCE_GPR_R14		0x0E
#define GCE_GPR_R15		0x0F


#define CMDQ_GPR_DEBUG_TIMER		GCE_GPR_R14
#define CMDQ_GPR_DEBUG_DUMMY		GCE_GPR_R15

enum {
	CMDQ_TEST_SUBSYS_GCE,
	CMDQ_TEST_SUBSYS_MMSYS,
	CMDQ_TEST_SUBSYS_NR,
	CMDQ_TEST_SUBSYS_ERR = 99
};

struct test_node {
	struct device	*dev;
	void __iomem	*va;
	phys_addr_t	pa;
	struct clk	*clk;
	struct clk	*clk_timer;
};

struct cmdq_test {
	struct device		*dev;
	struct test_node	gce;
	struct cmdq_client	*clt;
	struct dentry		*fs;
};

static struct cmdq_test		*gtest;

void cmdq_test_mbox_polling(struct cmdq_test *test)
{
	
	void			*va_base;
	dma_addr_t		pa_base;
	size_t			buf_size = PAGE_SIZE; /* real buffer size */
	struct device *dev;

	const u32	pttn = 0xdada1818;
	const u32	mask = 0xff00ff00;

	struct cmdq_client		*clt = test->clt;
	struct cmdq_pkt			*pkt;

	int ret;
	u32 val;

	dev = test->dev;

	va_base = dma_alloc_coherent(dev, buf_size, &pa_base, GFP_KERNEL);

	pr_info("%s: va:%#lx pa:%#lx",
		__func__, va_base, pa_base);

#if 0
	if (clk_prepare_enable(test->gce.clk)) {
		pr_info("clk fail");
		return;
	}

	if (clk_prepare_enable(test->gce.clk_timer)) {
		pr_info("clk fail");
		return;
	}
#endif
	writel(0xffffffff, (void *)va_base);
	val = readl((void *)va_base);
	pr_info("pttn:%#x mask:%#x val %x", pttn, mask, val);

	writel(0, (void *)va_base);

	pkt = cmdq_pkt_create(clt, buf_size);

	cmdq_pkt_assign(pkt, CMDQ_THR_SPR_0, CMDQ_ADDR_HIGH(pa_base));
	cmdq_pkt_write_s_mask_value(pkt, CMDQ_THR_SPR_0, CMDQ_ADDR_LOW(pa_base), pttn, mask);

	cmdq_pkt_poll_addr(pkt, (pttn & mask), pa_base, mask, CMDQ_GPR_DEBUG_TIMER);

	ret = cmdq_pkt_flush(pkt);
	if (ret) {
		pr_info("cmdq test out\n");
	}

	val = readl((void *)va_base);

	pr_info("pkt:%px pttn:%#x mask:%#x val %x",
		 pkt, pttn, mask, val);
	cmdq_pkt_destroy(pkt);

#if 0
	clk_disable_unprepare(test->gce.clk_timer);
	clk_disable_unprepare(test->gce.clk);
#endif

	pr_info("%s end", __func__);
}


static void
cmdq_test_trigger(struct cmdq_test *test, const s32 id)
{
	switch (id) {
	case 14:
		cmdq_test_mbox_polling(test);
		break;
	default:
		break;
	}
}

#define MAX_SCAN 30

static ssize_t
cmdq_test_write(struct file *filp, const char *buf, size_t count, loff_t *offp)
{
	struct cmdq_test *test = (struct cmdq_test *)filp->f_inode->i_private;
	char		str[MAX_SCAN] = {0};
	s32		len, id = 0;

	len = (count < MAX_SCAN - 1) ? count : (MAX_SCAN - 1);
	if (copy_from_user(str, buf, len)) {
		pr_info("copy_from_user failed len:%d", len);
		return count;
	}
	str[len] = '\0';

	if (sscanf(str, "%d", &id) != 1) {
		pr_info("sscanf failed str:%s sec:%d id:%d", str, id);
		return count;
	}
	pr_info("test:%p len:%d id:%d str:%s", test, len, id, str);

	cmdq_test_trigger(test, id);
	return count;
}

static const struct file_operations cmdq_test_fops = {
	.write = cmdq_test_write,
};

static int cmdq_test_probe(struct platform_device *pdev)
{
	struct cmdq_test	*test;
	struct device_node	*np;
	struct platform_device	*np_pdev;
	struct resource		res;
	struct dentry		*dir;
	int			ret;

	test = devm_kzalloc(&pdev->dev, sizeof(*test), GFP_KERNEL);
	if (!test)
		return -ENOMEM;
	test->dev = &pdev->dev;
	gtest = test;

	// gce
	np = of_parse_phandle(pdev->dev.of_node, "mediatek,gce", 0);
	if (!np) {
		pr_info("of_parse_phandle mediatek,gce failed");
		return -EINVAL;
	}

	np_pdev = of_find_device_by_node(np);
	of_node_put(np);
	if (!np_pdev)
		return -EINVAL;
	test->gce.dev = &np_pdev->dev;

	test->gce.va = of_iomap(np_pdev->dev.of_node, 0);
	if (!test->gce.va)
		return -EINVAL;

	ret = of_address_to_resource(np_pdev->dev.of_node, 0, &res);
	if (ret)
		return ret;
	test->gce.pa = res.start;

	test->gce.clk = devm_clk_get(&np_pdev->dev, "gce");
	if (IS_ERR(test->gce.clk)) {
		pr_info("devm_clk_get gce clk failed:%ld",
			PTR_ERR(test->gce.clk));
		test->gce.clk = NULL;
	}

	test->gce.clk_timer = devm_clk_get(&np_pdev->dev, "gce-timer");
	if (IS_ERR(test->gce.clk_timer)) {
		pr_info("devm_clk_get gce clk_timer failed:%ld",
			PTR_ERR(test->gce.clk_timer));
		test->gce.clk_timer = NULL;
	}
	pr_info("gce dev:%px va:%px pa:%px",
		test->gce.dev, test->gce.va, &test->gce.pa);

	// clt
	test->clt = cmdq_mbox_create(&pdev->dev, 0, 2000);
	if (IS_ERR(test->clt) || !test->clt) {
		if (!test->clt)
			return -ENXIO;
	}

	pr_info("%s test:%px dev:%px clt:%px",
		__func__, test, test->dev, test->clt);

	// fs
	dir = debugfs_create_dir("cmdq", NULL);
	if (IS_ERR(dir) && PTR_ERR(dir) != -EEXIST) {
		pr_info("debugfs_create_dir cmdq failed:%ld", PTR_ERR(dir));
		return PTR_ERR(dir);
	}

	test->fs = debugfs_create_file(
		"cmdq-test", 0444, dir, test, &cmdq_test_fops);
	if (IS_ERR(test->fs)) {
		pr_info("debugfs_create_file cmdq-test failed:%ld",
			PTR_ERR(test->fs));
		return PTR_ERR(test->fs);
	}

	platform_set_drvdata(pdev, test);

	return 0;
}

static int cmdq_test_remove(struct platform_device *pdev)
{
	struct cmdq_test *test = (struct cmdq_test *)platform_get_drvdata(pdev);

	cmdq_mbox_destroy(test->clt);

	return 0;
}

static const struct of_device_id cmdq_test_of_ids[] = {
	{
		.compatible = "mediatek,cmdq-test",
	},
	{}
};
MODULE_DEVICE_TABLE(of, cmdq_test_of_ids);

static struct platform_driver cmdq_test_drv = {
	.probe = cmdq_test_probe,
	.remove = cmdq_test_remove,
	.driver = {
		.name = "cmdq-test",
		.of_match_table = cmdq_test_of_ids,
	},
};
module_platform_driver(cmdq_test_drv);
