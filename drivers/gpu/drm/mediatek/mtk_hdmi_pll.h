#ifndef _MTK_HDMI_PLL_H
#define _MTK_HDMI_PLL_H

enum hdmi_display_color_depth {
	HDMI_DEEP_COLOR_24BITS,
	HDMI_DEEP_COLOR_30BITS,
	HDMI_DEEP_COLOR_36BITS,
	HDMI_DEEP_COLOR_48BITS,
};

struct mtk_hdmi_pll;

struct mtk_hdmi_pll_ops {
	int	(*enable)(struct mtk_hdmi_pll *pll);
	int	(*disable)(struct mtk_hdmi_pll *pll);
	int (*set_rate)(struct mtk_hdmi_pll *pll, u32 clock, enum hdmi_display_color_depth depth);
	struct module *owner;
};

struct mtk_hdmi_pll {
	struct device *dev;
	void * data;
	struct list_head list;
	struct mtk_hdmi_pll_ops *ops;
};

static inline void mtk_hdmi_pll_set_drvdata(struct mtk_hdmi_pll *pll, void *data)
{
	dev_set_drvdata(pll->dev, data);
}

static inline void *mtk_hdmi_pll_get_drvdata(struct mtk_hdmi_pll *pll)
{
	return dev_get_drvdata(pll->dev);
}

struct mtk_hdmi_pll * mtk_hdmi_pll_create(struct device *dev, struct mtk_hdmi_pll_ops *ops);
struct mtk_hdmi_pll * mtk_hdmi_pll_get(struct device_node *np);
int mtk_hdmi_pll_register(struct mtk_hdmi_pll *pll);
int mtk_hdmi_pll_enable(struct mtk_hdmi_pll *pll);
int mtk_hdmi_pll_disable(struct mtk_hdmi_pll *pll);
int mtk_hdmi_pll_set_rate(struct mtk_hdmi_pll *pll, u32 clock, enum hdmi_display_color_depth depth);
void mtk_hdmi_pll_destory(struct mtk_hdmi_pll * pll);

#endif
