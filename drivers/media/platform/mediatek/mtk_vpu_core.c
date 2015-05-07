/*
* Copyright (c) 2014 MediaTek Inc.
* Author: Andrew-CT Chen <andrew-ct.chen@mediatek.com>
*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License version 2 as
* published by the Free Software Foundation.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*/

#include <linux/of_irq.h>
#include <linux/interrupt.h>
#include <linux/firmware.h>
#include <linux/of_address.h>
#include <linux/iommu.h>

#include "mtk_vpu_core.h"

#define BUF_LEN			512
#define SHARE_BUF_SIZE		64
#define INIT_TIMEOUT		2000 /* in ms */
/* vpu bank0 extended virtural address */
#define VPU_PMEM0_VIRT(vpu)	vpu->mem.bank0.p_va
#define VPU_DMEM0_VIRT(vpu)	vpu->mem.bank0.d_va
/* vpu bank0 extended phsyial address */
#define VPU_PMEM0_PHY(vpu)	vpu->mem.bank0.p_pa
#define VPU_DMEM0_PHY(vpu)	vpu->mem.bank0.d_pa
/* vpu bank0 extended iova address*/
#define VPU_PMEM0_IOVA(vpu)	vpu->mem.bank0.p_iova
#define VPU_DMEM0_IOVA(vpu)	vpu->mem.bank0.d_iova

#define VPU_SRAM_WRITEL(value, offset, dev) writel(value,\
						     dev->vpureg.sram +\
						     offset)
#define VPU_SRAM_READL(offset, dev) readl(dev->vpureg.sram + offset)
#define VPU_REG_WRITEL(val, offset, dev) writel(val,\
						dev->vpureg.cfg + offset)
#define VPU_REG_READL(offset, dev)         readl(dev->vpureg.cfg + offset)

#define VPU_PTCM_SIZE		(0x10000UL)	/* 64KB */
#define VPU_DTCM_SIZE		(0x10000UL)	/* 64KB */
#define VPU_DTCM_OFFSET		(0x18000UL)
#define VPU_EXT_P_SIZE		(0x100000UL)	/* 1MB */
#define VPU_EXT_D_SIZE		(0x200000UL)	/* 2MB */
#define VPU_PTCM(dev)		(dev->vpureg.sram)
#define VPU_DTCM(dev)		(dev->vpureg.sram + VPU_DTCM_OFFSET)

#define VPU_P_FW		"vpu_p.bin"
#define VPU_D_FW		"vpu_d.bin"

#define VPU_BASE		(0x0)
#define VPU_PMEM_EXT0_ADDR	(0x000C)
#define VPU_PMEM_EXT1_ADDR	(0x0010)
#define VPU_DMEM_EXT0_ADDR	(0x0014)
#define VPU_DMEM_EXT1_ADDR	(0x0018)
#define VPU_TO_HOST		(0x001C)
#define VPU_TO_SPM		(0x0020)
#define HOST_TO_VPU		(0x0024)

#define VPU_IPC_INT		(1 << 8)

/* vpu firmware type */
enum vpu_fw {
	VPU_P_IND,
	VPU_D_IND,
};

struct bank0_s {
	void *p_va;
	void *d_va;
	dma_addr_t p_pa;
	dma_addr_t d_pa;
	dma_addr_t p_iova;
	dma_addr_t d_iova;
};

struct bank1_s {
	void *p_va;
	void *d_va;
	dma_addr_t p_pa;
	dma_addr_t d_pa;
	dma_addr_t p_iova;
	dma_addr_t d_iova;
};

struct vpu_mem {
	struct bank0_s bank0;
	struct bank1_s bank1;
};

struct vpu_regs {
	void __iomem *sram;
	void __iomem *cfg;
	int irq;
};

struct vpu_print {
	struct work_struct ws;
	struct workqueue_struct *wq;
};

struct vpu_run {
	wait_queue_head_t wq;
	u32 st;
};

/* vpu output log to kernel */
struct vpu_log_info {
	unsigned int log_buf_addr;
	unsigned int log_start_idx_addr;
	unsigned int log_end_idx_addr;
	unsigned int log_lock_addr;
};

struct vpu_ipi_desc {
	ipi_handler_t handler;
	const char *name;
	void *priv;
};

struct share_obj {
	enum ipi_id id;
	unsigned int len;
	unsigned char reserve[8];
	unsigned char share_buf[SHARE_BUF_SIZE - 16];
};

struct mtk_vpu_dev {
	struct vpu_mem mem;
	struct vpu_regs vpureg;
	struct vpu_print print;
	struct vpu_run run;
	struct vpu_log_info log_info;
	struct vpu_ipi_desc ipi_desc[VPU_NR_IPI];
	struct share_obj *recv_buf;
	struct share_obj *send_buf;
	struct mtk_vcodec_dev *vcodec_dev;
	struct mutex vpu_mutex; /* Mutex for vpu */
};

static struct mtk_vpu_dev *g_vpu_dev;

static void logger_ipi_handler(int id, void *data,
			       unsigned int len, void *priv);
static void buf_full_ipi_handler(int id, void *data,
				 unsigned int len, void *priv);
static void vpu_init_ipi_handler(int id, void *data,
				 unsigned int len, void *priv);
static int vpu_dt_init(struct vpu_regs *vpureg);
static int load_requested_vpu(size_t fw_size,
			      const u8 *fw_data,
			      u8 fw_type);
static int vpu_alloc_p_ext_mem(size_t size, struct mtk_vpu_dev *vpu_dev);
static int vpu_alloc_d_ext_mem(size_t size, struct mtk_vpu_dev *vpu_dev);
static ssize_t vpu_get_log_buf(struct mtk_vpu_dev *vpu_dev,
			       unsigned char *vpu_log_buf);
static void vpu_print_func(struct work_struct *ws);
static void vpu_ipi_init(struct mtk_vpu_dev *vpu_dev);
static void vpu_ipi_handler(struct mtk_vpu_dev *vpu_dev);
static irqreturn_t vpu_irq_handler(int irq, void *dev_id);

int vpu_init(struct mtk_vcodec_dev *dev)
{
	int ret = 0;
	struct mtk_vpu_dev *vpu_dev;
	struct device *plat_dev;

	pr_info("vpu initialization\n");
	if (!dev)
		return -ENODEV;
	plat_dev = &dev->plat_dev->dev;

	vpu_dev = devm_kzalloc(plat_dev, sizeof(struct mtk_vpu_dev),
			       GFP_KERNEL);
	if (!vpu_dev)
		return -ENOMEM;

	vpu_dev->vcodec_dev = dev;
	g_vpu_dev = vpu_dev;

	ret = vpu_dt_init(&vpu_dev->vpureg);
	if (ret < 0) {
		pr_err("VPU Device Init Fail\n");
		goto err_dt_init;
	}

	vpu_ipi_init(vpu_dev);

	/* register logger IPI */
	vpu_ipi_registration(IPI_LOGGER, logger_ipi_handler,
			     "logger", vpu_dev);

	/* register log buf full IPI */
	vpu_ipi_registration(IPI_BUF_FULL, buf_full_ipi_handler,
			     "buf_full", vpu_dev);

	/* register vpu initialization IPI */
	vpu_ipi_registration(IPI_VPU_INIT, vpu_init_ipi_handler,
			     "vpu_init", vpu_dev);

	ret = vpu_alloc_p_ext_mem(VPU_EXT_P_SIZE, vpu_dev);
	if (unlikely(ret != 0)) {
		pr_err("[VPU] allocate PM failed\n");
		goto  err_dt_init;
	}

	ret = vpu_alloc_d_ext_mem(VPU_EXT_D_SIZE, vpu_dev);
	if (unlikely(ret != 0)) {
		pr_err("[VPU] allocate DM failed\n");
		goto err_dt_init;
	}

	ret = request_irq(
			  vpu_dev->vpureg.irq, vpu_irq_handler,
			  IRQF_TRIGGER_HIGH,
			  "VPU IPC_VPU2HOST", vpu_dev);
	if (ret) {
		pr_err("request irq failed %d\n", ret);
		ret = -EBUSY;
		goto error_req_irq;
	}

	return 0;

error_req_irq:
	dma_free_coherent(plat_dev, VPU_EXT_P_SIZE,
			  VPU_PMEM0_VIRT(vpu_dev),
			  VPU_PMEM0_PHY(vpu_dev));
	dma_free_coherent(plat_dev, VPU_EXT_D_SIZE,
			  VPU_DMEM0_VIRT(vpu_dev),
			  VPU_DMEM0_PHY(vpu_dev));
err_dt_init:
	devm_kfree(plat_dev, vpu_dev);

	return ret;
}

int vpu_ipi_registration(enum ipi_id id, ipi_handler_t handler,
			 const char *name, void *priv)
{
	struct vpu_ipi_desc *ipi_desc = g_vpu_dev->ipi_desc;

	if (id < VPU_NR_IPI) {
		ipi_desc[id].name = name;

		if (handler == NULL)
			return -EINVAL;

		ipi_desc[id].handler = handler;
		ipi_desc[id].priv = priv;

		return 0;
	} else {
		return -EINVAL;
	}
}

int vpu_ipi_send(enum ipi_id id, void *buf,
		 unsigned int len, unsigned int wait)
{
	unsigned int sw_rstn;
	struct mtk_vpu_dev *vpu_dev = g_vpu_dev;
	struct mutex mutex = vpu_dev->vpu_mutex;
	struct share_obj *send_obj = vpu_dev->send_buf;

	sw_rstn = VPU_REG_READL(VPU_BASE, vpu_dev);
	if (sw_rstn == 0x0) {
		pr_info("[VPU] vpu_ipi_send: VPU not enabled\n");
		return -ENXIO;
	}
	if (id < VPU_NR_IPI) {
		if (len > sizeof(send_obj->share_buf) || buf == NULL)
			return -EINVAL;

		if (VPU_REG_READL(HOST_TO_VPU, vpu_dev) && !wait)
			return -EBUSY;

		mutex_lock(&mutex);

		if (wait)
			while (VPU_REG_READL(HOST_TO_VPU, vpu_dev))
				;

		memcpy((void *)send_obj->share_buf, buf, len);
		send_obj->len = len;
		send_obj->id = id;
		VPU_REG_WRITEL(0x1, HOST_TO_VPU, vpu_dev);

		if (wait)
			while (VPU_REG_READL(HOST_TO_VPU, vpu_dev))
				;

		mutex_unlock(&mutex);
	} else {
		return -EINVAL;
	}

	return 0;
}

void *vpu_mapping_dm_addr(uintptr_t *dtcm_dmem_addr)
{
	struct mtk_vpu_dev *vpu_dev = g_vpu_dev;
	uintptr_t *p_vpu_dtcm = VPU_DTCM(vpu_dev);
	unsigned long ul_dtcm_dmem_addr = (unsigned long)(dtcm_dmem_addr);

	if (dtcm_dmem_addr == NULL ||
	    (ul_dtcm_dmem_addr > (VPU_DTCM_SIZE + VPU_EXT_D_SIZE)))
		return ERR_PTR(-EINVAL);

	if (ul_dtcm_dmem_addr < VPU_DTCM_SIZE)
		return (uintptr_t *)((ul_dtcm_dmem_addr +
				     (unsigned long)p_vpu_dtcm));

	return (((unsigned long)dtcm_dmem_addr - VPU_DTCM_SIZE) +
		VPU_DMEM0_VIRT(vpu_dev));
}

void *vpu_mapping_ext_mem_addr(uintptr_t *virt_ext_mem_addr)
{
	struct mtk_vpu_dev *vpu_dev = g_vpu_dev;
	unsigned long virt_extmem_addr = (unsigned long)virt_ext_mem_addr;
	unsigned long d_virt = (unsigned long)VPU_DMEM0_VIRT(vpu_dev);
	unsigned long p_virt = (unsigned long)VPU_PMEM0_VIRT(vpu_dev);
	unsigned long d_phy = (unsigned long)VPU_DMEM0_PHY(vpu_dev);
	unsigned long p_phy = (unsigned long)VPU_PMEM0_PHY(vpu_dev);

	if (virt_ext_mem_addr == NULL)
		return ERR_PTR(-EINVAL);

	if (d_virt > p_virt)
		if (virt_extmem_addr > d_virt)
			return (uintptr_t *)(d_phy +
			       (virt_extmem_addr - d_virt));
		else
			return (uintptr_t *)(p_phy +
			       (virt_extmem_addr - p_virt));
	else if (virt_extmem_addr > p_virt)
		return (uintptr_t *)(p_phy + (virt_extmem_addr - p_virt));
	else
		return (uintptr_t *)(d_phy + (virt_extmem_addr - d_virt));
}

int vpu_load_firmware(struct mtk_vcodec_dev *v_dev, int force_load)
{
	struct device *this_dev = &v_dev->plat_dev->dev;
	const struct firmware *vpu_firmware;
	int ret;
	struct mtk_vpu_dev *vpu_dev = g_vpu_dev;
	struct vpu_run *run = &vpu_dev->run;

	if (force_load == 0) {
		unsigned int sw_rstn;

		sw_rstn = VPU_REG_READL(VPU_BASE, vpu_dev);
		if (sw_rstn) {
			pr_warn("vpu is running already\n");
			return 0;
		}
	}

	init_waitqueue_head(&run->wq);
	pr_debug("firmware request\n");
	ret = request_firmware(&vpu_firmware, VPU_P_FW, this_dev);
	if (ret < 0) {
		pr_err("Failed to load %s, %d.\n", VPU_P_FW, ret);
		return ret;
	}

	pr_debug("Downloaded firmware size: %zu.\n", vpu_firmware->size);
	/* Downloading firmware to device here */
	load_requested_vpu(vpu_firmware->size,
			   vpu_firmware->data,
			   VPU_P_IND);
	release_firmware(vpu_firmware);

	ret = request_firmware(&vpu_firmware, VPU_D_FW,
			       this_dev);
	if (ret < 0) {
		pr_err("Failed to load %s, %d.\n", VPU_D_FW, ret);
		return ret;
	}

	pr_debug("Downloaded firmware size: %zu.\n",
		 vpu_firmware->size);
	load_requested_vpu(vpu_firmware->size,
			   vpu_firmware->data,
			   VPU_D_IND);
	/* Downloading firmware to device here */
	release_firmware(vpu_firmware);
	/* boot up vpu */
	VPU_REG_WRITEL(0x1, VPU_BASE, vpu_dev);

	ret = wait_event_interruptible_timeout(run->wq,
					       run->st ==
					       IPI_VPU_INIT,
					       msecs_to_jiffies(INIT_TIMEOUT));
	if (0 == ret) {
		pr_err("[VPU] wait vpu initialization timout !\n");
		return -ETIME;
	} else if (-ERESTARTSYS == ret) {
		pr_err("[VPU] wait vpu interrupted by a signal\n");
		return ret;
	}

	run->st = 0;
	pr_info("vpu is ready\n");

	return 0;
}

static void logger_ipi_handler(int id, void *data, unsigned int len, void *priv)
{
	struct vpu_log_info *log_info = (struct vpu_log_info *)data;
	struct mtk_vpu_dev *vpu_dev = (struct mtk_vpu_dev *)priv;

	vpu_dev->log_info.log_buf_addr = log_info->log_buf_addr;
	vpu_dev->log_info.log_start_idx_addr = log_info->log_start_idx_addr;
	vpu_dev->log_info.log_end_idx_addr = log_info->log_end_idx_addr;
	vpu_dev->log_info.log_lock_addr = log_info->log_lock_addr;

	pr_debug("vpu_log_buf_addr = 0x%x\n",
		 vpu_dev->log_info.log_buf_addr);
	pr_debug("vpu_log_start_idx_addr = 0x%x\n",
		 vpu_dev->log_info.log_start_idx_addr);
	pr_debug("vpu_log_end_idx_addr = 0x%x\n",
		 vpu_dev->log_info.log_end_idx_addr);
	pr_debug("vpu_log_lock_addr = 0x%x\n",
		 vpu_dev->log_info.log_lock_addr);
}

static void buf_full_ipi_handler(int id,
				 void *data, unsigned int len,
				 void *priv)
{
	struct mtk_vpu_dev *vpu_dev = (struct mtk_vpu_dev *)priv;

	queue_work(vpu_dev->print.wq, &vpu_dev->print.ws);
}

static void vpu_init_ipi_handler(int id, void *data,
				 unsigned int len,
				 void *priv)
{
	struct mtk_vpu_dev *vpu_dev = (struct mtk_vpu_dev *)priv;

	wake_up_interruptible(&vpu_dev->run.wq);
	vpu_dev->run.st = *((unsigned int *)data);
}

static int vpu_dt_init(struct vpu_regs *vpureg)
{
	int ret = 0;
	struct vpu_regs *mreg = vpureg;
	struct device_node *node = NULL;

	node = of_find_compatible_node(NULL, NULL, "mediatek,mt8173-vpu");
	if (!node) {
		pr_err("Can't find node: mediatek,mt8173-vpu\n");
		ret = -EINVAL;
		goto OUT_VPU_DT_INIT;
	}

	mreg->sram = of_iomap(node, 0);

	if (!mreg->sram) {
		pr_err("Unable to ioremap mregisters\n");
		ret = -ENOMEM;
		goto OUT_VPU_DT_INIT;
	}

	mreg->cfg = of_iomap(node, 1);
	mreg->irq = irq_of_parse_and_map(node, 0);

	if (!mreg->cfg) {
		pr_err("Unable to ioremap registers\n");
		ret = -ENOMEM;
		goto OUT_VPU_DT_INIT;
	}

OUT_VPU_DT_INIT:
	return ret;
}

/* load vpu PMEM/DMEM */
static int load_requested_vpu(size_t fw_size, const u8 *fw_data, u8 fw_type)
{
	unsigned int sw_rstn;
	int ret = 0;
	u32 target_size = fw_type ? VPU_DTCM_SIZE : VPU_PTCM_SIZE;
	size_t extra_fw_size = 0;
	struct mtk_vpu_dev *vpu_dev = g_vpu_dev;

	sw_rstn = VPU_REG_READL(VPU_BASE, vpu_dev);
	if (sw_rstn == 0x1)
		pr_crit("VPU is already running, reboot now...\n");

	/* reset VPU */
	VPU_REG_WRITEL(0x0, VPU_BASE, vpu_dev);

	if (fw_size <= 0) {
		pr_err("VPU boot up failed --> can not get data image size\n");
		ret = -1;
		goto error;
	}

	/* handle extended firmware size */
	if (fw_size > target_size) {
		pr_debug("firmware size > 0x10000, %ld\n", fw_size);
		extra_fw_size = fw_size - target_size;
		pr_debug("extra_fw_size %lx\n", extra_fw_size);
		fw_size = target_size;
	}
	memcpy(fw_type ? ((void *)VPU_DTCM(vpu_dev)) :
	       ((void *)VPU_PTCM(vpu_dev)),
	       (const void *)fw_data, fw_size);
	/* download to extended memory if need */
	if (extra_fw_size > 0) {
		pr_debug("download extended memory type %x\n", fw_type);
		memcpy(fw_type ?
			    ((void *)VPU_DMEM0_VIRT(vpu_dev)) :
			    ((void *)VPU_PMEM0_VIRT(vpu_dev)),
			    (const void *)(fw_data + target_size),
			    extra_fw_size);
	}

	return ret;

error:
	pr_err("[VPU] boot up failed!!! free images\n");

	return ret;
}

static int vpu_alloc_p_ext_mem(size_t size, struct mtk_vpu_dev *vpu_dev)
{
	struct device *plat_dev = &vpu_dev->vcodec_dev->plat_dev->dev;
	struct iommu_dma_domain *dma_domain = arch_get_dma_domain(plat_dev);
	struct iommu_domain *domain = iommu_dma_raw_domain(dma_domain);

	VPU_PMEM0_VIRT(vpu_dev) = dma_alloc_coherent(plat_dev,
						     VPU_EXT_P_SIZE,
						     &vpu_dev->mem.bank0.p_iova,
						     GFP_KERNEL);
	if (VPU_PMEM0_VIRT(vpu_dev) == NULL)
		return -1;

	VPU_PMEM0_PHY(vpu_dev) = iommu_iova_to_phys(domain,
						    vpu_dev->mem.bank0.p_iova);

	/* Disable extend0. Enable extend1 */
	VPU_REG_WRITEL(0x1, VPU_PMEM_EXT0_ADDR, vpu_dev);
	VPU_REG_WRITEL((VPU_PMEM0_PHY(vpu_dev) & 0xFFFFF000),
		       VPU_PMEM_EXT1_ADDR, vpu_dev);

	pr_info("[VPU]: Program extend memory phy=0x%llx virt=0x%p iova=0x%llx\n",
		VPU_PMEM0_PHY(vpu_dev),
		VPU_PMEM0_VIRT(vpu_dev),
		VPU_PMEM0_IOVA(vpu_dev));

	return 0;
}

static int vpu_alloc_d_ext_mem(size_t size, struct mtk_vpu_dev *vpu_dev)
{
	struct device *plat_dev = &vpu_dev->vcodec_dev->plat_dev->dev;
	struct iommu_dma_domain *dma_domain = arch_get_dma_domain(plat_dev);
	struct iommu_domain *domain = iommu_dma_raw_domain(dma_domain);

	VPU_DMEM0_VIRT(vpu_dev) = dma_alloc_coherent(plat_dev,
						     VPU_EXT_D_SIZE,
						     &vpu_dev->mem.bank0.d_iova,
						     GFP_KERNEL);
	if (VPU_DMEM0_VIRT(vpu_dev) == NULL)
		return -1;

	VPU_DMEM0_PHY(vpu_dev) = iommu_iova_to_phys(domain,
						    vpu_dev->mem.bank0.d_iova);

	/* Disable extend0. Enable extend1 */
	VPU_REG_WRITEL(0x1, VPU_DMEM_EXT0_ADDR, vpu_dev);
	VPU_REG_WRITEL((VPU_DMEM0_PHY(vpu_dev) & 0xFFFFF000),
		       VPU_DMEM_EXT1_ADDR, vpu_dev);

	pr_info("[VPU] Data extend memory phy=0x%llx virt=0x%p iova=0x%llx\n",
		VPU_DMEM0_PHY(vpu_dev),
		VPU_DMEM0_VIRT(vpu_dev),
		VPU_DMEM0_IOVA(vpu_dev));

	return 0;
}

static ssize_t vpu_get_log_buf(struct mtk_vpu_dev *vpu_dev,
			       unsigned char *vpu_log_buf)
{
	ssize_t i = 0;
	unsigned long log_start_idx;
	unsigned long log_end_idx;
	unsigned long log_buf_max_len = BUF_LEN;
	unsigned char *__log_buf = (unsigned char *)(VPU_DTCM(vpu_dev) +
				    vpu_dev->log_info.log_buf_addr);

	log_start_idx = VPU_SRAM_READL((vpu_dev->log_info.log_start_idx_addr
				       + VPU_DTCM_OFFSET),
				       vpu_dev);
	log_end_idx = VPU_SRAM_READL((vpu_dev->log_info.log_end_idx_addr +
				     VPU_DTCM_OFFSET),
				     vpu_dev);

	if (!vpu_log_buf) {
		pr_err("input null buffer\n");
		goto out;
	}

#define LOG_BUF_MASK (log_buf_max_len-1)
#define LOG_BUF(idx) (__log_buf[(idx) & LOG_BUF_MASK])

	/* Read VPU log */
	i = 0;
	while ((log_start_idx != log_end_idx) && i < log_buf_max_len) {
		vpu_log_buf[i] = LOG_BUF(log_start_idx);
		log_start_idx++;
		i++;
	}
	vpu_log_buf[i] = '\0';
	VPU_SRAM_WRITEL(log_start_idx,
			(vpu_dev->log_info.log_start_idx_addr +
			VPU_DTCM_OFFSET),
			vpu_dev);

out:

	return i;
}

/* Output vpu log to kernel log */
static void vpu_print_func(struct work_struct *ws)
{
	unsigned char vpu_log_buf[BUF_LEN];
	struct vpu_print *print = container_of(ws, struct vpu_print,
				    ws);
	struct mtk_vpu_dev *vpu_dev = container_of(print, struct mtk_vpu_dev,
				    print);

	vpu_get_log_buf(vpu_dev, vpu_log_buf);
	VPU_SRAM_WRITEL(0x0, (vpu_dev->log_info.log_lock_addr +
			      VPU_DTCM_OFFSET), vpu_dev);
	pr_notice("%s\n", vpu_log_buf);
}

static void vpu_ipi_init(struct mtk_vpu_dev *vpu_dev)
{
	VPU_REG_WRITEL(0x0, VPU_TO_HOST, vpu_dev);

	vpu_dev->print.wq = create_singlethread_workqueue("vpu_print");
	INIT_WORK(&vpu_dev->print.ws, vpu_print_func);

	vpu_dev->recv_buf = (struct share_obj *)VPU_DTCM(vpu_dev);
	vpu_dev->send_buf = vpu_dev->recv_buf + 1;
	memset(vpu_dev->send_buf, 0, SHARE_BUF_SIZE);
	mutex_init(&vpu_dev->vpu_mutex);
}

void vpu_ipi_handler(struct mtk_vpu_dev *vpu_dev)
{
	struct share_obj *rcv_obj = vpu_dev->recv_buf;
	struct vpu_ipi_desc *ipi_desc = vpu_dev->ipi_desc;

	if (ipi_desc[rcv_obj->id].handler) {
		ipi_desc[rcv_obj->id].handler(rcv_obj->id,
						  rcv_obj->share_buf,
						  rcv_obj->len,
						  ipi_desc[rcv_obj->id].priv);
	} else {
		pr_notice("[VPU] No such ipi id = %d\n", rcv_obj->id);
	}
	VPU_REG_WRITEL(0x0, VPU_TO_SPM, vpu_dev);
}

static irqreturn_t vpu_irq_handler(int irq, void *priv)
{
	struct mtk_vpu_dev *vpu_dev = (struct mtk_vpu_dev *)priv;
	unsigned long vpu_to_host = VPU_REG_READL(VPU_TO_HOST, vpu_dev);

	if (vpu_to_host & VPU_IPC_INT)
		vpu_ipi_handler(vpu_dev);

	VPU_REG_WRITEL(0x0, VPU_TO_HOST, vpu_dev);

	return IRQ_HANDLED;
}
