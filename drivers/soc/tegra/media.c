#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/gpio.h>
#include <linux/delay.h>
#include <linux/regulator/consumer.h>

#include <media/soc_camera.h>

#include <dt-bindings/gpio/tegra-gpio.h>

#define CAM_RST		TEGRA_GPIO(BB, 3)
#define CAM1_PWDN	TEGRA_GPIO(BB, 5)
#define CAM2_PWDN	TEGRA_GPIO(BB, 6)
#define CAM1_RST	TEGRA_GPIO(CC, 1)
#define CAM2_RST	TEGRA_GPIO(CC, 2)
#define AF_PWDN		TEGRA_GPIO(BB, 7)

/* IMX219 */
static int imx219_subdev_power(struct device *dev, int on)
{
	int retval = 0;

	if (on) {
		retval = gpio_request(CAM_RST, "cam-rst");
		if (retval < 0) {
			dev_err(dev, "failed requesting gpio cam-rst\n");
			return retval;
		}

		retval = gpio_request(AF_PWDN, "af-pwdn");
		if (retval < 0) {
			dev_err(dev, "failed requesting gpio Af-pwdn\n");
			return retval;
		}

		retval = gpio_request(CAM1_PWDN, "cam1-pwdn");
		if (retval < 0) {
			dev_err(dev, "failed requesting gpio cam1-pwdn\n");
			return retval;
		}

		gpio_direction_output(CAM_RST, 0);
		msleep(10);
		gpio_direction_output(AF_PWDN, 1);
		gpio_direction_output(CAM1_PWDN, 0);
		gpio_set_value(CAM_RST, 1);
		msleep(10);
	} else {
		gpio_set_value(CAM_RST, 0);
		gpio_set_value(CAM1_PWDN, 1);
		gpio_set_value(AF_PWDN, 0);

		gpio_free(CAM1_PWDN);
		gpio_free(AF_PWDN);
		gpio_free(CAM_RST);
	}

	return retval;
}

static struct regulator_bulk_data imx219_subdev_regulators[] = {
	{ .supply = "vdd_1v2_cam" },
	{ .supply = "vdd-2v7" },
	{ .supply = "avdd-cam-af" },
	{ .supply = "vdd-cam-1v05" },
};

static struct soc_camera_subdev_desc imx219_subdev_desc = {
	.power = imx219_subdev_power,
	.sd_pdata = {
		.regulators = imx219_subdev_regulators,
		.num_regulators = ARRAY_SIZE(imx219_subdev_regulators),
	},
};

/* IMX208 */
static int imx208_subdev_power(struct device *dev, int on)
{
	int retval = 0;

	return retval;
}

static struct regulator_bulk_data imx208_subdev_regulators[] = {
	{ .supply = "vdd_1v2_cam" },
	{ .supply = "vdd-2v7" },
	{ .supply = "avdd-cam-af" },
	{ .supply = "vdd-cam-1v05" },
};

static struct soc_camera_subdev_desc imx208_subdev_desc = {
	.power = imx208_subdev_power,
	.sd_pdata = {
		.regulators = imx208_subdev_regulators,
		.num_regulators = ARRAY_SIZE(imx208_subdev_regulators),
	},
};

/* Bus notifier for hooking platform data to the sensors */
static int tegra_media_notifier_call(struct notifier_block *nb,
				     unsigned long event, void *__dev)
{
	struct device *dev = __dev;

	if (event != BUS_NOTIFY_ADD_DEVICE)
		return NOTIFY_DONE;

	if (of_device_is_compatible(dev->of_node, "sony,imx219"))
		dev->platform_data = &imx219_subdev_desc;
	else if (of_device_is_compatible(dev->of_node, "sony,imx208"))
		dev->platform_data = &imx208_subdev_desc;

	return NOTIFY_OK;
}

static struct notifier_block tegra_media_nb = {
	.notifier_call = tegra_media_notifier_call,
};

static int __init tegra_media_arch_init(void)
{
	bus_register_notifier(&i2c_bus_type, &tegra_media_nb);

	return 0;
}
arch_initcall(tegra_media_arch_init);
