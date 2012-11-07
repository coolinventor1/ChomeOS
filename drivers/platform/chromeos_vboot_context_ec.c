/*
 *  Copyright (C) 2012 The Chromium OS Authors
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#define pr_fmt(fmt) "chromeos_vboot_context_ec: " fmt

#include <linux/chromeos_platform.h>
#include <linux/module.h>
#include <linux/mfd/chromeos_ec.h>
#include <linux/mfd/chromeos_ec_commands.h>
#include <linux/of.h>
#include <linux/platform_device.h>


#include "chromeos.h"

/*
 * Read the vboot_context buffer contents into the user provided space.
 *
 * returns number of bytes copied, or negative error.
 */
static int chromeos_vboot_context_ec_read(struct device *dev,
		void *buf, size_t count)
{
	struct chromeos_ec_device *ec = dev_get_drvdata(dev->parent);
	struct ec_params_vbnvcontext param;
	struct ec_response_vbnvcontext resp;
	int err;

	param.op = EC_VBNV_CONTEXT_OP_READ;
	err = ec->command_sendrecv(ec,
			EC_CMD_VBNV_CONTEXT, EC_VER_VBNV_CONTEXT,
			&param, sizeof(param.op),
			&resp, sizeof(resp));
	if (err < 0)
		return err;

	count = min(count, sizeof(resp.block));
	memcpy(buf, resp.block, count);

	return count;
}

static int chromeos_vboot_context_ec_write(struct device *dev,
		const void *buf, size_t count)
{
	struct chromeos_ec_device *ec = dev_get_drvdata(dev->parent);
	struct ec_params_vbnvcontext param;
	int err;

	count = min(count, sizeof(param.block));

	param.op = EC_VBNV_CONTEXT_OP_WRITE;
	memcpy(param.block, buf, count);
	err = ec->command_send(ec,
			EC_CMD_VBNV_CONTEXT, EC_VER_VBNV_CONTEXT,
			&param, sizeof(param));
	if (err < 0)
		return err;

	return count;
}

static
int __devinit chromeos_vboot_context_ec_probe(struct platform_device *pdev)
{
	return 0;
}

static
struct chromeos_vboot_context_driver chromeos_vboot_context_ec_driver = {
	.read = chromeos_vboot_context_ec_read,
	.write = chromeos_vboot_context_ec_write,
	.pdrv = {
		.probe = chromeos_vboot_context_ec_probe,
		.driver = {
			.name = "chromeos_vboot_context_ec",
		},
	},
};

static int __init chromeos_vboot_context_ec_init(void)
{
	int err;

	err = platform_driver_register(&chromeos_vboot_context_ec_driver.pdrv);
	if (err) {
		pr_err("unable to register driver\n");
		return err;
	}

	return 0;
}

static void __exit chromeos_vboot_context_ec_exit(void)
{
	platform_driver_unregister(&chromeos_vboot_context_ec_driver.pdrv);
}

module_init(chromeos_vboot_context_ec_init);
module_exit(chromeos_vboot_context_ec_exit);

MODULE_DESCRIPTION("ChromeOS vboot context EC driver");
MODULE_AUTHOR("Che-Liang Chiou <clchiou@chromium.org>");
MODULE_LICENSE("GPL");
