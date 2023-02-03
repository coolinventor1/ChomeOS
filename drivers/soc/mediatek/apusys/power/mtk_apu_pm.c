// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#include <linux/arm-smccc.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/mfd/syscon.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_clk.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/pm_domain.h>
#include <linux/regmap.h>
#include <linux/regulator/consumer.h>
#include <linux/soc/mediatek/mtk_sip_svc.h>
#include <linux/soc/mediatek/mtk_apu_secure.h>

#define ERIC_DEBUG	(0)

#define APU_PD_DEFAULT_SLV		BIT(4)
#define APU_PD_CAPS(_pd, _x)		((_pd)->data->caps & (_x))

/* apu_mbox spare register: mbox 4, spare 0..17 */
#define REG_MBOX_SPARE(mbox, reg)	\
	(((0x100 * (mbox))) + ((reg) * 0x4))

#define MTK_SIP_APUPWR_BUS_PROT_CG_ON		0x02U
#define MTK_SIP_APUPWR_BULK_PLL			0x03U
#define MTK_SIP_APUPWR_ACC_INIT_ALL		0x04U
#define MTK_SIP_APUPWR_ACC_TOP			0x05U

struct apu_top_domain {
	u32 spm_ext_buck_iso;
	u32 spm_ext_buck_iso_mask;
	u32 spm_cross_wake_m01;
	u32 wake_apu;
	u32 spm_other_pwr;
	u32 pwr_status;
	u32 conn_clr;
	u32 conn1_clr;
	u32 vcore_clr;
	u32 rpc_top_con;
	u32 rpc_top_con_init_mask;
	u32 rpc_top_sel;
	u32 rpc_top_intf_pwr_rdy;
	u32 pwr_rdy;
	u32 si11_ctrl_0;
	u32 si21_ctrl_0;
	u32 si22_ctrl_0;
	u32 si24_ctrl_0;
	const struct reg_sequence *rpc_sw_type;
	int num_rpc_sw;
};

static struct apu_top_domain mt8188_top_reg = {
	.si11_ctrl_0 = 0x48,
	.si21_ctrl_0 = 0x2C,
	.si22_ctrl_0 = 0x44,
	.si24_ctrl_0 = 0x1D0,
};

struct apusys {
	struct device *dev;
	struct regmap *scpsys;
	struct regmap *conn;
	struct regmap *conn1;
	struct regmap *vcore;
	struct regmap *rpc;
	struct regmap *fmem;
	void __iomem *apu_mbox;
	struct regulator *vsram_supply;
	const struct apu_pm_data *data;
	struct genpd_onecell_data pd_data;
	struct generic_pm_domain *domains[];
};

struct apu_domain {
	struct generic_pm_domain genpd;
	const struct apu_domain_data *data;
	struct apusys *apusys;
	struct regulator *domain_supply;
	int num_clks;
	struct clk_bulk_data *clks;
	struct clk *clk_top_conn;
	struct clk *clk_top_ipu_if;
	struct clk *clk_off;
	struct clk *clk_on_def;
};

struct apu_domain_data {
	int domain_idx;
	char *name;
	struct apu_top_domain *topd;
	u8 caps;
};

struct apu_pm_data {
	const struct apu_domain_data *domains_data;
	int num_domains;
};

#define to_apu_domain(gpd) container_of(gpd, struct apu_domain, genpd)

static int apu_top_init_hw(struct apu_domain *pd)
{
	int ret = 0;
	/* TODO: Eric: How about a smc call such like APU_PWR_INIT */

	return ret;
}

static const struct apu_domain_data apu_domain_data_mt8188[] = {
	{
		.domain_idx = 0,
		.name       = "apu-top",
		.topd       = &mt8188_top_reg,
//		.caps       = ,
	}
};

static const struct apu_pm_data mt8188_apu_pm_data = {
	.domains_data = apu_domain_data_mt8188,
	.num_domains  = ARRAY_SIZE(apu_domain_data_mt8188),
};

static int apu_top_power_on(struct generic_pm_domain *genpd)
{
	struct apu_domain *pd = to_apu_domain(genpd);
	struct apusys *apusys = pd->apusys;
	int ret, tmp;
	struct arm_smccc_res res;

pr_info("[Eric][%s][%d] ++\n", __func__, __LINE__);


	if (apusys->vsram_supply) {
		ret = regulator_enable(apusys->vsram_supply);
		if (ret)
			return ret;
	}

	if (pd->domain_supply) {
		ret = regulator_enable(pd->domain_supply);
		if (ret)
			goto err_regulator;
	}

	arm_smccc_smc(MTK_SIP_APUSYS_CONTROL, MTK_SIP_APUPWR_TOP_ON,
		      0, 0, 0, 0, 0, 0, &res);
	if (res.a0) {
		dev_err(apusys->dev, "apu top on fail: %lu\n", res.a0);
		ret = res.a0;
		goto err_top_on;
	}

	if (APU_PD_CAPS(pd, APU_PD_DEFAULT_SLV)) {
		;
	}

pr_info("[Eric][%s][%d] --\n", __func__, __LINE__);
	return 0;

err_top_on:
	if (pd->domain_supply) {
		tmp = regulator_disable(pd->domain_supply);
		if (tmp)
			dev_err(apusys->dev, "disable domain_supply fail: %d\n",
				tmp);
	}

err_regulator:
	if (apusys->vsram_supply) {
		tmp = regulator_disable(apusys->vsram_supply);
		if (tmp)
			dev_err(apusys->dev, "disable vsram_supply fail: %d\n",
			tmp);
	}

pr_info("[Eric][%s][%d] --\n", __func__, __LINE__);
	return ret;
}

static int apu_top_power_off(struct generic_pm_domain *genpd)
{
	struct apu_domain *pd = to_apu_domain(genpd);
	struct apusys *apusys = pd->apusys;
	int ret, tmp;
	struct arm_smccc_res res;

pr_info("[Eric][%s][%d] ++\n", __func__, __LINE__);
	if (APU_PD_CAPS(pd, APU_PD_DEFAULT_SLV)) {
		;
	}

	arm_smccc_smc(MTK_SIP_APUSYS_CONTROL, MTK_SIP_APUPWR_TOP_OFF,
		      0, 0, 0, 0, 0, 0, &res);
	if (res.a0) {
		dev_err(apusys->dev, "apu top off fail: %lu\n", res.a0);
		return res.a0;
	}

	if (apusys->vsram_supply) {
		tmp = regulator_disable(apusys->vsram_supply);
		if (tmp)
			ret = tmp;
	}

	if (pd->domain_supply) {
		tmp = regulator_disable(pd->domain_supply);
		if (tmp)
			ret = tmp;
	}

pr_info("[Eric][%s][%d] --\n", __func__, __LINE__);
	return ret;
}

static struct generic_pm_domain *apu_add_one_domain(struct apusys *apusys,
						    struct device_node *node)
{
	const struct apu_domain_data *domain_data;
	struct apu_domain *pd;
	int ret;
	u32 id;

	ret = of_property_read_u32(node, "reg", &id);
	if (ret) {
		dev_dbg(apusys->dev, "%pOF: invalid reg: %d\n", node, ret);
		return ERR_PTR(ret);
	}

	if (id >= apusys->data->num_domains) {
		dev_dbg(apusys->dev, "%pOF: invalid id %d\n", node, id);
		return ERR_PTR(-EINVAL);
	}

	domain_data = &apusys->data->domains_data[id];

	pd = devm_kzalloc(apusys->dev, sizeof(*pd), GFP_KERNEL);
	if (!pd)
		return ERR_PTR(-ENOMEM);

	pd->data   = domain_data;
	pd->apusys = apusys;

	pd->domain_supply = devm_regulator_get_optional(apusys->dev, "domain");
	if (IS_ERR(pd->domain_supply)) {
		ret = PTR_ERR(pd->domain_supply);
		if (ret != -EPROBE_DEFER) {
			dev_dbg(apusys->dev, "domain_supply fail, ret=%d", ret);
			apusys->vsram_supply = NULL;
		}
		return ERR_PTR(ret);
	}

	if (apusys->domains[id]) {
		ret = -EEXIST;
		dev_err(apusys->dev, "domain id %d already exists\n", id);
		goto err_put_clocks;
	}

	/* set rpc hw init status */
	ret = apu_top_init_hw(pd);
	if (ret) {
		dev_err(apusys->dev, "top init fail ret = %d\n", ret);
		goto err_put_clocks;
	}

	if (!pd->data->name)
		pd->genpd.name = node->name;
	else
		pd->genpd.name = pd->data->name;
	pd->genpd.power_off = apu_top_power_off;
	pd->genpd.power_on = apu_top_power_on;

	ret = pm_genpd_init(&pd->genpd, NULL, true);
	if (ret) {
		dev_err(apusys->dev, "init power domain fail\n");
		goto err_put_clocks;
	}

	apusys->domains[id] = &pd->genpd;

	return apusys->pd_data.domains[id];

err_put_clocks:
	return ERR_PTR(ret);
}

static void apu_remove_one_domain(struct apu_domain *pd)
{
	int ret;

	/*
	 * We're in the error cleanup already, so we only complain,
	 * but won't emit another error on top of the original one.
	 */
	ret = pm_genpd_remove(&pd->genpd);
	if (ret)
		dev_dbg(pd->apusys->dev,
			"Remove domain '%s' : %d - state may be inconsistent\n",
			pd->genpd.name, ret);
}

static void apu_domain_cleanup(struct apusys *apusys)
{
	struct generic_pm_domain *genpd;
	struct apu_domain *pd;
	int i;

	for (i = apusys->pd_data.num_domains - 1; i >= 0; i--) {
		genpd = apusys->pd_data.domains[i];
		if (genpd) {
			pd = to_apu_domain(genpd);
			apu_remove_one_domain(pd);
		}
	}
}

static const struct of_device_id apu_pm_of_match[] = {
	{
		.compatible = "mediatek,mt8188-apu-pm",
		.data = &mt8188_apu_pm_data,
	},
	{}
};

static int apu_pm_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct device_node *np = dev->of_node;
	const struct apu_pm_data *data;
	struct device_node *node;
	struct apusys *apusys;
	int ret;

pr_info("[Eric][%s][%d] ++\n", __func__, __LINE__);

	data = of_device_get_match_data(&pdev->dev);
	if (!data) {
		dev_dbg(dev, "no power domain data\n");
pr_info("[Eric][%s][%d] --\n", __func__, __LINE__);
		return -EINVAL;
	}

	apusys = devm_kzalloc(dev,
			      struct_size(apusys, domains, data->num_domains),
			      GFP_KERNEL);
	if (!apusys) {
pr_info("[Eric][%s][%d] --\n", __func__, __LINE__);
		return -ENOMEM;
	}

	platform_set_drvdata(pdev, apusys);
	apusys->dev = dev;
	apusys->data = data;
	apusys->pd_data.domains = apusys->domains;
	apusys->pd_data.num_domains = data->num_domains;

	apusys->vsram_supply = devm_regulator_get_optional(dev, "vsram");
	if (IS_ERR(apusys->vsram_supply)) {
		ret = PTR_ERR(apusys->vsram_supply);
		if (ret != -EPROBE_DEFER) {
			dev_err(dev, "vsram_supply fail, ret=%d", ret);
			apusys->vsram_supply = NULL;
		}
pr_info("[Eric][%s][%d] --\n", __func__, __LINE__);
		return ret;
	}

	/* rpc */
	apusys->rpc = syscon_node_to_regmap(np);
	if (IS_ERR(apusys->rpc)) {
		dev_err(dev, "Unable to get rpc\n");
pr_info("[Eric][%s][%d] --\n", __func__, __LINE__);
		return PTR_ERR(apusys->rpc);
	}

	for_each_available_child_of_node(np, node) {
		struct generic_pm_domain *domain;

		domain = apu_add_one_domain(apusys, node);
		if (IS_ERR(domain)) {
			ret = PTR_ERR(domain);
			of_node_put(node);
pr_info("[Eric][%s][%d] --\n", __func__, __LINE__);
			goto err_cleanup_domains;
		}
	}

	ret = of_genpd_add_provider_onecell(np, &apusys->pd_data);
	if (ret) {
		dev_dbg(dev, "failed to add provider: %d\n", ret);
pr_info("[Eric][%s][%d] --\n", __func__, __LINE__);
		goto err_cleanup_domains;
	}

pr_info("[Eric][%s][%d] --\n", __func__, __LINE__);
	return 0;

err_cleanup_domains:
	apu_domain_cleanup(apusys);
	return ret;
}

static int apu_pm_remove(struct platform_device *pdev)
{
	struct apusys *apusys = platform_get_drvdata(pdev);

	of_genpd_del_provider(pdev->dev.of_node);
	apu_domain_cleanup(apusys);

	return 0;
}

static struct platform_driver apu_pm_driver = {
	.probe = apu_pm_probe,
	.remove = apu_pm_remove,
	.driver = {
		.name = "mtk-apu-pm",
		.suppress_bind_attrs = true,
		.of_match_table = apu_pm_of_match,
	},
};
module_platform_driver(apu_pm_driver);
MODULE_DESCRIPTION("APU Power Domain Driver");
MODULE_LICENSE("GPL v2");