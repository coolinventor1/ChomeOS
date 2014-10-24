/*
 * Imagination Technologies Pulse Width Modulator driver
 *
 * Copyright (c) 2014, Imagination Technologies
 *
 * Based on drivers/pwm/pwm-tegra.c, Copyright (c) 2010, NVIDIA Corporation
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 */

#include <linux/clk.h>
#include <linux/err.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/pwm.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/slab.h>
#include <linux/mfd/syscon.h>

/* PWM registers */
#define CR_PWM_CTRL_CFG			0x0000 /* Control and config register */
#define PWM_CH_DIV_MASK(ch)		(BIT(ch * 2 + 4) | BIT(ch * 2 + 5))
#define PWM_CH_DIV_SHIFT(ch)		(ch * 2 + 4)

#define CR_PWM0_CFG			0x0004 /* PWM0 config register */
#define PWM_CH_ADDR_SHIFT(ch)		(ch * 4)

#define CR_PERIP_PWM_PDM_CONTROL	0x0140 /* PWM and PDM ctrl register */
#define PWM_PDM_CH_CTRL_SHIFT(ch)	(ch * 4)

#define NUM_PWM			4
#define SUB_DIV0		1
#define SUB_DIV1		2
#define NO_SUB_DIV		0
#define SUB_DIV0_DIV1		3
#define DUTY_SHIFT		16
#define CLK_DIV_SHIFT		2
#define TMBASE_SHIFT		0
#define MIN_TMBASE_STEPS	1
#define MAX_TMBASE_STEPS	65536
#define MIN_DUTY_STEPS		0
#define MAX_DUTY_STEPS		65535

struct img_pwm_chip {
	struct device   *dev;
	struct clk      *clk;
	struct pwm_chip chip;
	void __iomem    *base;
	struct regmap *periph_regs;
	unsigned long available_channels;
};

static inline struct img_pwm_chip *to_img_pwm_chip(struct pwm_chip *chip)
{
	return container_of(chip, struct img_pwm_chip, chip);
}

static inline void img_pwm_writel(struct img_pwm_chip *chip,
			unsigned int reg, unsigned long val)
{
	writel(val, chip->base + reg);
}

static inline unsigned int img_pwm_readl(struct img_pwm_chip *chip,
						unsigned int reg)
{
	return readl(chip->base + reg);
}

static int img_pwm_get_div_and_tmbase(struct pwm_chip *chip,
				unsigned long in_freq, unsigned long out_freq,
				unsigned int *divider, unsigned int *tmbase)
{
	unsigned long mul;

	mul = DIV_ROUND_UP(in_freq, out_freq);

	if (mul > MAX_TMBASE_STEPS * 512)
		return -EINVAL;

	if (mul <= MAX_TMBASE_STEPS) {
		*divider = 1;
		*tmbase = mul;
	} else if (mul <= MAX_TMBASE_STEPS * 8) {
		*divider = 8;
		*tmbase = mul / 8;
		*tmbase += mul % 8;
	} else if (mul <= MAX_TMBASE_STEPS * 64) {
		*divider = 64;
		*tmbase = mul / 64;
		*tmbase += mul % 64;
	} else if (mul <= MAX_TMBASE_STEPS * 512) {
		*divider = 512;
		*tmbase = mul / 512;
		*tmbase += mul % 512;
	}

	return 0;
}

static void img_pwm_ch_config(struct img_pwm_chip *chip,
			unsigned int ch_num, unsigned int divider,
			unsigned int tmbase_steps, unsigned int duty_steps)
{
	unsigned int div;
	unsigned long val;

	switch (divider) {
	case 1:
		div = NO_SUB_DIV;
		break;
	case 8:
		div = SUB_DIV0;
		break;
	case 64:
		div = SUB_DIV1;
		break;
	case 512:
		div = SUB_DIV0_DIV1;
		break;
	}

	val = img_pwm_readl(chip, CR_PWM_CTRL_CFG);
	val &= ~PWM_CH_DIV_MASK(ch_num);
	val |= (div << PWM_CH_DIV_SHIFT(ch_num)) & PWM_CH_DIV_MASK(ch_num);
	img_pwm_writel(chip, CR_PWM_CTRL_CFG, val);

	duty_steps = duty_steps << DUTY_SHIFT;
	tmbase_steps = tmbase_steps << TMBASE_SHIFT;
	val = (duty_steps | tmbase_steps);
	img_pwm_writel(chip, CR_PWM0_CFG + PWM_CH_ADDR_SHIFT(ch_num), val);
}

static int img_pwm_config(struct pwm_chip *chip,
		struct pwm_device *pwm, int duty_ns, int period_ns)
{
	unsigned int divider;
	unsigned int duty_steps;
	unsigned int tmbase_steps;
	unsigned long output_clk_hz;
	unsigned long input_clk_hz;
	struct img_pwm_chip *pwm_chip;

	pwm_chip = to_img_pwm_chip(chip);

	if (!test_bit(pwm->hwpwm, &pwm_chip->available_channels)) {
		dev_err(chip->dev,
			"Hardware denied access to channel %d.\n", pwm->hwpwm);
		return -EINVAL;
	}

	input_clk_hz = clk_get_rate(pwm_chip->clk);
	output_clk_hz = DIV_ROUND_UP(NSEC_PER_SEC, period_ns);
	if (img_pwm_get_div_and_tmbase(chip, input_clk_hz,
				output_clk_hz, &divider, &tmbase_steps) < 0) {
		dev_err(chip->dev,
			"failed to configure timebase steps/divider value.\n");
		return -EINVAL;
	}

	duty_steps = (tmbase_steps * duty_ns) / (period_ns);
	img_pwm_ch_config(pwm_chip, pwm->hwpwm, divider,
						tmbase_steps, duty_steps);
	return 0;
}

static int img_pwm_enable(struct pwm_chip *chip, struct pwm_device *pwm)
{
	unsigned int val = 0;
	struct img_pwm_chip *pwm_chip;

	pwm_chip = to_img_pwm_chip(chip);

	if (!test_bit(pwm->hwpwm, &pwm_chip->available_channels)) {
		dev_err(chip->dev,
		"Hardware denied access to channel %d.\n", pwm->hwpwm);
		return -EBUSY;
	}

	val = img_pwm_readl(pwm_chip, CR_PWM_CTRL_CFG);
	val |= BIT(pwm->hwpwm);
	img_pwm_writel(pwm_chip, CR_PWM_CTRL_CFG, val);
	regmap_read(pwm_chip->periph_regs, CR_PERIP_PWM_PDM_CONTROL, &val);
	val &= ~BIT(PWM_PDM_CH_CTRL_SHIFT(pwm->hwpwm));
	regmap_write(pwm_chip->periph_regs, CR_PERIP_PWM_PDM_CONTROL, val);

	return 0;
}

static void img_pwm_disable(struct pwm_chip *chip, struct pwm_device *pwm)
{
	unsigned int val = 0;
	struct img_pwm_chip *pwm_chip;

	pwm_chip = to_img_pwm_chip(chip);

	if (!test_bit(pwm->hwpwm, &pwm_chip->available_channels)) {
		dev_err(chip->dev,
		"Hardware denied access to channel %d.\n", pwm->hwpwm);
		return;
	}

	val = img_pwm_readl(pwm_chip, CR_PWM_CTRL_CFG);
	val &= ~BIT(pwm->hwpwm);
	img_pwm_writel(pwm_chip, CR_PWM_CTRL_CFG, val);
	regmap_read(pwm_chip->periph_regs, CR_PERIP_PWM_PDM_CONTROL, &val);
	val |= BIT(PWM_PDM_CH_CTRL_SHIFT(pwm->hwpwm));
	regmap_write(pwm_chip->periph_regs, CR_PERIP_PWM_PDM_CONTROL, val);
}

static const struct pwm_ops img_pwm_ops = {
	.config = img_pwm_config,
	.enable = img_pwm_enable,
	.disable = img_pwm_disable,
	.owner = THIS_MODULE,
};

static inline int img_pwm_dt_parse(struct platform_device *pdev,
				struct img_pwm_chip *chip)
{
	unsigned int val = 0;
	struct device_node *node = pdev->dev.of_node;

	if (of_property_read_u32(node, "img,pwm-available-channels", &val)) {
		dev_err(&pdev->dev,
			"missing pwm-available-channels property in the DT.\n");
		return -EINVAL;
	}
	chip->available_channels = val;

	return 0;
}

static struct pwm_device *
img_pwm_of_xlate(struct pwm_chip *chip, const struct of_phandle_args *args)
{
	struct pwm_device *pwm_dev;
	struct img_pwm_chip *pwm_chip;

	if (chip->of_pwm_n_cells < 2)
		return ERR_PTR(-EINVAL);

	if (args->args[0] >= chip->npwm)
		return ERR_PTR(-EINVAL);

	pwm_chip = to_img_pwm_chip(chip);

	if (!test_bit(args->args[0], &pwm_chip->available_channels)) {
		dev_err(chip->dev,
			"Hardware denied access to channel %d.\n",
			args->args[0]);
		 return ERR_PTR(-EBUSY);
	}

	pwm_dev = pwm_request_from_chip(chip, args->args[0], NULL);
	if (IS_ERR(pwm_dev))
		return pwm_dev;

	pwm_set_period(pwm_dev, args->args[1]);

	return pwm_dev;
}

static int img_pwm_probe(struct platform_device *pdev)
{
	int ret;
	struct resource *res;
	struct img_pwm_chip *pwm;

	pwm = devm_kzalloc(&pdev->dev, sizeof(*pwm), GFP_KERNEL);
	if (!pwm)
		return -ENOMEM;

	pwm->dev = &pdev->dev;
	ret = img_pwm_dt_parse(pdev, pwm);
	if (ret)
		return -EINVAL;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	pwm->base = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(pwm->base))
		return PTR_ERR(pwm->base);

	pwm->periph_regs = syscon_regmap_lookup_by_phandle(pdev->dev.of_node,
							"img,cr-periph");
	if (IS_ERR(pwm->periph_regs))
		return PTR_ERR(pwm->periph_regs);

	pwm->clk = devm_clk_get(&pdev->dev, "pwm");
	if (IS_ERR(pwm->clk)) {
		dev_err(&pdev->dev, "failed to get the clock.\n");
		return PTR_ERR(pwm->clk);
	}

	ret = clk_prepare_enable(pwm->clk);
	if (ret < 0) {
		dev_err(&pdev->dev, "could not prepare or enable pwm clock.\n");
		return ret;
	}

	pwm->chip.dev = &pdev->dev;
	pwm->chip.ops = &img_pwm_ops;
	pwm->chip.of_xlate = img_pwm_of_xlate;
	pwm->chip.of_pwm_n_cells = 2;
	pwm->chip.base = -1;
	pwm->chip.npwm = NUM_PWM;

	ret = pwmchip_add(&pwm->chip);
	if (ret < 0) {
		dev_err(&pdev->dev, "pwmchip_add failed: %d\n", ret);
		clk_disable_unprepare(pwm->clk);
		return ret;
	}

	platform_set_drvdata(pdev, pwm);

	return 0;
}

static int img_pwm_remove(struct platform_device *pdev)
{
	int i;
	unsigned int val = 0;
	struct img_pwm_chip *pwm_chip = platform_get_drvdata(pdev);

	for (i = 0; i < NUM_PWM; i++) {
		val = img_pwm_readl(pwm_chip, CR_PWM_CTRL_CFG);
		val &= ~BIT(i);
		img_pwm_writel(pwm_chip, CR_PWM_CTRL_CFG, val);
	}

	clk_disable_unprepare(pwm_chip->clk);

	return pwmchip_remove(&pwm_chip->chip);
}

static const struct of_device_id img_pwm_of_match[] = {
	{ .compatible = "img,pistachio-pwm", },
	{ }
};
MODULE_DEVICE_TABLE(of, img_pwm_of_match);

static struct platform_driver img_pwm_driver = {
	.driver = {
		.name = "img-pwm",
		.of_match_table = of_match_ptr(img_pwm_of_match),
	},
	.probe = img_pwm_probe,
	.remove = img_pwm_remove,
};
module_platform_driver(img_pwm_driver);

MODULE_AUTHOR("Sai Masarapu <Sai.Masarapu@imgtec.com>");
MODULE_DESCRIPTION("Imagination Technologies PWM DAC driver");
MODULE_LICENSE("GPL v2");
