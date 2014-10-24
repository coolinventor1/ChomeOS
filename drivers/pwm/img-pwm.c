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
#include <linux/slab.h>

/* PWM registers */
#define IMG_PWM_CTRL_CFG	0x0000 /* Control and config register */
#define IMG_PWM_CFG_OFFSET	0x0004 /* PWM0 config register */
#define IMG_PWM_PDM_CTRL	0x0140 /* PWM and PDM ctrl register */

#define PWM_ON			1
#define NUM_PWM			4
#define DIV_VAL_1		1
#define DIV_VAL_8		8
#define DIV_VAL_64		64
#define DIV_VAL_512		512
#define MAX_DIV_VAL		512
#define SUB_DIV0		1
#define SUB_DIV1		2
#define NO_SUB_DIV		0
#define SUB_DIV0_DIV1		3
#define DUTY_SHIFT		16
#define CLK_DIV_SHIFT		2
#define TMBASE_SHIFT		0
#define PWM_STRIDE		4
#define MIN_TMBASE_STEPS	1
#define MAX_TMBASE_STEPS	65536
#define MIN_DUTY_STEPS		0
#define MAX_DUTY_STEPS		65535

/*==============================================================*/
/* Export the following function from peripheral driver */

static inline void perip_writel(unsigned int val, unsigned int reg)
{
}
/*==============================================================*/

struct img_pwm_chip {
	struct device   *dev;
	struct clk      *clk;
	struct pwm_chip chip;
	void __iomem    *base;
	unsigned int channel_map;
	unsigned int ch_mapped[NUM_PWM];
};

static inline void img_pwm_writel(struct img_pwm_chip *chip,
			unsigned int reg, unsigned long val)
{
	writel(val, chip->base + reg);
}

static inline int img_pwm_get_div_and_tmbase(struct pwm_chip *chip,
				unsigned long in_freq, unsigned long out_freq,
				unsigned int *divider, unsigned int *tmbase)
{
	unsigned long mul;

	mul = in_freq/out_freq + 1;

	if (mul > MAX_TMBASE_STEPS * MAX_DIV_VAL) {
		dev_err(chip->dev, "Could not prepare or enable the clock.\n");
		return -EINVAL;
	}
	if (mul <= MAX_TMBASE_STEPS * DIV_VAL_1) {
		*divider = DIV_VAL_1;
		*tmbase = mul;
	} else if (mul <= MAX_TMBASE_STEPS * DIV_VAL_8) {
		*divider = DIV_VAL_8;
		*tmbase = mul/DIV_VAL_8;
		*tmbase += mul % DIV_VAL_8;
	} else if (mul <= MAX_TMBASE_STEPS * DIV_VAL_64) {
		*divider = DIV_VAL_64;
		*tmbase = mul/DIV_VAL_64;
		*tmbase += mul % DIV_VAL_64;
	} else if (mul <= MAX_TMBASE_STEPS * DIV_VAL_512) {
		*divider = DIV_VAL_512;
		*tmbase = mul/DIV_VAL_512;
		*tmbase += mul % DIV_VAL_512;
	}
	return 0;
}

static inline void img_pwm_ch_config(struct img_pwm_chip *chip,
			unsigned int ch_num, unsigned int divider,
			unsigned int tmbase_steps, unsigned int duty_steps)
{
	unsigned int div = 0;
	unsigned long val = 0;

	switch (divider) {
	case DIV_VAL_1:
		div = NO_SUB_DIV;
		break;
	case DIV_VAL_8:
		div = SUB_DIV0;
		break;
	case DIV_VAL_64:
		div = SUB_DIV1;
		break;
	case DIV_VAL_512:
		div = SUB_DIV0_DIV1;
		break;
	}
	val = (div << ((ch_num * CLK_DIV_SHIFT) + PWM_STRIDE));
	val = val | (PWM_ON << ch_num);
	img_pwm_writel(chip, IMG_PWM_CTRL_CFG, val);
	val = 0;
	duty_steps = duty_steps << DUTY_SHIFT;
	tmbase_steps = tmbase_steps << TMBASE_SHIFT;
	val = duty_steps | tmbase_steps;
	img_pwm_writel(chip, IMG_PWM_CFG_OFFSET +
					(ch_num * PWM_STRIDE), val);
}

static int img_pwm_config(struct pwm_chip *chip,
		struct pwm_device *pwm, int duty_ns, int period_ns)
{
	int ret;
	unsigned int ch_num;
	unsigned int divider = 0;
	unsigned int duty_steps = 0;
	unsigned int tmbase_steps = 1;
	unsigned long output_clk_hz = 1;
	unsigned long input_clk_hz;
	struct img_pwm_chip *pwm_chip;

	pwm_chip = container_of(chip, struct img_pwm_chip, chip);
	ch_num = pwm_chip->ch_mapped[pwm->hwpwm];
	input_clk_hz  = clk_get_rate(pwm_chip->clk);
	output_clk_hz = NSEC_PER_SEC/period_ns + 1;
	if (img_pwm_get_div_and_tmbase(chip, input_clk_hz,
				output_clk_hz, &divider, &tmbase_steps) < 0) {
		dev_err(chip->dev,
			"failed to configure timebase steps/divider value.\n");
		return -EINVAL;
	}
	duty_steps = (tmbase_steps) * (duty_ns/period_ns);

	/*
	 * If the PWM channel is disabled, make sure to turn on the clock
	 * before writing the register. Otherwise, keep it enabled.
	 */
	if (!test_bit(PWMF_ENABLED, &pwm->flags)) {
		ret = clk_prepare_enable(pwm_chip->clk);
		if (ret)
			return ret;
	}

	img_pwm_ch_config(pwm_chip, ch_num, divider,
						tmbase_steps, duty_steps);
	/*
	 * If the PWM is not enabled, turn the clock off again to save power.
	 */
	if (!test_bit(PWMF_ENABLED, &pwm->flags))
		clk_disable_unprepare(pwm_chip->clk);

	return 0;
}

static int img_pwm_enable(struct pwm_chip *chip, struct pwm_device *pwm)
{
	int ret = 0;
	unsigned int ch_num;
	struct img_pwm_chip *pwm_chip;

	pwm_chip = container_of(chip, struct img_pwm_chip, chip);
	ch_num = pwm_chip->ch_mapped[pwm->hwpwm];
	ret = clk_prepare_enable(pwm_chip->clk);
	if (ret < 0) {
		dev_err(chip->dev, "could not prepare or enable pwm clock.\n");
		return ret;
	}

	/* Enable PWM channel */
	perip_writel((1 << (ch_num * PWM_STRIDE)), IMG_PWM_PDM_CTRL);
	return 0;
}

static void img_pwm_disable(struct pwm_chip *chip,
							struct pwm_device *pwm)
{
	unsigned int ch_num;
	struct img_pwm_chip *pwm_chip;

	pwm_chip = container_of(chip, struct img_pwm_chip, chip);
	ch_num = pwm_chip->ch_mapped[pwm->hwpwm];

	/* Disable PWM channel */
	perip_writel((0 << (pwm->hwpwm * PWM_STRIDE)), IMG_PWM_PDM_CTRL);
	clk_disable_unprepare(pwm_chip->clk);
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
	struct device_node *node = pdev->dev.of_node;

	if (of_property_read_u32(node, "img,pwm-channel-map",
				&chip->channel_map)) {
		dev_err(&pdev->dev,
			"missing pwm-channel-map property in the DT.\n");
		return -EINVAL;
	}

	return 0;
}

static int img_pwm_probe(struct platform_device *pdev)
{
	int i = 0;
	int j = 0;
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

	pwm->clk = devm_clk_get(&pdev->dev, "pwm_clk");
	if (IS_ERR(pwm->clk))
		return PTR_ERR(pwm->clk);
	for_each_set_bit(i, (unsigned long *)&pwm->channel_map, NUM_PWM)
		pwm->ch_mapped[j++] = i;

	pwm->chip.dev = &pdev->dev;
	pwm->chip.ops = &img_pwm_ops;
	pwm->chip.base = -1;
	pwm->chip.npwm = j;
	ret = pwmchip_add(&pwm->chip);
	if (ret < 0) {
		dev_err(&pdev->dev, "pwmchip_add failed: %d\n", ret);
		return ret;
	}

	platform_set_drvdata(pdev, pwm);
	return 0;
}

static int img_pwm_remove(struct platform_device *pdev)
{
	int i;

	struct img_pwm_chip *img_pwm =
					platform_get_drvdata(pdev);

	for (i = 0; i < NUM_PWM; i++) {
		struct pwm_device *pwm = &img_pwm->chip.pwms[i];
		if (!test_bit(PWMF_ENABLED, &pwm->flags))
			if (clk_prepare_enable(img_pwm->clk) < 0)
				continue;
		/* Disable PWM channel */
		perip_writel((0 << (i * PWM_STRIDE)), IMG_PWM_PDM_CTRL);
		clk_disable_unprepare(img_pwm->clk);
	}
	return pwmchip_remove(&img_pwm->chip);
}

static const struct of_device_id img_pwm_of_match[] = {
	{ .compatible = "img,pwm", },
	{ }
};

MODULE_DEVICE_TABLE(of, img_pwm_of_match);

static struct platform_driver img_pwm_driver = {
	.driver = {
		.name = "img-pwm",
		.owner = THIS_MODULE,
		.of_match_table = img_pwm_of_match,
	},
	.probe = img_pwm_probe,
	.remove = img_pwm_remove,
};

module_platform_driver(img_pwm_driver);

MODULE_AUTHOR("Sai Masarapu <Sai.Masarapu@imgtec.com>");
MODULE_DESCRIPTION("Imagination Technologies PWM DAC driver");
MODULE_LICENSE("GPL v2");
