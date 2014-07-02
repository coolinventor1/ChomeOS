#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <plat/map-base.h>

#include <drm/drmP.h>
#include <drm/exynos_drm.h>
#include "exynos_drm_gsc_master.h"
#include "regs-gsc-master.h"

struct gsc_master_context {
	struct resource *regs_res;
	void __iomem *regs;
};

static void gsc_master_set_dst(struct gsc_master_context *ctx, int gsc, int dst)
{
	u32 val, val2;
	val = readl(ctx->regs + GSCLBLK_CFG0);
	val2 = readl(ctx->regs + GSCLBLK_CFG1);
	printk(KERN_ERR"==== gsc master before %08x %08x\n", val, val2);

	val &= ~GSC_DST_MASK;
	val |= (GSC_DST_FIMD1 << GSCLBLK_CFG0_GSC3_DST_SHIFT);
	writel(val, ctx->regs + GSCLBLK_CFG0);

	val = readl(ctx->regs + GSCLBLK_CFG0);
	val2 = readl(ctx->regs + GSCLBLK_CFG1);
	printk(KERN_ERR"==== gsc master after %08x %08x\n", val, val2);
}

static int gsc_master_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct gsc_master_context *ctx;

	ctx = devm_kzalloc(dev, sizeof(*ctx), GFP_KERNEL);
	if (!ctx)
		return -ENOMEM;

	/* resource memory */
	ctx->regs_res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	ctx->regs = devm_request_and_ioremap(dev, ctx->regs_res);
	if (!ctx->regs) {
		dev_err(dev, "failed to map registers.\n");
		return -ENXIO;
	}

	dev_info(&pdev->dev, "drm gsc master registered successfully.\n");

	gsc_master_set_dst(ctx, 0, 0);

	return 0;
}

static int gsc_master_remove(struct platform_device *pdev)
{
	return 0;
}

static struct of_device_id gsc_master_dt_match[] = {
	{
		.compatible = "samsung,exynos-drm-gsc-master",
	}, {
		/* end node */
	}
};
MODULE_DEVICE_TABLE(of, gsc_master_dt_match);

struct platform_driver gsc_master_driver = {
	.probe		= gsc_master_probe,
	.remove		= gsc_master_remove,
	.driver		= {
		.name	= "exynos-drm-gsc-master",
		.owner	= THIS_MODULE,
		.of_match_table = of_match_ptr(gsc_master_dt_match),
	},
};

