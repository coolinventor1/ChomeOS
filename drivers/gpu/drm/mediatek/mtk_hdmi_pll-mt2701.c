/*
 * Copyright (c) 2014 MediaTek Inc.
 * Author: Jie Qiu <jie.qiu@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/mfd/syscon.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/types.h>
#include "mtk_hdmi.h"
#include "mtk_hdmi_pll.h"
#include "mtk_hdmi_pll_regs-mt2701.h"

struct mtk_hdmi_phy {
	void __iomem *regs;
	u8 drv_imp_clk;
	u8 drv_imp_d2;
	u8 drv_imp_d1;
	u8 drv_imp_d0;
	u32 ibias;
	u32 ibias_up;
};

static const unsigned char POSDIV[3][4]=
{
  {0x3, 0x3, 0x3, 0x2},	   // 27Mhz	  
  {0x2, 0x1, 0x1, 0x1},	   //74Mhz
  {0x1, 0x0, 0x0, 0x0}	   //148Mhz
};

static const unsigned char FBKSEL[3][4]=
{
  {0x1, 0x1, 0x1, 0x1},	   // 27Mhz	  
  {0x1, 0x0, 0x1, 0x1},	   //74Mhz
  {0x1, 0x0, 0x1, 0x1}	   //148Mhz
};

static const unsigned char FBKDIV[3][4]=
{
  {19, 24, 29, 19},	   // 27Mhz	  
  {19, 24, 14, 19},	   //74Mhz
  {19, 24, 14, 19}	   //148Mhz
};

static const unsigned char DIVEN[3][4]=
{
  {0x2, 0x1, 0x1, 0x2},	   // 27Mhz	  
  {0x2, 0x2, 0x2, 0x2},	   //74Mhz
  {0x2, 0x2, 0x2, 0x2}	   //148Mhz
};

static const unsigned char HTPLLBP[3][4]=
{
  {0xc, 0xc, 0x8, 0xc},	   // 27Mhz	  
  {0xc, 0xf, 0xf, 0xc},	   //74Mhz
  {0xc, 0xf, 0xf, 0xc}	   //148Mhz
};

static const unsigned char HTPLLBC[3][4]=
{
  {0x2, 0x3, 0x3, 0x2},	   // 27Mhz	  
  {0x2, 0x3, 0x3, 0x2},	   //74Mhz
  {0x2, 0x3, 0x3, 0x2}	   //148Mhz
};

static const unsigned char HTPLLBR[3][4]=
{
  {0x1, 0x1, 0x0, 0x1},	   // 27Mhz	  
  {0x1, 0x2, 0x2, 0x1},	   //74Mhz
  {0x1, 0x2, 0x2, 0x1}	   //148Mhz
};


static void mtk_hdmi_phy_mask(struct mtk_hdmi_phy *hdmi_phy, u32 offset,
			      u32 val, u32 mask)
{
	u32 tmp = readl(hdmi_phy->regs  + offset) & ~mask;

	tmp |= (val & mask);
	writel(tmp, hdmi_phy->regs + offset);
}

static void mtk_hdmi_phy_enable_tmds(struct mtk_hdmi_phy *hdmi_phy)
{
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON7, RG_HTPLL_AUTOK_EN, RG_HTPLL_AUTOK_EN);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, 0, RG_HTPLL_RLH_EN);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, (0x3<<RG_HTPLL_POSDIV), RG_HTPLL_POSDIV_MASK);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON2, RG_HDMITX_EN_MBIAS, RG_HDMITX_EN_MBIAS);
	usleep_range(100, 150);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, RG_HTPLL_EN, RG_HTPLL_EN);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON2, RG_HDMITX_EN_TX_CKLDO, RG_HDMITX_EN_TX_CKLDO);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON0, (0xf<<RG_HDMITX_EN_SLDO), RG_HDMITX_EN_SLDO_MASK);
	usleep_range(100, 150);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON2, RG_HDMITX_MBIAS_LPF_EN, RG_HDMITX_MBIAS_LPF_EN);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON2, RG_HDMITX_EN_TX_POSDIV, RG_HDMITX_EN_TX_POSDIV);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON0, (0xf<<RG_HDMITX_EN_SER), RG_HDMITX_EN_SER_MASK);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON0, (0xf<<RG_HDMITX_EN_PRED), RG_HDMITX_EN_PRED_MASK);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON0, (0xf<<RG_HDMITX_EN_DRV), RG_HDMITX_EN_DRV_MASK);
	usleep_range(100, 150);
}

static void mtk_hdmi_phy_disable_tmds(struct mtk_hdmi_phy *hdmi_phy)
{
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON0, 0, RG_HDMITX_EN_DRV_MASK);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON0, 0, RG_HDMITX_EN_PRED_MASK);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON0, 0, RG_HDMITX_EN_SER_MASK);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON2, 0, RG_HDMITX_EN_TX_POSDIV);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON2, 0, RG_HDMITX_MBIAS_LPF_EN);
	usleep_range(100, 150);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON0, 0, RG_HDMITX_EN_SLDO_MASK);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON2, 0, RG_HDMITX_EN_TX_CKLDO);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, 0, RG_HTPLL_EN);
	usleep_range(100, 150);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON2, 0, RG_HDMITX_EN_MBIAS);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, 0, RG_HTPLL_POSDIV_MASK);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, 0, RG_HTPLL_RLH_EN);
	mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON7, 0, RG_HTPLL_AUTOK_EN);
	usleep_range(100, 150);

}

static int mtk_hdmi_phy_set_pll(struct mtk_hdmi_pll *phy, u32 clock,
			  enum hdmi_display_color_depth depth)
{
	struct mtk_hdmi_phy *hdmi_phy = mtk_hdmi_pll_get_drvdata(phy);
	unsigned int pix;

	/* FIXME - get rate from PLL clock */
	if (clock <= 27000000)
		pix = 0;
	else if (clock <= 74000000)
		pix = 1;
	else
		pix = 2;

  mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, (0x3<<RG_HTPLL_PREDIV), RG_HTPLL_PREDIV_MASK);
  mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, (0x3<<RG_HTPLL_POSDIV), RG_HTPLL_POSDIV_MASK);
  mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, (0x1<<RG_HTPLL_IC), RG_HTPLL_IC_MASK);
  mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, (0x1<<RG_HTPLL_IR), RG_HTPLL_IR_MASK);
  mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON2, ((POSDIV[pix][depth])<<RG_HDMITX_TX_POSDIV), RG_HDMITX_TX_POSDIV_MASK);
  mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, ((FBKSEL[pix][depth])<<RG_HTPLL_FBKSEL), RG_HTPLL_FBKSEL_MASK);
  mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, ((FBKDIV[pix][depth])<<RG_HTPLL_FBKDIV), RG_HTPLL_FBKDIV_MASK);
  mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON7, ((DIVEN[pix][depth])<<RG_HTPLL_DIVEN), RG_HTPLL_DIVEN_MASK);
  mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, ((HTPLLBP[pix][depth])<<RG_HTPLL_BP), RG_HTPLL_BP_MASK);
  mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, ((HTPLLBC[pix][depth])<<RG_HTPLL_BC), RG_HTPLL_BC_MASK);
  mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON6, ((HTPLLBR[pix][depth])<<RG_HTPLL_BR), RG_HTPLL_BR_MASK);

  if((pix == 2)&&(depth != HDMI_DEEP_COLOR_24BITS))
  {
	   mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON1, RG_HDMITX_PRED_IMP, RG_HDMITX_PRED_IMP);
	   mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON1, (0x6<<RG_HDMITX_PRED_IBIAS), RG_HDMITX_PRED_IBIAS_MASK);
	   mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON0, (0xf<<RG_HDMITX_EN_IMP), RG_HDMITX_EN_IMP_MASK);
	   mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON1, (0x28<<RG_HDMITX_DRV_IMP), RG_HDMITX_DRV_IMP_MASK);
	   mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON4, 0x28, RG_HDMITX_RESERVE_MASK);
	   mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON0, (0x1C<<RG_HDMITX_DRV_IBIAS), RG_HDMITX_DRV_IBIAS_MASK);
  }
  else
  {
	   mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON1, 0, RG_HDMITX_PRED_IMP);
	   mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON1, (0x3<<RG_HDMITX_PRED_IBIAS), RG_HDMITX_PRED_IBIAS_MASK);
	   mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON0, (0x0<<RG_HDMITX_EN_IMP), RG_HDMITX_EN_IMP_MASK);
	   mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON1, (0x28<<RG_HDMITX_DRV_IMP), RG_HDMITX_DRV_IMP_MASK);
	   mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON4, 0x28, RG_HDMITX_RESERVE_MASK);
	   mtk_hdmi_phy_mask(hdmi_phy, HDMI_CON0, (0xa<<RG_HDMITX_DRV_IBIAS), RG_HDMITX_DRV_IBIAS_MASK);
  }

  return 0;
}

static int mtk_hdmi_phy_power_on(struct mtk_hdmi_pll *phy)
{
	struct mtk_hdmi_phy *hdmi_phy = mtk_hdmi_pll_get_drvdata(phy);

	mtk_hdmi_phy_enable_tmds(hdmi_phy);

	return 0;
}

static int mtk_hdmi_phy_power_off(struct mtk_hdmi_pll *phy)
{
	struct mtk_hdmi_phy *hdmi_phy = mtk_hdmi_pll_get_drvdata(phy);

	mtk_hdmi_phy_disable_tmds(hdmi_phy);

	return 0;
}

static struct mtk_hdmi_pll_ops mtk_hdmi_phy_ops = {
	.enable = mtk_hdmi_phy_power_on,
	.disable = mtk_hdmi_phy_power_off,
	.set_rate = mtk_hdmi_phy_set_pll,
	.owner = THIS_MODULE,
};

static inline int drv_imp_div(u8 drv_imp)
{
	int sum = drv_imp & 0x1f;

	if (drv_imp & 0x20)
		sum += 20;
	return sum;
}

static int mtk_hdmi_phy_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct mtk_hdmi_phy *hdmi_phy;
	struct resource *mem;
	struct mtk_hdmi_pll *phy;
	int ret;

	hdmi_phy = devm_kzalloc(dev, sizeof(*hdmi_phy), GFP_KERNEL);
	if (!hdmi_phy)
		return -ENOMEM;

	mem = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	hdmi_phy->regs = devm_ioremap_resource(dev, mem);
	if (IS_ERR(hdmi_phy->regs)) {
		ret = PTR_ERR(hdmi_phy->regs);
		dev_err(dev, "Failed to get memory resource: %d\n", ret);
		return ret;
	}

	ret = of_property_read_u32(dev->of_node, "ibias", &hdmi_phy->ibias);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to get ibias: %d\n", ret);
		return ret;
	}

	ret = of_property_read_u32(dev->of_node, "ibias_up",
				   &hdmi_phy->ibias_up);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to get ibias up: %d\n", ret);
		return ret;
	}

	phy = mtk_hdmi_pll_create(dev, &mtk_hdmi_phy_ops);
	if (IS_ERR(phy)) {
		dev_err(dev, "Failed to create HDMI PHY\n");
		return PTR_ERR(phy);
	}

	mtk_hdmi_pll_register(phy);
	
	mtk_hdmi_pll_set_drvdata(phy, hdmi_phy);

	return 0;
}

static int mtk_hdmi_phy_remove(struct platform_device *pdev)
{
	return 0;
}

static const struct of_device_id mtk_hdmi_phy_match[] = {
	{ .compatible = "mediatek,mt2701-hdmi-phy", },
	{},
};

static struct platform_driver mtk_hdmi_phy_driver = {
	.probe = mtk_hdmi_phy_probe,
	.remove = mtk_hdmi_phy_remove,
	.driver = {
		.name = "mediatek,mt2701-hdmi-phy",
		.of_match_table = mtk_hdmi_phy_match,
	},
};

static int __init mtk_hdmi_pll_init(void)
{
	int ret;

	ret = platform_driver_register(&mtk_hdmi_phy_driver);
	if (ret < 0) {
		pr_err("register hdmi phy platform driver failed!");
		return ret;
	}

	return 0;
}

static void __exit mtk_hdmi_pll_exit(void)
{
	platform_driver_unregister(&mtk_hdmi_phy_driver);
}

module_init(mtk_hdmi_pll_init);
module_exit(mtk_hdmi_pll_exit);

MODULE_AUTHOR("Jie Qiu <jie.qiu@mediatek.com>");
MODULE_DESCRIPTION("MediaTek HDMI PLL Driver");
MODULE_LICENSE("GPL v2");
