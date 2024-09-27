// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2024 MediaTek Inc.
 */

#include <linux/arm-smccc.h>
#include <linux/kernel.h>
#include <linux/dev_printk.h>
#include <linux/err.h>
#include <linux/firmware/mediatek/mtk-apu.h>
#include <linux/firmware.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/mailbox/mtk-apu-mailbox.h>
#include <linux/of_address.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/soc/mediatek/mtk_apu_pwr.h>
#include <soc/mediatek/mtk_sip_svc.h>
#include "../mtk_apu_pwr_ipi.h"
#include "../mtk_apu_top.h"

/* RPC offset define */
#define MTK_APU_RPC_STATUS_1		(0x0034)
#define MTK_APU_RPC_INTF_PWR_RDY	(0x0044)
#define MTK_APU_RPC_PWR_ACK		(0x0048)

/* vcore offset define */
#define MTK_APU_VCORE_CG_CLR		(0x0008)

/* rcx offset define */
#define MTK_APU_RCX_CG_CLR		(0x0008)

enum apupw_reg {
	RCX,
	VCORE,
	RPC,
	APUPW_MAX_REGS,
};

struct ptimg_hdr_t {
	unsigned int magic;	/* magic number*/
	unsigned int hdr_size;	/* header size */
	unsigned int img_size;	/* img size */
	unsigned int align;	/* alignment */
	unsigned int id;	/* image id */
	unsigned int addr;	/* memory addr */
};

struct apusys_secure_info_t {
	unsigned int total_sz;
	unsigned int up_code_buf_ofs;
	unsigned int up_code_buf_sz;

	unsigned int up_fw_ofs;
	unsigned int up_fw_sz;
	unsigned int up_xfile_ofs;
	unsigned int up_xfile_sz;
	unsigned int mdla_fw_boot_ofs;
	unsigned int mdla_fw_boot_sz;
	unsigned int mdla_fw_main_ofs;
	unsigned int mdla_fw_main_sz;
	unsigned int mdla_xfile_ofs;
	unsigned int mdla_xfile_sz;
	unsigned int mvpu_fw_ofs;
	unsigned int mvpu_fw_sz;
	unsigned int mvpu_xfile_ofs;
	unsigned int mvpu_xfile_sz;
	unsigned int mvpu_sec_fw_ofs;
	unsigned int mvpu_sec_fw_sz;
	unsigned int mvpu_sec_xfile_ofs;
	unsigned int mvpu_sec_xfile_sz;

	unsigned int up_coredump_ofs;
	unsigned int up_coredump_sz;
	unsigned int mdla_coredump_ofs;
	unsigned int mdla_coredump_sz;
	unsigned int mvpu_coredump_ofs;
	unsigned int mvpu_coredump_sz;
	unsigned int mvpu_sec_coredump_ofs;
	unsigned int mvpu_sec_coredump_sz;

	unsigned int ce_bin_ofs;
	unsigned int ce_bin_sz;
};

#define PT_MAGIC	(0x58901690)

enum PT_ID_APUSYS {
	PT_ID_APUSYS_FW,
	PT_ID_APUSYS_XFILE,
	PT_ID_MDLA_FW_BOOT,
	PT_ID_MDLA_FW_MAIN,
	PT_ID_MDLA_XFILE,
	PT_ID_MVPU_FW,
	PT_ID_MVPU_XFILE,
	PT_ID_MVPU_SEC_FW,
	PT_ID_MVPU_SEC_XFILE,
	PT_ID_CE_BIN,
	PT_ID_CE_BIN_DUMMY
};

struct mtk_apu_power {
	void __iomem *regs[APUPW_MAX_REGS];
	struct regmap_field *apu_smmu_sema_regmap_field;
};

static const char *reg_name[APUPW_MAX_REGS] = {
	"RCX", "VCORE", "RPC"
};

static const struct reg_field mtk_apu_smmu_sema_reg_field = {
	.reg = 0xA0,
	.lsb = 0,
	.msb = 31,
};

static struct regmap *get_mbox_regmap(struct device_node *node)
{
	struct device_node *mbox_node;
	struct platform_device *mbox_pdev;
	struct regmap *regmap = NULL;

	mbox_node = of_parse_phandle(node, "mbox-spare-reg", 0);
	if (!mbox_node)
		return ERR_PTR(-ENODEV);

	mbox_pdev = of_find_device_by_node(mbox_node);
	if (!mbox_pdev) {
		regmap = ERR_PTR(-EPROBE_DEFER);
		goto out_put_node;
	}

	regmap = dev_get_regmap(&mbox_pdev->dev, NULL);
	if (!regmap)
		regmap = ERR_PTR(-EINVAL);

	platform_device_put(mbox_pdev);

out_put_node:
	of_node_put(mbox_node);
	return regmap;
}

static int init_reg_base(struct platform_device *pdev, struct mtk_apu_power *apupw)
{
	for (unsigned int idx = 0; idx < ARRAY_SIZE(reg_name); idx++) {
		apupw->regs[idx] = devm_platform_ioremap_resource_byname(pdev, reg_name[idx]);
		if (IS_ERR(apupw->regs[idx]))
			return dev_err_probe(&pdev->dev, PTR_ERR(apupw->regs[idx]),
					     "%s remap base fail\n", reg_name[idx]);
	}

	return 0;
}

static uint32_t apusys_pwr_smc_call(struct device *dev, uint32_t smc_id, uint32_t a2)
{
	struct arm_smccc_res res;

	dev_dbg(dev, "%s: smc call %d\n", __func__, smc_id);

	arm_smccc_smc(MTK_SIP_APUSYS_CONTROL, smc_id, a2, 0, 0, 0, 0, 0, &res);
	if (((long) res.a0) < 0)
		dev_err(dev, "%s: smc call %d return error(%lu)\n", __func__, smc_id, res.a0);

	return res.a0;
}


static int get_reserved_mem(struct device *dev, void **resv_mem_va)
{
	struct device_node *data_np;
	struct resource r;
	int ret;

	data_np = of_parse_phandle(dev->of_node, "memory-region", 0);
	if (!data_np) {
		dev_err(dev, "No reserved memory region found.\n");
		return -EINVAL;
	}

	ret = of_address_to_resource(data_np, 0, &r);
	if (ret) {
		dev_err(dev, "failed to parse reserved memory: %d\n", ret);
		of_node_put(data_np);
		return ret;
	}
	of_node_put(data_np);

	*resv_mem_va = devm_ioremap(dev, r.start, resource_size(&r));

	return 0;
}

static int parse_ce_bin(struct device *dev, const struct firmware *fw, void *resv_mem_va)
{
	struct apusys_secure_info_t *sec_info_ptr = NULL;
	const struct ptimg_hdr_t *hdr;
	const void *img;
	void *resv_ce_va;
	int ret = -1;

	hdr = (const struct ptimg_hdr_t *)(fw->data + 0x200);
	dev_info(dev, "%s: hdr->magic is 0x%x\n", __func__, hdr->magic);

	sec_info_ptr = resv_mem_va + 0x100000;
	sec_info_ptr->ce_bin_ofs = 0x100000 + roundup(sizeof(*sec_info_ptr), 16);
	resv_ce_va = resv_mem_va + sec_info_ptr->ce_bin_ofs;

	while (hdr->magic == PT_MAGIC && ret) {
		img = ((const void *) hdr) + hdr->hdr_size;
		dev_info(dev, "Rhdr->hdr_size= 0x%x\n", hdr->hdr_size);
		dev_info(dev, "img address is %p\n", img);

		switch (hdr->id) {
		case PT_ID_CE_BIN:
			dev_info(dev, "PT_ID_CE_BIN\n");
			sec_info_ptr->ce_bin_sz = hdr->hdr_size + hdr->img_size;
			memcpy_toio(resv_ce_va, img, sec_info_ptr->ce_bin_sz);
			dev_info(dev, "ce_bin_sz = 0x%x\n", sec_info_ptr->ce_bin_sz);
			ret = 0;
			break;
		default:
			break;
		}

		dev_info(dev, "hdr->img_size = 0x%x, roundup(hdr->img_size, hdr->align) = 0x%x\n",
			hdr->img_size, roundup(hdr->img_size, hdr->align));
		img += roundup(hdr->img_size, hdr->align);
		hdr = (const struct ptimg_hdr_t *)img;
	}

	return 0;
}

static int load_ce_bin(struct device *dev, char *fw_path)
{
	const struct firmware *fw;
	int ret;
	void *resv_mem_va;

	ret = request_firmware(&fw, fw_path, dev);
	if (ret < 0) {
		dev_err(dev, "failed to load firmware '%s': %d\n", fw_path, ret);
		return ret;
	}

	ret = get_reserved_mem(dev, &resv_mem_va);
	if (ret)
		goto out_release_fw;

	ret = parse_ce_bin(dev, fw, resv_mem_va);
	if (ret)
		goto out_unmap_mem;

	ret = apusys_pwr_smc_call(dev, MTK_APUSYS_KERNEL_OP_APUSYS_SETUP_CE_BIN, 0);
	if (ret)
		dev_err(dev, "%s: load ce bin failed, ret = %d\n", __func__, ret);

out_unmap_mem:
	devm_iounmap(dev, resv_mem_va);

out_release_fw:
	release_firmware(fw);

	return ret;
}

static int __apu_wake_rpc_rcx(struct device *dev, struct mtk_apu_power *apupw)
{
	int ret = 0, val = 0;

	dev_dbg(dev, "%s before wakeup RCX MTK_APU_RPC_INTF_PWR_RDY = 0x%x\n", __func__,
		readl(apupw->regs[RPC] + MTK_APU_RPC_INTF_PWR_RDY));

	/* Used RV SMC call to wake up RPC */
	apusys_pwr_smc_call(dev, MTK_APUSYS_KERNEL_OP_APUSYS_PWR_TOP_ON, 0);

	ret = readl_relaxed_poll_timeout_atomic((apupw->regs[RPC] + MTK_APU_RPC_INTF_PWR_RDY),
			val, (val & 0x1UL), 50, 10000);

	if (ret) {
		dev_err(dev, "%s polling RPC RDY timeout, ret %d\n", __func__, ret);
		dev_err(dev, "%s RCX MTK_APU_RPC_PWR_ACK = 0x%x\n", __func__,
			readl(apupw->regs[RPC] + MTK_APU_RPC_PWR_ACK));
		goto out;
	}

	dev_dbg(dev, "%s after wakeup RCX MTK_APU_RPC_INTF_PWR_RDY = 0x%x\n", __func__,
		readl(apupw->regs[RPC] + MTK_APU_RPC_INTF_PWR_RDY));

	ret |= readl_relaxed_poll_timeout_atomic((apupw->regs[RPC] + MTK_APU_RPC_STATUS_1),
			val, (val & (0x1 << 13)), 50, 10000);

	if (ret) {
		dev_err(dev, "%s polling ARE FSM timeout, ret %d\n", __func__, ret);
		dev_err(dev, "%s RCX MTK_APU_RPC_PWR_ACK 0x%x\n", __func__,
			 readl(apupw->regs[RPC] + MTK_APU_RPC_PWR_ACK));
		goto out;
	}

	/* clear vcore/rcx cgs */
	writel(0xFFFFFFFF, apupw->regs[VCORE] + MTK_APU_VCORE_CG_CLR);
	writel(0xFFFFFFFF, apupw->regs[RCX] + MTK_APU_RCX_CG_CLR);

out:
	return ret;
}

static int mt8196_apu_top_on(struct device *dev, struct mtk_apu_power *apupw)
{
	int ret = 0;

	ret = __apu_wake_rpc_rcx(dev, apupw);
	if (ret) {
		dev_err(dev, "%s fail to wakeup RPC, ret %d\n", __func__, ret);
		return ret;
	}

	dev_dbg(dev, "%s RCX before Spare RG = 0x%x\n", __func__, readl(apupw->regs[RCX] + 0x110));

	writel(0x12345678, apupw->regs[RCX] + 0x110);

	dev_dbg(dev, "%s RCX after Spare RG = 0x%x\n", __func__, readl(apupw->regs[RCX] + 0x110));

	return 0;
}

static int mt8196_apu_top_pb(struct platform_device *pdev)
{
	int ret = 0, val = 0;
	struct device *dev = &pdev->dev;
	struct regmap *regmap;
	struct mtk_apu_power *apupw;
	char *fw_path = "mediatek/mt8196/apusys.img";

	ret = load_ce_bin(dev, fw_path);
	if (ret)
		return ret;

	apupw = devm_kzalloc(dev, sizeof(*apupw), GFP_KERNEL);
	if (!apupw)
		return -ENOMEM;

	ret = init_reg_base(pdev, apupw);
	if (ret)
		return ret;

	regmap = get_mbox_regmap(dev->of_node);
	if (IS_ERR(regmap)) {
		ret = PTR_ERR(regmap);
		return dev_err_probe(dev, ret, "failed to get mailbox regmap: %d\n", ret);
	}

	apupw->apu_smmu_sema_regmap_field = devm_regmap_field_alloc(dev, regmap, mtk_apu_smmu_sema_reg_field);
	if (IS_ERR(apupw->apu_smmu_sema_regmap_field)) {
		ret = PTR_ERR(apupw->apu_smmu_sema_regmap_field);
		return dev_err_probe(dev, ret, "failed to allocate apu smmu sema regmap field: %d\n", ret);
	}

	ret = mt8196_apu_top_on(dev, apupw);
	if (ret)
		return dev_err_probe(dev, ret, "fail to power on APU\n");

	ret = readl_relaxed_poll_timeout_atomic((apupw->regs[RPC] + MTK_APU_RPC_INTF_PWR_RDY),
			val, (val & 0x1UL), 50, 10000);
	if (ret)
		return dev_err_probe(dev, ret, "fail to wait for RPC ready\n");

	/* release hw sema before smmu driver init */
	dev_dbg(dev, "%s release hw sema before smmu driver init\n", __func__);
	ret = regmap_field_write(apupw->apu_smmu_sema_regmap_field, 0x2);
	if (ret)
		return dev_err_probe(dev, ret, "failed to release hw sema (%d)\n", ret);

	dev_set_drvdata(dev, apupw);

	return ret;
}

static int mt8196_get_rpc_status(struct platform_device *pdev)
{
	struct mtk_apu_power *apupw = dev_get_drvdata(&pdev->dev);

	return readl(apupw->regs[RPC] + MTK_APU_RPC_STATUS_1);
}

static int mt8196_get_rpc_pwr_status(struct platform_device *pdev)
{
	struct mtk_apu_power *apupw = dev_get_drvdata(&pdev->dev);

	return readl(apupw->regs[RPC] + MTK_APU_RPC_INTF_PWR_RDY);
}

const struct apupwr_plat_data mt8196_plat_data = {
	.probe = mt8196_apu_top_pb,
	.get_rpc_status = mt8196_get_rpc_status,
	.get_rpc_pwr_status = mt8196_get_rpc_pwr_status,
};
