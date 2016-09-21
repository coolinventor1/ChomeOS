/*
 * Driver for voltage controller regulators
 *
 * Copyright (C) 2017 Google, Inc.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/delay.h>
#include <linux/err.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/regulator/driver.h>
#include <linux/regulator/of_regulator.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/sort.h>

struct vctrl_voltage_range {
	int min_uV;
	int max_uV;
};

struct vctrl_voltage_ranges {
	struct vctrl_voltage_range ctrl;
	struct vctrl_voltage_range out;
};

struct vctrl_voltage_table {
	int ctrl;
	int out;
};

struct vctrl_data {
	struct regulator_dev *rdev;
	struct regulator_desc desc;
	struct regulator *ctrl_supply;
	unsigned int min_slew_down_rate;
	unsigned int ovp_threshold;
	struct vctrl_voltage_ranges vrange;
	struct vctrl_voltage_table *vtable;
	int sel;
};

static int vctrl_calc_ctrl_voltage(struct vctrl_data *drvdata, int out_uV)
{
	struct vctrl_voltage_range *ctrl = &drvdata->vrange.ctrl;
	struct vctrl_voltage_range *out = &drvdata->vrange.out;

	return ctrl->min_uV +
		DIV_ROUND_CLOSEST_ULL((s64)(out_uV - out->min_uV) *
				      (ctrl->max_uV - ctrl->min_uV),
				      out->max_uV - out->min_uV);
}

static int vctrl_calc_output_voltage(struct vctrl_data *drvdata, int ctrl_uV)
{
	struct vctrl_voltage_range *ctrl = &drvdata->vrange.ctrl;
	struct vctrl_voltage_range *out = &drvdata->vrange.out;

	if (ctrl_uV < 0) {
		pr_err("vctrl: failed to get control voltage\n");
		return ctrl_uV;
	}

	if (ctrl_uV < ctrl->min_uV)
		return out->min_uV;

	if (ctrl_uV > ctrl->max_uV)
		return out->max_uV;

	return out->min_uV +
		DIV_ROUND_CLOSEST_ULL((s64)(ctrl_uV - ctrl->min_uV) *
				      (out->max_uV - out->min_uV),
				      ctrl->max_uV - ctrl->min_uV);
}

static int vctrl_get_voltage(struct regulator_dev *rdev)
{
	struct vctrl_data *drvdata = rdev_get_drvdata(rdev);
	int ctrl_uV = regulator_get_voltage(drvdata->ctrl_supply);

	return vctrl_calc_output_voltage(drvdata, ctrl_uV);
}

static int vctrl_set_voltage(struct regulator_dev *rdev,
			     int req_min_uV, int req_max_uV,
			     unsigned int *selector)
{
	struct vctrl_data *drvdata = rdev_get_drvdata(rdev);
	struct regulator *ctrl_supply = drvdata->ctrl_supply;
	int orig_ctrl_uV = regulator_get_voltage(ctrl_supply);
	int uV = vctrl_calc_output_voltage(drvdata, orig_ctrl_uV);
	int ret;

	if (req_min_uV >= uV || !drvdata->ovp_threshold)
		/* voltage rising or no OVP */
		return regulator_set_voltage(
			ctrl_supply,
			vctrl_calc_ctrl_voltage(drvdata, req_min_uV),
			vctrl_calc_ctrl_voltage(drvdata, req_max_uV));

	while (uV > req_min_uV) {
		int max_drop_uV = (uV * drvdata->ovp_threshold) / 100;
		int next_uV;
		int next_ctrl_uV;
		int delay;

		/* Make sure no infinite loop even in crazy cases */
		if (max_drop_uV == 0)
			max_drop_uV = 1;

		next_uV = max_t(int, req_min_uV, uV - max_drop_uV);
		next_ctrl_uV = vctrl_calc_ctrl_voltage(drvdata, next_uV);

		ret = regulator_set_voltage(ctrl_supply,
					    next_ctrl_uV,
					    next_ctrl_uV);
		if (ret)
			goto err;

		delay = DIV_ROUND_UP(uV - next_uV, drvdata->min_slew_down_rate);
		usleep_range(delay, delay + DIV_ROUND_UP(delay, 10));

		uV = next_uV;
	}

	return 0;

err:
	/* Try to go back to original voltage */
	regulator_set_voltage(ctrl_supply, orig_ctrl_uV, orig_ctrl_uV);

	return ret;
}

static int vctrl_get_voltage_sel(struct regulator_dev *rdev)
{
	struct vctrl_data *drvdata = rdev_get_drvdata(rdev);

	return drvdata->sel;
}

static int vctrl_set_voltage_sel(struct regulator_dev *rdev, unsigned selector)
{
	struct vctrl_data *drvdata = rdev_get_drvdata(rdev);
	struct regulator *ctrl_supply = drvdata->ctrl_supply;
	int orig_sel = drvdata->sel;
	int target_uV;
	int uV;
	int i;
	int ret;

	if (selector >= rdev->desc->n_voltages)
		return -EINVAL;

	orig_sel = vctrl_get_voltage_sel(rdev);
	if (orig_sel < 0) {
		dev_err(&rdev->dev, "failed to get current voltage\n");
		return -1;
	}

	uV = drvdata->vtable[orig_sel].out;
	target_uV = drvdata->vtable[selector].out;

	if (target_uV >= uV || !drvdata->ovp_threshold) {
		/* voltage rising or no OVP */
		ret = regulator_set_voltage(ctrl_supply,
					    drvdata->vtable[selector].ctrl,
					    drvdata->vtable[selector].ctrl);
		if (!ret)
			drvdata->sel = selector;

		return ret;
	}

	while (drvdata->sel != selector) {
		int uV = drvdata->vtable[drvdata->sel].out;
		int max_drop_uV = (uV * drvdata->ovp_threshold) / 100;
		int next_uV = max_t(int, target_uV, uV - max_drop_uV);
		int next_sel;
		int delay;

		/* Find lowest voltage above the OVP threshold */
		for (i = 0; i < orig_sel; i++) {
			if (drvdata->vtable[i].out >= next_uV) {
				next_sel = i;
				break;
			}
		}

		if (next_sel == orig_sel) {
			/*
			 * The voltage change can not be performed without
			 * exceeding the OVP threshold.
			 */
			dev_err(&rdev->dev,
				"voltage change would exceed OVP threshold\n");
			ret = -EINVAL;
			goto err;
		}

		ret = regulator_set_voltage(ctrl_supply,
					    drvdata->vtable[next_sel].ctrl,
					    drvdata->vtable[next_sel].ctrl);
		if (ret) {
			dev_err(&rdev->dev,
				"failed to set control voltage to %duV\n",
				drvdata->vtable[next_sel].ctrl);
			goto err;
		}

		drvdata->sel = next_sel;

		delay = DIV_ROUND_UP(uV - drvdata->vtable[next_sel].out,
				     drvdata->min_slew_down_rate);
		usleep_range(delay, delay + DIV_ROUND_UP(delay, 10));
	}

	return 0;

err:
	/* Try to go back to original voltage */
	regulator_set_voltage(ctrl_supply, drvdata->vtable[orig_sel].ctrl,
			      drvdata->vtable[orig_sel].ctrl);

	return ret;
}

static int vctrl_list_voltage(struct regulator_dev *rdev,
			      unsigned selector)
{
	struct vctrl_data *drvdata = rdev_get_drvdata(rdev);

	if (selector >= rdev->desc->n_voltages)
		return -EINVAL;

	return drvdata->vtable[selector].out;
}


static int vctrl_parse_dt(struct platform_device *pdev,
			  struct vctrl_data *drvdata)
{
	int ret;
	struct device_node *np = pdev->dev.of_node;
	u32 pval;
	u32 vrange_ctrl[2];
	u32 vrange_out[2];

	ret = of_property_read_u32(np, "ovp-threshold-percent", &pval);
	if (!ret) {
		drvdata->ovp_threshold = pval;
		if (drvdata->ovp_threshold > 100) {
			dev_err(&pdev->dev,
				"ovp-threshold-percent (%u) > 100\n",
				drvdata->ovp_threshold);
			return -EINVAL;
		}
	}

	ret = of_property_read_u32(np, "min-slew-down-rate", &pval);
	if (!ret) {
		drvdata->min_slew_down_rate = pval;

		/* We use the value as int and as divider; sanity check */
		if (drvdata->min_slew_down_rate == 0) {
			dev_err(&pdev->dev,
				"min-slew-down-rate must not be 0\n");
			return -EINVAL;
		} else if (drvdata->min_slew_down_rate > INT_MAX) {
			dev_err(&pdev->dev, "min-slew-down-rate (%u) too big\n",
				drvdata->min_slew_down_rate);
			return -EINVAL;
		}
	}

	if (drvdata->ovp_threshold && !drvdata->min_slew_down_rate) {
		dev_err(&pdev->dev,
			"ovp-threshold-percent requires min-slew-down-rate\n");
		return -EINVAL;
	}

	ret = of_property_read_u32_array(np, "ctrl-voltage-range", vrange_ctrl,
					 2);
	if (ret) {
		dev_err(&pdev->dev, "Failed to read ctrl-voltage-range: %d\n",
			ret);
		return ret;
	}

	if (vrange_ctrl[0] >= vrange_ctrl[1]) {
		dev_err(&pdev->dev, "ctrl-voltage-range is invalid: %d-%d\n",
			vrange_ctrl[0], vrange_ctrl[1]);
		return -EINVAL;
	}

	ret = of_property_read_u32_array(np, "output-voltage-range", vrange_out,
					 2);
	if (ret) {
		dev_err(&pdev->dev, "Failed to read output-voltage-range: %d\n",
			ret);
		return ret;
	}

	if (vrange_out[0] >= vrange_out[1]) {
		dev_err(&pdev->dev, "output-voltage-range is invalid: %d-%d\n",
			vrange_out[0], vrange_out[1]);
		return -EINVAL;
	}

	drvdata->vrange.ctrl.min_uV = vrange_ctrl[0];
	drvdata->vrange.ctrl.max_uV = vrange_ctrl[1];
	drvdata->vrange.out.min_uV = vrange_out[0];
	drvdata->vrange.out.max_uV = vrange_out[1];

	return 0;
}

static int vctrl_cmp_ctrl_uV(const void *a, const void *b)
{
	const struct vctrl_voltage_table *at = a;
	const struct vctrl_voltage_table *bt = b;

	return at->ctrl - bt->ctrl;
}

static int vctrl_init_vtable(struct platform_device *pdev)
{
	struct vctrl_data *drvdata = platform_get_drvdata(pdev);
	struct regulator_desc *rdesc = &drvdata->desc;
	struct regulator *ctrl_supply = drvdata->ctrl_supply;
	struct vctrl_voltage_range *vrange_ctrl = &drvdata->vrange.ctrl;
	int n_voltages;
	int ctrl_uV;
	int i, idx_vt;

	n_voltages = regulator_count_voltages(ctrl_supply);
	rdesc->n_voltages = n_voltages;

	/* determine number of steps within the range of the vctrl regulator */
	for (i = 0; i < n_voltages; i++) {
		ctrl_uV = regulator_list_voltage(ctrl_supply, i);

		if (ctrl_uV < vrange_ctrl->min_uV ||
		    ctrl_uV > vrange_ctrl->max_uV) {
			rdesc->n_voltages--;
			continue;
		}
	}

	drvdata->vtable = devm_kzalloc(
		&pdev->dev,
		rdesc->n_voltages * sizeof(struct vctrl_voltage_table),
		GFP_KERNEL);
	if (drvdata->vtable == NULL)
		return -ENOMEM;

	/* create mapping control <=> output voltage */
	for (i = 0, idx_vt = 0; i < n_voltages; i++) {
		ctrl_uV = regulator_list_voltage(ctrl_supply, i);

		if (ctrl_uV < vrange_ctrl->min_uV ||
		    ctrl_uV > vrange_ctrl->max_uV)
			continue;

		drvdata->vtable[idx_vt].ctrl = ctrl_uV;
		drvdata->vtable[idx_vt].out =
			vctrl_calc_output_voltage(drvdata, ctrl_uV);
		idx_vt++;
	}

	/* we rely on the table to be ordered by ascending voltage */
	sort(drvdata->vtable, rdesc->n_voltages,
	     sizeof(struct vctrl_voltage_table), vctrl_cmp_ctrl_uV,
	     NULL);

	return 0;
}

static struct regulator_ops vctrl_ops_cont = {
	.get_voltage	  = vctrl_get_voltage,
	.set_voltage	  = vctrl_set_voltage,
};

static struct regulator_ops vctrl_ops_non_cont = {
	.set_voltage_sel = vctrl_set_voltage_sel,
	.get_voltage_sel = vctrl_get_voltage_sel,
	.list_voltage    = vctrl_list_voltage,
	.map_voltage     = regulator_map_voltage_iterate,
};

static struct regulator_desc vctrl_desc_cont = {
	.name		= "vctrl",
	.type		= REGULATOR_VOLTAGE,
	.owner		= THIS_MODULE,
	.continuous_voltage_range = true,
	.ops		= &vctrl_ops_cont,
};

static struct regulator_desc vctrl_desc_non_cont = {
	.name		= "vctrl",
	.type		= REGULATOR_VOLTAGE,
	.owner		= THIS_MODULE,
	.ops		= &vctrl_ops_non_cont,
};

static int vctrl_probe(struct platform_device *pdev)
{
	struct device_node *np = pdev->dev.of_node;
	struct vctrl_data *drvdata;
	const struct regulator_init_data *init_data;
	struct regulator_desc *rdesc;
	struct regulator_config cfg = { };
	struct vctrl_voltage_range *vrange_ctrl;
	int ctrl_uV;
	int ret;

	drvdata = devm_kzalloc(&pdev->dev, sizeof(struct vctrl_data),
			       GFP_KERNEL);
	if (drvdata == NULL)
		return -ENOMEM;

	platform_set_drvdata(pdev, drvdata);

	drvdata->ctrl_supply = devm_regulator_get(&pdev->dev, "ctrl");
	if (IS_ERR(drvdata->ctrl_supply))
		return -EINVAL;

	ret = vctrl_parse_dt(pdev, drvdata);
	if (ret)
		return ret;

	vrange_ctrl = &drvdata->vrange.ctrl;
	rdesc = &drvdata->desc;

	/* determine if the voltage range of the control supply is continuous */
	if ((regulator_count_voltages(drvdata->ctrl_supply) == 1) &&
	    regulator_is_supported_voltage(drvdata->ctrl_supply,
					   vrange_ctrl->min_uV,
					   vrange_ctrl->min_uV) &&
	    regulator_is_supported_voltage(drvdata->ctrl_supply,
					   vrange_ctrl->max_uV,
					   vrange_ctrl->max_uV))
		memcpy(rdesc, &vctrl_desc_cont, sizeof(drvdata->desc));
	else
		memcpy(rdesc, &vctrl_desc_non_cont, sizeof(drvdata->desc));

	init_data = of_get_regulator_init_data(&pdev->dev, np, rdesc);
	if (!init_data)
		return -ENOMEM;

	cfg.of_node = np;
	cfg.dev = &pdev->dev;
	cfg.driver_data = drvdata;
	cfg.init_data = init_data;

	if (!rdesc->continuous_voltage_range) {
		ret = vctrl_init_vtable(pdev);
		if (ret)
			return ret;

		ctrl_uV = regulator_get_voltage(drvdata->ctrl_supply);
		if (ctrl_uV < 0) {
			dev_err(&pdev->dev, "failed to get control voltage\n");
			return ctrl_uV;
		}

		/* determine current voltage selector from control voltage */
		if (ctrl_uV < vrange_ctrl->min_uV) {
			drvdata->sel = 0;
		} else if (ctrl_uV > vrange_ctrl->max_uV) {
			drvdata->sel = rdesc->n_voltages - 1;
		} else {
			int i;

			for (i = 0; i < rdesc->n_voltages; i++) {
				if (ctrl_uV == drvdata->vtable[i].ctrl) {
					drvdata->sel = i;
					break;
				}
			}
		}
	}

	drvdata->rdev = devm_regulator_register(&pdev->dev, &drvdata->desc,
						&cfg);
	if (IS_ERR(drvdata->rdev)) {
		ret = PTR_ERR(drvdata->rdev);
		dev_err(&pdev->dev, "Failed to register regulator: %d\n", ret);
		return ret;
	}

	return 0;
}

static const struct of_device_id vctrl_of_match[] = {
	{ .compatible = "vctrl-regulator", },
	{},
};
MODULE_DEVICE_TABLE(of, vctrl_of_match);

static struct platform_driver vctrl_driver = {
	.probe		= vctrl_probe,
	.driver		= {
		.name		= "vctrl-regulator",
		.of_match_table = of_match_ptr(vctrl_of_match),
	},
};

module_platform_driver(vctrl_driver);

MODULE_DESCRIPTION("Voltage Controlled Regulator Driver");
MODULE_AUTHOR("Matthias Kaehlcke <mka@chromium.org>");
MODULE_LICENSE("GPL");
