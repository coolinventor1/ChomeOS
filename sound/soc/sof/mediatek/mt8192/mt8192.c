// SPDX-License-Identifier: (GPL-2.0-only OR BSD-3-Clause)
//
// Copyright(c) 2021 Mediatek Inc. All rights reserved.
//
// Authors: Allen-KH Cheng <allen-kh.cheng@mediatek.com>
//

/*
 * SOF Hardware interface for MTK 8195 audio DSP IP
 */

#include <linux/firmware.h>
#include <linux/of_platform.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/pm_domain.h>
#include <linux/delay.h>
#include <linux/module.h>
#include <sound/sof.h>
#include <sound/sof/xtensa.h>
#include "../adsp_helper.h"
#include "mt8192-ipc.h"
#include "mt8192.h"
#include "mt8192-clk.h"
#include "../../ops.h"
#include "../../sof-audio.h"


static struct adsp_chip_info *adsp_info;

static struct snd_soc_acpi_mach sof_mt8192_mach = {
	.id = "819201",
	.drv_name = "mt8192-sof-sound",
	.sof_tplg_filename = "sof-mt8192-nocodec.tplg",
};

static void *get_adsp_chip_data(void)
{
	return (void *)adsp_info;
}

void __iomem *get_adsp_reg_base(void)
{
	struct adsp_chip_info *adsp;

	adsp = get_adsp_chip_data();
	if (!adsp)
		return NULL;

	return adsp->va_cfgreg;
}
EXPORT_SYMBOL(get_adsp_reg_base);

void __iomem *get_mbox_reg_base(u32 id)
{
	struct adsp_chip_info *adsp;

	adsp = get_adsp_chip_data();
	if (!adsp)
		return NULL;

	if (id >= DSP_MBOX_NUM)
		return NULL;

	return adsp->va_mboxreg[id];
}
EXPORT_SYMBOL(get_mbox_reg_base);


static int mt8192_get_mailbox_offset(struct snd_sof_dev *sdev)
{
	return MBOX_OFFSET;
}

static int mt8192_get_window_offset(struct snd_sof_dev *sdev, u32 id)
{
	return MBOX_OFFSET;
}

static int mt8192_send_msg(struct snd_sof_dev *sdev, struct snd_sof_ipc_msg *msg)
{

	sof_mailbox_write(sdev, sdev->host_box.offset, msg->msg_data,
			  msg->msg_size);

	adsp_ipi_send(sdev, ADSP_IPI_MBOX_REQ, ADSP_IPI_OP_REQ);

	return 0;
}

int platform_parse_resource(struct platform_device *pdev, void *data)
{
	int ret = 0;
	struct resource *res;
	struct resource resource;
	struct device_node *mem_region;
	struct device *dev = &pdev->dev;
	struct adsp_chip_info *adsp = data;
	int i = 0;

	res = &resource;
	//memory-region = <&adsp_mem_reserved>;
	mem_region = of_parse_phandle(dev->of_node, "memory-region", 0);
	if (!mem_region) {
		dev_info(dev, "no 'memory-region' phandle\n");
		return -ENODEV;
	}

	ret = of_address_to_resource(mem_region, 0, res);
	if (ret) {
		dev_info(dev, "of_address_to_resource failed\n");
		return ret;
	}

	adsp->pa_dram = (phys_addr_t)res->start;
	adsp->dramsize = (u32)resource_size(res);

	if (((u32)adsp->pa_dram) & 0x1000) {
		dev_info(dev, "adsp memory(0x%x) is not 4K-aligned\n",
			(u32)adsp->pa_dram);
		return -EINVAL;
	}

	if (adsp->dramsize < TOTAL_SIZE_SHARED_DRAM_FROM_TAIL) {
		dev_info(dev, "adsp memroy(0x%x) is not enough for share\n",
			(u32)adsp->dramsize);
		return -EINVAL;
	}

	pr_info("[ADSP] dma reserve memory pa: %pa, size: 0x%x\n",
		&adsp->pa_dram,
		adsp->dramsize);

	/* Parse CFG base */
	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res) {
		dev_info(dev, "no ADSP-CFG register resource\n");
		return -ENXIO;
	}

	/* remap for DSP register accessing */
	adsp->va_cfgreg = devm_ioremap_resource(dev, res);
	if (IS_ERR(adsp->va_cfgreg))
		return PTR_ERR(adsp->va_cfgreg);

	adsp->pa_cfgreg = (phys_addr_t)res->start;
	adsp->cfgregsize = (u32)resource_size(res);

	pr_info("[ADSP] cfg base address reg-pa: %pa, reg-va: %px \n",
		&adsp->pa_cfgreg,
		adsp->va_cfgreg);


	/* Parse TSIP-L2TCM */
	res = platform_get_resource(pdev, IORESOURCE_MEM, 1);
	if (!res) {
		dev_info(dev, "no L2TCM resource\n");
		return -ENXIO;
	}

	adsp->pa_sram0 = (phys_addr_t)res->start;
	adsp->sram0size = (u32)resource_size(res);
	if (adsp->sram0size < TOTAL_SIZE_SHARED_SRAM_FROM_TAIL) {
		dev_info(dev, "adsp SRAM(0x%x) is not enough for share\n",
			(u32)adsp->sram0size);
		return -EINVAL;
	}

	pr_info("[ADSP] sram0 pa: %pa, size: 0x%x\n",
		 &adsp->pa_sram0, adsp->sram0size);

	/* Parse TSIP-L2TCM */
	res = platform_get_resource(pdev, IORESOURCE_MEM, 2);
	if (!res) {
		dev_info(dev, "no L2TCM resource\n");
		return -ENXIO;
	}

	adsp->pa_sram1 = (phys_addr_t)res->start;
	adsp->sram1size = (u32)resource_size(res);
	if (adsp->sram1size < TOTAL_SIZE_SHARED_SRAM_FROM_TAIL) {
		dev_info(dev, "adsp SRAM(0x%x) is not enough for share\n",
			(u32)adsp->sram1size);
		return -EINVAL;
	}

	pr_info("[ADSP] sram1 pa: %pa, size: 0x%x\n",
		 &adsp->pa_sram0, adsp->sram1size);

	/* Parse MBOX base */
	for (i = 0; i < DSP_MBOX_NUM; i++) {
		res = platform_get_resource(pdev, IORESOURCE_MEM, 3 + i);
		if (!res) {
			dev_err(dev, "no MBOX resource %d\n", i);
			return -ENXIO;
		}

		adsp->pa_mboxreg[i] = (phys_addr_t)res->start;
		adsp->mboxsize[i] = (u32)resource_size(res);
		pr_info("[ADSP] mbox[%d] pa: %pa, size: 0x%xn",
			i, &adsp->pa_mboxreg[i], (u32)adsp->mboxsize[i]);
	}

	res = platform_get_resource(pdev, IORESOURCE_MEM, 5);
	adsp->pa_dtcm_c0 = devm_ioremap_resource(dev, res);
	res = platform_get_resource(pdev, IORESOURCE_MEM, 6);
	adsp->pa_itcm_c0 = devm_ioremap_resource(dev, res);

	return ret;
}


/*  Init the basic DSP DRAM address */
static int adsp_memory_remap_init(struct device *dev, void * data)
{
	int err = 0;
	void __iomem *vaddr_emi_map, *vaddr_sram_con;
	struct adsp_chip_info *adsp;
	int offset;

	adsp = get_adsp_chip_data();
	pr_info("adsp_memory_remap_init: 0x%llx\n",adsp->pa_dram);

	if (!adsp) {
		err = -EBUSY;
		goto TAIL;
	}

	vaddr_sram_con = ioremap(ADSP_SRAM_POOL_CON_ADDR, 4);
	vaddr_emi_map = ioremap(DSP_EMI_MAP_ADDR, 4);
	pr_info("vaddr_sram_con %px, vaddr_emi_map : %px\n", vaddr_sram_con, vaddr_emi_map);

	if (!vaddr_sram_con || !vaddr_emi_map) {
		err = -ENOMEM;
		goto TAIL;
	}

	writel(readl(vaddr_sram_con) & ~DSP_SRAM_POOL_PD_MASK, vaddr_sram_con);
	offset = adsp->pa_dram - DRAM_PHYS_BASE_FROM_DSP_VIEW;
	offset >>= 12;
	pr_info("adsp->pa_dram %llx, offset 0x%x\n", adsp->pa_dram, offset);
	WARN_ON(offset < 0);
	writel(offset, vaddr_emi_map);

	iounmap(vaddr_sram_con);
	iounmap(vaddr_emi_map);
TAIL:
	return err;
}

int adsp_shared_base_ioremap(struct platform_device *pdev, void *data)
{
	int ret = 0;
	u32 shared_size;
	struct device *dev = &pdev->dev;
	struct adsp_chip_info *adsp = data;

	/* remap shared-dram base to be non-cachable */
	shared_size = TOTAL_SIZE_SHARED_DRAM_FROM_TAIL;

	adsp->pa_shared_dram = adsp->pa_dram + adsp->dramsize - shared_size;
	if (adsp->va_dram) {
		adsp->shared_dram = adsp->va_dram + DSP_DRAM_SIZE -shared_size;

	} else {
		adsp->shared_dram = devm_ioremap(dev, adsp->pa_shared_dram, shared_size);
		if (!adsp->shared_dram) {
			dev_info(dev, "ioremap failed at line %d\n", __LINE__);
			ret = -ENOMEM;
			goto tail;
		}
	}
	pr_info("[ADSP] shared-dram vbase=%px, phy addr :%llx,  size=0x%x\n",
		adsp->shared_dram, adsp->pa_shared_dram, shared_size);
	/* split shared-dram mblock for details used */
tail:
	return ret;
}

int adsp_must_setting_early(struct device *dev, void * data)
{
	return adsp_memory_remap_init(dev, data);
}

int adsp_clock_power_on(struct device *dev)
{
	int ret = 0;
	void __iomem *va_reg;
	//u32 base;


	/* Enable ADSP always on */
	ret = device_init_wakeup(dev, true);
	if (ret)
		goto TAIL;

	/* TINFO="Release bus protect - step1 : 0" */
	va_reg= devm_ioremap(dev, INFRA_TOPAXI_PROTC_2_CLR,0x40);
	writel(DSP_PROT_STEP1_0_MASK, va_reg);

	/* support adsp-power at 'probe' phase */
	adsp_pm_register_early(dev);
	adsp_enable_clock(dev);

	/* Open ADSP power */
	ret = adsp_power_enable(dev);
	if (ret)
		goto TAIL;

	/* Open ADSP clock */
	ret = adsp_default_clk_init(dev, 1);
	if (ret)
		goto TAIL;

	// Enable SCP L2TCM Power
	va_reg = devm_ioremap(dev, L2TCM_SRAM_PD_0, 0x40);
	writel(0x0, va_reg);
	va_reg = devm_ioremap(dev, L2TCM_SRAM_PD_1, 0x40);
	writel(0x0, va_reg);
	va_reg = devm_ioremap(dev, L2TCM_SRAM_PD_2, 0x40);
	writel(0x0, va_reg);

TAIL:
	return ret;
}

int adsp_clock_power_off(struct device *dev)
{
	int ret = 0;

	/* Disable ADSP always on */
	ret = device_init_wakeup(dev, false);
	if (ret)
		goto TAIL;

	/* Close ADSP clock */
	ret = adsp_default_clk_init(dev, 0);
	if (ret)
		goto TAIL;

	/* Close ADSP power-domains */
	ret = adsp_power_disable(dev);

TAIL:
	return ret;
}



static int mt8192_run(struct snd_sof_dev *sdev)
{
	u32 adsp_bootup_addr;
	int ret = 0;

	/* Run HIFIxDSP , sleep 20ms after power on */
	adsp_bootup_addr = SRAM_PHYS_BASE_FROM_DSP_VIEW;
	pr_info("[ADSP][HIFI3] adsp bootup addr : 0x%08X\n", adsp_bootup_addr);
	msleep(20);

	pr_info("[ADSP][HIFI3] hifixdsp_boot_sequence \n");
	hifixdsp_boot_sequence(adsp_bootup_addr);

	return ret;
}

static int mt8192_ipi_init(struct snd_sof_dev *sdev)
{
	int ret;

	ret = mt8192_mbox_init(sdev);
	if (ret < 0) {
		dev_err(sdev->dev, "error: failed to init adsp ipi device:%d\n",
			ret);
		return ret;
	}

	return ret;
}



static int mt8192_dsp_probe(struct snd_sof_dev *sdev)
{
	struct platform_device *pdev =
		container_of(sdev->dev, struct platform_device, dev);
	struct adsp_priv *priv;
	int ret = 0, i = 0, mailbox_type = 0;

	priv = devm_kzalloc(&pdev->dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	sdev->pdata->hw_pdata = priv;
	priv->dev = sdev->dev;
	priv->sdev = sdev;
	dev_err(sdev->dev, "mt8192_probe\n");

	/* power up device associated power domains */
	/*MTK_TODO*/
	priv->pd_dev = devm_kmalloc_array(&pdev->dev, priv->num_domains,
					  sizeof(*priv->pd_dev), GFP_KERNEL);

	if (!priv->pd_dev)
		return -ENOMEM;

	priv->adsp = devm_kzalloc(&pdev->dev, sizeof(struct adsp_chip_info),
				GFP_KERNEL);

	if (!priv->adsp)
		return -ENOMEM;

	adsp_info = priv->adsp;

	ret = platform_parse_resource(pdev, adsp_info);
	if (ret) {
		dev_err(sdev->dev, "platform_parse_resource failed\n");
		return ret;
	}

	ret = platform_parse_clock(&pdev->dev);
	if (ret) {
		dev_err(sdev->dev, "platform_parse_clock failed\n");
		return -EINVAL;
	}

	/* Open HIFIxDSP power and clock */
	ret = adsp_clock_power_on(&pdev->dev);

	if (ret) {
		dev_err(sdev->dev, "adsp_clock_power_on fail!\n");
		return -EINVAL;
	}

	ret = mt8192_ipi_init(sdev);

	if (ret < 0) {
		dev_err(sdev->dev, "error: failed to init adsp ipi:%d\n", ret);
		return ret;
	}

	sdev->bar[SOF_FW_BLK_TYPE_IRAM] = devm_ioremap(sdev->dev,
			priv->adsp->pa_sram0, priv->adsp->sram0size);

	if (!sdev->bar[SOF_FW_BLK_TYPE_IRAM]) {
		dev_err(sdev->dev, "failed to ioremap base %pa size 0x%x \n",
			&priv->adsp->pa_sram0, priv->adsp->sram0size);
		return -EINVAL;
	}
	pr_info("[ADSP] mem_zone[%d] va: 0x%px pa: %pa size: 0x%x \n",(int)SOF_FW_BLK_TYPE_IRAM,
	    sdev->bar[SOF_FW_BLK_TYPE_IRAM],
		&priv->adsp->pa_sram0, priv->adsp->sram0size);

	sdev->bar[SOF_FW_BLK_TYPE_DRAM] = devm_ioremap(sdev->dev,
			priv->adsp->pa_sram1, priv->adsp->sram1size);

	if (!sdev->bar[SOF_FW_BLK_TYPE_DRAM]) {
		dev_err(sdev->dev, "failed to ioremap base %pa size 0x%x \n",
			&priv->adsp->pa_sram1, priv->adsp->sram1size);
		return -EINVAL;
	}
	pr_info("[ADSP] mem_zone[%d] va: 0x%px pa: %pa size: 0x%x \n",(int)SOF_FW_BLK_TYPE_DRAM,
	    sdev->bar[SOF_FW_BLK_TYPE_DRAM],
		&priv->adsp->pa_sram1, priv->adsp->sram1size);

#ifdef ADSP_USE_DRAM
	/* system RAM */
	sdev->bar[SOF_FW_BLK_TYPE_SRAM] = devm_ioremap_wc(sdev->dev,
		priv->adsp->pa_dram, priv->adsp->dramsize);
	if (!sdev->bar[SOF_FW_BLK_TYPE_SRAM]) {
		dev_err(sdev->dev, "failed to ioremap base %pa size 0x%x\n",
			&priv->adsp->pa_dram, priv->adsp->dramsize);
		return -EINVAL;
	}

	adsp_info->va_dram = sdev->bar[SOF_FW_BLK_TYPE_SRAM] ;
	mailbox_type = SOF_FW_BLK_TYPE_SRAM;
#else
	mailbox_type = SOF_FW_BLK_TYPE_IRAM;
#endif

	ret =  adsp_shared_base_ioremap(pdev, adsp_info);
	if (ret) {
		dev_err(sdev->dev, "adsp_shared_base_ioremap fail!\n");
		return -EINVAL;
	}

	sdev->mmio_bar = mailbox_type;
	sdev->mailbox_bar = mailbox_type;

	pr_info("[ADSP] mem_zone[%d] va: 0x%px pa: %pa size: 0x%x \n",(int)SOF_FW_BLK_TYPE_SRAM,
	    sdev->bar[SOF_FW_BLK_TYPE_SRAM],
		&priv->adsp->pa_dram, priv->adsp->dramsize);

	/* map MBOX base */
	for (i = 0; i < DSP_MBOX_NUM; i++) {
		priv->adsp->va_mboxreg[i] = devm_ioremap(sdev->dev,
			priv->adsp->pa_mboxreg[i], priv->adsp->mboxsize[i]);
		pr_info("[ADSP] MBOX[%d] pa :%pa, va : %px, size=0x%x \n",
			i, &priv->adsp->pa_mboxreg[i], priv->adsp->va_mboxreg[i], (u32)priv->adsp->mboxsize[i]);
	}

	/* set default mailbox offset for FW ready message */
	sdev->dsp_box.offset = mt8192_get_mailbox_offset(sdev);

	return 0;
}

static int mt8192_dsp_remove(struct snd_sof_dev *sdev)
{
	struct platform_device *pdev =
		container_of(sdev->dev, struct platform_device, dev);

	dev_info(sdev->dev, "mt8192_remove\n");
#if 0
	struct adsp_priv *priv = sdev->pdata->hw_pdata;
	int i;

	for (i = 0; i < priv->num_domains; i++) {
		device_link_del(priv->link[i]);
		dev_pm_domain_detach(priv->pd_dev[i], false);
	}
#endif
	adsp_clock_power_off(&pdev->dev);

	return 0;
}

/* mt8192 mapping between type and BAR idx */
static int mt8192_get_bar_index(struct snd_sof_dev *sdev, u32 type)
{
#ifndef ADSP_USE_DRAM
	if (type == SOF_FW_BLK_TYPE_SRAM)
		type = SOF_FW_BLK_TYPE_IRAM;
#endif
	return type;
}

static void mt8192_ipc_msg_data(struct snd_sof_dev *sdev,
			      struct snd_pcm_substream *substream,
			      void *p, size_t sz)
{
	sof_mailbox_read(sdev, sdev->dsp_box.offset, p, sz);
}

static int mt8192_ipc_pcm_params(struct snd_sof_dev *sdev,
			       struct snd_pcm_substream *substream,
			       const struct sof_ipc_pcm_params_reply *reply)
{
	return 0;
}

static void mt8192_machine_select(struct snd_sof_dev *sdev)
{
	struct snd_sof_pdata *sof_pdata = sdev->pdata;
	//const struct sof_dev_desc *desc = sof_pdata->desc;
	struct snd_soc_acpi_mach *mach;

	mach = &sof_mt8192_mach;
	if (!mach) {
		dev_warn(sdev->dev, "warning: No matching ASoC machine driver found\n");
		return;
	}

	sof_pdata->tplg_filename = mach->sof_tplg_filename;
	sof_pdata->machine = mach;
}



static struct snd_soc_dai_driver mt8192_dai[] = {
{
	.name = "esai0",
	.playback = {
		.channels_min = 1,
		.channels_max = 8,
	},
	.capture = {
		.channels_min = 1,
		.channels_max = 8,
	},
},
{
	.name = "sai1",
	.playback = {
		.channels_min = 1,
		.channels_max = 32,
	},
	.capture = {
		.channels_min = 1,
		.channels_max = 32,
	},
},
};

#if defined(demo_ipc_test)
int ipi_test(struct snd_sof_dev *sdev)
{
       struct sof_ipi_test_msg msg;
       struct sof_ipc_reply reply;
       int ret;
       int i;

       for (i = 0; i < 5; i++) {
               msg.hdr.size = sizeof(msg);
               msg.hdr.cmd = SOF_IPC_GLB_TEST_MSG | SOF_IPC_TEST_IPC_FLOOD;
               msg.count = i;
               msleep(2000);
               ret = sof_ipc_tx_message(sdev->ipc, msg.hdr.cmd, &msg, msg.hdr.size,
                               &reply, sizeof(reply));

               pr_err("%s ret %d", __func__, ret);
       }

       return 0;
}
#endif

/* mt8192 ops */
struct snd_sof_dsp_ops sof_mt8192_ops = {
	/* probe and remove */
	.probe		= mt8192_dsp_probe,
	.remove		= mt8192_dsp_remove,
	/* DSP core boot */
	.run		= mt8192_run,

	/* Block IO */
	.block_read	= sof_block_read,
	.block_write	= sof_block_write,

	/* Module IO */
	.read64	= sof_io_read64,

	/* ipc */
	.send_msg	= mt8192_send_msg,
	.fw_ready	= sof_fw_ready,
	.get_mailbox_offset	= mt8192_get_mailbox_offset,
	.get_window_offset	= mt8192_get_window_offset,

	.ipc_msg_data	= mt8192_ipc_msg_data,
	.ipc_pcm_params	= mt8192_ipc_pcm_params,

	/* machine driver */
	.machine_select = mt8192_machine_select,
	.machine_register = sof_machine_register,

	/* module loading */
	.load_module	= snd_sof_parse_module_memcpy,
	.get_bar_index	= mt8192_get_bar_index,

	/* firmware loading */
	.load_firmware	= snd_sof_load_firmware_memcpy,

#if defined(demo_ipc_test)
	.post_fw_run	= ipi_test,
#endif

	/* Debug information */
	//.dbg_dump = mt8192_dump,

	/* debug */
	//.dbg_dump	= mt8192_dsp_dump,
	//.ipc_dump	= mt8192_ipc_dump,

	/* Firmware ops */
	.arch_ops = &sof_xtensa_arch_ops,

	/* DAI drivers */
	.drv = mt8192_dai,
	.num_drv = ARRAY_SIZE(mt8192_dai),

	/* ALSA HW info flags */
	.hw_info =	SNDRV_PCM_INFO_MMAP |
			SNDRV_PCM_INFO_MMAP_VALID |
			SNDRV_PCM_INFO_INTERLEAVED |
			SNDRV_PCM_INFO_PAUSE |
			SNDRV_PCM_INFO_NO_PERIOD_WAKEUP,
};
EXPORT_SYMBOL(sof_mt8192_ops);

MODULE_IMPORT_NS(SND_SOC_SOF_XTENSA);
MODULE_LICENSE("Dual BSD/GPL");
