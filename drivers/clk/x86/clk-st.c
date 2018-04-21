/*
 * clock framework for AMD Stoney based clocks
 *
 * Copyright 2018 Advanced Micro Devices, Inc.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
 * THE COPYRIGHT HOLDER(S) OR AUTHOR(S) BE LIABLE FOR ANY CLAIM, DAMAGES OR
 * OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
 * ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 * OTHER DEALINGS IN THE SOFTWARE.
 */

#include <linux/clk.h>
#include <linux/clkdev.h>
#include <linux/clk-provider.h>
#include <linux/platform_data/clk-st.h>
#include <linux/platform_device.h>

/* Clock Driving Strength 2 register */
#define CLKDRVSTR2	0x28
/* Clock Control 1 register */
#define MISCCLKCNTL1	0x40
/* Auxiliary clock1 enable bit */
#define OSCCLKENB	2
/* 25Mhz auxiliary output clock freq bit */
#define OSCOUT1CLK25MHZ	16

static const char *clk_oscout1_parents[] = { "clk48MHz", "clk25MHz" };

static int st_clk_probe(struct platform_device *pdev)
{
	struct st_clk_data *st_data;
	struct device *dev = &pdev->dev;
	struct clk *clk_48m;
	struct clk *clk_25m;
	struct clk *clk_oscout1_mux;
	struct clk *clk_oscout1;
	struct clk_lookup *clk_lookup_oscout;

	st_data = dev_get_platdata(&pdev->dev);
	if (!st_data || !st_data->base)
		return -EINVAL;

	clk_48m = clk_register_fixed_rate(dev, "clk48MHz", NULL, 0,
					  48000000);
	clk_25m = clk_register_fixed_rate(dev, "clk25MHz", NULL, 0,
					  25000000);

	clk_oscout1_mux = clk_register_mux(dev, "oscout1_mux",
		clk_oscout1_parents, ARRAY_SIZE(clk_oscout1_parents),
		0, st_data->base + CLKDRVSTR2, OSCOUT1CLK25MHZ, 3, 0, NULL);

	clk_set_parent(clk_oscout1_mux, clk_25m);

	clk_oscout1 = clk_register_gate(dev, "oscout1", "oscout1_mux",
		0, st_data->base + MISCCLKCNTL1, OSCCLKENB,
		CLK_GATE_SET_TO_DISABLE, NULL);

	clk_lookup_oscout = clkdev_create(clk_oscout1, "oscout1", "%s",
		dev_name(dev));

	return 0;
}

static struct platform_driver st_clk_driver = {
	.driver = {
		.name = "clk-st",
	},
	.probe = st_clk_probe,
};
builtin_platform_driver(st_clk_driver);
