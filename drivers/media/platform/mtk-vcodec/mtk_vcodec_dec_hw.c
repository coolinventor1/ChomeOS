// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2016 MediaTek Inc.
 * Author: PC Chen <pc.chen@mediatek.com>
 *         Tiffany Lin <tiffany.lin@mediatek.com>
 */

#include <linux/slab.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/module.h>
#include <linux/of_device.h>
#include <linux/of.h>

#include "mtk_vcodec_drv.h"
#include "mtk_vcodec_dec.h"
#include "mtk_vcodec_dec_pm.h"
#include "mtk_vcodec_intr.h"
#include "mtk_vcodec_util.h"
#include "mtk_vcodec_fw.h"

#define VDEC_HW_ACTIVE	0x10
#define VDEC_IRQ_CFG	0x11
#define VDEC_IRQ_CLR	0x10
#define VDEC_IRQ_CFG_REG	0xa4

static int mtk_vdec_hw_bind(struct device *dev, struct device *master,
	void *data)
{
	struct mtk_vcodec_dev *comp_priv = dev_get_drvdata(dev);
	struct mtk_vcodec_dev *master_priv = data;
	int i = 0;

	for (i = 0; i < MTK_VDEC_HW_MAX; i++) {
		if (dev->of_node != master_priv->component_node[i])
			continue;

		master_priv->hw_dev[i] = comp_priv;
		comp_priv->hw_id = i;
		break;
	}

	if (i == MTK_VDEC_HW_MAX)
		dev_err(dev, "Failed to get component node\n");
	else
		dev_err(dev, "Success to get component node: %d\n", comp_priv->hw_id);

	comp_priv->reg_base[VDEC_SYS] = master_priv->reg_base[VDEC_SYS];
	mtk_v4l2_debug(0, "reg[0] base=0x%lx", (unsigned long)comp_priv->reg_base[VDEC_SYS]);

	return 0;
}

static void mtk_vdec_hw_unbind(struct device *dev, struct device *master,
	void *data)
{
	struct mtk_vcodec_dev *comp_priv = dev_get_drvdata(dev);

	comp_priv->reg_base[VDEC_SYS] = 0;
}

static const struct component_ops mtk_vdec_hw_component_ops = {
	.bind = mtk_vdec_hw_bind,
	.unbind = mtk_vdec_hw_unbind,
};

/* Wake up context wait_queue */
static void wake_up_ctx(struct mtk_vcodec_ctx *ctx)
{
	ctx->int_cond = 1;
	wake_up_interruptible(&ctx->queue);
}


/* Wake up context wait_queue */
static void wake_up_core_ctx(struct mtk_vcodec_ctx *ctx)
{
	ctx->int_core_cond = 1;
	wake_up_interruptible(&ctx->core_queue);
}
#if 0
static int mtk_vcodec_dec_get_hw_id(struct mtk_vcodec_dev *mtkdev)
{
	int ret;
	struct platform_device *pdev;

	pdev = mtkdev->plat_dev;
	ret = of_property_read_u32(pdev->dev.of_node, "mediatek,hw_id", &mtkdev->hw_id);
	if (ret < 0) {
		dev_err(&pdev->dev, "get hw id fail\n");
		return -EINVAL;
	} else
		dev_err(&pdev->dev, "get hw id hw_id %d\n", mtkdev->hw_id);

	return 0;
}
#endif
static irqreturn_t mtk_vcodec_dec_irq_handler(int irq, void *priv)
{
	struct mtk_vcodec_dev *dev = priv;
	struct mtk_vcodec_ctx *ctx;
	u32 cg_status = 0;
	unsigned int dec_done_status = 0;
	void __iomem *vdec_misc_addr;

	ctx = mtk_vcodec_get_curr_ctx(dev);

	if (dev->hw_id == MTK_VDEC_LAT0) {
		vdec_misc_addr = dev->reg_base[VDEC_MISC] +	VDEC_IRQ_CFG_REG;
		/* check if HW active or not */
		cg_status = readl(dev->reg_base[0]);
		if ((cg_status & VDEC_HW_ACTIVE) != 0) {
			mtk_v4l2_err("DEC ISR, VDEC active is not 0x0 (0x%08x)",
				     cg_status);
			return IRQ_HANDLED;
		}
	} else
		vdec_misc_addr = dev->reg_base[0] + VDEC_IRQ_CFG_REG;

	dec_done_status = readl(vdec_misc_addr);
	ctx->irq_status = dec_done_status;
	if ((dec_done_status & MTK_VDEC_IRQ_STATUS_DEC_SUCCESS) !=
		MTK_VDEC_IRQ_STATUS_DEC_SUCCESS)
		return IRQ_HANDLED;

	/* clear interrupt */
	writel((readl(vdec_misc_addr) | VDEC_IRQ_CFG), vdec_misc_addr);
	writel((readl(vdec_misc_addr) & ~VDEC_IRQ_CLR), vdec_misc_addr);

	if (dev->hw_id == MTK_VDEC_LAT0) {
		wake_up_ctx(ctx);
		mtk_v4l2_debug(3,
			"mtk_vcodec_dec_irq_handler :wake up ctx %d, dec_done_status=%x",
			ctx->id, dec_done_status);
	} else {
		wake_up_core_ctx(ctx);
		mtk_v4l2_debug(3,
			"mtk_vcodec_dec_core_irq_handler :wake up ctx %d, dec_done_status=%x",
			ctx->id, dec_done_status);
	}

	return IRQ_HANDLED;
}

static int mtk_vcodec_get_reg_base(struct mtk_vcodec_dev *dev)
{
	struct platform_device *pdev = dev->plat_dev;
	struct resource *res;
	int reg_num, i, ret = 0;

	reg_num = of_property_count_elems_of_size(pdev->dev.of_node, "reg", sizeof(u32) * 4);
	if (!reg_num || reg_num > NUM_MAX_VDEC_REG_BASE) {
		dev_err(&pdev->dev, "invalid register property size\n");
		return -EINVAL;
	}
	dev_err(&pdev->dev, "reg_num = %d\n", reg_num);

	for (i = 0; i < reg_num; i++) {
		res = platform_get_resource(pdev, IORESOURCE_MEM, i);
		if (res == NULL) {
			dev_err(&pdev->dev, "get memory resource failed.");
			ret = -ENXIO;
			break;
		}
		dev->reg_base[i + 1] = devm_ioremap_resource(&pdev->dev, res);
		if (IS_ERR((__force void *)dev->reg_base[i + 1])) {
			ret = PTR_ERR((__force void *)dev->reg_base[i + 1]);
			break;
		}
		mtk_v4l2_debug(0, "reg[%d] base=0x%lx", i + 1, (unsigned long)dev->reg_base[i + 1]);
	}

	return 0;
}

static int mtk_vcodec_irq_handler(struct mtk_vcodec_dev *dev)
{
	struct platform_device *pdev = dev->plat_dev;
	struct resource *res;
	int ret = 0;

	res = platform_get_resource(pdev, IORESOURCE_IRQ, 0);
	if (res == NULL) {
		dev_err(&pdev->dev, "failed to get irq resource");
		return -ENOENT;
	}

	dev->dec_irq = platform_get_irq(pdev, 0);
	ret = devm_request_irq(&pdev->dev, dev->dec_irq,
				mtk_vcodec_dec_irq_handler,
				0, pdev->name, dev);
	if (ret) {
		dev_err(&pdev->dev, "Failed to install dev->dec_irq %d (%d)",
			dev->dec_irq,
			ret);
		return -ENOENT;
	}

	disable_irq(dev->dec_irq);

	return 0;
}

static int mtk_vdec_hw_probe(struct platform_device *pdev)
{
	struct mtk_vcodec_dev *dev;
	int ret;

	dev = devm_kzalloc(&pdev->dev, sizeof(*dev), GFP_KERNEL);
	if (!dev)
		return -ENOMEM;

	dev->plat_dev = pdev;
	dev->vdec_pdata = of_device_get_match_data(&pdev->dev);

	spin_lock_init(&dev->irqlock);
	mutex_init(&dev->dec_mutex);
	mutex_init(&dev->dev_mutex);
	ret = mtk_vcodec_init_dec_pm(dev);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to get mt vcodec clock source");
		goto err_dec_pm;
	}

	ret = mtk_vcodec_get_reg_base(dev);
	if (ret)
		goto err_res;
	
	ret = mtk_vcodec_irq_handler(dev);
	if (ret)
		goto err_res;

	dev_err(&pdev->dev, "mtk vdec hw dev addr = 0x%lx", (unsigned long)dev);
	platform_set_drvdata(pdev, dev);

	ret = component_add(&pdev->dev, &mtk_vdec_hw_component_ops);
	if (ret)
		dev_err(&pdev->dev, "Failed to add component: %d\n", ret);

	return 0;
err_res:
	mtk_vcodec_release_dec_pm(dev);
err_dec_pm:

	return ret;
}

extern const struct mtk_vcodec_dec_pdata mtk_req_8192_pdata;
static int mtk_vdec_hw_remove(struct platform_device *pdev)
{
	return 0;
}

static const struct of_device_id mtk_vdec_hw_ids[] = {
	{
		.compatible = "mediatek,mt8192-vcodec-lat",
		.data = &mtk_req_8192_pdata,
	},
	{
		.compatible = "mediatek,mt8192-vcodec-core",
		.data = &mtk_req_8192_pdata,
	},
	{},
};

MODULE_DEVICE_TABLE(of, mtk_vdec_hw_ids);

struct platform_driver mtk_vdec_hw_driver = {
	.probe	= mtk_vdec_hw_probe,
	.remove	= mtk_vdec_hw_remove,
	.driver	= {
		.name	= "mtk-vdec-hw",
		.of_match_table = mtk_vdec_hw_ids,
	},
};

