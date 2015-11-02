/*
 * Copyright (c) 2015, NVIDIA CORPORATION. All rights reserved.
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
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include <core/device.h>
#include <subdev/clk.h>
#include <subdev/timer.h>
#include <subdev/volt.h>

static int tegra_gpu_devfreq_target(struct device *dev, unsigned long *_freq,
			      u32 flags)
{
	return 0;
}

static int tegra_gpu_devfreq_get_dev_status(struct device *dev,
				      struct devfreq_dev_status *stat)
{
	return 0;
}

static int tegra_devfreq_get_target_freq(struct devfreq *df,
					unsigned long *freq)
{
	struct devfreq_dev_profile *profile = df->profile;
	struct tegra_devfreq *td = container_of(profile, struct tegra_devfreq,
			profile);
	struct nvkm_clk *clk = container_of(td, struct nvkm_clk, devfreq);

	if (clk->pstate < 0)
		*freq = clk->devfreq.freq_table[0];
	else
		/* Just returne the current frequency */
		*freq = clk->devfreq.freq_table[clk->pstate];

	return 0;
}

static int tegra_devfreq_handler(struct devfreq *devfreq,
				unsigned int event, void *data)
{
	int ret = 0;

	switch (event) {
	case DEVFREQ_GOV_START:
		mutex_lock(&devfreq->lock);
		ret = update_devfreq(devfreq);
		mutex_unlock(&devfreq->lock);
		devfreq_monitor_start(devfreq);
		break;

	case DEVFREQ_GOV_STOP:
		devfreq_monitor_stop(devfreq);
		break;

	case DEVFREQ_GOV_INTERVAL:
		devfreq_interval_update(devfreq, (unsigned int *)data);
		break;

	case DEVFREQ_GOV_SUSPEND:
		devfreq_monitor_suspend(devfreq);
		break;

	case DEVFREQ_GOV_RESUME:
		devfreq_monitor_resume(devfreq);
		break;

	default:
		break;
	}

	return ret;
}

static struct devfreq_governor tegra_gpu_devfreq_governor = {
	.name = "tegra-gpu",
	.get_target_freq = tegra_devfreq_get_target_freq,
	.event_handler = tegra_devfreq_handler,
};

int tegra_devfreq_ctor(struct nvkm_clk *clk, struct nvkm_pstate *pstates,
		int num_pstates)
{
	struct platform_device *pdev = nv_device(clk)->platformdev;
	struct device *dev;
	int i, ret;

	if (IS_ERR_OR_NULL(pdev))
		return -EINVAL;

	clk->devfreq.freq_table =
		kzalloc(sizeof(*clk->devfreq.freq_table) * num_pstates,
				GFP_KERNEL);
	if (!clk->devfreq.freq_table)
		return -ENOMEM;

	for (i = 0; i < num_pstates; i++)
		clk->devfreq.freq_table[i] =
			pstates[i].base.domain[nv_clk_src_gpc];

	clk->devfreq.profile.initial_freq = clk->devfreq.freq_table[0];
	clk->devfreq.profile.max_state = num_pstates;
	clk->devfreq.profile.polling_ms = 100;
	clk->devfreq.profile.target = tegra_gpu_devfreq_target;
	clk->devfreq.profile.get_dev_status =
		tegra_gpu_devfreq_get_dev_status;
	clk->devfreq.profile.freq_table =
		clk->devfreq.freq_table;

	ret = devfreq_add_governor(&tegra_gpu_devfreq_governor);
	if (ret) {
		nv_error(clk, "failed to add governor");
		return -EINVAL;
	}

	dev = &pdev->dev;
	clk->devfreq.devfreq = devfreq_add_device(dev, &clk->devfreq.profile,
			"tegra-gpu", NULL);
	if (IS_ERR(clk->devfreq.devfreq)) {
		nv_error(clk, "failed to add device");
		return -EINVAL;
	}

	return 0;
}

void tegra_devfreq_dtor(struct nvkm_clk *clk)
{
	int ret;

	devfreq_remove_device(clk->devfreq.devfreq);

	ret = devfreq_remove_governor(&tegra_gpu_devfreq_governor);
	if (ret)
		nv_error(clk, "failed to remove governor\n");

	kfree(clk->devfreq.freq_table);

	return;
}
