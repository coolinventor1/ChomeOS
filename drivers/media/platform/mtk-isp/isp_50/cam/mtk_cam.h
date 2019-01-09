/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (C) 2015 MediaTek Inc.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#ifndef __CAMERA_ISP_H
#define __CAMERA_ISP_H

#include <linux/cdev.h>
#include <linux/clk.h>
#include <linux/interrupt.h>
#include <linux/ioctl.h>
#include <linux/irqreturn.h>
#include <linux/miscdevice.h>
#include <linux/pm_qos.h>
#include <linux/scatterlist.h>

#include "mtk_cam-dev.h"
#include "mtk_cam-ctx.h"
#include "mtk_cam-vpu.h"

#define ISP_DEV_NAME                "mtk-cam"
#define ISP_NODE_NAME                "mtkcam"

#define UNI_A_BASE_HW   0x1A003000
#define CAM_A_BASE_HW   0x1A004000
#define CAM_B_BASE_HW   0x1A006000

#define CAM_A_MAX_WIDTH  (3328)
#define CAM_A_MAX_HEIGHT  (2496)
#define CAM_B_MAX_WIDTH  (5376)
#define CAM_B_MAX_HEIGHT  (4032)
#define CAM_MIN_WIDTH  (120*4)
#define CAM_MIN_HEIGHT (90*2)

#define RRZ_MAX_WIDTH (8192)
#define RRZ_MAX_HEIGHT (6144)
#define RRZ_MIN_WIDTH CAM_MIN_WIDTH
#define RRZ_MIN_HEIGHT CAM_MIN_HEIGHT

#define R_IMGO	BIT(_imgo_)
#define R_RRZO	BIT(_rrzo_)
#define R_AAO	BIT(_aao_)
#define R_AFO	BIT(_afo_)
#define R_LCSO	BIT(_lcso_)
#define R_PDO	BIT(_pdo_)
#define R_LMVO	BIT(_lmvo_)
#define R_FLKO	BIT(_flko_)
#define R_RSSO	BIT(_rsso_)
#define R_PSO	BIT(_pso_)

#define PORT_AAO 12
#define PORT_FLKO 16
#define PORT_PSO 18
#define PORT_UNKNOWN 53

#ifdef NO_VPU_ACK_ISSUE
#define ISP_COMPOSING_MAX_NUM		(4)
#define ISP_FRAME_COMPOSING_MAX_NUM		(3)
#else
#define ISP_COMPOSING_MAX_NUM		(400)
#define ISP_FRAME_COMPOSING_MAX_NUM		(300)
#endif

#define CQ_ADDRESS_OFFSET	0x640
#define CQ_BUFFER_COUNT		3

#define DMA_ERR_STR "IMGO:0x%x, RRZO:0x%x, AAO=0x%x, AFO=0x%x, LCSO=0x%x, " \
					"PSO=0x%x, FLKO=0x%x, BPCI:0x%x, LSCI=0x%x\n"


#define IRQ_STAT_STR "cam%c, SOF_%d vcnt(%d) irq(0x%x), " \
					"dma(0x%x), magic(%d)/cq_num(%d)\n"

/* if isp has been suspend, frame cnt needs to add previous value*/
#define ISP_RD32_TG_CAM_FRM_CNT(p1_dev, irqtype, reg_module) ({\
	unsigned int _regval;\
	_regval = readl(REG_TG_INTER_ST(p1_dev->isp_devs, reg_module));\
	_regval = ((_regval & 0x00FF0000) >> 16) +\
	p1_dev->isp_ctx.cam_tg_inter_st[irqtype];\
	if (_regval > 255) { \
		_regval -= 256;\
	} \
	_regval;\
})

/* Get HW modules' base address from device nodes */
#define ISP_CAMSYS_CONFIG_BASE(isp_devs) (isp_devs[ISP_CAMSYS_CONFIG_IDX].regs)

/*
 * In order with the suquence of device nodes defined in dtsi
 * in dtsi rule, one hw module should mapping to one node
 */
enum ISP_DEV_NODE_ENUM {
	ISP_CAMSYS_CONFIG_IDX = 0,
	ISP_UNI_A_IDX,		/* CAMTOP in .dtsi */
	ISP_CAM_A_IDX,
	ISP_CAM_B_IDX,
	ISP_DEV_NODE_NUM
};

/*
 * module's interrupt , each module should have its own isr.
 * note:
 * mapping to isr table,isr_table when using no device tree
 */
enum ISP_IRQ_TYPE_ENUM {
	ISP_IRQ_TYPE_CAMA_ST,
	ISP_IRQ_TYPE_CAMB_ST,
	ISP_IRQ_TYPE_MAX
};

enum _isp_dma_enum_ {
	_imgo_ = 0,
	_rrzo_,
	_ufeo_,
	_aao_,
	_afo_,
	_lcso_,
	_pdo_,
	_lmvo_,
	_flko_,
	_rsso_,
	_pso_,
	_ufgo_,
	_bpci_,
	_lsci_,
	_rawi_,
	_pdi_,
	_cam_max_,
};

enum {
	img_fmt_unknown		= 0x0000,
	img_fmt_raw_start	= 0x2200,
	img_fmt_bayer8		= img_fmt_raw_start,	/*!< Bayer format, 8-bit */
	img_fmt_bayer10,				/*!< Bayer format, 10-bit */
	img_fmt_bayer12,				/*!< Bayer format, 12-bit */
	img_fmt_bayer14,				/*!< Bayer format, 14-bit */
	img_fmt_fg_bayer8,				/*!< Full-G (8-bit) */
	img_fmt_fg_bayer10,				/*!< Full-G (10-bit) */
	img_fmt_fg_bayer12,				/*!< Full-G (12-bit) */
	img_fmt_fg_bayer14,				/*!< Full-G (14-bit) */
};

enum {
    raw_pxl_id_b   = 0,  // B Gb Gr R
    raw_pxl_id_gb,       // Gb B R Gr
    raw_pxl_id_gr,       // Gr R B Gb
    raw_pxl_id_r         // R Gr Gb B
};

enum {
	pix_mode_none = 0,
	pix_mode_1,
	pix_mode_2,
	pix_mode_4,
	pix_mode_max,
};

struct isr_table {
	irq_handler_t isr_fp;
	unsigned int int_number;
	char device_name[16];
};

struct isp_info_struct {
	spinlock_t spinlockirq[ISP_IRQ_TYPE_MAX];
	spinlock_t spinlockclock;
	unsigned int usercount;
	int irqnum;
};

struct isp_dequeue_num {
	struct list_head list_entry;
	unsigned int request_num;
};

struct isp_queue {
	struct list_head queue;
	struct mutex queuelock;
	unsigned int queueCnt;
	spinlock_t lock;
};

struct isp_thread {
	struct task_struct *thread;
	wait_queue_head_t wq;
};

enum mtk_isp_vpu_ipi_type {
	VPU_ISP_CMD = 0,
	VPU_ISP_FRAME,
};

struct mtk_isp_queue_work {
	struct list_head list_entry;
	struct work_struct frame_work;
	unsigned int request_num;
	union {
		struct mtk_isp_vpu_cmd cmd;
		struct p1_frame_param frameparams;
		struct mtk_cam_ctx_start_param frameparam;
	};
	struct mtk_isp_p1_ctx *isp_ctx;
	enum mtk_isp_vpu_ipi_type type;
	unsigned int irq_status;
	unsigned int dma_status;
};

struct mtk_irqcb_work {
	struct work_struct frame_work;
	struct img_ipi_frameparam *frameparams;
};

struct isp_clk_struct {
	struct clk *isp_cam_clk[2];
};

struct isp_device {
	void __iomem *regs;
	struct device *dev;
	int irq;
};

struct mtk_isp_p1_ctx {
	atomic_t vpu_state;
	struct isp_queue composer_txlist;
	struct isp_thread composer_tx_thread;

	struct isp_queue composer_eventlist;
	struct isp_thread composer_event_thread;

	struct workqueue_struct *composer_cmd_wrkq;
	struct workqueue_struct *composer_frame_wrkq;
	wait_queue_head_t composing_cmd_waitq;
	wait_queue_head_t composing_frame_waitq;
	struct mutex composer_tx_lock;
	/* increase after ipi */
	atomic_t num_composing;
	/* increase after frame enqueue */
	atomic_t num_frame_composing;
	/* current composed frame id */
	atomic_t composed_frame_id;

	struct isp_queue p1_enqueue_list;
	struct isp_queue p1_dequeue_list;
	struct workqueue_struct *p1_dequeue_workq;
	unsigned int ready_frame;
	unsigned int cur_sof_frame;
	unsigned int last_sof_frame;
	unsigned int cq_addr_index;

	/* for V4L2 common driver  */
	void (*v4l2cb)(void *data, struct platform_device *pdev);
	struct platform_device *v4l2_pdev;

	unsigned int isp_hw_module;
	phys_addr_t scp_mem_pa;
	void* scp_mem_va;
	dma_addr_t scp_mem_iova;
	struct sg_table sgtable;

	/* increase after Stream ON, decrease when Stream OFF */
	atomic_t isp_stream_cnt;
	/* increase after open, decrease when close */
	atomic_t isp_user_cnt;
	/* increase after enqueue, rolling over after 255 */
	bool isp_enqueued;
	int isp_frame_cnt;

	void (*composer_deinit_donecb)(void *isp_ctx);

	struct isp_clk_struct isp_clk;

	unsigned int dmaerr_cam[ISP_IRQ_TYPE_MAX][_cam_max_];
	unsigned int cam_tg_inter_st[ISP_IRQ_TYPE_MAX];

	/* isr dbg log , sw isr response counter , +1 when sw receive 1 sof isr. */
	unsigned int sof_count[ISP_IRQ_TYPE_MAX];
	int vsync_cnt[ISP_IRQ_TYPE_MAX];

	unsigned int enabled_dma_ports;

	struct list_head list;
};


struct isp_p1_device {
	struct platform_device *pdev;

	/* for VPU driver  */
	struct platform_device *vpu_pdev;

	struct mtk_isp_p1_ctx isp_ctx;
	unsigned int irq;

	struct isp_info_struct ispinfo;
	struct isp_device *isp_devs;
};

struct mtk_isp_p1_drv_data {
	struct mtk_cam_dev isp_dev;
	struct isp_p1_device p1_dev;
};

#define p1_dev_to_drv(__p1_dev) \
	container_of(__p1_dev, \
	struct mtk_isp_p1_drv_data, p1_dev)

#define p1_ctx_to_drv(__p1_ctx) \
	container_of(__p1_ctx, \
	struct mtk_isp_p1_drv_data, p1_dev.isp_ctx)

#define p1_ctx_to_dev(__p1_ctx) \
	container_of(__p1_ctx, \
	struct isp_p1_device, isp_ctx)

extern int isp_composer_init(struct mtk_isp_p1_ctx *isp_ctx);
extern void isp_composer_hw_init(struct mtk_isp_p1_ctx *isp_ctx);
extern void isp_composer_hw_config(struct mtk_isp_p1_ctx *isp_ctx,
				       struct p1_config_param *config_param);
extern void isp_composer_stream(struct mtk_isp_p1_ctx *isp_ctx, int on);
extern void isp_composer_hw_deinit(struct mtk_isp_p1_ctx *isp_ctx,
	void (*donecb)(void *data));
extern void isp_composer_enqueue(struct mtk_isp_p1_ctx *isp_ctx,
	void *data,
	enum mtk_isp_vpu_ipi_type type);

/**
 * mtk_isp_open -
 *
 * @pdev:	isp platform device
 *
 * Enqueue a frame to isp driver.
 *
 * Return: Return 0 if ipi registers successfully, otherwise it is failed.
 */
int mtk_isp_open(struct platform_device *pdev);

/**
 * mtk_isp_release -
 *
 * @pdev:	isp platform device
 *
 * Release isp driver and related resources.
 *
 * Return: Return 0 if ipi registers successfully, otherwise it is failed.
 */
int mtk_isp_release(struct platform_device *pdev);

/**
 * mtk_isp_prepare -
 *
 * @pdev:	isp platform device
 * @param: isp configuration parameters
 *
 * Prepare isp HW.
 *
 * Return: Return 0 if ipi registers successfully, otherwise it is failed.
 */
int mtk_isp_prepare(struct platform_device *pdev,
	struct mtk_cam_ctx_open_param *param);

/**
 * mtk_isp_streamon -
 *
 * @pdev:	isp platform device
 * @id: reserved
 *
 * Start output image.
 *
 * Return: Return 0 if ipi registers successfully, otherwise it is failed.
 */
int mtk_isp_streamon(struct platform_device *pdev, u16 id);

/**
 * mtk_isp_streamoff -
 *
 * @pdev:	isp platform device
 * @id: reserved
 *
 *  Stop output image.
 *
 * Return: Return 0 if ipi registers successfully, otherwise it is failed.
 */
int mtk_isp_streamoff(struct platform_device *pdev, u16 id);

/**
 * mtk_isp_register_cb -
 *
 * @pdev:	isp platform device
 * @v4l2_pdev:	v4l2 driver platform device
 * @func:	the callback function to be registered
 *
 * Registered from v4l2 and to be called if image is ready.
 *
 * Return: Return 0 if ipi registers successfully, otherwise it is failed.
 */
int mtk_isp_register_finished_cb(struct platform_device *pdev,
	struct platform_device *v4l2_pdev,
	void (*func)(void *, struct platform_device *));

/**
 * mtk_isp_enqueue - enqueue to isp driver
 *
 * @pdev:	isp platform device
 * @frameparamsbase: frame parameters
 *
 * Enqueue a frame to isp driver.
 *
 * Return: Return 0 if ipi registers successfully, otherwise it is failed.
 */
int mtk_isp_enqueue(struct platform_device *pdev,
	struct mtk_cam_ctx_start_param *frameparamsbase);

#endif /*__CAMERA_ISP_H*/
