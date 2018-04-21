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

#include <linux/acpi.h>
#include <linux/clk.h>
#include <linux/platform_data/clk-st.h>
#include <linux/platform_device.h>

static struct platform_device *clkdev;

struct clk* st_oscout_clk_get(void)
{
	return clk_get(&clkdev->dev, "oscout1");
}
EXPORT_SYMBOL(st_oscout_clk_get);

static int acpi_st_create_device(struct acpi_device *adev,
				   const struct acpi_device_id *id)
{
	struct resource_entry *rentry;
	struct list_head resource_list;
	struct platform_device *pdev;
	struct st_clk_data *clk_data;
	int ret;

	clk_data = kzalloc(sizeof(*clk_data), GFP_KERNEL);
	if (!clk_data)
		return -ENOMEM;

	pdev = acpi_create_platform_device(adev, NULL);

	INIT_LIST_HEAD(&resource_list);
	ret = acpi_dev_get_resources(adev, &resource_list, NULL, NULL);
	if (ret < 0)
		return -ENOMEM;

	list_for_each_entry(rentry, &resource_list, node)
		if (resource_type(rentry->res) == IORESOURCE_MEM) {
			clk_data->base = ioremap(rentry->res->start,
						 resource_size(rentry->res));
			break;
		}

	acpi_dev_free_resource_list(&resource_list);

	clkdev = platform_device_register_data(&pdev->dev, "clk-st",
					       PLATFORM_DEVID_NONE, clk_data,
					       sizeof(*clk_data));
	if (IS_ERR(clkdev)) {
		kfree(clk_data);
		return PTR_ERR(clkdev);
	}

	return 0;
}

static const struct acpi_device_id st_misc_acpi_id[] = {
	{ "AMD0040", 0 },
	{},
};

static struct acpi_scan_handler acpi_st_handler = {
	.ids = st_misc_acpi_id,
	.attach = acpi_st_create_device,
};

void __init acpi_st_init(void)
{
	acpi_scan_add_handler(&acpi_st_handler);
}
