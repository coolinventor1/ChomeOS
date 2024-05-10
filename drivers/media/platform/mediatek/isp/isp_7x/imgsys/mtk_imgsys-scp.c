// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2019 MediaTek Inc.
 */
#include <linux/slab.h>
#include <linux/remoteproc.h>
#include "mtk_imgsys-debug.h"
#include "mtk_imgsys-cmdq.h"
#include "mtk_imgsys-scp.h"

/**
 * struct mtk_scp_reserve_mblock - information about memory buffer allocated in kernel
 *
 * @id:             memory ID
 * @start_phys:     starting addr(phy/iova) about allocated buffer
 * @start_virt:     starting addr(kva) about allocated buffer
 * @start_dma:      starting addr(iova) about allocated buffer
 * @size:           allocated buffer size
 */
struct mtk_scp_reserve_mblock {
	unsigned int id;
	phys_addr_t start_phys;
	void *start_virt;
	phys_addr_t start_dma;
	phys_addr_t size;
};

struct mtk_scp_reserve_mblock reserve_mblock[] = {
	{
		/*share buffer for frame setting, to be sw usage*/
		.id = IMG_MEM_FOR_HW_ID,
		.start_phys = 0x0,
		.start_virt = NULL,
		.start_dma  = 0x0,
		.size = 0x400000,   /*need more than 4MB*/
	},
	{
		.id = WPE_MEM_C_ID,
		.start_phys = 0x0,
		.start_virt = NULL,
		.start_dma  = 0x0,
		.size = 0xE1000,   /*900KB*/
	},
	{
		.id = WPE_MEM_T_ID,
		.start_phys = 0x0,
		.start_virt = NULL,
		.start_dma  = 0x0,
		.size = 0x196000,   /*1MB + 600KB*/
	},
	{
		.id = TRAW_MEM_C_ID,
		.start_phys = 0x0,
		.start_virt = NULL,
		.start_dma  = 0x0,
		.size = 0x4C8000,   /*4MB + 800KB*/
	},
	{
		.id = TRAW_MEM_T_ID,
		.start_phys = 0x0,
		.start_virt = NULL,
		.start_dma  = 0x0,
		.size = 0x1AC8000,   /*26MB + 800KB*/
	},
	{
		.id = DIP_MEM_C_ID,
		.start_phys = 0x0,
		.start_virt = NULL,
		.start_dma  = 0x0,
		.size = 0x5C8000,   /*5MB + 800KB*/
	},
	{
		.id = DIP_MEM_T_ID,
		.start_phys = 0x0,
		.start_virt = NULL,
		.start_dma  = 0x0,
		.size = 0x1FAF000,   /*31MB + 700KB*/
	},
	{
		.id = PQDIP_MEM_C_ID,
		.start_phys = 0x0,
		.start_virt = NULL,
		.start_dma  = 0x0,
		.size = 0x100000,   /*1MB*/
	},
	{
		.id = PQDIP_MEM_T_ID,
		.start_phys = 0x0,
		.start_virt = NULL,
		.start_dma  = 0x0,
		.size = 0x170000,   /*1MB + 500KB*/
	},
	{
		.id = ADL_MEM_C_ID,
		.start_phys = 0x0,
		.start_virt = NULL,
		.start_dma  = 0x0,
		.size = 0x100000,   /*1MB*/
	},
	{
		.id = ADL_MEM_T_ID,
		.start_phys = 0x0,
		.start_virt = NULL,
		.start_dma  = 0x0,
		.size = 0x200000,   /*2MB*/
	},
	{
		.id = IMG_MEM_G_ID,
		.start_phys = 0x0,
		.start_virt = NULL,
		.start_dma  = 0x0,
		.size = 0x1800000,
	},
};

static phys_addr_t isp_get_reserve_mem_phys(unsigned int id)
{
	if (id >= NUMS_MEM_ID) {
		pr_info("[SCP] no reserve memory for %d", id);
		return 0;
	} else {
		return reserve_mblock[id].start_phys;
	}
}
static phys_addr_t isp_get_reserve_mem_dma(unsigned int id)
{
	if (id >= NUMS_MEM_ID) {
		pr_info("[SCP] no reserve memory for %d", id);
		return 0;
	} else {
		return reserve_mblock[id].start_dma;
	}
}

void *isp_get_reserve_mem_virt(unsigned int id)
{
	if (id >= NUMS_MEM_ID)
		return NULL;
	else
		return reserve_mblock[id].start_virt;
}

phys_addr_t isp_get_reserve_mem_size(unsigned int id)
{
	if (id >= NUMS_MEM_ID) {
		pr_info("[SCP] no reserve memory for %d", id);
		return 0;
	} else {
		return reserve_mblock[id].size;
	}
}

int isp_allocate_working_buffer(struct mtk_imgsys_dev *imgsys_dev)
{
	enum isp_rsv_mem_id_t id;
	unsigned int block_num;
	void *ptr;
	dma_addr_t addr;

	block_num = ARRAY_SIZE(reserve_mblock);
	for (id = 0; id < block_num; id++) {
		switch (id) {
		case IMG_MEM_G_ID:
			/* gce buffer */
			ptr = dma_alloc_coherent(imgsys_dev->smem_dev, reserve_mblock[id].size,
						 &addr, GFP_KERNEL);
			if (!ptr)
				return -ENOMEM;

			reserve_mblock[id].start_virt = ptr;
			reserve_mblock[id].start_phys = addr;
			reserve_mblock[id].start_dma =
				dma_map_resource(imgsys_dev->dev, addr, reserve_mblock[id].size,
						 DMA_BIDIRECTIONAL, DMA_ATTR_SKIP_CPU_SYNC);
			if (dma_mapping_error(imgsys_dev->dev, reserve_mblock[id].start_dma)) {
				dev_err(imgsys_dev->dev, "failed to map scp iova\n");
				return -ENOMEM;
			}
			break;
		default:
			/* imgsys working buffer */
			ptr = dma_alloc_coherent(imgsys_dev->smem_dev, reserve_mblock[id].size,
						 &addr, GFP_KERNEL);
			if (!ptr)
				return -ENOMEM;

			reserve_mblock[id].start_virt = ptr;
			reserve_mblock[id].start_phys = addr;
			reserve_mblock[id].start_dma =
				dma_map_resource(imgsys_dev->dev, addr, reserve_mblock[id].size,
						 DMA_TO_DEVICE, DMA_ATTR_SKIP_CPU_SYNC);
			if (dma_mapping_error(imgsys_dev->dev, reserve_mblock[id].start_dma)) {
				dev_err(imgsys_dev->dev, "failed to map scp iova\n");
				return -ENOMEM;
			}
			break;
		}
	}

	return 0;
}

int isp_release_working_buffer(struct mtk_imgsys_dev *imgsys_dev)
{
	enum isp_rsv_mem_id_t id;

	/* release reserved memory */
	for (id = 0; id < NUMS_MEM_ID; id++) {
		switch (id) {
		case IMG_MEM_G_ID:
			dma_unmap_resource(imgsys_dev->dev,  reserve_mblock[id].start_dma,
					     reserve_mblock[id].size,
					     DMA_BIDIRECTIONAL,
					     DMA_ATTR_SKIP_CPU_SYNC);
			dma_free_coherent(imgsys_dev->smem_dev, reserve_mblock[id].size,
					  reserve_mblock[id].start_virt,
					  reserve_mblock[id].start_phys);
			break;
		default:
			dma_unmap_resource(imgsys_dev->dev,  reserve_mblock[id].start_dma,
					     reserve_mblock[id].size,
					     DMA_TO_DEVICE,
					     DMA_ATTR_SKIP_CPU_SYNC);
			dma_free_coherent(imgsys_dev->smem_dev, reserve_mblock[id].size,
					  reserve_mblock[id].start_virt,
					  reserve_mblock[id].start_phys);
			break;
		}
		reserve_mblock[id].start_dma = 0x0;
		reserve_mblock[id].start_virt = NULL;
		reserve_mblock[id].start_phys = 0x0;
        pr_info("%s:[SCP](%d) phys:0x%llx, virt:0x%p, dma:0x%llx, size:0x%llx\n",
		__func__, id, isp_get_reserve_mem_phys(id),
		isp_get_reserve_mem_virt(id),
		isp_get_reserve_mem_dma(id),
		isp_get_reserve_mem_size(id));
	}

	return 0;
}

int isp_get_init_info(struct img_init_info *info)
{
	if (!info) {
		pr_info("%s:NULL info\n", __func__);
		return -1;
	}

	info->hw_buf = isp_get_reserve_mem_phys(DIP_MEM_FOR_HW_ID);
	/*WPE:0, ADL:1, TRAW:2, DIP:3, PQDIP:4 */
	info->module_info[0].c_wbuf =
				isp_get_reserve_mem_phys(WPE_MEM_C_ID);
	info->module_info[0].c_wbuf_dma =
				isp_get_reserve_mem_dma(WPE_MEM_C_ID);
	info->module_info[0].c_wbuf_sz =
				isp_get_reserve_mem_size(WPE_MEM_C_ID);
	info->module_info[0].c_wbuf_fd = 0;
	info->module_info[0].t_wbuf =
				isp_get_reserve_mem_phys(WPE_MEM_T_ID);
	info->module_info[0].t_wbuf_dma =
				isp_get_reserve_mem_dma(WPE_MEM_T_ID);
	info->module_info[0].t_wbuf_sz =
				isp_get_reserve_mem_size(WPE_MEM_T_ID);
	info->module_info[0].t_wbuf_fd = 0;

	// ADL
	info->module_info[1].c_wbuf =
				isp_get_reserve_mem_phys(ADL_MEM_C_ID);
	info->module_info[1].c_wbuf_dma =
				isp_get_reserve_mem_dma(ADL_MEM_C_ID);
	info->module_info[1].c_wbuf_sz =
				isp_get_reserve_mem_size(ADL_MEM_C_ID);
	info->module_info[1].c_wbuf_fd = 0;
	info->module_info[1].t_wbuf =
				isp_get_reserve_mem_phys(ADL_MEM_T_ID);
	info->module_info[1].t_wbuf_dma =
				isp_get_reserve_mem_dma(ADL_MEM_T_ID);
	info->module_info[1].t_wbuf_sz =
				isp_get_reserve_mem_size(ADL_MEM_T_ID);
 	info->module_info[1].t_wbuf_fd = 0;

	// TRAW
	info->module_info[2].c_wbuf =
				isp_get_reserve_mem_phys(TRAW_MEM_C_ID);
	info->module_info[2].c_wbuf_dma =
				isp_get_reserve_mem_dma(TRAW_MEM_C_ID);
	info->module_info[2].c_wbuf_sz =
				isp_get_reserve_mem_size(TRAW_MEM_C_ID);
	info->module_info[2].c_wbuf_fd = 0;
	info->module_info[2].t_wbuf =
				isp_get_reserve_mem_phys(TRAW_MEM_T_ID);
	info->module_info[2].t_wbuf_dma =
				isp_get_reserve_mem_dma(TRAW_MEM_T_ID);
	info->module_info[2].t_wbuf_sz =
				isp_get_reserve_mem_size(TRAW_MEM_T_ID);
	info->module_info[2].t_wbuf_fd = 0;

	// DIP
	info->module_info[3].c_wbuf =
				isp_get_reserve_mem_phys(DIP_MEM_C_ID);
	info->module_info[3].c_wbuf_dma =
				isp_get_reserve_mem_dma(DIP_MEM_C_ID);
	info->module_info[3].c_wbuf_sz =
				isp_get_reserve_mem_size(DIP_MEM_C_ID);
	info->module_info[3].c_wbuf_fd = 0;
	info->module_info[3].t_wbuf =
				isp_get_reserve_mem_phys(DIP_MEM_T_ID);
	info->module_info[3].t_wbuf_dma =
				isp_get_reserve_mem_dma(DIP_MEM_T_ID);
	info->module_info[3].t_wbuf_sz =
				isp_get_reserve_mem_size(DIP_MEM_T_ID);
	info->module_info[3].t_wbuf_fd = 0;

	// PQDIP
	info->module_info[4].c_wbuf =
				isp_get_reserve_mem_phys(PQDIP_MEM_C_ID);
	info->module_info[4].c_wbuf_dma =
				isp_get_reserve_mem_dma(PQDIP_MEM_C_ID);
	info->module_info[4].c_wbuf_sz =
				isp_get_reserve_mem_size(PQDIP_MEM_C_ID);
	info->module_info[4].c_wbuf_fd = 0;
	info->module_info[4].t_wbuf =
				isp_get_reserve_mem_phys(PQDIP_MEM_T_ID);
	info->module_info[4].t_wbuf_dma =
				isp_get_reserve_mem_dma(PQDIP_MEM_T_ID);
	info->module_info[4].t_wbuf_sz =
				isp_get_reserve_mem_size(PQDIP_MEM_T_ID);
	info->module_info[4].t_wbuf_fd = 0;

	/*common*/
	info->g_wbuf_fd = 0;
	info->g_wbuf = isp_get_reserve_mem_phys(IMG_MEM_G_ID);
	info->g_wbuf_sz = isp_get_reserve_mem_size(IMG_MEM_G_ID);

	return 0;
}

int imgsys_scp_init(struct mtk_imgsys_dev *imgsys_dev, scp_ipi_handler_t imgsys_scp_handler)
{
	int ret = 0;

	ret = rproc_boot(imgsys_dev->rproc_handle);
	if (ret) {
		dev_err(imgsys_dev->dev, "%s failed to rproc_boot\n", __func__);
		return ret;
	}

	ret = scp_ipi_register(imgsys_dev->scp, SCP_IPI_IMGSYS_CMD,
			       imgsys_scp_handler, imgsys_dev);
	if (ret) {
		dev_err(imgsys_dev->dev, "%s failed to register IPI cmd\n", __func__);
		return ret;
	}

	dev_info(imgsys_dev->dev, "%s success to register IPI cmd of SCP_IPI_IMGSYS_CMD\n", __func__);

	return ret;
}

void imgsys_scp_deinit(struct mtk_imgsys_dev *imgsys_dev)
{
	rproc_shutdown(imgsys_dev->rproc_handle);
}

int imgsys_scp_send(struct mtk_imgsys_dev *imgsys_dev,
			     enum scp_id id, void *buf,
			     unsigned int len, int req_fd,
			     unsigned int wait)
{
	struct share_buf send_obj = { 0 };
	int ret = 0;

	dev_dbg(imgsys_dev->dev, "%s id:%d len %d\n",
		__func__, id, len);

	if (id < SCP_INIT_ID || id >= SCP_MAX_ID ||
	    len > sizeof(send_obj.share_data) || !buf) {
		dev_info(imgsys_dev->dev,
			 "%s failed to send scp message (Invalid arg.), len/sz(%d/%ld)\n",
			 __func__, len, sizeof(send_obj.share_data));
		return -EINVAL;
	}

	send_obj.len = len;
	send_obj.id = id;
	memcpy((void *)send_obj.share_data, buf, len);

	send_obj.info.send.scp = id;
	send_obj.info.send.req = req_fd;
	send_obj.info.send.ack = (wait ? 1 : 0);
	send_obj.info.send.seq = 0;

	ret = scp_ipi_send(imgsys_dev->scp, SCP_IPI_IMGSYS_CMD, (void *)&send_obj,
			   sizeof(send_obj), wait ? msecs_to_jiffies(SCP_TIMEOUT_MS) : 0);
	if (ret)
		dev_err(imgsys_dev->dev, "%s: send SCP(%d) failed %d\n", __func__, id, ret);

	return 0;
}

