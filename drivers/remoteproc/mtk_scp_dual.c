// SPDX-License-Identifier: GPL-2.0
//
// Copyright (c) 2019 MediaTek Inc.

#include <linux/err.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of_address.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>

#include <linux/debugfs.h>

#include "mtk_common.h"
#include "remoteproc_internal.h"

static void mt8195_power_on_sram(void __iomem *addr)
{
	int i;

	for (i = 31; i >= 0; i--)
		writel(GENMASK(i, 0), addr);
	writel(0, addr);
}

static void mt8195_power_off_sram(void __iomem *addr)
{
	int i;

	writel(0, addr);
	for (i = 0; i < 32; i++)
		writel(GENMASK(i, 0), addr);
}

static int mt8195_scp_dual_before_load(struct mtk_scp *scp)
{
	u32 sec_ctrl;
	struct device *dev = scp->dev;
	struct device_node *np = dev->of_node;
	struct platform_device *main_pdev;
	struct mtk_scp *scp_core0;

	/* Get sram start address from SCP core 0 */
	main_pdev = of_find_device_by_node(np->parent);
	if (!main_pdev) {
		dev_err(dev, "Cannot find SCP core 0 node\n");
		return -ENODEV;
	}
	scp_core0 = platform_get_drvdata(main_pdev);
	put_device(&main_pdev->dev);

	mt8195_power_on_sram(scp->reg_base + MT8195_CPU1_SRAM_PD);

	/* Hold SCP in reset while loading FW. */
	scp->data->scp_reset_assert(scp);

	/* enable MPU for all memory regions */
	writel(0xff, scp->reg_base + MT8195_CORE1_MEM_ATT_PREDEF);

	/* The value of SRAM offset range is from the viewpoint of SCP core 1.
	 * This configuration adds an offset on SCP bus when SCP core 1 accesses SCP SRAM.
	 * Because SCP core 0 and core 1 both boot from address 0, this must be configured
	 * before boot SCP core 1.
	 */
	writel(0, scp->reg_base + MT8195_L2TCM_OFFSET_RANGE_0_LOW);
	writel(scp->sram_size, scp->reg_base + MT8195_L2TCM_OFFSET_RANGE_0_HIGH);
	writel(scp->sram_phys - scp_core0->sram_phys, scp->reg_base + MT8195_L2TCM_OFFSET);

	/* enable sram offset for fetching instruction and data */
	sec_ctrl = readl(scp->reg_base + MT8195_SEC_CTRL);
	sec_ctrl |= MT8195_CORE_OFFSET_ENABLE_I | MT8195_CORE_OFFSET_ENABLE_D;
	writel(sec_ctrl, scp->reg_base + MT8195_SEC_CTRL);

	return 0;
}

static void mt8195_scp_dual_irq_handler(struct mtk_scp *scp)
{
	u32 scp_to_host;

	scp_to_host = readl(scp->reg_base + MT8195_SSHUB2APMCU_IPC_SET);

	if (scp_to_host & MT8192_SCP_IPC_INT_BIT) {
		scp_ipi_handler(scp);

		/*
		 * SCP won't send another interrupt until we clear
		 * MT8195_SSHUB2APMCU_IPC_CLR.
		 */
		writel(MT8192_SCP_IPC_INT_BIT,
		       scp->reg_base + MT8195_SSHUB2APMCU_IPC_CLR);
	}
}

static void mt8195_scp_dual_reset_assert(struct mtk_scp *scp)
{
	writel(1, scp->reg_base + MT8195_CORE1_SW_RSTN_SET);
}

static void mt8195_scp_dual_reset_deassert(struct mtk_scp *scp)
{
	writel(1, scp->reg_base + MT8195_CORE1_SW_RSTN_CLR);
}

static void *mt8195_scp_dual_da_to_va(struct mtk_scp *scp, u64 da, size_t len)
{
	int offset;

	if (da >= scp->sram_phys &&
	    (da + len) <= scp->sram_phys + scp->sram_size) {
		offset = da - scp->sram_phys;
		return (void __force *)scp->sram_base + offset;
	}

	/* optional memory region */
	if (scp->l1tcm_size &&
	    da >= scp->l1tcm_phys &&
	    (da + len) <= scp->l1tcm_phys + scp->l1tcm_size) {
		offset = da - scp->l1tcm_phys;
		return (void __force *)scp->l1tcm_base + offset;
	}

	/* optional memory region */
	if (scp->dram_size &&
	    da >= scp->dma_addr &&
	    (da + len) <= scp->dma_addr + scp->dram_size) {
		offset = da - scp->dma_addr;
		return scp->cpu_addr + offset;
	}

	return NULL;
}

static void mt8195_scp_dual_stop(struct mtk_scp *scp)
{
	/* Power off CPU SRAM */
	mt8195_power_off_sram(scp->reg_base + MT8195_CPU1_SRAM_PD);

	/* Disable SCP watchdog */
	writel(0, scp->reg_base + MT8195_CORE1_WDT_CFG);
}

static int mt8195_scp_dual_clk_get(struct mtk_scp *scp)
{
	scp->clk = NULL;

	return 0;
}

static const struct mtk_scp_of_data mt8195_scp_dual_of_data = {
	.scp_clk_get = mt8195_scp_dual_clk_get,
	.scp_before_load = mt8195_scp_dual_before_load,
	.scp_irq_handler = mt8195_scp_dual_irq_handler,
	.scp_reset_assert = mt8195_scp_dual_reset_assert,
	.scp_reset_deassert = mt8195_scp_dual_reset_deassert,
	.scp_stop = mt8195_scp_dual_stop,
	.scp_da_to_va = mt8195_scp_dual_da_to_va,
	.host_to_scp_reg = MT8192_GIPC_IN_SET,
	.host_to_scp_int_bit = MT8195_HOST_IPC_INT_BIT,
};

static const struct rproc_ops scp_ops = {
	.start		= scp_start,
	.stop		= scp_stop,
	.load		= scp_load,
	.da_to_va	= scp_da_to_va,
	.parse_fw	= scp_parse_fw,
};

static void scp_init_ipi_handler(void *data, unsigned int len, void *priv)
{
	struct mtk_scp *scp = (struct mtk_scp *)priv;
	struct scp_run *run = (struct scp_run *)data;

	scp->run.signaled = run->signaled;
	strscpy(scp->run.fw_ver, run->fw_ver, SCP_FW_VER_LEN);
	wake_up_interruptible(&scp->run.wq);
}

#ifdef CONFIG_DEBUG_FS
static struct dentry *d;
static struct dentry *f;

struct echo_test {
	uint32_t v;
	uint32_t p;
	uint32_t dram_pa;
	uint32_t dram_sz;
};

#define SCP_IPI_DEBUG SCP_IPI_VDEC_H264

static void ipi_echo_test (void *data, unsigned int len, void *priv)
{
	struct echo_test *rx;

	pr_info("[SCP_IPI]%s rx data %px len %x(%d) priv %px\n", __func__, data, len, len, priv);

	rx = (struct echo_test *)data;

	pr_info("[SCP_IPI]%s rx v %u p %px\n", __func__, rx->v, rx->p);

	if (rx->dram_pa != 0) {
		void __iomem *dram_va;

		pr_info("[SCP_IPI] dram pa %x sz %x\n", rx->dram_pa, rx->dram_sz);

		dram_va = ioremap(rx->dram_pa, rx->dram_sz);
		if (!dram_va)
			pr_info("[SCP_IPI]fail to remap\n");
		else {
			uint32_t i;
			uint32_t *va = (uint32_t *)dram_va;

			for (i = 0; i < rx->dram_sz/4; i++) {
				pr_info("[SCP_IPI] [%d]=%d\n", i, ioread32(&va[i]));
			}
			iounmap(dram_va);
		}
	}
}

struct platform_device *debugfs_pdev;

static int debugfs_set(void *data, u64 val)
{
	struct mtk_scp *scp_dual;
	static struct echo_test tx = {0, 0x20000000};
	int ret;

	pr_info("[SCP_IPI]%s val:%llu\n", __func__, val);

	if (val == 0) {
		pr_info("[SCP_IPI]%s register ipi\n", __func__);
		scp_dual = scp_get(debugfs_pdev);
		if (!scp_dual) {
			pr_err("[SCP_IPI]cannot find scp_dual\n");
		} else {
			ret = scp_ipi_register(scp_dual, SCP_IPI_DEBUG, ipi_echo_test, NULL);
			pr_info("[SCP_IPI]scp_ipi_register ret %d\n", ret);
		}
		scp_put(scp_dual);
	} else if (val == 1) {
		pr_info("[SCP_IPI] %s unregister ipi\n", __func__);
		scp_dual = scp_get(debugfs_pdev);
		scp_ipi_unregister(scp_dual, SCP_IPI_DEBUG);
		scp_put(scp_dual);
	} else if (val == 2) {
		scp_dual = scp_get(debugfs_pdev);

		pr_info("[SCP_IPI]scp dual %px reg_base %px reg %x bit %x\n",
			scp_dual, scp_dual->reg_base,
			scp_dual->data->host_to_scp_reg, scp_dual->data->host_to_scp_int_bit);

		pr_info("[SCP_IPI]scp dual tx v %d %px size %x %x %x\n", tx.v, tx.p, sizeof(tx), sizeof(tx.v), sizeof(tx.p));

		tx.dram_pa = 0;
		ret = scp_ipi_send(scp_dual, SCP_IPI_DEBUG, &tx, sizeof(tx), 1000);
		pr_info("[SCP_IPI]scp_ipi_send ret %d\n", ret);

		tx.v += 1;
		tx.p += 0x100;
		scp_put(scp_dual);
	} else if (val == 3) {
		/* scp write on non-cacheable dram */
		scp_dual = scp_get(debugfs_pdev);
		tx.dram_pa = 1;
		tx.v += 100;
		ret = scp_ipi_send(scp_dual, SCP_IPI_DEBUG, &tx, sizeof(tx), 3000);
		scp_put(scp_dual);
	} else if (val == 4) {
		/* scp write on cacheable dram */
		scp_dual = scp_get(debugfs_pdev);
		tx.dram_pa = 2;
		tx.v += 10000;
		ret = scp_ipi_send(scp_dual, SCP_IPI_DEBUG, &tx, sizeof(tx), 3000);
		scp_put(scp_dual);
	}

	return 0;
}

static int debugfs_get(void *data, u64 *val)
{
	static u64 cnt = 0;

	printk("%s\n", __func__);

	*val = cnt++;

	return 0;
}

DEFINE_SIMPLE_ATTRIBUTE(fops, debugfs_get, debugfs_set, "%llu\n");
#endif

static int scp_dual_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct device_node *np = dev->of_node;
	struct mtk_scp *scp;
	struct rproc *rproc;
	char *fw_name = "scp-dual.img";
	int ret, i;
	struct resource *res;

	rproc = devm_rproc_alloc(dev,
			    np->name,
			    &scp_ops,
			    fw_name,
			    sizeof(*scp));
	if (!rproc) {
		dev_err(dev, "unable to allocate remoteproc\n");
		return -ENOMEM;
	}

	scp = (struct mtk_scp *)rproc->priv;
	scp->rproc = rproc;
	scp->dev = dev;
	scp->data = of_device_get_match_data(dev);
	platform_set_drvdata(pdev, scp);

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "sram");
	scp->sram_base = devm_ioremap(dev, res->start, resource_size(res));
	if (IS_ERR((__force void *)scp->sram_base)) {
		dev_err(dev, "Failed to parse and map sram memory\n");
		ret = PTR_ERR((__force void *)scp->sram_base);
		return ret;
	} else {
		scp->sram_size = resource_size(res);
		scp->sram_phys = res->start;
	}

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "cfg");
	scp->reg_base = devm_ioremap(dev, res->start, resource_size(res));
	if (IS_ERR((__force void *)scp->reg_base)) {
		dev_err(dev, "Failed to parse and map cfg memory\n");
		ret = PTR_ERR((__force void *)scp->reg_base);
		return ret;
	}

	mutex_init(&scp->send_lock);
	for (i = 0; i < SCP_IPI_MAX; i++)
		mutex_init(&scp->ipi_desc[i].lock);

	ret = scp_map_memory_region(scp);
	if (ret)
		goto destroy_mutex;

	/* register SCP initialization IPI */
	ret = scp_ipi_register(scp, SCP_IPI_INIT, scp_init_ipi_handler, scp);
	if (ret) {
		dev_err(dev, "Failed to register IPI_SCP_INIT\n");
		goto release_dev_mem;
	}

	init_waitqueue_head(&scp->run.wq);
	init_waitqueue_head(&scp->ack_wq);

	ret = devm_request_threaded_irq(dev, platform_get_irq(pdev, 0), NULL,
					scp_irq_handler, IRQF_ONESHOT,
					pdev->name, scp);

	if (ret) {
		dev_err(dev, "failed to request irq\n");
		goto remove_ipi;
	}

	/* disable auto boot before register rproc.
	 * it's booted as a subdevice of scp core 0.
	 */
	rproc->auto_boot = false;
	ret = devm_rproc_add(dev, rproc);
	if (ret)
		goto remove_ipi;

	scp_add_rpmsg_subdev(scp);

	scp->dual_probe_done = 1;

#ifdef CONFIG_DEBUG_FS
	debugfs_pdev = pdev;
	d = debugfs_create_dir("demo", NULL);
	if (!d) {
		printk("create debugfs dir failed\n");
		return -ENOMEM;
	}

	f = debugfs_create_file("op", 0644, d, NULL, &fops);
	if (!f) {
		printk("create debugfs file failed\n");
		return -ENOMEM;
	}
#endif

	return 0;

remove_ipi:
	scp_ipi_unregister(scp, SCP_IPI_INIT);
release_dev_mem:
	scp_unmap_memory_region(scp);
destroy_mutex:
	for (i = 0; i < SCP_IPI_MAX; i++)
		mutex_destroy(&scp->ipi_desc[i].lock);
	mutex_destroy(&scp->send_lock);
	return ret;
}

static int scp_dual_remove(struct platform_device *pdev)
{
	struct mtk_scp *scp = platform_get_drvdata(pdev);
	int i;

	scp_remove_rpmsg_subdev(scp);
	scp_ipi_unregister(scp, SCP_IPI_INIT);
	scp_unmap_memory_region(scp);
	for (i = 0; i < SCP_IPI_MAX; i++)
		mutex_destroy(&scp->ipi_desc[i].lock);
	mutex_destroy(&scp->send_lock);

	return 0;
}

static const struct of_device_id mtk_scp_dual_of_match[] = {
	{ .compatible = "mediatek,mt8195-scp-dual", .data = &mt8195_scp_dual_of_data },
	{},
};
MODULE_DEVICE_TABLE(of, mtk_scp_dual_of_match);

static struct platform_driver mtk_scp_dual_driver = {
	.probe = scp_dual_probe,
	.remove = scp_dual_remove,
	.driver = {
		.name = "mtk-scp-dual",
		.of_match_table = mtk_scp_dual_of_match,
	},
};

module_platform_driver(mtk_scp_dual_driver);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("MediaTek SCP dualcore control driver");
