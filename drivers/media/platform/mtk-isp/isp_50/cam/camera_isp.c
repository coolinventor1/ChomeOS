/*
 * Copyright (C) 2016 MediaTek Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See http://www.gnu.org/licenses/gpl-2.0.html for more details.
 */

#include <linux/atomic.h>
#include <linux/cdev.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/ktime.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/sched/clock.h> //cpu_clock()
#include <linux/spinlock.h>
#include <linux/types.h>
#include <linux/videodev2.h>
#include <linux/vmalloc.h>


#ifdef CONFIG_COMPAT
/* 64 bit */
#include <linux/fs.h>
#include <linux/compat.h>
#endif

#ifdef CONFIG_PM_WAKELOCKS
#include <linux/pm_wakeup.h>
#else
#include <linux/wakelock.h>
#endif

#ifdef CONFIG_OF
#include <linux/of_platform.h>  /* for device tree */
#include <linux/of_irq.h>       /* for device tree */
#include <linux/of_address.h>   /* for device tree */
#endif

#include <soc/mediatek/smi.h>
#include "mtk_vpu.h"

#include "camera_isp.h"
#include "camera_isp-regs.h"
#include "camera_isp-v4l2.h"
#include "mtk_isp-ctx.h"

#define MyTag "[ISP]"

#define mt_reg_sync_writel(v, a) \
		do {	\
			__raw_writel((v), (void __force __iomem *)((a)));	\
			/* add memory barrier */ \
			mb();  \
		} while (0)

#define ISP_WR32(addr, data)	mt_reg_sync_writel(data, addr)
#define ISP_RD32(addr)			ioread32((void *)addr)

static irqreturn_t isp_irq_cam(enum ISP_IRQ_TYPE_ENUM irq_module, void *data);
static irqreturn_t isp_irq_cam_a(int irq, void *data);
static irqreturn_t isp_irq_cam_b(int irq, void *data);

static void isp_taskletfunc_cam_a(unsigned long data);
static void isp_taskletfunc_cam_b(unsigned long data);
static void isp_bh_workqueue(struct work_struct *pwork);
static void isp_dequeue_workqueue(struct work_struct *pwork);

const struct isr_table irq_cb_tbl[ISP_IRQ_TYPE_MAX] = {
	{isp_irq_cam_a, 0, "cam2"},
	{isp_irq_cam_b, 0, "cam3"},
	{NULL, 0, "cam1"}	/* UNI */
};

/*
 * Note!!! The order and member of .compatible must be the same with that in
 *  "ISP_DEV_NODE_ENUM" in camera_isp.h
 */
static const struct of_device_id isp_of_ids[] = {
	{.compatible = "mediatek,mt8183-camsys",},
	{.compatible = "mediatek,cam1",},
	{.compatible = "mediatek,cam2",},
	{.compatible = "mediatek,cam3",},
	{}
};

struct tasklet_struct tkt[ISP_IRQ_TYPE_MAX];

static struct tasklet_table isp_tasklet[ISP_IRQ_TYPE_MAX] = {
	{isp_taskletfunc_cam_a, &tkt[ISP_IRQ_TYPE_CAMA_ST]},
	{isp_taskletfunc_cam_b, &tkt[ISP_IRQ_TYPE_CAMB_ST]},
	{NULL, &tkt[ISP_IRQ_TYPE_CAMC_ST]},
	{NULL, &tkt[ISP_IRQ_TYPE_UNIA_ST]}
};

static struct ispworkquetable isp_workque[ISP_IRQ_TYPE_MAX] = {
	{ISP_IRQ_TYPE_CAMA_ST},
	{ISP_IRQ_TYPE_CAMB_ST},
	{ISP_IRQ_TYPE_CAMC_ST},
	{ISP_IRQ_TYPE_UNIA_ST}
};

/******* Utility ***********/
u32 get_img_fmt(u32 fourcc)
{
	switch (fourcc) {
	case V4L2_PIX_FMT_MTISP_B10:
		return eImgFmt_BAYER10;
	case V4L2_PIX_FMT_MTISP_F10:
		return eImgFmt_FG_BAYER10;
	default:
		return eImgFmt_UNKNOWN;
	}
}

static inline struct isp_p1_device *get_p1device_by_name(void)
{
	struct isp_p1_device *p1_dev = NULL;
	struct platform_device *pdev = NULL;
	struct device_node *pnode = of_find_node_by_name(NULL, "camsys");

	if (pnode != NULL) {
		pdev = of_find_device_by_node(pnode);
		p1_dev = get_p1_device(&pdev->dev);
	}
	return p1_dev;
}

static inline struct isp_p1_device *get_p1device(struct file *file)
{
	struct miscdevice *miscdev = file->private_data;

	return container_of(miscdev, struct isp_p1_device, mdev);
}

static inline unsigned int isp_mstojiffies(unsigned int Ms)
{
	return ((Ms * HZ + 512) >> 10);
}

static inline unsigned int isp_ustojiffies(unsigned int Us)
{
	return (((Us / 1000) * HZ + 512) >> 10);
}

static inline unsigned int
isp_getirqstate(struct isp_p1_device *p1_dev, unsigned int type,
				unsigned int stType, unsigned int userNum,
				unsigned int status)
{
	unsigned int ret;
	unsigned long flags;

	spin_lock_irqsave(&(p1_dev->ispinfo.spinlockirq[type]), flags);
	ret = (p1_dev->ispinfo.irqinfo.stat_info[type][stType][userNum] & status);
	spin_unlock_irqrestore(&(p1_dev->ispinfo.spinlockirq[type]), flags);
	return ret;
}

static inline unsigned int isp_jiffiestoms(unsigned int Jiffies)
{
	return ((Jiffies * 1000) / HZ);
}

static void isp_dumpdmadeepdbg(struct isp_p1_device *p1_dev,
				enum ISP_IRQ_TYPE_ENUM module)
{
	unsigned int dmaerr[_cam_max_];
	char cam[10] = { '\0' };
	enum ISP_DEV_NODE_ENUM regmodule;	/* for read/write register */

	switch (module) {
	case ISP_IRQ_TYPE_CAMA_ST:
		regmodule = ISP_CAM_A_IDX;
		strncpy(cam, "CAM_A", sizeof("CAM_A"));
		break;
	case ISP_IRQ_TYPE_CAMB_ST:
		regmodule = ISP_CAM_B_IDX;
		strncpy(cam, "CAM_B", sizeof("CAM_B"));
		break;
	case ISP_IRQ_TYPE_CAMC_ST:
		regmodule = ISP_CAM_C_IDX;
		strncpy(cam, "CAM_C", sizeof("CAM_C"));
		break;
	default:
		LOG_NOTICE("unsupported module:0x%x\n", module);
		return;
	}

	dmaerr[_imgo_] =
		ISP_RD32(REG_IMGO_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_rrzo_] =
		ISP_RD32(REG_RRZO_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_aao_] =
		ISP_RD32(REG_AAO_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_afo_] =
		ISP_RD32(REG_AFO_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_lcso_] =
		ISP_RD32(REG_LCSO_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_ufeo_] =
		ISP_RD32(REG_UFEO_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_bpci_] =
		ISP_RD32(REG_BPCI_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_lsci_] =
		ISP_RD32(REG_LSCI_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_pdo_] =
		ISP_RD32(REG_PDO_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_pso_] =
		ISP_RD32(REG_PSO_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_pdi_] =
		ISP_RD32(REG_PDI_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_lmvo_] =
		ISP_RD32(REG_LMVO_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_flko_] =
		ISP_RD32(REG_FLKO_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_rsso_] =
		ISP_RD32(REG_RSSO_A_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_ufgo_] =
		ISP_RD32(REG_UFGO_ERR_STAT(p1_dev->isp_devs, regmodule));
	dmaerr[_rawi_] =
		ISP_RD32(REG_RAWI_ERR_STAT(p1_dev->isp_devs, ISP_UNI_A_IDX));

	IRQ_LOG_KEEPER(p1_dev, module, _LOG_ERR, "camsys:0x%x\n",
				ISP_RD32(ISP_CAMSYS_CONFIG_BASE(p1_dev->isp_devs)));

	IRQ_LOG_KEEPER(p1_dev, module, _LOG_ERR,
		"%s:IMGO:0x%x,RRZO:0x%x,AAO=0x%x,AFO=0x%x,LCSO=0x%x,UFEO=0x%x\n",
		       cam,
		       dmaerr[_imgo_],
		       dmaerr[_rrzo_],
		       dmaerr[_aao_],
		       dmaerr[_afo_],
		       dmaerr[_lcso_],
		       dmaerr[_ufeo_]);
	IRQ_LOG_KEEPER(p1_dev, module, _LOG_ERR,
		"%s:PDO=0x%x,PSO=0x%x\nEISO=0x%x,RSSO=0x%x,UFGO=0x%x,FLKO=0x%x\n",
		       cam,
		       dmaerr[_pdo_],
		       dmaerr[_pso_],
		       dmaerr[_lmvo_],
		       dmaerr[_rsso_],
		       dmaerr[_ufgo_],
		       dmaerr[_flko_]);
	IRQ_LOG_KEEPER(p1_dev, module, _LOG_ERR,
		       "%s:BPCI:0x%x,LSCI=0x%x,PDI=0x%x,RAWI=0x%x\n",
		       cam, dmaerr[_bpci_],
		       dmaerr[_lsci_],
		       dmaerr[_pdi_],
		       dmaerr[_rawi_]);
	p1_dev->isp_ctx.dmaerr_cam[module][_imgo_] |= dmaerr[_imgo_];
	p1_dev->isp_ctx.dmaerr_cam[module][_rrzo_] |= dmaerr[_rrzo_];
	p1_dev->isp_ctx.dmaerr_cam[module][_aao_] |= dmaerr[_aao_];
	p1_dev->isp_ctx.dmaerr_cam[module][_afo_] |= dmaerr[_afo_];
	p1_dev->isp_ctx.dmaerr_cam[module][_lcso_] |= dmaerr[_lcso_];
	p1_dev->isp_ctx.dmaerr_cam[module][_ufeo_] |= dmaerr[_ufeo_];
	p1_dev->isp_ctx.dmaerr_cam[module][_bpci_] |= dmaerr[_bpci_];
	p1_dev->isp_ctx.dmaerr_cam[module][_lsci_] |= dmaerr[_lsci_];
	p1_dev->isp_ctx.dmaerr_cam[module][_pdo_] |= dmaerr[_pdo_];
	p1_dev->isp_ctx.dmaerr_cam[module][_pso_] |= dmaerr[_pso_];
	p1_dev->isp_ctx.dmaerr_cam[module][_flko_] |= dmaerr[_flko_];
	p1_dev->isp_ctx.dmaerr_cam[module][_lmvo_] |= dmaerr[_lmvo_];
	p1_dev->isp_ctx.dmaerr_cam[module][_rsso_] |= dmaerr[_rsso_];
	p1_dev->isp_ctx.dmaerr_cam[module][_ufgo_] |= dmaerr[_ufgo_];
	p1_dev->isp_ctx.dmaerr_cam[module][_rawi_] |= dmaerr[_rawi_];
	p1_dev->isp_ctx.dmaerr_cam[module][_pdi_] |= dmaerr[_pdi_];

}

static inline int camsys_power_on(struct isp_p1_device *p1_dev)
{
	int ret;

	ret = pm_runtime_get_sync(p1_dev->isp_ctx.isp_clk.dev);
	if (ret)
		LOG_NOTICE("pm_runtime_get_sync fail %d", ret);
	return ret;
}

static inline int camsys_power_off(struct isp_p1_device *p1_dev)
{
	int ret;

	ret = pm_runtime_put_sync(p1_dev->isp_ctx.isp_clk.dev);
	if (ret)
		LOG_NOTICE("pm_runtime_put_sync fail %d", ret);
	return ret;
}

static inline void prepare_enable_ccf_clock(struct isp_p1_device *p1_dev)
{
	int ret;
	/* must keep this clk open order: */
	/* CG_SCP_SYS_DIS-> CG_DISP0_SMI_COMMON -> CG_SCP_SYS_ISP/CAM -> ISP clk */

	/* enable through smi API */
	LOG_INF("enable CG/MTCMOS through SMI CLK API\n");
	ret = mtk_smi_larb_get(p1_dev->isp_ctx.isp_clk.larbipu);
	if (ret)
		LOG_NOTICE("mtk_smi_larb_get larb3 fail %d", ret);

	ret = mtk_smi_larb_get(p1_dev->isp_ctx.isp_clk.larbcam);
	if (ret)
		LOG_NOTICE("mtk_smi_larb_get larb6 fail %d", ret);

	ret = clk_prepare_enable(p1_dev->isp_ctx.isp_clk.isp_scp_sys_dis);
	if (ret)
		LOG_NOTICE("cannot pre-en isp_scp_sys_dis clock\n");

	ret = clk_prepare_enable(p1_dev->isp_ctx.isp_clk.isp_scp_sys_isp);
	if (ret)
		LOG_NOTICE("cannot pre-en isp_scp_sys_isp clock\n");

	ret = clk_prepare_enable(p1_dev->isp_ctx.isp_clk.isp_scp_sys_cam);
	if (ret)
		LOG_NOTICE("cannot pre-en isp_scp_sys_cam clock\n");

	ret = clk_prepare_enable(p1_dev->isp_ctx.isp_clk.isp_cam_camsys);
	if (ret)
		LOG_NOTICE("cannot pre-en isp_cam_camsys clock\n");

	ret = clk_prepare_enable(p1_dev->isp_ctx.isp_clk.isp_cam_camtg);
	if (ret)
		LOG_NOTICE("cannot pre-en isp_cam_camtg clock\n");

}

static inline void disable_unprepare_ccf_clock(struct isp_p1_device *p1_dev)
{
	/* must keep this clk close order: */
	/* ISP clk -> CG_SCP_SYS_ISP/CAM -> CG_DISP0_SMI_COMMON -> CG_SCP_SYS_DIS*/

	clk_disable_unprepare(p1_dev->isp_ctx.isp_clk.isp_cam_camtg);
	clk_disable_unprepare(p1_dev->isp_ctx.isp_clk.isp_cam_camsys);
	clk_disable_unprepare(p1_dev->isp_ctx.isp_clk.isp_scp_sys_cam);
	clk_disable_unprepare(p1_dev->isp_ctx.isp_clk.isp_scp_sys_isp);
	clk_disable_unprepare(p1_dev->isp_ctx.isp_clk.isp_scp_sys_dis);

	LOG_INF("disable CG/MTCMOS through SMI CLK API\n");
	mtk_smi_larb_put(p1_dev->isp_ctx.isp_clk.larbcam);
	mtk_smi_larb_put(p1_dev->isp_ctx.isp_clk.larbipu);
}

/******* ISP P1 Character Driver ***********/
static void isp_enableclock(bool en, void *data)
{
	struct isp_p1_device *p1_dev =
				container_of(data, struct isp_p1_device, isp_ctx);

	LOG_INF("%s isp_dev: 0x%p\n", __func__, p1_dev);
	if (en) {
		/*CCF*/
		LOG_INF("CCF:prepare_enable clk\n");
		spin_lock(&(p1_dev->ispinfo.spinlockclock));
		p1_dev->isp_ctx.u4enableclockcount++;
		spin_unlock(&(p1_dev->ispinfo.spinlockclock));
		camsys_power_on(p1_dev);
		/* !!cannot be used in spinlock!! */
		prepare_enable_ccf_clock(p1_dev);
		/* Disable CAMSYS_HALT1_EN: */
		/*LSCI & BPCI, To avoid ISP halt keep arise */
		/* ALSK TBD */
		LOG_INF("NEED UPDATE CAMSYS_HALT1_EN: LSCI & BPCI SETTING\n");
	} else {		/* Disable clock. */
		LOG_INF("CCF:disable_unprepare clk\n");
		spin_lock(&(p1_dev->ispinfo.spinlockclock));
		if (p1_dev->isp_ctx.u4enableclockcount == 0) {
			spin_unlock(&(p1_dev->ispinfo.spinlockclock));
			LOG_INF("isp_dev->u4enableclockcount aleady be 0, do nothing\n");
			return;
		}

		p1_dev->isp_ctx.u4enableclockcount--;
		spin_unlock(&(p1_dev->ispinfo.spinlockclock));
		/* !!cannot be used in spinlock!! */
		disable_unprepare_ccf_clock(p1_dev);
		camsys_power_off(p1_dev);
	}
}

static int isp_wait_irq(struct isp_p1_device *p1_dev,
				struct isp_wait_irq_struct *WaitIrq)
{
	int ret = 0, timeout = WaitIrq->eventinfo.timeout;
	int evtuserkey = WaitIrq->eventinfo.userkey;
	enum ISP_ST_ENUM evtst_type = WaitIrq->eventinfo.st_type;
	enum ISP_IRQ_TYPE_ENUM irqtype = WaitIrq->type;
	unsigned int evtstatus = WaitIrq->eventinfo.stat_info;
	unsigned long flags;
	unsigned int irqStatus;

	int idx = my_get_pow_idx(evtstatus);
	struct timeval time_getrequest;
	struct timeval time_ready2return;
	bool freeze_passbysigcnt = false;
	unsigned long long sec = 0;
	unsigned long usec = 0;

	sec = cpu_clock(0);	/* ns */
	do_div(sec, 1000);	/* usec */
	usec = do_div(sec, 1000000);	/* sec and usec */
	time_getrequest.tv_usec = usec;
	time_getrequest.tv_sec = sec;

	if (irqtype >= ISP_IRQ_TYPE_MAX) {
		LOG_NOTICE("WaitIrq: type error(%d)\n", irqtype);
		return -EFAULT;
	}

	if (evtst_type >= ISP_IRQ_ST_MAX) {
		LOG_NOTICE("WaitIrq: st_type error(%d)\n", evtst_type);
		return -EFAULT;
	}

	if (evtuserkey >= MAX_IRQ_USERS ||
		evtuserkey < 0) {
		LOG_NOTICE("WaitIrq: userkey error(%d)\n", evtuserkey);
		return -EFAULT;
	}

	/* 1. wait type update */
	if (WaitIrq->eventinfo.clear_type == ISP_IRQ_CLEAR_STATUS) {
		spin_lock_irqsave(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);
		p1_dev->ispinfo.irqinfo.stat_info[irqtype][evtst_type][evtuserkey] &=
		    (~evtstatus);
		spin_unlock_irqrestore(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);
		return ret;
	}

	spin_lock_irqsave(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);
	if (evtstatus &
	    p1_dev->ispinfo.irqinfo.markedflag[irqtype][evtst_type][evtuserkey]) {
		spin_unlock_irqrestore(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);
			freeze_passbysigcnt = !(isp_getirqstate(p1_dev, irqtype, evtst_type,
								evtuserkey, evtstatus));
	} else {
		spin_unlock_irqrestore(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);
		if (WaitIrq->eventinfo.clear_type == ISP_IRQ_CLEAR_WAIT) {
			spin_lock_irqsave(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);
			if (p1_dev->ispinfo.irqinfo.stat_info[irqtype][evtst_type][evtuserkey] &
				evtstatus)
				p1_dev->ispinfo.irqinfo.stat_info[irqtype][evtst_type][evtuserkey] &=
				    (~evtstatus);
			spin_unlock_irqrestore(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);
		} else if (WaitIrq->eventinfo.clear_type == ISP_IRQ_CLEAR_ALL) {
			spin_lock_irqsave(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);
			p1_dev->ispinfo.irqinfo.stat_info[irqtype][evtst_type][evtuserkey] = 0;
			spin_unlock_irqrestore(&(p1_dev->ispinfo.spinlockirq[irqtype]),
					       flags);
		}
	}

	/* Store irqinfo status in here to redeuce time of spin_lock_irqsave */
	spin_lock_irqsave(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);
	irqStatus =
	    p1_dev->ispinfo.irqinfo.stat_info[irqtype][evtst_type][evtuserkey];
	spin_unlock_irqrestore(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);

	if (WaitIrq->eventinfo.clear_type == ISP_IRQ_CLEAR_NONE) {
		if (p1_dev->ispinfo.irqinfo.stat_info[irqtype][evtst_type][evtuserkey]
		    & evtstatus) {
			goto NON_CLEAR_WAIT;
		}
	}

	/* 2. start to wait signal */
	timeout = wait_event_interruptible_timeout(
							p1_dev->ispinfo.waitqueuehead[irqtype],
						   isp_getirqstate(p1_dev, irqtype,
								   evtst_type,
								   evtuserkey,
								   evtstatus),
						   isp_mstojiffies(timeout));
	/* check if user is interrupted by system signal */
	if ((timeout != 0)
	    &&
	    (!isp_getirqstate
	     (p1_dev, irqtype, evtst_type, evtuserkey,
	      evtstatus))) {
		LOG_DBG("interrupted by system signal,return value(%d)\n", timeout);
		LOG_DBG("irq irqtype/User/Sts(0x%x/%d/0x%x)\n",
			irqtype, evtuserkey, evtstatus);
		ret = -ERESTARTSYS;	/* actually it should be -ERESTARTSYS */
		goto EXIT;
	}
	/* timeout */
	if (timeout == 0) {
		/* Store irqinfo status in here to redeuce time of spin_lock_irqsave */
		spin_lock_irqsave(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);
		irqStatus =
		    p1_dev->ispinfo.irqinfo.stat_info[irqtype][evtst_type][evtuserkey];
		spin_unlock_irqrestore(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);

		LOG_NOTICE("ERRRR WaitIrq Clear(%d) irqtype(%d) StType(%d)",
			WaitIrq->eventinfo.clear_type, irqtype, evtst_type);
		LOG_NOTICE("Status(0x%08X) WaitStatus(0x%08X) timeout(%d) key(%d)\n",
			irqStatus, evtstatus, timeout, evtuserkey);

		ret = -EFAULT;
		goto EXIT;
	}

NON_CLEAR_WAIT:
	/* 3. get interrupt and update time related information that would be */
	/* return to user */
	/* do_gettimeofday(&time_ready2return); */
	sec = cpu_clock(0);	/* ns */
	do_div(sec, 1000);	/* usec */
	usec = do_div(sec, 1000000);	/* sec and usec */
	time_ready2return.tv_usec = usec;
	time_ready2return.tv_sec = sec;


	spin_lock_irqsave(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);
	p1_dev->ispinfo.irqinfo.stat_info[irqtype][evtst_type][evtuserkey]
	    &= (~evtstatus);	/* clear the status if someone get the irq */
	spin_unlock_irqrestore(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);

EXIT:
	/* 4. clear mark flag / reset marked time / reset time related infor */
	/* and passedby signal count */
	spin_lock_irqsave(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);
	if (evtstatus &
	    p1_dev->ispinfo.irqinfo.markedflag[irqtype][evtst_type][evtuserkey]) {
		p1_dev->ispinfo.irqinfo.markedflag[irqtype][evtst_type][evtuserkey] &=
		    (~evtstatus);
		p1_dev->ispinfo.irqinfo.markedtime_usec[irqtype][idx][evtuserkey] = 0;
		p1_dev->ispinfo.irqinfo.markedtime_sec[irqtype][idx][evtuserkey] = 0;
		p1_dev->ispinfo.irqinfo.passedbysigcnt[irqtype][idx][evtuserkey] = 0;
	}
	spin_unlock_irqrestore(&(p1_dev->ispinfo.spinlockirq[irqtype]), flags);


	return ret;
}

#ifdef ISP_HW_UT
int mtk_isp_config_ut(struct platform_device *pdev,
				struct p1_config_param *config_param)
{
	int ret = 0;
	struct isp_p1_device *p1_dev;
	struct mtk_isp_p1_ctx *isp_ctx;

	LOG_INF("[camera_isp]%s\n", __func__);

	p1_dev = get_p1_device(&pdev->dev);
	isp_ctx = &p1_dev->isp_ctx;

	isp_composer_hw_config(isp_ctx, config_param);
	return ret;
}
#endif

#ifdef ISP_HW_UT
static long isp_ioctl(struct file *pfile, unsigned int cmd,
				unsigned long param)
{
	int ret = 0;
	struct p1_config_param config_param;
	struct p1_frame_param frame_param;
	unsigned int stream_on;
	struct isp_p1_device *p1_dev = NULL;

	if (pfile->private_data == NULL) {
		LOG_NOTICE("private_data is NULL,(process, pid, tgid)=(%s, %d, %d)\n",
			   current->comm, current->pid, current->tgid);
		return -EFAULT;
	}
	p1_dev = get_p1device(pfile);
	switch (cmd) {
	case ISP_HW_UT_P1_CONFIG:
		LOG_DBG("%s ISP_HW_UT_P1_CONFIG\n", __func__);

		/* Maybe need to set clock PMQoS enable memory bandwidth PMQoS*/

		if (copy_from_user(&config_param,
			(void *)param,
			sizeof(struct p1_config_param)) != 0) {
			LOG_NOTICE("get module fail\n");
			ret = -EFAULT;
		} else {
			mtk_isp_config_ut(p1_dev->pdev, &config_param);
		}
		break;
	case ISP_HW_UT_P1_ENQUE:
		LOG_DBG("%s ISP_HW_UT_P1_ENQUE\n", __func__);
		if (copy_from_user(&frame_param,
			(void *)param,
			sizeof(struct p1_frame_param)) != 0) {
			LOG_NOTICE("get module fail\n");
			ret = -EFAULT;
		} else {
			struct mtk_isp_queue_work *framejob;

			framejob = kzalloc(sizeof(*framejob), GFP_ATOMIC);
			if (!framejob) {
				LOG_NOTICE("framejob is lost\n");
				break;
			}
			framejob->request_num = frame_param.magic_num;
			LOG_NOTICE("ISP_HW_UT_P1_ENQUE framejob->request_num=%d\n",
				   framejob->request_num);

			mutex_lock(&p1_dev->isp_ctx.p1_enqueue_list.queuelock);
			list_add_tail(&framejob->list_entry,
				      &p1_dev->isp_ctx.p1_enqueue_list.queue);
			p1_dev->isp_ctx.p1_enqueue_list.queueCnt++;
			mutex_unlock(&p1_dev->isp_ctx.p1_enqueue_list.queuelock);

			isp_composer_enqueue(&p1_dev->isp_ctx,
				&frame_param,
				VPU_ISP_FRAME);
		}
		break;
	case ISP_HW_UT_P1_STREAM_ON:
		LOG_DBG("%s ISP_HW_UT_P1_STREAM_ON\n", __func__);
		if (copy_from_user(&stream_on,
			(void *)param,
			sizeof(unsigned int)) != 0) {
			LOG_NOTICE("get stream_on from user fail\n");
			ret = -EFAULT;
		} else {
			if (stream_on == 1)
				mtk_isp_streamon(p1_dev->pdev, 1);
			else
				mtk_isp_streamoff(p1_dev->pdev, 0);
		}
		break;
	default:
		{
			LOG_NOTICE("Unknown cmd(%d)\n", cmd);
			ret = -EPERM;
			break;
		}
	}
	if (ret != 0)
		LOG_NOTICE("Fail, cmd(%d), pid(%d), (process, pid, tgid)=(%s, %d, %d)\n",
			   cmd,
			   p1_dev->puserinfo->pid,
			   current->comm,
			   current->pid,
			   current->tgid);
	return ret;
}
#endif

static int isp_open(struct inode *pinode, struct file *pfile)
{
	int ret = 0;
	unsigned int i, j;
	int q = 0, p = 0;
	struct isp_p1_device *p1_dev = NULL;

	p1_dev = get_p1device(pfile);

	LOG_DBG("- E. usercount: %d.\n", p1_dev->ispinfo.usercount);

	spin_lock(&(p1_dev->ispinfo.spinlockispref));

	p1_dev->puserinfo = NULL;
	p1_dev->puserinfo = kmalloc(sizeof(struct isp_user_info_struct),
							GFP_ATOMIC);
	if (p1_dev->puserinfo == NULL) {
		LOG_DBG("ERROR: kmalloc failed, (process, pid, tgid)=(%s, %d, %d)\n",
			current->comm, current->pid, current->tgid);
		ret = -ENOMEM;
	} else {
		p1_dev->puserinfo->pid = current->pid;
		p1_dev->puserinfo->tid = current->tgid;
	}
	LOG_DBG("%s ispp1dev->puserinfo:0x%p\n", __func__, p1_dev->puserinfo);

	if (p1_dev->ispinfo.usercount > 0) {
		p1_dev->ispinfo.usercount++;
		spin_unlock(&(p1_dev->ispinfo.spinlockispref));
		LOG_DBG("Curr usercount(%d)\n", p1_dev->ispinfo.usercount);
		LOG_DBG("(process, pid, tgid)=(%s, %d, %d),users exist\n",
			current->comm,
			current->pid,
			current->tgid);
		goto EXIT;
	} else {
		p1_dev->ispinfo.usercount++;
		spin_unlock(&(p1_dev->ispinfo.spinlockispref));

#if defined(CONFIG_LOG_TOO_MUCH_WARNING)
		/* kernel log limit to (current+150) lines per second */
		p1_dev->isp_ctx.pr_detect_count = get_detect_count();
		i = p1_dev->isp_ctx.pr_detect_count + 150;
		set_detect_count(i);
#endif
		LOG_DBG("Curr usercount(%d)\n", p1_dev->ispinfo.usercount);
		LOG_DBG(
			"(process, pid, tgid)=(%s, %d, %d),log_limit_line(%d), first user\n",
			current->comm,
			current->pid,
			current->tgid);
		LOG_DBG("log_limit_line(%d), first user\n", i);
	}

	/* do wait queue head init when re-enter in camera */
	for (i = 0; i < MAX_IRQ_USERS; i++) {
		p1_dev->isp_ctx.firstunusedirquserkey = 1;
		strncpy((void *)p1_dev->isp_ctx.irquserkey_userinfo[i].userName,
			"DefaultUserNametoAllocMem",
			USERKEY_STR_LEN);
		p1_dev->isp_ctx.irquserkey_userinfo[i].userKey = -1;
	}

	for (i = 0; i < ISP_IRQ_TYPE_MAX; i++) {
		for (j = 0; j < ISP_IRQ_ST_MAX; j++) {
			for (q = 0; q < MAX_IRQ_USERS; q++) {
				p1_dev->ispinfo.irqinfo.stat_info[i][j][q] = 0;
				p1_dev->ispinfo.irqinfo.markedflag[i][j][q] = 0;
				for (p = 0; p < 32; p++) {
					p1_dev->ispinfo.irqinfo.markedtime_sec[i][p][q] = 0;
					p1_dev->ispinfo.irqinfo.markedtime_usec[i][p][q] = 0;
					p1_dev->ispinfo.irqinfo.passedbysigcnt[i][p][q] = 0;
					p1_dev->ispinfo.irqinfo.lastestsigtime_sec[i][p] = 0;
					p1_dev->ispinfo.irqinfo.lastestsigtime_usec[i][p] = 0;
				}
			}
		}
	}
	/* reset backup regs */
	memset(p1_dev->isp_ctx.bkreg, 0,
			sizeof(struct _isp_bk_reg_t) * ISP_IRQ_TYPE_MAX);

#ifdef KERNEL_LOG
	p1_dev->ispinfo.debugmask = (ISP_DBG_INT);
#endif

EXIT:
	mtk_isp_open(p1_dev->pdev);
	LOG_INF("- X. ret: %d. usercount: %d. isp_dev->u4enableclockcount:%d\n",
		ret, p1_dev->ispinfo.usercount, p1_dev->isp_ctx.u4enableclockcount);


	LOG_INF("- X. ret: %d. usercount: %d. isp_dev->u4enableclockcount:%d\n",
		ret, p1_dev->ispinfo.usercount, p1_dev->isp_ctx.u4enableclockcount);

	return ret;

}

static int isp_release(struct inode *pinode, struct file *pfile)
{
	unsigned int i = 0;
	struct isp_p1_device *p1_dev = NULL;

	p1_dev = get_p1device(pfile);

	LOG_DBG("- E. usercount: %d.\n", p1_dev->ispinfo.usercount);

	LOG_DBG("%s ispp1dev->puserinfo:0x%p\n", __func__, p1_dev->puserinfo);

	if (p1_dev->puserinfo != NULL) {
		kfree(p1_dev->puserinfo);
		p1_dev->puserinfo = NULL;
	}

	spin_lock(&(p1_dev->ispinfo.spinlockispref));
	p1_dev->ispinfo.usercount--;
	if (p1_dev->ispinfo.usercount > 0) {
		spin_unlock(&(p1_dev->ispinfo.spinlockispref));
		LOG_DBG("Curr usercount(%d)\n", p1_dev->ispinfo.usercount);
		LOG_DBG("(process, pid, tgid)=(%s, %d, %d), users exist\n",
			current->comm,
			current->pid,
			current->tgid);
		goto EXIT;
	} else {
		spin_unlock(&(p1_dev->ispinfo.spinlockispref));
	}

	mtk_isp_release(p1_dev->pdev);
	/* AP is not expected to be dead. */
	/* The driver must releae the wakelock, otherwise the system will not enter */
	/* the power-saving mode */
	if (p1_dev->isp_ctx.waitLockct) {
		LOG_INF("wakelock disable!! cnt(%d)\n", p1_dev->isp_ctx.waitLockct);
#ifdef CONFIG_PM_WAKELOCKS
		__pm_relax(&p1_dev->isp_ctx.isp_wake_lock);
#else
		wake_unlock(&p1_dev->isp_ctx.isp_wake_lock);
#endif
		p1_dev->isp_ctx.waitLockct = 0;
	}
	/* reset */
	for (i = 0; i < MAX_IRQ_USERS; i++) {
		p1_dev->isp_ctx.firstunusedirquserkey = 1;
		strncpy((void *)p1_dev->isp_ctx.irquserkey_userinfo[i].userName,
			"DefaultUserNametoAllocMem",
			USERKEY_STR_LEN);
		p1_dev->isp_ctx.irquserkey_userinfo[i].userKey = -1;
	}

	/* reset backup regs */
	memset(p1_dev->isp_ctx.bkreg, 0,
		sizeof(struct _isp_bk_reg_t) * ISP_IRQ_TYPE_MAX);

	/* Disable clock.
	 *  1. clkmgr: isp_dev->u4enableclockcount=0, call clk_enable/disable
	 *  2. CCF: call clk_enable/disable every time
	 *     -> when p1_dev->ispinfo.usercount, disable all ISP clk
	 */
	spin_lock(&(p1_dev->ispinfo.spinlockclock));
	i = p1_dev->isp_ctx.u4enableclockcount;
	spin_unlock(&(p1_dev->ispinfo.spinlockclock));
	while (i > 0) {
		isp_enableclock(MFALSE, &p1_dev->isp_ctx);
		i--;
	}

EXIT:

	LOG_INF("- X. usercount: %d. isp_dev->u4enableclockcount:%d\n",
		p1_dev->ispinfo.usercount,
		p1_dev->isp_ctx.u4enableclockcount);
	return 0;
}

static const struct file_operations ispfileoper = {
	.owner = THIS_MODULE,
	.open = isp_open,
	.release = isp_release,
#ifdef ISP_HW_UT
	.unlocked_ioctl = isp_ioctl,
#endif
};

static inline void isp_unreg_char_dev(struct isp_p1_device *p1_dev)
{
	LOG_DBG("- %s E.", __func__);
	/* Release char driver */
	if (p1_dev->pispchardrv != NULL) {
		cdev_del(p1_dev->pispchardrv);
		p1_dev->pispchardrv = NULL;
	}

	unregister_chrdev_region(p1_dev->ispdevno, 1);
}

static inline int isp_reg_char_dev(struct isp_p1_device *p1_dev)
{
	int ret = 0;

	LOG_DBG("- %s E.\n", __func__);
	ret = alloc_chrdev_region(&p1_dev->ispdevno, 0, 1, ISP_DEV_NAME);
	if ((ret) < 0) {
		LOG_NOTICE("alloc_chrdev_region failed, %d\n", ret);
		return ret;
	}
	/* Allocate driver */
	p1_dev->pispchardrv = cdev_alloc();
	if (p1_dev->pispchardrv == NULL) {
		LOG_NOTICE("cdev_alloc failed\n");
		ret = -ENOMEM;
		goto EXIT;
	}
	/* Attatch file operation. */
	cdev_init(p1_dev->pispchardrv, &ispfileoper);

	p1_dev->pispchardrv->owner = THIS_MODULE;
	/* Add to system */
	ret = cdev_add(p1_dev->pispchardrv, p1_dev->ispdevno, 1);
	if ((ret) < 0) {
		LOG_NOTICE("Attatch file operation failed, %d\n", ret);
		goto EXIT;
	}

EXIT:
	if (ret < 0)
		isp_unreg_char_dev(p1_dev);

	LOG_DBG("- X.\n");
	return ret;
}

static struct mtk_isp_ctx_desc mtk_isp_ctx_desc_p1
	= {"proc_device_camisp", mtk_isp_ctx_p1_init,};

static int isp_probe(struct platform_device *pdev)
{
	int ret = 0;
	int i = 0, j = 0;
	unsigned char n;
	unsigned int irq_info[3];	/* Record interrupts info from device tree */
	void *tmp;
	struct mtk_isp_p1_drv_data *p1_drv;
	struct isp_p1_device *p1_dev = NULL;
	struct mtk_isp_p1_ctx *isp_ctx;
	struct isp_device *isp_dev = NULL;
	struct device *dev = NULL;

	LOG_INF("- E. ISP driver probe.\n");

	/* Get platform_device parameters */
	if (pdev == NULL) {
		dev_err(&pdev->dev, "pdev is NULL\n");
		return -ENXIO;
	}

	if (strcmp(pdev->dev.of_node->name, "camisp") == 0) {

		p1_drv = devm_kzalloc(&pdev->dev, sizeof(*p1_drv), GFP_KERNEL);
		dev_set_drvdata(&pdev->dev, p1_drv);

		p1_dev = &p1_drv->p1_dev;
		isp_ctx = &p1_dev->isp_ctx;
		atomic_set(&p1_dev->isp_ctx.nr_isp_devs, 0);
		platform_set_drvdata(pdev, p1_dev);

		p1_dev->pdev = pdev;
		p1_dev->mdev.minor = MISC_DYNAMIC_MINOR;
		p1_dev->mdev.name = ISP_DEV_NAME;
		p1_dev->mdev.fops	= &ispfileoper;
		p1_dev->mdev.parent = NULL;

		ret = misc_register(&p1_dev->mdev);
		if (ret)
			LOG_NOTICE("cannot misc_register\n");

		for (i = 0; i < ISP_DEV_NODE_NUM; i++)
			p1_dev->isp_ctx.suspnedrecord[i] = 0;

		p1_dev->isp_ctx.firstunusedirquserkey = 1;
		atomic_set(&p1_dev->isp_ctx.u4devnodect, 0);

		/* isr log */
		if (PAGE_SIZE <
			((ISP_IRQ_TYPE_MAX *
			NORMAL_STR_LEN * ((DBG_PAGE + INF_PAGE + ERR_PAGE) + 1)))) {
			i = 0;
			while (i <
			((ISP_IRQ_TYPE_MAX * NORMAL_STR_LEN *
				((DBG_PAGE + INF_PAGE + ERR_PAGE) + 1))))
				i += PAGE_SIZE;

		} else {
			i = PAGE_SIZE;
		}
		p1_dev->isp_ctx.plog_kmalloc = kmalloc(i, GFP_KERNEL);
		if ((p1_dev->isp_ctx.plog_kmalloc) == NULL) {
			LOG_NOTICE("mem not enough\n");
			return -ENOMEM;
		}
		memset(p1_dev->isp_ctx.plog_kmalloc, 0x00, i);
		tmp = p1_dev->isp_ctx.plog_kmalloc;
		for (j = 0; j < ISP_IRQ_TYPE_MAX; j++) {
			p1_dev->isp_ctx.svlog[j]._str[_LOG_DBG] = (char *)tmp;
			tmp = (void *)((char *)tmp + (NORMAL_STR_LEN * DBG_PAGE));
			p1_dev->isp_ctx.svlog[j]._str[_LOG_INF] = (char *)tmp;
			tmp = (void *)((char *)tmp + (NORMAL_STR_LEN * INF_PAGE));
			p1_dev->isp_ctx.svlog[j]._str[_LOG_ERR] = (char *)tmp;
			tmp = (void *)((char *)tmp + (NORMAL_STR_LEN * ERR_PAGE));
		}
		/* log buffer ,in case of overflow */
		tmp = (void *)((char *)tmp + NORMAL_STR_LEN);

	} else {
		struct device_node *pnode = of_find_node_by_name(NULL, "camsys");

		if (pnode != NULL) {
			struct platform_device *pdev = of_find_device_by_node(pnode);

			p1_dev = get_p1_device(&pdev->dev);
			isp_ctx = &p1_dev->isp_ctx;
		} else {
			LOG_INF("pnode == NULL");
			return ret;
		}
	}


	atomic_inc(&p1_dev->isp_ctx.nr_isp_devs);
	atomic_inc(&p1_dev->isp_ctx.u4devnodect);

	p1_dev->isp_devs =
	    krealloc(p1_dev->isp_devs,
			sizeof(struct isp_device) * atomic_read(&p1_dev->isp_ctx.nr_isp_devs),
			GFP_KERNEL);
	if (!p1_dev->isp_devs) {
		dev_err(&pdev->dev, "Unable to allocate isp_devs\n");
		return -ENOMEM;
	}

	isp_dev = &(p1_dev->isp_devs[atomic_read(&p1_dev->isp_ctx.nr_isp_devs) - 1]);
	isp_dev->dev = &pdev->dev;

	/* iomap registers */
	isp_dev->regs = of_iomap(pdev->dev.of_node, 0);
	if (!isp_dev->regs) {
		dev_err(&pdev->dev,
			"Unable to ioremap regs, of_iomap fail, nr_isp_devs=%d, devnode(%s).\n",
			atomic_read(&p1_dev->isp_ctx.nr_isp_devs), pdev->dev.of_node->name);
		return -ENOMEM;
	}

	LOG_INF("nr_isp_devs=%d, devnode(%s), map_addr=0x%lx\n",
		atomic_read(&p1_dev->isp_ctx.nr_isp_devs), pdev->dev.of_node->name,
		(unsigned long)isp_dev->regs);

	/* get IRQ ID and request IRQ */
	isp_dev->irq = irq_of_parse_and_map(pdev->dev.of_node, 0);

	if (isp_dev->irq > 0) {
		/* Get IRQ Flag from device node */
		if (of_property_read_u32_array
		    (pdev->dev.of_node, "interrupts", irq_info, ARRAY_SIZE(irq_info))) {
			dev_err(&pdev->dev, "get irq flags from DTS fail!!\n");
			return -ENODEV;
		}

		for (i = 0; i < ISP_IRQ_TYPE_MAX; i++) {
			if ((strcmp(pdev->dev.of_node->name,
				irq_cb_tbl[i].device_name) == 0) &&
			    (irq_cb_tbl[i].isr_fp != NULL)) {

				ret = request_irq(isp_dev->irq,
						(irq_handler_t) irq_cb_tbl[i].isr_fp, irq_info[2],
						(const char *)irq_cb_tbl[i].device_name, isp_ctx);
				if (ret) {
					dev_err(&pdev->dev,
						"request_irq fail, nr_isp_devs=%d, devnode(%s)\n",
						atomic_read(&p1_dev->isp_ctx.nr_isp_devs),
						pdev->dev.of_node->name);
					dev_err(&pdev->dev, "irq=%d, ISR: %s\n",
						isp_dev->irq,
						irq_cb_tbl[i].device_name);
					return ret;
				}

				LOG_INF("nr_isp_devs=%d, devnode(%s), irq=%d, ISR: %s\n",
					atomic_read(&p1_dev->isp_ctx.nr_isp_devs),
					pdev->dev.of_node->name,
					isp_dev->irq, irq_cb_tbl[i].device_name);
				break;
			}
		}

		if (i >= ISP_IRQ_TYPE_MAX) {
			LOG_INF("No corresponding ISR!!: nr_isp_devs=%d, devnode(%s)\n",
				atomic_read(&p1_dev->isp_ctx.nr_isp_devs),
				pdev->dev.of_node->name);
			LOG_INF("irq=%d\n", isp_dev->irq);
		}
	} else {
		LOG_INF("No IRQ!!: nr_isp_devs=%d, devnode(%s), irq=%d\n",
			atomic_read(&p1_dev->isp_ctx.nr_isp_devs),
			pdev->dev.of_node->name,
			isp_dev->irq);
	}

	/* Only register char driver in the 1st time */
	if (atomic_read(&p1_dev->isp_ctx.nr_isp_devs) == 1) {
		struct platform_device *pDevTmp = pdev;
		struct device_node *node;

		/* Register char driver */
		ret = isp_reg_char_dev(p1_dev);
		if ((ret)) {
			dev_err(&pdev->dev, "register char failed\n");
			return ret;
		}

		/* Create class register */
		p1_dev->pispclass = class_create(THIS_MODULE, "ispdrv");
		if (IS_ERR(p1_dev->pispclass)) {
			ret = PTR_ERR(p1_dev->pispclass);
			LOG_NOTICE("Unable to create class, err = %d\n", ret);
			goto EXIT;
		}
		dev = device_create(p1_dev->pispclass,
						NULL,
						p1_dev->ispdevno,
						NULL,
						ISP_DEV_NAME);

		if (IS_ERR(dev)) {
			ret = PTR_ERR(dev);
			dev_err(&pdev->dev, "Failed to create device: /dev/%s, err = %d\n",
				ISP_DEV_NAME, ret);
			goto EXIT;
		}

		/* Init spinlocks */
		spin_lock_init(&(p1_dev->ispinfo.spinlockispref));
		spin_lock_init(&(p1_dev->ispinfo.spinlockisp));
		for (n = 0; n < ISP_IRQ_TYPE_MAX; n++) {
			spin_lock_init(&(p1_dev->ispinfo.spinlockirq[n]));
			spin_lock_init(&(p1_dev->ispinfo.spinlockirqcnt[n]));
		}
		spin_lock_init(&(p1_dev->ispinfo.spinlockrtbc));
		spin_lock_init(&(p1_dev->ispinfo.spinlockclock));

		/* CCF */
		dev = &pDevTmp->dev;

		node = of_parse_phandle(dev->of_node, "mediatek,larb", 3);
		if (!node) {
			LOG_NOTICE("no mediatek,larb found");
			return -ENXIO;
		}
		pDevTmp = of_find_device_by_node(node);
		if (!pDevTmp) {
			LOG_NOTICE("no mediatek,larb device found");
			return -ENXIO;
		}
		p1_dev->isp_ctx.isp_clk.larbipu = &pDevTmp->dev;

		node = of_parse_phandle(dev->of_node, "mediatek,larb", 6);
		if (!node) {
			LOG_NOTICE("no mediatek,larb found");
			return -ENXIO;
		}

		pDevTmp = of_find_device_by_node(node);
		if (!pDevTmp) {
			LOG_NOTICE("no mediatek,larb device found");
			return -ENXIO;
		}

		p1_dev->isp_ctx.isp_clk.larbcam = &pDevTmp->dev;
		p1_dev->isp_ctx.isp_clk.dev = &pdev->dev;

		p1_dev->isp_ctx.isp_clk.isp_scp_sys_dis =
			devm_clk_get(&pdev->dev, "isp_scp_sys_dis");
		p1_dev->isp_ctx.isp_clk.isp_scp_sys_isp =
			devm_clk_get(&pdev->dev, "isp_scp_sys_isp");
		p1_dev->isp_ctx.isp_clk.isp_scp_sys_cam =
			devm_clk_get(&pdev->dev, "isp_scp_sys_cam");
		p1_dev->isp_ctx.isp_clk.isp_cam_camsys =
			devm_clk_get(&pdev->dev, "CAMSYS_CAM_CGPDN");
		p1_dev->isp_ctx.isp_clk.isp_cam_camtg =
			devm_clk_get(&pdev->dev, "CAMSYS_CAMTG_CGPDN");

		if (IS_ERR(p1_dev->isp_ctx.isp_clk.isp_scp_sys_dis)) {
			LOG_NOTICE("cannot get isp_scp_sys_dis clock\n");
			return PTR_ERR(p1_dev->isp_ctx.isp_clk.isp_scp_sys_dis);
		}
		if (IS_ERR(p1_dev->isp_ctx.isp_clk.isp_scp_sys_isp)) {
			LOG_NOTICE("cannot get isp_scp_sys_isp clock\n");
			return PTR_ERR(p1_dev->isp_ctx.isp_clk.isp_scp_sys_isp);
		}
		if (IS_ERR(p1_dev->isp_ctx.isp_clk.isp_scp_sys_cam)) {
			LOG_NOTICE("cannot get isp_scp_sys_cam clock\n");
			return PTR_ERR(p1_dev->isp_ctx.isp_clk.isp_scp_sys_cam);
		}
		if (IS_ERR(p1_dev->isp_ctx.isp_clk.isp_cam_camsys)) {
			LOG_NOTICE("cannot get isp_cam_camsys clock\n");
			return PTR_ERR(p1_dev->isp_ctx.isp_clk.isp_cam_camsys);
		}
		if (IS_ERR(p1_dev->isp_ctx.isp_clk.isp_cam_camtg)) {
			LOG_NOTICE("cannot get isp_cam_camtg clock\n");
			return PTR_ERR(p1_dev->isp_ctx.isp_clk.isp_cam_camtg);
		}

		for (i = 0; i < ISP_IRQ_TYPE_MAX; i++)
			init_waitqueue_head(&p1_dev->ispinfo.waitqueuehead[i]);
#ifdef CONFIG_PM_WAKELOCKS
		wakeup_source_init(&p1_dev->isp_ctx.isp_wake_lock,
			"isp_lock_wakelock");
#else
		wake_lock_init(&p1_dev->isp_ctx.isp_wake_lock, WAKE_LOCK_SUSPEND,
			"isp_lock_wakelock");
#endif

		for (i = 0; i < ISP_IRQ_TYPE_MAX; i++)
			tasklet_init(isp_tasklet[i].pisp_tkt, isp_tasklet[i].tkt_cb, 0);

		for (i = 0; i < ISP_IRQ_TYPE_MAX; i++) {
			isp_workque[i].module = i;
			memset((void *)&(isp_workque[i].isp_bh_work), 0,
			       sizeof(isp_workque[i].isp_bh_work));
			INIT_WORK(&(isp_workque[i].isp_bh_work), isp_bh_workqueue);
		}

		/* Init p1_dev->isp_ctx.ispinfo */
		spin_lock(&(p1_dev->ispinfo.spinlockispref));
		p1_dev->ispinfo.usercount = 0;
		spin_unlock(&(p1_dev->ispinfo.spinlockispref));
		p1_dev->ispinfo.irqinfo.mask[ISP_IRQ_TYPE_CAMA_ST][SIGNAL_INT] =
			INT_ST_MASK_CAM;
		p1_dev->ispinfo.irqinfo.mask[ISP_IRQ_TYPE_CAMB_ST][SIGNAL_INT] =
			INT_ST_MASK_CAM;
		/* only cam have warning mask */
		p1_dev->ispinfo.irqinfo.warnmask[ISP_IRQ_TYPE_CAMA_ST][SIGNAL_INT] =
		    INT_ST_MASK_CAM_WARN;
		p1_dev->ispinfo.irqinfo.warnmask[ISP_IRQ_TYPE_CAMB_ST][SIGNAL_INT] =
		    INT_ST_MASK_CAM_WARN;

		p1_dev->ispinfo.irqinfo.errmask[ISP_IRQ_TYPE_CAMA_ST][SIGNAL_INT] =
		    INT_ST_MASK_CAM_ERR;
		p1_dev->ispinfo.irqinfo.errmask[ISP_IRQ_TYPE_CAMB_ST][SIGNAL_INT] =
		    INT_ST_MASK_CAM_ERR;

		/* Init irqcntinfo */
		for (i = 0; i < ISP_IRQ_TYPE_MAX; i++) {
			for (j = 0; j < ISP_ISR_MAX_NUM; j++) {
				p1_dev->ispinfo.irqcntinfo.m_err_int_cnt[i][j] = 0;
				p1_dev->ispinfo.irqcntinfo.m_warn_int_cnt[i][j] = 0;
			}
			p1_dev->ispinfo.irqcntinfo.m_err_int_mark[i] = 0;
			p1_dev->ispinfo.irqcntinfo.m_warn_int_mark[i] = 0;

			p1_dev->ispinfo.irqcntinfo.m_int_usec[i] = 0;
		}

EXIT:
		if (ret < 0)
			isp_unreg_char_dev(p1_dev);

	}

	/* initialize the v4l2 common part */
	ret = mtk_isp_dev_core_init(pdev, &p1_drv->isp_dev, &mtk_isp_ctx_desc_p1);

	if (ret)
		dev_err(&pdev->dev, "P1 v4l2 common part init failed: %d\n", ret);

	LOG_INF("- X. ISP driver probe.\n");

	return ret;
}

static int isp_remove(struct platform_device *pdev)
{
	/*    struct resource *pRes; */
	int irqnum;
	int i;
	struct isp_p1_device *p1_dev = NULL;
	struct mtk_isp_p1_drv_data *drv_data =
		dev_get_drvdata(&pdev->dev);

	if (drv_data) {
		mtk_isp_dev_core_release(pdev, &drv_data->isp_dev);
		p1_dev = &drv_data->p1_dev;
	} else {
		dev_err(&pdev->dev, "Can't find p1 driver data\n");
		return -EINVAL;
	}

	pm_runtime_disable(&pdev->dev);

	LOG_DBG("- E.\n");
	/* unregister char driver. */
	isp_unreg_char_dev(p1_dev);

	/* Release IRQ */
	disable_irq(p1_dev->ispinfo.irqnum);
	irqnum = platform_get_irq(pdev, 0);
	free_irq(irqnum, NULL);

	/* kill tasklet */
	for (i = 0; i < ISP_IRQ_TYPE_MAX; i++)
		tasklet_kill(isp_tasklet[i].pisp_tkt);

	device_destroy(p1_dev->pispclass, p1_dev->ispdevno);
	class_destroy(p1_dev->pispclass);
	p1_dev->pispclass = NULL;

	/* free the memory areas */
	kfree(p1_dev->isp_ctx.plog_kmalloc);

	misc_deregister(&p1_dev->mdev);
	kfree(p1_dev);

	return 0;
}

static int isp_suspend(struct platform_device *pdev, pm_message_t Mesg)
{
	unsigned int regVal;
	int irqtype, ret, module;
	char moduleName[128];

	unsigned int regtgst, loopCnt;
	struct isp_wait_irq_struct waitirq;
	ktime_t time;
	unsigned long long sec = 0, m_sec = 0;
	unsigned long long timeoutMs = 500000000;	/*500ms */
	struct isp_p1_device *p1_dev;

	p1_dev = get_p1_device(&pdev->dev);
	ret = 0;
	module = -1;
	strncpy(moduleName, pdev->dev.of_node->name, 127);

	atomic_dec(&p1_dev->isp_ctx.u4devnodect);

	/*
	 * Check clock counter instead of check p1_dev->isp_ctx.ispinfo.usercount
	 * for ensuring current clocks are on or off
	 */
	spin_lock(&(p1_dev->ispinfo.spinlockclock));
	if (!p1_dev->isp_ctx.u4enableclockcount) {
		spin_unlock(&(p1_dev->ispinfo.spinlockclock));
		if (strcmp(moduleName,
				irq_cb_tbl[ISP_IRQ_TYPE_CAMA_ST].device_name) == 0) {
			LOG_DBG("%s - X. usercount=%d,wakelock:%d,devct:%d\n", moduleName,
				p1_dev->ispinfo.usercount, p1_dev->isp_ctx.u4enableclockcount,
				atomic_read(&p1_dev->isp_ctx.u4devnodect));
		} else if (p1_dev->ispinfo.usercount != 0) {
			LOG_INF("%s - X. usercount=%d\n",
			     moduleName,
			     p1_dev->ispinfo.usercount);
			LOG_INF("isp_dev->u4enableclockcount=0, wakelock:%d,devct:%d\n",
			     p1_dev->isp_ctx.u4enableclockcount,
			     atomic_read(&p1_dev->isp_ctx.u4devnodect));
		}

		return ret;
	}
	spin_unlock(&(p1_dev->ispinfo.spinlockclock));

	for (irqtype = 0; irqtype < ISP_IRQ_TYPE_MAX; irqtype++) {
		if (strcmp(moduleName, irq_cb_tbl[irqtype].device_name) == 0)
			break;
	}

	switch (irqtype) {
	case ISP_IRQ_TYPE_CAMA_ST:
		module = ISP_CAM_A_IDX;
		break;
	case ISP_IRQ_TYPE_CAMB_ST:
		module = ISP_CAM_B_IDX;
		break;
	case ISP_IRQ_TYPE_CAMC_ST:
		module = ISP_CAM_C_IDX;
		break;
	case ISP_IRQ_TYPE_MAX:
		LOG_NOTICE("dev name is not found (%s)\n", moduleName);
		break;
	case ISP_IRQ_TYPE_UNIA_ST:
	default:
		break;
	}

	if (module < 0)
		goto EXIT;

	regVal = ISP_RD32(REG_TG_VF_CON(p1_dev->isp_devs, module));

	if (regVal & 0x01) {
		LOG_INF("%s_suspend,disable VF,wakelock:%d,clk:%d,devct:%d\n",
			moduleName,
			p1_dev->isp_ctx.waitLockct,
			p1_dev->isp_ctx.u4enableclockcount,
			atomic_read(&p1_dev->isp_ctx.u4devnodect));
		p1_dev->isp_ctx.suspnedrecord[module] = 1;
		/* disable VF */
		ISP_WR32(REG_TG_VF_CON(p1_dev->isp_devs, module),
			(regVal & (~0x01)));

		/* wait TG idle */
		loopCnt = 3;
		waitirq.type = irqtype;
		waitirq.eventinfo.clear_type = ISP_IRQ_CLEAR_WAIT;
		waitirq.eventinfo.stat_info = VS_INT_ST;
		waitirq.eventinfo.st_type = SIGNAL_INT;
		waitirq.eventinfo.timeout = 0x100;
		waitirq.eventinfo.userkey = 0x0;
		waitirq.bdumpreg = 0;

		do {
			regtgst =
				(ISP_RD32(REG_TG_INTER_ST(p1_dev->isp_devs, module)) &
					0x00003F00) >> 8;
			if (regtgst == 1)
				break;

			LOG_INF("%s: wait 1VD (%d)\n", moduleName, loopCnt);
			ret = isp_wait_irq(p1_dev, &waitirq);
			/* first wait is clear wait, others are non-clear wait */
			waitirq.eventinfo.clear_type = ISP_IRQ_CLEAR_NONE;
		} while (--loopCnt);

		if (-ERESTARTSYS == ret) {
			LOG_INF("%s: interrupt by system signal, wait idle\n", moduleName);
			/* timer */
			time = ktime_get();
			m_sec = time;

			while (regtgst != 1) {
				regtgst =
					(ISP_RD32(REG_TG_INTER_ST(p1_dev->isp_devs, module)) &
						0x00003F00) >> 8;
				/*timer */
				time = ktime_get();
				sec = time;
				/* wait time>timeoutMs, break */
				if ((sec - m_sec) > timeoutMs)
					break;
			}
			if (regtgst == 1)
				LOG_INF("%s: wait idle done\n", moduleName);
			else
				LOG_INF("%s: wait idle timeout(%lld)\n",
					moduleName, (sec - m_sec));
		}

		/*
		 * backup: frame CNT
		 * After VF enable, The frame count will be 0 at next VD;
		 * if it has P1_DON after set vf disable, p1_dev->isp_ctx.bkreg
		 * no need to add 1
		 */
		regtgst = ISP_RD32_TG_CAM_FRM_CNT(p1_dev, irqtype, module);
		p1_dev->isp_ctx.bkreg[irqtype].cam_tg_inter_st = regtgst;
		regVal = ISP_RD32(REG_TG_SEN_MODE(p1_dev->isp_devs, module));
		ISP_WR32(REG_TG_SEN_MODE(p1_dev->isp_devs, module),
				(regVal & (~0x01)));
	} else {
		LOG_INF("%s_suspend,wakelock:%d,clk:%d,devct:%d\n",
			moduleName, p1_dev->isp_ctx.waitLockct,
			p1_dev->isp_ctx.u4enableclockcount,
			atomic_read(&p1_dev->isp_ctx.u4devnodect));
		p1_dev->isp_ctx.suspnedrecord[module] = 0;
	}

EXIT:
	/* last dev node will disable clk "isp_dev->u4enableclockcount" times */
	if (!atomic_read(&p1_dev->isp_ctx.u4devnodect)) {
		spin_lock(&(p1_dev->ispinfo.spinlockclock));
		loopCnt = p1_dev->isp_ctx.u4enableclockcount;
		spin_unlock(&(p1_dev->ispinfo.spinlockclock));

		LOG_INF("%s - X. wakelock:%d, last dev node,disable clk:%d\n",
			moduleName, p1_dev->isp_ctx.waitLockct, loopCnt);
		while (loopCnt > 0) {
			isp_enableclock(MFALSE, &p1_dev->isp_ctx);
			loopCnt--;
		}
	}

	return 0;
}

static int isp_resume(struct platform_device *pdev)
{
	unsigned int regVal;
	int irqtype, ret, module;
	char moduleName[128];
	struct isp_p1_device *p1_dev;

	p1_dev = get_p1_device(&pdev->dev);
	ret = 0;
	module = -1;
	strncpy(moduleName, pdev->dev.of_node->name, 127);

	/* update device node count */
	atomic_inc(&p1_dev->isp_ctx.u4devnodect);

	if (p1_dev->ispinfo.usercount == 0) {
		/* Only print cama log */
		if (strcmp(moduleName,
			irq_cb_tbl[ISP_IRQ_TYPE_CAMA_ST].device_name) == 0)
			LOG_DBG("%s - X. usercount=0\n", moduleName);

		return 0;
	}

	for (irqtype = 0; irqtype < ISP_IRQ_TYPE_MAX; irqtype++) {
		if (strcmp(moduleName, irq_cb_tbl[irqtype].device_name) == 0)
			break;
	}

	switch (irqtype) {
	case ISP_IRQ_TYPE_CAMA_ST:
		module = ISP_CAM_A_IDX;
		break;
	case ISP_IRQ_TYPE_CAMB_ST:
		module = ISP_CAM_B_IDX;
		break;
	case ISP_IRQ_TYPE_CAMC_ST:
		module = ISP_CAM_C_IDX;
		break;
	case ISP_IRQ_TYPE_MAX:
		LOG_NOTICE("dev name is not found (%s)\n", moduleName);
		break;
	case ISP_IRQ_TYPE_UNIA_ST:
	default:
		break;
	}

	if (module < 0)
		return ret;

	isp_enableclock(MTRUE, &p1_dev->isp_ctx);

	if (p1_dev->isp_ctx.suspnedrecord[module]) {
		LOG_INF("%s_resume,enable VF,wakelock:%d,clk:%d,devct:%d\n", moduleName,
			p1_dev->isp_ctx.waitLockct, p1_dev->isp_ctx.u4enableclockcount,
			atomic_read(&p1_dev->isp_ctx.u4devnodect));
		p1_dev->isp_ctx.suspnedrecord[module] = 0;

		/*cmos */
		regVal = ISP_RD32(REG_TG_SEN_MODE(p1_dev->isp_devs, module));
		ISP_WR32(REG_TG_SEN_MODE(p1_dev->isp_devs, module),
				(regVal | 0x01));
		/*vf */
		regVal = ISP_RD32(REG_TG_VF_CON(p1_dev->isp_devs, module));
		ISP_WR32(REG_TG_VF_CON(p1_dev->isp_devs, module), (regVal | 0x01));
	} else {
		LOG_INF("%s_resume,wakelock:%d,clk:%d,devct:%d\n", moduleName,
			p1_dev->isp_ctx.waitLockct, p1_dev->isp_ctx.u4enableclockcount,
			atomic_read(&p1_dev->isp_ctx.u4devnodect));
	}

	return 0;
}

/* power management */
#ifdef CONFIG_PM
int isp_pm_suspend(struct device *device)
{
	struct platform_device *pdev = to_platform_device(device);

	WARN_ON(pdev == NULL);

	return isp_suspend(pdev, PMSG_SUSPEND);
}

int isp_pm_resume(struct device *device)
{
	struct platform_device *pdev = to_platform_device(device);

	WARN_ON(pdev == NULL);

	return isp_resume(pdev);
}

int isp_pm_restore_noirq(struct device *device)
{
	return 0;
}
#else
#define isp_pm_suspend NULL
#define isp_pm_resume  NULL
#define isp_pm_restore_noirq NULL
#endif

void irq_int_err_check_cam(struct isp_p1_device *p1_dev,
				unsigned int warnstatus,
				unsigned int errstatus,
				unsigned int warntwo,
				enum ISP_IRQ_TYPE_ENUM module)
{
	/* ERR print */
	if (errstatus) {
		switch (module) {
		case ISP_IRQ_TYPE_CAMA_ST:
			p1_dev->isp_ctx.ispintstatus[ISP_IRQ_TYPE_CAMA_ST].ispinterr |=
			    (errstatus | warnstatus);
			p1_dev->isp_ctx.ispintstatus[ISP_IRQ_TYPE_CAMA_ST].ispint3err |=
				(warntwo);
			IRQ_LOG_KEEPER(p1_dev, module, _LOG_ERR,
				       "CAM_A:raw_int_err:0x%x_0x%x, raw_int3_err:0x%x\n",
				       warnstatus, errstatus, warntwo);

			/* DMA ERR print */
			if (errstatus & DMA_ERR_ST)
				isp_dumpdmadeepdbg(p1_dev, module);

			break;
		case ISP_IRQ_TYPE_CAMB_ST:
			p1_dev->isp_ctx.ispintstatus[ISP_IRQ_TYPE_CAMB_ST].ispinterr |=
			    (errstatus | warnstatus);
			p1_dev->isp_ctx.ispintstatus[ISP_IRQ_TYPE_CAMB_ST].ispint3err |=
				(warntwo);
			IRQ_LOG_KEEPER(p1_dev, module, _LOG_ERR,
				       "CAM_B:raw_int_err:0x%x_0x%x, raw_int3_err:0x%x\n",
				       warnstatus, errstatus, warntwo);

			/* DMA ERR print */
			if (errstatus & DMA_ERR_ST)
				isp_dumpdmadeepdbg(p1_dev, module);

			break;
		default:
			break;
		}
	}
}

enum CAM_FrameST irq_cam_frame_status(struct isp_p1_device *p1_dev,
						enum ISP_DEV_NODE_ENUM module,
						enum ISP_IRQ_TYPE_ENUM irq_mod,
						unsigned int delayCheck)
{
	int dma_map[_cam_max_] = {
		/* 0,  1,  2,  3,  4,  5,  6,  7,  8,  9, */
		0,		/* _imgo_ */
		1,		/* _rrzo_ */
		2,		/* _ufeo_ */
		-1,		/* _aao_ */
		-1,		/* _af_statistic_ */
		3,		/* _lcso_ */
		-1,		/* _pdo_ */
		4,		/* _lmvo_ */
		-1,		/* _flko_ */
		5,		/* _rsso_ */
		-1,		/* _pso_ */
		6		/* _ufgo_ */
	};

	unsigned int dma_en;
	union frame_buffer_ctrl_1 frame_buffer_ctrl1[7];
	union frame_buffer_ctrl_2 frame_buffer_ctrl2[7];
	bool bquemode = MFALSE;
	unsigned int product = 1;
	unsigned int i;

	if ((module < ISP_CAM_A_IDX) || (module >= ISP_DEV_NODE_NUM)) {
		LOG_NOTICE("unsupported module:0x%x\n", module);
		return CAM_FST_DROP_FRAME;
	}

	dma_en = ISP_RD32(REG_CTL_DMA_EN(p1_dev->isp_devs, module));
	LOG_NOTICE("dma_en:0x%x\n", dma_en);

	if (dma_en & 0x1) {
		frame_buffer_ctrl1[dma_map[_imgo_]].raw =
			ISP_RD32(REG_FBC_IMGO_CTL1(p1_dev->isp_devs, module));
		frame_buffer_ctrl2[dma_map[_imgo_]].raw =
			ISP_RD32(REG_FBC_IMGO_CTL2(p1_dev->isp_devs, module));
	} else {
		frame_buffer_ctrl1[dma_map[_imgo_]].raw = 0x0;
		frame_buffer_ctrl2[dma_map[_imgo_]].raw = 0x0;
	}

	if (dma_en & 0x2) {
		frame_buffer_ctrl1[dma_map[_ufeo_]].raw =
			ISP_RD32(REG_FBC_UFEO_CTL1(p1_dev->isp_devs, module));
		frame_buffer_ctrl2[dma_map[_ufeo_]].raw =
			ISP_RD32(REG_FBC_UFEO_CTL2(p1_dev->isp_devs, module));
	} else {
		frame_buffer_ctrl1[dma_map[_ufeo_]].raw = 0x0;
		frame_buffer_ctrl2[dma_map[_ufeo_]].raw = 0x0;
	}


	if (dma_en & 0x4) {
		frame_buffer_ctrl1[dma_map[_rrzo_]].raw =
			ISP_RD32(REG_FBC_RRZO_CTL1(p1_dev->isp_devs, module));
		frame_buffer_ctrl2[dma_map[_rrzo_]].raw =
			ISP_RD32(REG_FBC_RRZO_CTL2(p1_dev->isp_devs, module));
	} else {
		frame_buffer_ctrl1[dma_map[_rrzo_]].raw = 0x0;
		frame_buffer_ctrl2[dma_map[_rrzo_]].raw = 0x0;
	}

	if (dma_en & 0x10) {
		frame_buffer_ctrl1[dma_map[_lcso_]].raw =
			ISP_RD32(REG_FBC_LCSO_CTL1(p1_dev->isp_devs, module));
		frame_buffer_ctrl2[dma_map[_lcso_]].raw =
			ISP_RD32(REG_FBC_LCSO_CTL2(p1_dev->isp_devs, module));
	} else {
		frame_buffer_ctrl1[dma_map[_lcso_]].raw = 0x0;
		frame_buffer_ctrl2[dma_map[_lcso_]].raw = 0x0;
	}

	if (dma_en & 0x4000) {
		frame_buffer_ctrl1[dma_map[_lmvo_]].raw =
			ISP_RD32(REG_FBC_LMVO_CTL1(p1_dev->isp_devs, module));
		frame_buffer_ctrl2[dma_map[_lmvo_]].raw =
			ISP_RD32(REG_FBC_LMVO_CTL2(p1_dev->isp_devs, module));
	} else {
		frame_buffer_ctrl1[dma_map[_lmvo_]].raw = 0x0;
		frame_buffer_ctrl2[dma_map[_lmvo_]].raw = 0x0;
	}

	if (dma_en & 0x8000) {
		frame_buffer_ctrl1[dma_map[_rsso_]].raw =
			ISP_RD32(REG_FBC_RSSO_CTL1(p1_dev->isp_devs, module));
		frame_buffer_ctrl2[dma_map[_rsso_]].raw =
			ISP_RD32(REG_FBC_RSSO_CTL2(p1_dev->isp_devs, module));
	} else {
		frame_buffer_ctrl1[dma_map[_rsso_]].raw = 0x0;
		frame_buffer_ctrl2[dma_map[_rsso_]].raw = 0x0;
	}

	if (dma_en & 0x10000) {
		frame_buffer_ctrl1[dma_map[_ufgo_]].raw =
			ISP_RD32(REG_FBC_UFGO_CTL1(p1_dev->isp_devs, module));
		frame_buffer_ctrl2[dma_map[_ufgo_]].raw =
			ISP_RD32(REG_FBC_UFGO_CTL2(p1_dev->isp_devs, module));
	} else {
		frame_buffer_ctrl1[dma_map[_ufgo_]].raw = 0x0;
		frame_buffer_ctrl2[dma_map[_ufgo_]].raw = 0x0;
	}

	for (i = 0; i < _cam_max_; i++) {
		if (dma_map[i] >= 0) {
			if (frame_buffer_ctrl1[dma_map[i]].raw != 0) {
				bquemode =
					frame_buffer_ctrl1[dma_map[i]].bits.frame_buffer_mode;
				break;
			}
		}
	}

	if (bquemode) {
		for (i = 0; i < _cam_max_; i++) {
			if (dma_map[i] < 0)
				continue;

			if (frame_buffer_ctrl1[dma_map[i]].raw != 0) {
				product *=
					frame_buffer_ctrl2[dma_map[i]].bits.frame_buffer_cnt;
				if (product == 0) {
					LOG_NOTICE("QueMode product = 0, DROP FRAME\n");
					return CAM_FST_DROP_FRAME;
				}
			}

		}
	} else {
		for (i = 0; i < _cam_max_; i++) {
			if (dma_map[i] < 0)
				continue;

			if (frame_buffer_ctrl1[dma_map[i]].raw != 0) {
				product *=
					(frame_buffer_ctrl1[dma_map[i]].bits.frame_buffer_num -
					frame_buffer_ctrl2[dma_map[i]].bits.frame_buffer_cnt);
				if (product == 0) {
					LOG_NOTICE("Not QueMode product = 0, DROP FRAME\n");
					return CAM_FST_DROP_FRAME;
				}
			}

		}
	}

	if (product == 1)
		return CAM_FST_LAST_WORKING_FRAME;
	else
		return CAM_FST_NORMAL;
}

irqreturn_t isp_irq_cam_a(int irq, void *data)
{
	return isp_irq_cam(ISP_IRQ_TYPE_CAMA_ST, data);
}

irqreturn_t isp_irq_cam_b(int irq, void *data)
{
	return isp_irq_cam(ISP_IRQ_TYPE_CAMB_ST, data);
}

irqreturn_t isp_irq_cam_c(int irq, void *data)
{
	return isp_irq_cam(ISP_IRQ_TYPE_CAMC_ST, data);
}

irqreturn_t isp_irq_cam(enum ISP_IRQ_TYPE_ENUM irq_module, void *data)
{
	unsigned int module = irq_module;
	unsigned int reg_module = ISP_CAM_A_IDX;
	unsigned int i, cardinalnum = 0;
	unsigned int irqstatus, irqenstatus, errstatus, warnstatus, dmastatus;
	unsigned int warnstatus_2, cur_v_cnt = 0;
	struct mtk_isp_p1_ctx *isp_ctx = data;

	union frame_buffer_ctrl_1 frame_buffer_ctrl1[2];
	union frame_buffer_ctrl_2 frame_buffer_ctrl2[2];

	struct timeval time_frmb;
	unsigned long long sec = 0;
	unsigned long usec = 0;
	ktime_t time;
	unsigned int irqenableorig, irqenablenew;
	bool irq_notified = MFALSE;

	struct isp_p1_device *p1_dev =
		container_of(data, struct isp_p1_device, isp_ctx);
	struct isp_device *isp_devs = p1_dev->isp_devs;

	/*
	 * Avoid touch hwmodule when clock is disable.
	 * DEVAPC will moniter this kind of err
	 */
	if (p1_dev->isp_ctx.u4enableclockcount == 0)
		return IRQ_HANDLED;

	sec = cpu_clock(0);	/* ns */
	do_div(sec, 1000);	/* usec */
	usec = do_div(sec, 1000000);	/* sec and usec */
	time_frmb.tv_usec = usec;
	time_frmb.tv_sec = sec;

	p1_dev->isp_ctx.svlog[module]._lastirqtime.sec = sec;
	p1_dev->isp_ctx.svlog[module]._lastirqtime.usec = usec;

	switch (irq_module) {
	case ISP_IRQ_TYPE_CAMA_ST:
		reg_module = ISP_CAM_A_IDX;
		cardinalnum = 0;
		break;
	case ISP_IRQ_TYPE_CAMB_ST:
		reg_module = ISP_CAM_B_IDX;
		cardinalnum = 1;
		break;
	case ISP_IRQ_TYPE_CAMC_ST:
		reg_module = ISP_CAM_C_IDX;
		cardinalnum = 2;
		break;
	default:
		LOG_NOTICE("Wrong IRQ module: %d\n", (unsigned int)module);
		return IRQ_HANDLED;
	}

	spin_lock(&(p1_dev->ispinfo.spinlockirq[module]));
	irqstatus =
		ISP_RD32(REG_CTL_RAW_INT_STAT(isp_devs, reg_module));
	dmastatus =
		ISP_RD32(REG_CTL_RAW_INT2_STAT(isp_devs, reg_module));
	warnstatus_2 =
		ISP_RD32(REG_CTL_RAW_INT3_STAT(isp_devs, reg_module));
	irqenstatus =
		ISP_RD32(REG_CTL_EN(isp_devs, reg_module));
	spin_unlock(&(p1_dev->ispinfo.spinlockirq[module]));

	errstatus =
		irqstatus & p1_dev->ispinfo.irqinfo.errmask[module][SIGNAL_INT];
	warnstatus =
		irqstatus & p1_dev->ispinfo.irqinfo.warnmask[module][SIGNAL_INT];
	irqstatus =
		irqstatus & p1_dev->ispinfo.irqinfo.mask[module][SIGNAL_INT];

	/*
	 * Check ERR/WRN ISR times, if it occur too frequently,
	 * mark it for avoding keep enter ISR It will happen KE
	 */
	for (i = 0; i < ISP_ISR_MAX_NUM; i++) {
		/* Only check irq that un marked yet */
		if (!((p1_dev->ispinfo.irqcntinfo.m_err_int_mark[module] & (1 << i)) ||
			(p1_dev->ispinfo.irqcntinfo.m_warn_int_mark[module] & (1 << i)))) {

			if (errstatus & (1 << i))
				p1_dev->ispinfo.irqcntinfo.m_err_int_cnt[module][i]++;

			if (warnstatus & (1 << i))
				p1_dev->ispinfo.irqcntinfo.m_warn_int_cnt[module][i]++;


			if (usec - p1_dev->ispinfo.irqcntinfo.m_int_usec[module] <
			    INT_ERR_WARN_TIMER_THREAS) {
				if (p1_dev->ispinfo.irqcntinfo.m_err_int_cnt[module][i] >=
				    INT_ERR_WARN_MAX_TIME)
					p1_dev->ispinfo.irqcntinfo.m_err_int_mark[module] |=
						(1 << i);

				if (p1_dev->ispinfo.irqcntinfo.m_warn_int_cnt[module][i] >=
				    INT_ERR_WARN_MAX_TIME)
					p1_dev->ispinfo.irqcntinfo.m_warn_int_mark[module] |=
						(1 << i);

			} else {
				p1_dev->ispinfo.irqcntinfo.m_int_usec[module] = usec;
				p1_dev->ispinfo.irqcntinfo.m_err_int_cnt[module][i] = 0;
				p1_dev->ispinfo.irqcntinfo.m_warn_int_cnt[module][i] = 0;
			}
		}

	}

	spin_lock(&(p1_dev->ispinfo.spinlockirq[module]));
	irqenableorig =
		ISP_RD32(REG_CTL_RAW_INT_EN(isp_devs, reg_module));
	spin_unlock(&(p1_dev->ispinfo.spinlockirq[module]));

	irqenablenew =
		irqenableorig & ~(p1_dev->ispinfo.irqcntinfo.m_err_int_mark[module] |
		p1_dev->ispinfo.irqcntinfo.m_warn_int_mark[module]);
	ISP_WR32(REG_CTL_RAW_INT_EN(isp_devs, reg_module),
		irqenablenew);

	irq_int_err_check_cam(p1_dev, warnstatus, errstatus, warnstatus_2, module);

	frame_buffer_ctrl1[0].raw =
		ISP_RD32(REG_FBC_IMGO_CTL1(isp_devs, reg_module));
	frame_buffer_ctrl1[1].raw =
		ISP_RD32(REG_FBC_RRZO_CTL1(isp_devs, reg_module));
	frame_buffer_ctrl2[0].raw =
		ISP_RD32(REG_FBC_IMGO_CTL2(isp_devs, reg_module));
	frame_buffer_ctrl2[1].raw =
		ISP_RD32(REG_FBC_RRZO_CTL2(isp_devs, reg_module));

	if (irqstatus & HW_PASS1_DON_ST) {
		int num = atomic_read(&isp_ctx->num_frame_composing);

		IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
			"%s HW_PASS1_DON_ST num:%d\n", __func__, num);
		if (num > 0) {
			num = atomic_dec_return(&isp_ctx->num_frame_composing);
			wake_up_interruptible(&isp_ctx->composing_frame_waitq);
		}

		if (p1_dev->ispinfo.debugmask & ISP_DBG_HW_DON) {
			IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
				"CAM%c P1_HW_DON_%d\n",
				'A' + cardinalnum,
				(p1_dev->isp_ctx.sof_count[module]) ?
				(p1_dev->isp_ctx.sof_count[module] - 1) :
				(p1_dev->isp_ctx.sof_count[module]));
		}
	}

	/* sof , done order chech . */
	if ((irqstatus & HW_PASS1_DON_ST) || (irqstatus & SOF_INT_ST))
		cur_v_cnt = ISP_RD32_TG_CAM_FRM_CNT(p1_dev, module, reg_module);

	if ((irqstatus & HW_PASS1_DON_ST) && (irqstatus & SOF_INT_ST)) {
		if (cur_v_cnt != p1_dev->isp_ctx.sof_count[module])
			IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
				       "isp sof_don block, %d_%d\n",
				       cur_v_cnt, p1_dev->isp_ctx.sof_count[module]);
	}

	spin_lock(&(p1_dev->ispinfo.spinlockirq[module]));
	if (irqstatus & VS_INT_ST)
		p1_dev->isp_ctx.vsync_cnt[cardinalnum]++;

	if (irqstatus & SW_PASS1_DON_ST) {
		unsigned int magic_num;
		unsigned long flags;
		struct mtk_isp_queue_work *isp_composer_work = NULL;

		/* enque ready frame */
		magic_num = ISP_RD32(REG_MAGIC_NUM(isp_devs, reg_module));
		isp_composer_work = kzalloc(sizeof(*isp_composer_work), GFP_KERNEL);

		isp_composer_work->isp_ctx = isp_ctx;
		isp_composer_work->request_num = magic_num;
		isp_composer_work->irq_status = (irqstatus & INT_DMA_ST_MASK_CAM) |
			(dmastatus & INT_DMA_ST_MASK_CAM);

		spin_lock_irqsave(&isp_ctx->p1_dequeue_list.lock, flags);
		list_add_tail(&isp_composer_work->list_entry,
			&isp_ctx->p1_dequeue_list.queue);
		isp_ctx->p1_dequeue_list.queueCnt++;
		spin_unlock_irqrestore(&isp_ctx->p1_dequeue_list.lock, flags);

		IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
				"%s SW_PASS1_DON_ST IRQ status event(0x%x) magic_num: %d\n",
				__func__, isp_composer_work->irq_status, magic_num);
		INIT_WORK(&isp_composer_work->frame_work, isp_dequeue_workqueue);
		queue_work(isp_ctx->p1_dequeue_workq, &isp_composer_work->frame_work);
		irq_notified = MTRUE;

		time = ktime_get();	/* ns */
		sec = time;
		do_div(sec, 1000);	/* usec */
		usec = do_div(sec, 1000000);	/* sec and usec */
		/*
		 * update pass1 done time stamp for eis user(need match
		 * with the time stamp in image header)
		 */
		p1_dev->ispinfo.irqinfo.lastestsigtime_usec[module][10] =
				(unsigned int)(usec);
		p1_dev->ispinfo.irqinfo.lastestsigtime_sec[module][10] =
				(unsigned int)(sec);

		if (p1_dev->ispinfo.debugmask & ISP_DBG_INT) {
			/*SW p1_don is not reliable */
			if (p1_dev->isp_ctx.framestatus[module] != CAM_FST_DROP_FRAME) {
				IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
					       "CAM%c P1_DON_%d(0x%x_0x%x,0x%x_0x%x)\n",
					       'A' + cardinalnum,
					       (p1_dev->isp_ctx.sof_count[module]) ?
					       (p1_dev->isp_ctx.sof_count[module] - 1) :
					       (p1_dev->isp_ctx.sof_count[module]),
					       (unsigned int)(frame_buffer_ctrl1[0].raw),
					       (unsigned int)(frame_buffer_ctrl2[0].raw),
					       (unsigned int)(frame_buffer_ctrl1[1].raw),
					       (unsigned int)(frame_buffer_ctrl2[1].raw));
			}
		}
	}

	if (irqstatus & SOF_INT_ST) {
		unsigned int frmPeriod =
		    ((ISP_RD32(REG_TG_SUB_PERIOD(isp_devs, reg_module)) >> 8) &
					0x1F) + 1;
		unsigned int irqDelay = 0;
		unsigned int cq_num, magic_num, cq_baseaddress;

		cq_num = ISP_RD32(REG_CTL_SPARE2(isp_devs, reg_module));
		magic_num = ISP_RD32(REG_MAGIC_NUM(isp_devs, reg_module));

		if (cq_num > magic_num) {
			cq_baseaddress = magic_num % 3;
			ISP_WR32(CQ_THR0_BASEADDR(isp_devs, reg_module),
				isp_ctx->scp_mem_pa + (phys_addr_t)(0x640 * cq_baseaddress));
			IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
				"%s SOF_INT_ST cq_num: %d, magic_num:%d, cq_baseaddress: %d\n",
				__func__, cq_num, magic_num, cq_baseaddress);
		} else {
			IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
					"%s SOF_INT_ST cq_num: %d, magic_num:%d\n",
					__func__, cq_num, magic_num);
		}

		time = ktime_get();     /* ns */
		sec = time;
		do_div(sec, 1000);    /* usec */
		usec = do_div(sec, 1000000);    /* sec and usec */

		if (frmPeriod == 0) {
			IRQ_LOG_KEEPER(p1_dev, module, _LOG_ERR,
				"ERROR: Wrong sub-sample period: 0\n");
			goto LB_CAM_SOF_IGNORE;
		}

		/* chk this frame have EOF or not, dynimic dma port chk */
		p1_dev->isp_ctx.framestatus[module] =
			irq_cam_frame_status(p1_dev, reg_module, module, irqDelay);

		if (p1_dev->isp_ctx.framestatus[module] == CAM_FST_DROP_FRAME) {
			IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
				"CAM%c Lost p1 done_%d (0x%x):\n", 'A' + cardinalnum,
					p1_dev->isp_ctx.sof_count[module], cur_v_cnt);
		}

		/*
		 * During SOF, re-enable that err/warn irq had been marked and
		 * reset irqcntinfo
		 */
		irqenablenew =
			ISP_RD32(REG_CTL_RAW_INT_EN(isp_devs, reg_module));
		irqenablenew |= (p1_dev->ispinfo.irqcntinfo.m_err_int_mark[module] |
					p1_dev->ispinfo.irqcntinfo.m_warn_int_mark[module]);
		ISP_WR32(REG_CTL_RAW_INT_EN(isp_devs, reg_module),
			irqenablenew);

		p1_dev->ispinfo.irqcntinfo.m_err_int_mark[module] = 0;
		p1_dev->ispinfo.irqcntinfo.m_warn_int_mark[module] = 0;
		p1_dev->ispinfo.irqcntinfo.m_int_usec[module] = 0;

		for (i = 0; i < ISP_ISR_MAX_NUM; i++) {
			p1_dev->ispinfo.irqcntinfo.m_err_int_cnt[module][i] = 0;
			p1_dev->ispinfo.irqcntinfo.m_warn_int_cnt[module][i] = 0;
		}

		if (p1_dev->ispinfo.debugmask & ISP_DBG_INT) {
			static unsigned int m_sec = 0, m_usec;
			unsigned int magic_num;

			if (p1_dev->isp_ctx.pstrtbuf[module]->ring_buf[_imgo_].active)
				magic_num = ISP_RD32(REG_IMGO_FH_SPARE_2(p1_dev->isp_devs,
				reg_module));
			else
				magic_num = ISP_RD32(REG_RRZO_FH_SPARE_2(p1_dev->isp_devs,
				reg_module));

			if (p1_dev->isp_ctx.firstsof[module]) {
				m_sec = sec;
				m_usec = usec;
				p1_dev->isp_ctx.starttime[module].sec = sec;
				p1_dev->isp_ctx.starttime[module].usec = usec;
			}

			IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
				       "CAM%c P1_SOF_%d_%d(0x%x_0x%x,0x%x_0x%x)\n",
				       'A' + cardinalnum,
				       p1_dev->isp_ctx.sof_count[module],
				       cur_v_cnt,
				       ISP_RD32(REG_FBC_IMGO_CTL1(p1_dev->isp_devs,
													reg_module)),
				       ISP_RD32(REG_FBC_IMGO_CTL2(p1_dev->isp_devs,
													reg_module)),
				       ISP_RD32(REG_FBC_RRZO_CTL1(p1_dev->isp_devs,
													reg_module)),
				       ISP_RD32(REG_FBC_RRZO_CTL2(p1_dev->isp_devs,
													reg_module)));
			IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
				       "(0x%x,0x%x,%d)\n",
				       ISP_RD32(REG_IMGO_BASE_ADDR(p1_dev->isp_devs,
										reg_module)),
				       ISP_RD32(REG_RRZO_BASE_ADDR(p1_dev->isp_devs,
										reg_module)),
				       magic_num);
			IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
				       "int_us:%d,cq:0x%x\n",
				       (unsigned int)((sec * 1000000 + usec) -
				       (1000000 * m_sec + m_usec)),
				       ISP_RD32(CQ_THR0_BASEADDR(p1_dev->isp_devs,
				       reg_module)));

			/* keep current time */
			m_sec = sec;
			m_usec = usec;

			/* dbg information only */
			if (cur_v_cnt !=
				ISP_RD32_TG_CAM_FRM_CNT(p1_dev, module, reg_module))
				IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
					       "SW ISR right on next hw p1_done\n");

		}

		/*
		 * update SOF time stamp for eis user(need match
		 * with the time stamp in image header)
		 */
		p1_dev->ispinfo.irqinfo.lastestsigtime_usec[module][12] =
			(unsigned int)(sec);
		p1_dev->ispinfo.irqinfo.lastestsigtime_sec[module][12] =
			(unsigned int)(usec);

		p1_dev->isp_ctx.sof_count[module] += frmPeriod;
		/* for match vsync cnt */
		if (p1_dev->isp_ctx.sof_count[module] > 255)
			p1_dev->isp_ctx.sof_count[module] -= 256;

		p1_dev->isp_ctx.firstsof[module] = MFALSE;
	}
LB_CAM_SOF_IGNORE:

	for (i = 0; i < MAX_IRQ_USERS; i++) {
		/* 1. update interrupt status to all users */
		p1_dev->ispinfo.irqinfo.stat_info[module][SIGNAL_INT][i] |= irqstatus;
		p1_dev->ispinfo.irqinfo.stat_info[module][DMA_INT][i] |= dmastatus;

		/* 2. update signal time and passed by signal count */
		if (p1_dev->ispinfo.irqinfo.markedflag[module][SIGNAL_INT][i] &
			p1_dev->ispinfo.irqinfo.mask[module][SIGNAL_INT]) {
			unsigned int cnt = 0, tmp = irqstatus;

			while (tmp) {
				if (tmp & 0x1) {
					p1_dev->ispinfo.irqinfo.lastestsigtime_usec[module][cnt] =
					    (unsigned int)time_frmb.tv_usec;
					p1_dev->ispinfo.irqinfo.lastestsigtime_sec[module][cnt] =
					    (unsigned int)time_frmb.tv_sec;
					p1_dev->ispinfo.irqinfo.passedbysigcnt[module][cnt][i]++;
				}
				tmp = tmp >> 1;
				cnt++;
			}
		} else {
			/* no any interrupt is not marked and  in read mask in this irq type */
		}
	}

	/* notify IRQ event */
	if (!irq_notified && (irqstatus & INT_DMA_ST_MASK_CAM) |
	    (dmastatus & INT_DMA_ST_MASK_CAM)) {
		unsigned int magic_num;
		unsigned long flags;
		struct mtk_isp_queue_work *isp_composer_work = NULL;

		/* enque ready frame */
		magic_num = ISP_RD32(REG_MAGIC_NUM(isp_devs, reg_module));
		isp_composer_work = kzalloc(sizeof(*isp_composer_work), GFP_KERNEL);
		isp_composer_work->isp_ctx = isp_ctx;
		isp_composer_work->request_num = magic_num;
		isp_composer_work->irq_status = (irqstatus & INT_DMA_ST_MASK_CAM) |
			(dmastatus & INT_DMA_ST_MASK_CAM);

		spin_lock_irqsave(&isp_ctx->p1_dequeue_list.lock, flags);
		list_add_tail(&isp_composer_work->list_entry,
			&isp_ctx->p1_dequeue_list.queue);
		isp_ctx->p1_dequeue_list.queueCnt++;
		spin_unlock_irqrestore(&isp_ctx->p1_dequeue_list.lock, flags);
		LOG_DBG("IRQ status event(0x%x) magic_num: %d",
			isp_composer_work->irq_status, magic_num);
		INIT_WORK(&isp_composer_work->frame_work, isp_dequeue_workqueue);
		queue_work(isp_ctx->p1_dequeue_workq, &isp_composer_work->frame_work);
	}

	spin_unlock(&(p1_dev->ispinfo.spinlockirq[module]));

	wake_up_interruptible(&p1_dev->ispinfo.waitqueuehead[module]);

	if (irqstatus & INT_ST_LOG_MASK_CAM || dmastatus & DMA_ST_LOG_MASK_CAM) {
		/* dump log */
		IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
			"CAM%c SOF_%d vcnt(0x%x)\n",
			'A' + cardinalnum,
			p1_dev->isp_ctx.sof_count[module],
			cur_v_cnt);
		IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
			"irqstatus(0x%x), dmastatus(0x%x)\n",
			irqstatus,
			dmastatus);
		IRQ_LOG_KEEPER(p1_dev, module, _LOG_INF,
			"warnstatus_2(0x%x), irqenstatus(0x%x)\n",
			warnstatus_2,
			irqenstatus);
		schedule_work(&isp_workque[module].isp_bh_work);
	}
	return IRQ_HANDLED;
}

static void isp_taskletfunc_cam_a(unsigned long data)
{
	struct isp_p1_device *p1_dev = get_p1device_by_name();

	IRQ_LOG_PRINTER(p1_dev, ISP_IRQ_TYPE_CAMA_ST, _LOG_INF);
}

static void isp_taskletfunc_cam_b(unsigned long data)
{
	struct isp_p1_device *p1_dev = get_p1device_by_name();

	IRQ_LOG_PRINTER(p1_dev, ISP_IRQ_TYPE_CAMB_ST, _LOG_INF);
}

static void isp_bh_workqueue(struct work_struct *pwork)
{
	struct isp_p1_device *p1_dev = get_p1device_by_name();
	struct ispworkquetable *pWorkTable =
	    container_of(pwork, struct ispworkquetable, isp_bh_work);

	IRQ_LOG_PRINTER(p1_dev, pWorkTable->module, _LOG_ERR);
	IRQ_LOG_PRINTER(p1_dev, pWorkTable->module, _LOG_INF);
}

static void mtk_isp_notify(struct mtk_isp_p1_ctx *isp_ctx,
			   struct mtk_isp_ctx_start_param *frameparam)
{
	struct mtk_isp_p1_drv_data *drv_data;
	struct mtk_isp_ctx_finish_param fram_param;
	int r = 0;

	if (isp_ctx) {
		drv_data = p1_ctx_to_drv(isp_ctx);
	} else {
		pr_err("P1's isp_ctx can't be NULL\n");
		return;
	}

	fram_param.frame_id = frameparam->frame_bundle->id;
	fram_param.state = MTK_ISP_CTX_FRAME_DATA_DONE;
	dev_info(&drv_data->p1_dev.pdev->dev,
		"frame_id(%d)\n", fram_param.frame_id);

	if (drv_data->isp_dev.ctx.ops
			&& drv_data->isp_dev.ctx.ops->finish) {
		r = drv_data->isp_dev.ctx.ops->finish(
			&drv_data->isp_dev.ctx, &fram_param);
		if (r)
			dev_err(&drv_data->p1_dev.pdev->dev,
				"finish op failed: %d\n", r);
	}	else {
		dev_info(&drv_data->p1_dev.pdev->dev,
			"No finish op is exist\n");
	}
}

static void isp_dequeue_workqueue(struct work_struct *pwork)
{
	struct mtk_isp_queue_work *isp_composer_work =
	    container_of(pwork, struct mtk_isp_queue_work, frame_work);
	struct mtk_isp_queue_work *framejob;
	struct mtk_isp_p1_ctx *isp_ctx = isp_composer_work->isp_ctx;
	unsigned long flags;
	bool found;
	struct mtk_isp_dev_stat_event_data event_data;

	spin_lock_irqsave(&isp_ctx->p1_dequeue_list.lock, flags);
	isp_composer_work =
			list_first_entry(&isp_ctx->p1_dequeue_list.queue,
				struct mtk_isp_queue_work,
				list_entry);
	list_del(&isp_composer_work->list_entry);
	isp_ctx->p1_dequeue_list.queueCnt--;
	spin_unlock_irqrestore(&isp_ctx->p1_dequeue_list.lock, flags);

	found = false;
	mutex_lock(&isp_ctx->p1_enqueue_list.queuelock);
	list_for_each_entry(framejob, &isp_ctx->p1_enqueue_list.queue,
				list_entry) {
		/* Find the eu-queued request number */
		if (framejob->request_num == isp_composer_work->request_num) {
			found = true;
			isp_ctx->p1_enqueue_list.queueCnt--;
			list_del(&framejob->list_entry);
			kfree(isp_composer_work);
			break;
		}
	}
	mutex_unlock(&isp_ctx->p1_enqueue_list.queuelock);

	if (!found) {
		/*
		 * Due to error magic number ISP driver could NOT
		 * notify the V4L2 common driver to return buffer
		 */
		LOG_NOTICE("framejob->request_num(%d) is abnormal\n",
			   framejob->request_num);

		return;
	}

	/* Send event to the usrsapce */
	if (isp_composer_work->irq_status) {
		event_data.frame_number = framejob->frameparam.frame_bundle->id;
		event_data.status_mask = isp_composer_work->irq_status;
		/* TODO: wait V4L2 enqueue buf fix */
	}

	/* Pass to user space */
	mtk_isp_notify(isp_ctx, &framejob->frameparam);
	LOG_DBG("framejob->request_num(%d) is finished\n", framejob->request_num);

	kfree(framejob);
}

int isp_open_context(struct isp_p1_device *p1_dev)
{
	int ret = 0;
	struct mtk_isp_p1_ctx *isp_ctx;

	LOG_DBG("%s\n", __func__);

	isp_ctx = &p1_dev->isp_ctx;

	isp_ctx->p1_dequeue_workq = create_singlethread_workqueue("isp_dequeue");
	if (!isp_ctx->p1_dequeue_workq) {
		ret = -ENOMEM;
		destroy_workqueue(isp_ctx->p1_dequeue_workq);
		return ret;

	}

	INIT_LIST_HEAD(&isp_ctx->p1_enqueue_list.queue);
	mutex_init(&isp_ctx->p1_enqueue_list.queuelock);
	isp_ctx->p1_enqueue_list.queueCnt = 0;

	INIT_LIST_HEAD(&isp_ctx->p1_dequeue_list.queue);
	mutex_init(&isp_ctx->p1_dequeue_list.queuelock);
	isp_ctx->p1_dequeue_list.queueCnt = 0;

	return ret;
}

int isp_release_context(struct isp_p1_device *p1_dev)
{
	struct mtk_isp_p1_ctx *isp_ctx;
	struct mtk_isp_queue_work *framejob, *tmp_framejob;
	struct isp_dequeue_num *framedonejob, *tmp_framedonejob;

	LOG_DBG("%s\n", __func__);

	isp_ctx = &p1_dev->isp_ctx;

	flush_workqueue(isp_ctx->p1_dequeue_workq);
	destroy_workqueue(isp_ctx->p1_dequeue_workq);
	isp_ctx->p1_dequeue_workq = NULL;

	list_for_each_entry_safe(framejob, tmp_framejob,
				 &isp_ctx->p1_enqueue_list.queue, list_entry) {

		list_del(&framejob->list_entry);
		kfree(framejob);
		isp_ctx->p1_enqueue_list.queueCnt--;
	}

	list_for_each_entry_safe(framedonejob, tmp_framedonejob,
				 &isp_ctx->p1_dequeue_list.queue, list_entry) {

		list_del(&framedonejob->list_entry);
		kfree(framedonejob);
		isp_ctx->p1_dequeue_list.queueCnt--;
	}


	atomic_set(&isp_ctx->isp_user_cnt, 0);
	atomic_set(&isp_ctx->isp_stream_cnt, 0);
	/* atomic_set(&isp_ctx->isp_enque_cnt, 0); */

	mutex_destroy(&isp_ctx->p1_enqueue_list.queuelock);
	mutex_destroy(&isp_ctx->p1_dequeue_list.queuelock);

	return 0;
}

/******* ISP P1 Interface ***********/
int mtk_isp_open(struct platform_device *pdev)
{
	s32 usercount;
	int ret = 0;
	struct isp_p1_device *p1_dev;
	struct mtk_isp_p1_ctx *isp_ctx;

	LOG_INF("%s, devnode(%s)\n", __func__, pdev->dev.of_node->name);

	p1_dev = get_p1_device(&pdev->dev);
	isp_ctx = &p1_dev->isp_ctx;
	usercount = atomic_inc_return(&p1_dev->isp_ctx.isp_user_cnt);

	LOG_DBG("open isp_dev = 0x%p, usercount=%d\n", p1_dev, usercount);

	if (usercount == 1) {
		isp_open_context(p1_dev);
		/* Enable clock */
		isp_enableclock(MTRUE, isp_ctx);
		if (isp_composer_init(isp_ctx) < 0) {
			LOG_NOTICE("isp_composer_init fail\n");
			return -1;
		}
		p1_dev->vpu_pdev = vpu_get_plat_device(p1_dev->pdev);
		if (!p1_dev->vpu_pdev) {
			dev_err(&p1_dev->pdev->dev,
				"Failed to get VPU device\n");
			return -EINVAL;
		}

		ret = vpu_load_firmware(p1_dev->vpu_pdev);
		if (ret < 0) {
			/*
			 * Return 0 if downloading firmware successfully,
			 * otherwise it is failed
			 */
			dev_err(&p1_dev->pdev->dev,
				"vpu_load_firmware failed!");
			return -EINVAL;
		}

		/*ISP HW INIT */
		isp_composer_hw_init(isp_ctx);

		/* Maybe need to set clock PMQoS enable memory bandwidth PMQoS*/

#ifdef ISP_HW_UT
		p1_dev->isp_ctx.magic_num = 1;
#endif
	}
	LOG_DBG("usercount = %d\n", usercount);
	return 0;
}
EXPORT_SYMBOL(mtk_isp_open);

static void composer_deinit_done_cb(void *data)
{
	isp_enableclock(MFALSE, data);
}

int mtk_isp_release(struct platform_device *pdev)
{
	int ret = 0;
	struct isp_p1_device *p1_dev;
	struct mtk_isp_p1_ctx *isp_ctx;

	if (!pdev) {
		LOG_NOTICE("platform device is NULL\n");
		return -EINVAL;
	}

	p1_dev = get_p1_device(&pdev->dev);
	isp_ctx = &p1_dev->isp_ctx;

	if (atomic_dec_and_test(&p1_dev->isp_ctx.isp_user_cnt)) {
		/* Maybe need to remove PMQoS request of clock and memory bandwidth */
		isp_composer_hw_deinit(isp_ctx, composer_deinit_done_cb);
		isp_release_context(p1_dev);
	}
	LOG_DBG("[camera_isp]%s usercount = %d\n", __func__,
		atomic_read(&p1_dev->isp_ctx.isp_user_cnt));

	return ret;
}
EXPORT_SYMBOL(mtk_isp_release);

int mtk_isp_prepare(struct platform_device *pdev,
				struct mtk_isp_ctx_open_param *param)
{
	int ret = 0;
	struct isp_p1_device *p1_dev;
	struct mtk_isp_p1_ctx *isp_ctx;

	p1_dev = get_p1_device(&pdev->dev);
	isp_ctx = &p1_dev->isp_ctx;
	isp_ctx->enabled_dma_ports = param->enabled_dma_ports;

	LOG_INF("[camera_isp]%s, enabled_dma_ports(%x)\n", __func__,
		isp_ctx->enabled_dma_ports);
	return ret;
}
EXPORT_SYMBOL(mtk_isp_prepare);

int mtk_isp_streamon(struct platform_device *pdev, u16 id)
{
	struct isp_p1_device *p1_dev;
	struct mtk_isp_p1_ctx *isp_ctx;
	s32 count;
	int enable_dma = 0;
	struct p1_config_param config_param;

	LOG_INF("[camera_isp]%s\n", __func__);

	p1_dev = get_p1_device(&pdev->dev);
	isp_ctx = &p1_dev->isp_ctx;

	/* Config CQ */
#ifdef ISP_HW_UT
	enable_dma = (R_IMGO | R_RRZO | R_AAO | R_AFO | R_FLKO | R_PSO);
#else
	enable_dma = isp_ctx->enabled_dma_ports;
	LOG_INF("[camera_isp] enabled_dma_ports=0x%x\n", enable_dma);
#endif

	/* sensor config */
	/* TODO: read sensor configuration */
	/* IMX338_camera_sensor preview 2672*2008@30fps; */
	/* video 5344*4016@30fps; capture 21M@24fps */
	/* Preview config */
	config_param.cfg_in_param.continuous = 0x1;	/* fixed */
	config_param.cfg_in_param.subsample = 0x0;	/* no subsample */
	config_param.cfg_in_param.pixel_mode = 0x3;	/* _4_pix_, fixed */
	config_param.cfg_in_param.data_pattern = 0x0;	/* normal, fixed */
	/* eImgFmt_BAYER10, by sensor */
	config_param.cfg_in_param.img_fmt = eImgFmt_BAYER10;
	/* ERawPxlID_B => B_G_G_R, by sensor */
	config_param.cfg_in_param.raw_pixel_id = 0;
	config_param.cfg_in_param.crop.left = 0x0;
	config_param.cfg_in_param.crop.top = 0x0;
	config_param.cfg_in_param.crop.width = 2672;	/* 5344px, by sensor */
	config_param.cfg_in_param.crop.height = 2008;	/* 4016px, by sensor */

	/* DMAO_B::_config-[CAM_DMA_IMGO]:size(5344,4016,6720,6720),*/
	/* pixel_byte(10),cropW(0,0,5344,4016), */
	/* format(0x0),fps(0x1),cropX_inbussize(0) */
	if ((enable_dma & R_IMGO) == R_IMGO) {
		config_param.cfg_main_param.pure_raw = 0;
		config_param.cfg_main_param.pure_raw_pack = 0;
		config_param.cfg_main_param.bypass = 0;
		config_param.cfg_main_param.output.dma_port = 6; /* EPortIndex_IMGO */
		/* TODO: from v4l2 user */
		config_param.cfg_main_param.output.img_fmt =
			get_img_fmt(V4L2_PIX_FMT_MTISP_B10);
		config_param.cfg_main_param.output.pixel_byte = 10;
		/* config_param.cfg_main_param.output.size.w = 0x14e0;  5344 */
		/* TODO: from v4l2 user */
		config_param.cfg_main_param.output.size.w = 2672;
		/* config_param.cfg_main_param.output.size.h = 0xfb0;  4016 */
		/* TODO: from v4l2 user */
		config_param.cfg_main_param.output.size.h = 803;
		/* config_param.cfg_main_param.output.size.stride = 0x1a40;  6720 */
		config_param.cfg_main_param.output.size.stride = 3344;
		/* config_param.cfg_main_param.output.size.xsize = 0x1a40; 6720 */
		config_param.cfg_main_param.output.size.xsize = 1336;
		config_param.cfg_main_param.output.crop.left = 0x0;	/* 0 */
		/* config_param.cfg_main_param.output.crop.left = 640; */
		config_param.cfg_main_param.output.crop.top = 0x0;	/* 0 */
		/* config_param.cfg_main_param.output.crop.top = 502; */
		/* config_param.cfg_main_param.output.crop.width = 0x14e0;  5344 */
		/* TODO: from v4l2 user */
		config_param.cfg_main_param.output.crop.width = 1068;
		/* config_param.cfg_main_param.output.crop.height = 0xfb0;  4016 */
		/* TODO: from v4l2 user */
		config_param.cfg_main_param.output.crop.height = 803;

		LOG_INF("imgo pixel_byte:%d img_fmt:0x%x\n",
			config_param.cfg_main_param.output.pixel_byte,
			config_param.cfg_main_param.output.img_fmt);
		LOG_INF("imgo param size: w * h = (%0d x %0d) stride:%d\n",
			config_param.cfg_main_param.output.size.w,
			config_param.cfg_main_param.output.size.h,
			config_param.cfg_main_param.output.size.stride);
		LOG_INF("imgo param size: xsize:%d crop: w * h = (%0d x %0d)\n",
			config_param.cfg_main_param.output.size.xsize,
			config_param.cfg_main_param.output.crop.width,
			config_param.cfg_main_param.output.crop.height);
	}

	/* [configPipe] OutPorts[8] Crop=[0,0,5344,4016], */
	/* sz=(1920,1080), Stride=(3600/0/0), p(1) */
	/* DMAO_B::_config-[CAM_DMA_RRZO]:size(1920,1080,3600,3600), */
	/* pixel_byte(10),cropW(0,0,1920,1080), */
	/* format(0x0),fps(0x1),cropX_inbussize(0) */
	if ((enable_dma & R_RRZO) == R_RRZO) {
		config_param.cfg_resize_param.bypass = 0;
		/* EPortIndex_RRZO */
		config_param.cfg_resize_param.output.dma_port = 8;
		/* eImgFmt_FG_BAYER10; */
		config_param.cfg_resize_param.output.img_fmt =
			get_img_fmt(V4L2_PIX_FMT_MTISP_F10);
		config_param.cfg_resize_param.output.pixel_byte = 10;
		/* config_param.cfg_resize_param.output.size.w = 0x780;  1920 */
		/* TODO: from v4l2 user */
		config_param.cfg_resize_param.output.size.w = 1068;
		/* config_param.cfg_resize_param.output.size.h = 0x438;  1080 */
		 /* TODO: from v4l2 user */
		config_param.cfg_resize_param.output.size.h = 803;
		/* config_param.cfg_resize_param.output.size.stride = 0xe10;   3600 */
		config_param.cfg_resize_param.output.size.stride = 2016;
		/* config_param.cfg_resize_param.output.size.stride = 5024;*/
		/* config_param.cfg_resize_param.output.size.xsize = 0xe10; 3600 */
		config_param.cfg_resize_param.output.size.xsize = 2004;
		/* config_param.cfg_resize_param.output.crop.left = 0x0;*/
		config_param.cfg_resize_param.output.crop.left = 0x0;
		/* config_param.cfg_resize_param.output.crop.top = 0x0;*/
		config_param.cfg_resize_param.output.crop.top = 0x0;
		/* config_param.cfg_resize_param.output.crop.width = 0x14e0;   5344 */
		/* TODO: from v4l2 user */
		config_param.cfg_resize_param.output.crop.width = 1068;
		/* config_param.cfg_resize_param.output.crop.height = 0xfb0;  4016 */
		/* TODO: from v4l2 user */
		config_param.cfg_resize_param.output.crop.height = 803;

		LOG_INF("rrzo pixel_byte:%d img_fmt:0x%x\n",
			config_param.cfg_resize_param.output.pixel_byte,
			config_param.cfg_resize_param.output.img_fmt);
		LOG_INF("rrzo param size: w * h = (%0d x %0d) stride:%d\n",
			config_param.cfg_resize_param.output.size.w,
			config_param.cfg_resize_param.output.size.h,
			config_param.cfg_resize_param.output.size.stride);
		LOG_INF("rrzo param size: xsize:%d crop: w * h = (%0d x %0d)\n",
			config_param.cfg_resize_param.output.size.xsize,
			config_param.cfg_resize_param.output.crop.width,
			config_param.cfg_resize_param.output.crop.height);
	}

	isp_composer_hw_config(isp_ctx, &config_param);

	/* Stream on */
	count = atomic_inc_return(&isp_ctx->isp_stream_cnt);
	LOG_INF("[camera_isp]%s count:%d\n", __func__, count);
	isp_composer_stream(isp_ctx, 1);
	return 0;
}
EXPORT_SYMBOL(mtk_isp_streamon);

int mtk_isp_streamoff(struct platform_device *pdev, u16 id)
{
	struct isp_p1_device *p1_dev;
	struct mtk_isp_p1_ctx *isp_ctx;
	s32 count;

	p1_dev = get_p1_device(&pdev->dev);
	isp_ctx = &p1_dev->isp_ctx;

	count = atomic_dec_return(&isp_ctx->isp_stream_cnt);
	LOG_INF("[camera_isp]%s\n", __func__);
	isp_composer_stream(isp_ctx, 0);
	return 0;

}
EXPORT_SYMBOL(mtk_isp_streamoff);

int mtk_isp_enqueue(struct platform_device *pdev,
				struct mtk_isp_ctx_start_param *frameparamsbase)
{
	struct mtk_isp_p1_ctx *isp_ctx = NULL;
	struct isp_p1_device *p1_dev = NULL;
	struct p1_frame_param frameparams;
	struct mtk_isp_queue_work *framejob;
	struct mtk_isp_ctx_buffer **bundle_buffers;

	LOG_INF("[camera_isp]%s\n", __func__);

	p1_dev = get_p1_device(&pdev->dev);
	isp_ctx = &p1_dev->isp_ctx;

	framejob = kzalloc(sizeof(*framejob), GFP_ATOMIC);
	if (!framejob) {
		LOG_NOTICE("framejob is lost\n");
		return -1;
	}
	framejob->irq_status = 0;
	memcpy(&framejob->frameparam,
		frameparamsbase, sizeof(framejob->frameparam));

	bundle_buffers = &frameparamsbase->frame_bundle->buffers[0];

	if (bundle_buffers[MTK_ISP_CTX_P1_META_IN_0]) {
		frameparams.tuning_addr.iova = 0; /* FIXME: for UT only */
		frameparams.tuning_addr.pa = 0; /* FIXME: for UT only */
		/* TODO: Tuning buffer input address */
	}

	/* Image output */
	if (bundle_buffers[MTK_ISP_CTX_P1_MAIN_STREAM_OUT]) {
		frameparams.sof_idx =
		    bundle_buffers[MTK_ISP_CTX_P1_MAIN_STREAM_OUT]->user_sequence;
		frameparams.magic_num =
		    bundle_buffers[MTK_ISP_CTX_P1_MAIN_STREAM_OUT]->user_sequence;
#ifdef ISP_HW_UT
		frameparams.sof_idx = isp_ctx->magic_num;
		frameparams.magic_num = isp_ctx->magic_num;
		isp_ctx->magic_num++;
#endif
		LOG_NOTICE("user_sequence/magic_num(%d)\n", frameparams.magic_num);

		/* FIXME: fill real address */
		frameparams.img_dma_buffers[0].buffer.iova = 0;
		frameparams.img_dma_buffers[0].buffer.pa =
		    bundle_buffers[MTK_ISP_CTX_P1_MAIN_STREAM_OUT]->daddr;
		LOG_INF("main stream address:0x%x\n",
			frameparams.img_dma_buffers[0].buffer.pa);

		/* FIXME: test data */
		frameparams.img_dma_buffers[0].img_fmt = 0x2201;
		/* TODO: IMGO image format */
		LOG_INF("main stream image format:0x%x\n",
			frameparams.img_dma_buffers[0].img_fmt);

		/* FIXME: test data */
		frameparams.img_dma_buffers[0].pixel_byte = 10;
		/* TODO: IMGO pixel byte */
		LOG_INF("main stream pixel byte:%d\n",
			frameparams.img_dma_buffers[0].pixel_byte);
	}

	framejob->request_num = frameparams.magic_num;
	mutex_lock(&isp_ctx->p1_enqueue_list.queuelock);
	list_add_tail(&framejob->list_entry, &isp_ctx->p1_enqueue_list.queue);
	isp_ctx->p1_enqueue_list.queueCnt++;
	mutex_unlock(&isp_ctx->p1_enqueue_list.queuelock);

	/* Resize output */
	if (bundle_buffers[MTK_ISP_CTX_P1_PACKED_BIN_OUT]) {
		/* FIXME: fill real address */
		frameparams.img_dma_buffers[1].buffer.iova = 0;
		frameparams.img_dma_buffers[1].buffer.pa =
		    bundle_buffers[MTK_ISP_CTX_P1_PACKED_BIN_OUT]->daddr;
		LOG_INF("packed out address:0x%x\n",
			frameparams.img_dma_buffers[1].buffer.pa);

		/* FIXME: test data */
		frameparams.img_dma_buffers[1].img_fmt = 0x2205;
		/* TODO: RRZO image format */
		LOG_INF("packed out image format:0x%x\n",
			frameparams.img_dma_buffers[1].img_fmt);

		/* FIXME: test data */
		frameparams.img_dma_buffers[1].pixel_byte = 10;
		/* TODO: RRZO pixel byte */
		LOG_INF("packed out pixel byte:%d\n",
			frameparams.img_dma_buffers[1].pixel_byte);
	}

	if (bundle_buffers[MTK_ISP_CTX_P1_META_OUT_0]) {
		frameparams.meta1_addr.iova = 0; /* FIXME: for UT only */
		frameparams.meta1_addr.pa = 0; /* FIXME: for UT only */
		/* TODO: META0 buffer output address */
	}

	if (bundle_buffers[MTK_ISP_CTX_P1_META_OUT_1]) {
		frameparams.meta2_addr.iova = 0; /* FIXME: for UT only */
		frameparams.meta2_addr.pa = 0; /* FIXME: for UT only */
		/* TODO: META1 buffer output address */
	}

	isp_composer_enqueue(isp_ctx, &frameparams, VPU_ISP_FRAME);
	LOG_DBG("frame_no(0x%x)/frame_bundle id(0x%x) is queued\n"
		"magic_num(%d) (user sequence) is queued\n",
		frameparamsbase->frame_bundle->id,
		framejob->frameparam.frame_bundle->id,
		frameparams.magic_num);

	return 0;
}
EXPORT_SYMBOL(mtk_isp_enqueue);

const struct dev_pm_ops ISP_pm_ops = {
	.suspend = isp_pm_suspend,
	.resume = isp_pm_resume,
	.freeze = isp_pm_suspend,
	.thaw = isp_pm_resume,
	.poweroff = isp_pm_suspend,
	.restore = isp_pm_resume,
	.restore_noirq = isp_pm_restore_noirq,
};

static struct platform_driver IspDriver = {
	.probe = isp_probe,
	.remove = isp_remove,
	.suspend = isp_suspend,
	.resume = isp_resume,
	.driver = {
		   .name = ISP_DEV_NAME,
		   .owner = THIS_MODULE,
		   .of_match_table = isp_of_ids,
#ifdef CONFIG_PM
		   .pm = &ISP_pm_ops,
#endif
			}
};

static int __init isp_init(void)
{
	int ret = 0;

	LOG_DBG("- %s E.\n", __func__);

	ret = platform_driver_register(&IspDriver);
	if ((ret) < 0) {
		LOG_NOTICE("platform_driver_register fail\n");
		return ret;
	}

	LOG_DBG("- %s X. ret: %d.\n", __func__, ret);
	return ret;
}

static void __exit isp_exit(void)
{
	LOG_DBG("- %s E.\n", __func__);

	platform_driver_unregister(&IspDriver);

	LOG_DBG("- %s X.\n", __func__);
}

module_init(isp_init);
module_exit(isp_exit);
MODULE_DESCRIPTION("Camera ISP driver");
MODULE_AUTHOR("SW2");
MODULE_LICENSE("GPL");
