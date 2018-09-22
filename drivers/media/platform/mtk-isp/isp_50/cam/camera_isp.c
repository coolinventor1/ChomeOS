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
#include <linux/of_platform.h>
#include <linux/of_irq.h>
#include <linux/of_address.h>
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
#include "camera_isp.h"
#include "camera_isp-regs.h"
#include "camera_isp-v4l2.h"
#include "mtk_isp-ctx.h"
#include "mtk_vpu.h"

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
static const struct of_device_id mtk_isp_of_ids[] = {
	{.compatible = "mediatek,mt8183-camisp",},
	{}
};

static struct ispworkquetable isp_workque[ISP_IRQ_TYPE_MAX] = {
	{ISP_IRQ_TYPE_CAMA_ST},
	{ISP_IRQ_TYPE_CAMB_ST},
	{ISP_IRQ_TYPE_UNIA_ST}
};

/******* Utility ***********/
u32 get_img_fmt(u32 fourcc)
{
	switch (fourcc) {
	case V4L2_PIX_FMT_MTISP_B10:
		return img_fmt_bayer10;
	case V4L2_PIX_FMT_MTISP_F10:
		return img_fmt_fg_bayer10;
	default:
		return img_fmt_unknown;
	}
}

static struct isp_p1_device *get_p1_device(struct device *dev)
{
	struct mtk_isp_p1_drv_data *drv_data =
		dev_get_drvdata(dev);

	if (drv_data)
		return &drv_data->p1_dev;
	else
		return NULL;
}

static struct isp_p1_device *search_p1_device(void)
{
	struct isp_p1_device *p1_dev = NULL;
	struct platform_device *pdev = NULL;
	struct device_node *pnode = of_find_node_by_name(NULL, ISP_NODE_NAME);

	if (pnode != NULL) {
		pdev = of_find_device_by_node(pnode);
		p1_dev = get_p1_device(&pdev->dev);
	}
	return p1_dev;
}

static unsigned int isp_mstojiffies(unsigned int Ms)
{
	return ((Ms * HZ + 512) >> 10);
}

static unsigned int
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

static void isp_dumpdmadeepdbg(struct isp_p1_device *p1_dev,
				enum ISP_IRQ_TYPE_ENUM module)
{
	unsigned int dmaerr[_cam_max_];
	char cam[10] = { '\0' };
	enum ISP_DEV_NODE_ENUM regmodule;

	switch (module) {
	case ISP_IRQ_TYPE_CAMA_ST:
		regmodule = ISP_CAM_A_IDX;
		strncpy(cam, "CAM_A", sizeof("CAM_A"));
		break;
	case ISP_IRQ_TYPE_CAMB_ST:
		regmodule = ISP_CAM_B_IDX;
		strncpy(cam, "CAM_B", sizeof("CAM_B"));
		break;
	default:
		dev_err(&p1_dev->pdev->dev, "unsupported module:0x%x\n", module);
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

	push_irq_log(p1_dev, module, _LOG_ERR, "camsys:0x%x\n",
				ISP_RD32(ISP_CAMSYS_CONFIG_BASE(p1_dev->isp_devs)));

	push_irq_log(p1_dev, module, _LOG_ERR,
		"%s:IMGO:0x%x,RRZO:0x%x,AAO=0x%x,AFO=0x%x,LCSO=0x%x,UFEO=0x%x\n",
		       cam,
		       dmaerr[_imgo_],
		       dmaerr[_rrzo_],
		       dmaerr[_aao_],
		       dmaerr[_afo_],
		       dmaerr[_lcso_],
		       dmaerr[_ufeo_]);
	push_irq_log(p1_dev, module, _LOG_ERR,
		"%s:PDO=0x%x,PSO=0x%x\nEISO=0x%x,RSSO=0x%x,UFGO=0x%x,FLKO=0x%x\n",
		       cam,
		       dmaerr[_pdo_],
		       dmaerr[_pso_],
		       dmaerr[_lmvo_],
		       dmaerr[_rsso_],
		       dmaerr[_ufgo_],
		       dmaerr[_flko_]);
	push_irq_log(p1_dev, module, _LOG_ERR,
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

static int camsys_power_on(struct isp_p1_device *p1_dev)
{
	struct platform_device *pdev = p1_dev->pdev;
	int ret;

	ret = pm_runtime_get_sync(p1_dev->isp_ctx.isp_clk.dev);
	if (ret)
		dev_err(&pdev->dev, "pm_runtime_get_sync fail %d", ret);
	return ret;
}

static int camsys_power_off(struct isp_p1_device *p1_dev)
{
	int ret;
	struct platform_device *pdev = p1_dev->pdev;

	ret = pm_runtime_put_sync(p1_dev->isp_ctx.isp_clk.dev);
	if (ret)
		dev_err(&pdev->dev, "pm_runtime_put_sync fail %d", ret);
	return ret;
}

static void prepare_enable_ccf_clock(struct isp_p1_device *p1_dev)
{
	struct platform_device *pdev = p1_dev->pdev;
	int ret;

	/* must keep this clk open order: */
	/* CG_SCP_SYS_DIS-> CG_DISP0_SMI_COMMON -> CG_SCP_SYS_ISP/CAM -> ISP clk */

	/* enable through smi API */
	dev_info(&pdev->dev, "enable CG/MTCMOS through SMI CLK API\n");
	ret = mtk_smi_larb_get(p1_dev->isp_ctx.isp_clk.larbipu);
	if (ret)
		dev_err(&pdev->dev, "mtk_smi_larb_get larb3 fail %d", ret);

	ret = mtk_smi_larb_get(p1_dev->isp_ctx.isp_clk.larbcam);
	if (ret)
		dev_err(&pdev->dev, "mtk_smi_larb_get larb6 fail %d", ret);

	dev_info(&pdev->dev, "isp_cam_camsys rate=%ld\n",
		clk_get_rate(p1_dev->isp_ctx.isp_clk.isp_cam_camsys));
	ret = clk_prepare_enable(p1_dev->isp_ctx.isp_clk.isp_cam_camsys);
	if (ret)
		dev_err(&pdev->dev, "cannot pre-en isp_cam_camsys clock\n");

	dev_info(&pdev->dev, "isp_cam_camtg rate=%ld\n",
		clk_get_rate(p1_dev->isp_ctx.isp_clk.isp_cam_camtg));
	ret = clk_prepare_enable(p1_dev->isp_ctx.isp_clk.isp_cam_camtg);
	if (ret)
		dev_err(&pdev->dev, "cannot pre-en isp_cam_camtg clock\n");

}

static void disable_unprepare_ccf_clock(struct isp_p1_device *p1_dev)
{
	struct platform_device *pdev = p1_dev->pdev;

	/* must keep this clk close order: */
	/* ISP clk -> CG_SCP_SYS_ISP/CAM -> CG_DISP0_SMI_COMMON -> CG_SCP_SYS_DIS*/

	clk_disable_unprepare(p1_dev->isp_ctx.isp_clk.isp_cam_camtg);
	clk_disable_unprepare(p1_dev->isp_ctx.isp_clk.isp_cam_camsys);

	dev_info(&pdev->dev, "disable CG/MTCMOS through SMI CLK API\n");
	mtk_smi_larb_put(p1_dev->isp_ctx.isp_clk.larbcam);
	mtk_smi_larb_put(p1_dev->isp_ctx.isp_clk.larbipu);
}

static void isp_enableclock(bool en, void *data)
{
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(data);
	struct platform_device *pdev = p1_dev->pdev;

	dev_info(&pdev->dev, "%s en: %d\n", __func__, en);
	if (en) {
		/*CCF*/
		dev_info(&pdev->dev, "CCF:prepare_enable clk\n");
		spin_lock(&(p1_dev->ispinfo.spinlockclock));
		p1_dev->isp_ctx.enabled_clk_cnt++;
		spin_unlock(&(p1_dev->ispinfo.spinlockclock));
		camsys_power_on(p1_dev);
		prepare_enable_ccf_clock(p1_dev);
		dev_info(&pdev->dev,
			"NEED UPDATE CAMSYS_HALT1_EN: LSCI & BPCI SETTING\n");
	} else {		/* Disable clock. */
		dev_info(&pdev->dev, "CCF:disable_unprepare clk\n");
		spin_lock(&(p1_dev->ispinfo.spinlockclock));
		if (p1_dev->isp_ctx.enabled_clk_cnt == 0) {
			spin_unlock(&(p1_dev->ispinfo.spinlockclock));
			dev_info(&pdev->dev,
				"isp_dev->enabled_clk_cnt aleady be 0, do nothing\n");
			return;
		}

		p1_dev->isp_ctx.enabled_clk_cnt--;
		spin_unlock(&(p1_dev->ispinfo.spinlockclock));
		disable_unprepare_ccf_clock(p1_dev);
		camsys_power_off(p1_dev);
	}
}

static int isp_wait_irq(struct isp_p1_device *p1_dev,
				struct isp_wait_irq_struct *WaitIrq)
{
	struct platform_device *pdev = p1_dev->pdev;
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
		dev_err(&pdev->dev, "WaitIrq: type error(%d)\n", irqtype);
		return -EFAULT;
	}

	if (evtst_type >= ISP_IRQ_ST_MAX) {
		dev_err(&pdev->dev, "WaitIrq: st_type error(%d)\n", evtst_type);
		return -EFAULT;
	}

	if (evtuserkey >= ISP_ISR_MAX_NUM ||
		evtuserkey < 0) {
		dev_err(&pdev->dev, "WaitIrq: userkey error(%d)\n", evtuserkey);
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
		dev_dbg(&pdev->dev,
			"interrupted by system signal,return value(%d)\n", timeout);
		dev_dbg(&pdev->dev,
			"irq irqtype/User/Sts(0x%x/%d/0x%x)\n",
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

		dev_err(&pdev->dev,
			"ERRRR WaitIrq Clear(%d) irqtype(%d) StType(%d)",
			WaitIrq->eventinfo.clear_type, irqtype, evtst_type);
		dev_err(&pdev->dev,
			"Status(0x%08X) WaitStatus(0x%08X) timeout(%d) key(%d)\n",
			irqStatus, evtstatus, timeout, evtuserkey);

		ret = -EFAULT;
		goto EXIT;
	}

NON_CLEAR_WAIT:
	/* 3. get interrupt and update time related information that would be */
	/* return to user */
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

static struct mtk_isp_ctx_desc mtk_isp_ctx_desc_p1
	= {"proc_device_camisp", mtk_isp_ctx_p1_init,};

static int mtk_isp_probe(struct platform_device *pdev)
{
	int ret = 0;
	int i = 0, j = 0;
	void *tmp;
	struct mtk_isp_p1_drv_data *drv_data;
	struct isp_p1_device *p1_dev = NULL;
	struct mtk_isp_p1_ctx *isp_ctx;
	struct isp_device *isp_dev = NULL;
	struct device *dev = NULL;
	struct resource *res = NULL;
	char name[8];
	struct platform_device *pDevTmp = pdev;
	struct device_node *node;

	dev_info(&pdev->dev, "E. ISP driver probe.\n");

	/* Get platform_device parameters */
	if (pdev == NULL) {
		dev_err(&pdev->dev, "pdev is NULL\n");
		return -ENXIO;
	}

	dev_info(&pdev->dev, "devnode(%s)\n", pdev->dev.of_node->name);

	/* Allocate context */
	drv_data = devm_kzalloc(&pdev->dev, sizeof(*drv_data), GFP_KERNEL);
	dev_set_drvdata(&pdev->dev, drv_data);

	p1_dev = &drv_data->p1_dev;
	isp_ctx = &p1_dev->isp_ctx;
	p1_dev->pdev = pdev;
	p1_dev->isp_devs =
	    krealloc(p1_dev->isp_devs,
			sizeof(struct isp_device) * ISP_DEV_NODE_NUM, GFP_KERNEL);
	if (!p1_dev->isp_devs) {
		dev_err(&pdev->dev, "Unable to allocate isp_devs\n");
		return -ENOMEM;
	}

	/* Create class register */
	p1_dev->pispclass = class_create(THIS_MODULE, "ispdrv");
	if (IS_ERR(p1_dev->pispclass)) {
		ret = PTR_ERR(p1_dev->pispclass);
		dev_err(&pdev->dev, "Exit, Unable to create class, err = %d\n", ret);
				return ret;
	}

	dev = device_create(p1_dev->pispclass, NULL, p1_dev->ispdevno, NULL,
							ISP_DEV_NAME);
	if (IS_ERR(dev)) {
		ret = PTR_ERR(dev);
		dev_err(&pdev->dev,
			"Exit, Failed to create device: /dev/%s, err = %d\n",
			ISP_DEV_NAME, ret);
		return ret;
	}

	/* Init spinlocks */
	spin_lock_init(&(p1_dev->ispinfo.spinlockispref));
	spin_lock_init(&(p1_dev->ispinfo.spinlockisp));
	for (i = 0; i < ISP_IRQ_TYPE_MAX; i++) {
		spin_lock_init(&(p1_dev->ispinfo.spinlockirq[i]));
		spin_lock_init(&(p1_dev->ispinfo.spinlockirqcnt[i]));
	}
	spin_lock_init(&(p1_dev->ispinfo.spinlockrtbc));
	spin_lock_init(&(p1_dev->ispinfo.spinlockclock));

	/* get camisp iomap registers */
	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, ISP_NODE_NAME);
	p1_dev->isp_devs[0].regs = devm_ioremap_resource(&pdev->dev, res);

	dev_info(&pdev->dev, "map_addr=0x%lx\n",
		(unsigned long)p1_dev->isp_devs[0].regs);

	if (!p1_dev->isp_devs[0].regs) {
		dev_err(&pdev->dev, "Unable to ioremap registers, of_iomap fail, devnode(%s).\n",
			pdev->dev.of_node->name);
		return -ENOMEM;
	}

	/* iomap registers */
	for (i = ISP_UNI_A_IDX; i < ISP_DEV_NODE_NUM; i++) {
		isp_dev = &(p1_dev->isp_devs[i]);
		isp_dev->dev = &pdev->dev;
		sprintf(name, "cam%u", i);
		res = platform_get_resource_byname(pdev, IORESOURCE_MEM, name);
		p1_dev->isp_devs[i].regs = devm_ioremap_resource(&pdev->dev, res);

		dev_info(&pdev->dev, "%s, map_addr=0x%lx\n",
			name, (unsigned long)p1_dev->isp_devs[i].regs);

		if (!p1_dev->isp_devs[i].regs) {
			dev_err(&pdev->dev,
				"of_iomap fail, nr_isp_devs=%d, devnode(%s).\n",
				i, name);
			return -ENOMEM;
		}
	}

	/* get IRQ ID and request IRQ */
	for (i = 0; i < ARRAY_SIZE(irq_cb_tbl); i++) {
		struct irq_data *irq_data;
		u32 trigger_type;

		isp_dev = &(p1_dev->isp_devs[i + 1]);
		isp_dev->irq = platform_get_irq_byname(pdev, irq_cb_tbl[i].device_name);
		irq_data = irq_get_irq_data(isp_dev->irq);
		trigger_type = irq_get_trigger_type(irq_data->irq);

		if (isp_dev->irq > 0 && (irq_cb_tbl[i].isr_fp != NULL)) {
			dev_info(&pdev->dev,
				"%s: isp_dev->irq %d,  irq %d, hwirq:%d, trigger_type:%d\n",
				irq_cb_tbl[i].device_name, isp_dev->irq,
				irq_data->irq, irq_data->hwirq, trigger_type);
			ret = request_irq(isp_dev->irq,
					(irq_handler_t) irq_cb_tbl[i].isr_fp, trigger_type,
					(const char *)irq_cb_tbl[i].device_name, isp_ctx);
			if (ret) {
				dev_err(&pdev->dev,
					"request_irq fail, devnode(%s)\n",
					pdev->dev.of_node->name);
				dev_err(&pdev->dev, "irq=%d, ISR: %s\n",
					isp_dev->irq,
					irq_cb_tbl[i].device_name);
				return ret;
			}

			dev_info(&pdev->dev,
				"Registered irq=%d, irq_data->hwirq:%d, ISR: %s\n",
				irq_data->hwirq, isp_dev->irq, irq_cb_tbl[i].device_name);
		} else {
			dev_info(&pdev->dev,
				"No IRQ!!: irq=%d, irq_data->hwirq:%d, ISR: %s\n",
				irq_data->hwirq, isp_dev->irq, irq_cb_tbl[i].device_name);
		}
	}

	/* CCF */
	dev = &pDevTmp->dev;

	node = of_parse_phandle(dev->of_node, "mediatek,larb", 0);
	if (!node) {
		dev_err(&pdev->dev, "no mediatek,larb found");
		return -ENXIO;
	}
	pDevTmp = of_find_device_by_node(node);
	if (!pDevTmp) {
		dev_err(&pdev->dev, "no mediatek,larb device found");
		return -ENXIO;
	}
	p1_dev->isp_ctx.isp_clk.larbipu = &pDevTmp->dev;

	node = of_parse_phandle(dev->of_node, "mediatek,larb", 1);
	if (!node) {
		dev_err(&pdev->dev, "no mediatek,larb found");
		return -ENXIO;
	}

	pDevTmp = of_find_device_by_node(node);
	if (!pDevTmp) {
		dev_err(&pdev->dev, "no mediatek,larb device found");
		return -ENXIO;
	}

	p1_dev->isp_ctx.isp_clk.larbcam = &pDevTmp->dev;
	p1_dev->isp_ctx.isp_clk.dev = &pdev->dev;

	p1_dev->isp_ctx.isp_clk.isp_cam_camsys =
		devm_clk_get(&pdev->dev, "CAMSYS_CAM_CGPDN");
	p1_dev->isp_ctx.isp_clk.isp_cam_camtg =
		devm_clk_get(&pdev->dev, "CAMSYS_CAMTG_CGPDN");

	if (IS_ERR(p1_dev->isp_ctx.isp_clk.isp_cam_camsys)) {
		dev_err(&pdev->dev, "cannot get isp_cam_camsys clock\n");
		return -ENXIO;
	}
	if (IS_ERR(p1_dev->isp_ctx.isp_clk.isp_cam_camtg)) {
		dev_err(&pdev->dev, "cannot get isp_cam_camtg clock\n");
		return -ENXIO;
	}

	pm_runtime_enable(&pdev->dev);

	/* initialize the v4l2 common part */
	ret = mtk_isp_dev_core_init(pdev, &drv_data->isp_dev, &mtk_isp_ctx_desc_p1);
	if (ret)
		dev_err(&pdev->dev, "P1 v4l2 common part init failed: %d\n", ret);

	/* Init irqcntinfo */
	for (i = 0; i < ISP_IRQ_TYPE_MAX; i++) {
		for (j = 0; j < ISP_ISR_MAX_NUM; j++) {
			p1_dev->ispinfo.irqcntinfo.m_err_int_cnt[i][j] = 0;
			p1_dev->ispinfo.irqcntinfo.m_warn_int_cnt[i][j] = 0;
		}
		p1_dev->ispinfo.irqcntinfo.m_err_int_mark[i] = 0;
		p1_dev->ispinfo.irqcntinfo.m_warn_int_mark[i] = 0;
		p1_dev->ispinfo.irqcntinfo.m_int_usec[i] = 0;

		init_waitqueue_head(&p1_dev->ispinfo.waitqueuehead[i]);

		isp_workque[i].module = i;
		memset((void *)&(isp_workque[i].isp_bh_work), 0,
			sizeof(isp_workque[i].isp_bh_work));
		INIT_WORK(&(isp_workque[i].isp_bh_work), isp_bh_workqueue);
	}

#ifdef CONFIG_PM_WAKELOCKS
	wakeup_source_init(&p1_dev->isp_ctx.isp_wake_lock, "isp_lock_wakelock");
#else
	wake_lock_init(&p1_dev->isp_ctx.isp_wake_lock, WAKE_LOCK_SUSPEND,
		"isp_lock_wakelock");
#endif

	for (i = 0; i < ISP_DEV_NODE_NUM; i++)
		p1_dev->isp_ctx.suspnedrecord[i] = 0;

	/* Init p1_dev->ispinfo */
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

	/* isr log */
	if (PAGE_SIZE <
		((ISP_IRQ_TYPE_MAX *
		NORMAL_STR_LEN * ((DBG_PAGE + INF_PAGE + ERR_PAGE) + 1)))) {
		i = 0;
		while (i < ((ISP_IRQ_TYPE_MAX * NORMAL_STR_LEN *
				((DBG_PAGE + INF_PAGE + ERR_PAGE) + 1))))
			i += PAGE_SIZE;
	} else {
		i = PAGE_SIZE;
	}
	p1_dev->isp_ctx.plog_kmalloc = kmalloc(i, GFP_KERNEL);
	if ((p1_dev->isp_ctx.plog_kmalloc) == NULL) {
		dev_err(&pdev->dev, "mem not enough\n");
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

	dev_info(&pdev->dev, "- X. ISP driver probe.\n");

	return ret;
}

static int mtk_isp_remove(struct platform_device *pdev)
{
	/* struct resource *pRes; */
	int irqnum;
	struct isp_p1_device *p1_dev = NULL;

	p1_dev = get_p1_device(&pdev->dev);

	dev_info(&pdev->dev, "- E.\n");

	/* Release IRQ */
	disable_irq(p1_dev->ispinfo.irqnum);
	irqnum = platform_get_irq(pdev, 0);
	free_irq(irqnum, NULL);

	device_destroy(p1_dev->pispclass, p1_dev->ispdevno);
	class_destroy(p1_dev->pispclass);
	p1_dev->pispclass = NULL;

	/* free the memory areas */
	kfree(p1_dev->isp_ctx.plog_kmalloc);
	kfree(p1_dev);

	pm_runtime_disable(&pdev->dev);

	return 0;
}

static int mtk_isp_suspend(struct device *dev)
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

	p1_dev = get_p1_device(dev);
	ret = 0;
	module = -1;
	strncpy(moduleName, dev->of_node->name, 127);

	/*
	 * Check clock counter instead of check p1_dev->ispinfo.usercount
	 * for ensuring current clocks are on or off
	 */
	spin_lock(&(p1_dev->ispinfo.spinlockclock));
	if (!p1_dev->isp_ctx.enabled_clk_cnt) {
		spin_unlock(&(p1_dev->ispinfo.spinlockclock));
		if (strcmp(moduleName,
				irq_cb_tbl[ISP_IRQ_TYPE_CAMA_ST].device_name) == 0) {
			dev_dbg(dev, "%s - X. usercount=%d,wakelock:%d\n", moduleName,
				p1_dev->ispinfo.usercount, p1_dev->isp_ctx.enabled_clk_cnt);
		} else if (p1_dev->ispinfo.usercount != 0) {
			dev_dbg(dev, "%s - X. usercount=%d\n",
			     moduleName,
			     p1_dev->ispinfo.usercount);
			dev_dbg(dev, "isp_dev->enabled_clk_cnt=0, wakelock:%d\n",
			     p1_dev->isp_ctx.enabled_clk_cnt);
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
	case ISP_IRQ_TYPE_MAX:
		dev_err(dev, "dev name is not found (%s)\n", moduleName);
		break;
	case ISP_IRQ_TYPE_UNIA_ST:
	default:
		break;
	}

	if (module < 0)
		goto EXIT;

	regVal = ISP_RD32(REG_TG_VF_CON(p1_dev->isp_devs, module));

	if (regVal & 0x01) {
		dev_dbg(dev, "%s_suspend,disable VF,clk:%d\n",
			moduleName,
			p1_dev->isp_ctx.enabled_clk_cnt);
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

			dev_dbg(dev, "%s: wait 1VD (%d)\n", moduleName, loopCnt);
			ret = isp_wait_irq(p1_dev, &waitirq);
			/* first wait is clear wait, others are non-clear wait */
			waitirq.eventinfo.clear_type = ISP_IRQ_CLEAR_NONE;
		} while (--loopCnt);

		if (-ERESTARTSYS == ret) {
			dev_dbg(dev,
				"%s: interrupt by system signal, wait idle\n", moduleName);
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
				dev_dbg(dev, "%s: wait idle done\n", moduleName);
			else
				dev_dbg(dev, "%s: wait idle timeout(%lld)\n",
					moduleName, (sec - m_sec));
		}

		/*
		 * backup: frame CNT
		 * After VF enable, The frame count will be 0 at next VD;
		 * if it has P1_DON after set vf disable, p1_dev->isp_ctx.bkreg no need
		 * to add 1
		 */
		regtgst = ISP_RD32_TG_CAM_FRM_CNT(p1_dev, irqtype, module);
		p1_dev->isp_ctx.bkreg[irqtype].cam_tg_inter_st = regtgst;
		regVal = ISP_RD32(REG_TG_SEN_MODE(p1_dev->isp_devs, module));
		ISP_WR32(REG_TG_SEN_MODE(p1_dev->isp_devs, module),
				(regVal & (~0x01)));
	} else {
		dev_dbg(dev, "%s_suspend,clk:%d\n",
			moduleName, p1_dev->isp_ctx.enabled_clk_cnt);
		p1_dev->isp_ctx.suspnedrecord[module] = 0;
	}

EXIT:
	/* last dev node will disable clk "isp_dev->enabled_clk_cnt" times */
	spin_lock(&(p1_dev->ispinfo.spinlockclock));
	loopCnt = p1_dev->isp_ctx.enabled_clk_cnt;
	spin_unlock(&(p1_dev->ispinfo.spinlockclock));

	dev_dbg(dev, "%s - X. last dev node,disable clk:%d\n",
		moduleName, loopCnt);
	while (loopCnt > 0) {
		isp_enableclock(MFALSE, &p1_dev->isp_ctx);
		loopCnt--;
	}

	return 0;
}

static int mtk_isp_resume(struct device *dev)
{
	unsigned int regVal;
	int irqtype, ret, module;
	char moduleName[128];
	struct isp_p1_device *p1_dev;

	p1_dev = get_p1_device(dev);
	ret = 0;
	module = -1;
	strncpy(moduleName, dev->of_node->name, 127);

	if (p1_dev->ispinfo.usercount == 0) {
		/* Only print cama log */
		if (strcmp(moduleName,
			irq_cb_tbl[ISP_IRQ_TYPE_CAMA_ST].device_name) == 0)
			dev_dbg(dev, "%s - X. usercount=0\n", moduleName);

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
	case ISP_IRQ_TYPE_MAX:
		dev_err(dev, "dev name is not found (%s)\n", moduleName);
		break;
	case ISP_IRQ_TYPE_UNIA_ST:
	default:
		break;
	}

	if (module < 0)
		return ret;

	isp_enableclock(MTRUE, &p1_dev->isp_ctx);

	if (p1_dev->isp_ctx.suspnedrecord[module]) {
		dev_dbg(dev, "%s_resume,enable VF,clk:%d\n", moduleName,
			p1_dev->isp_ctx.enabled_clk_cnt);
		p1_dev->isp_ctx.suspnedrecord[module] = 0;

		/*cmos */
		regVal = ISP_RD32(REG_TG_SEN_MODE(p1_dev->isp_devs, module));
		ISP_WR32(REG_TG_SEN_MODE(p1_dev->isp_devs, module),
				(regVal | 0x01));
		/*vf */
		regVal = ISP_RD32(REG_TG_VF_CON(p1_dev->isp_devs, module));
		ISP_WR32(REG_TG_VF_CON(p1_dev->isp_devs, module), (regVal | 0x01));
	} else {
		dev_dbg(dev, "%s_resume,clk:%d\n", moduleName,
			p1_dev->isp_ctx.enabled_clk_cnt);
	}

	return 0;
}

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
			push_irq_log(p1_dev, module, _LOG_ERR,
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
			push_irq_log(p1_dev, module, _LOG_ERR,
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
	struct platform_device *pdev = p1_dev->pdev;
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
		dev_err(&pdev->dev, "unsupported module:0x%x\n", module);
		return CAM_FST_DROP_FRAME;
	}

	dma_en = ISP_RD32(REG_CTL_DMA_EN(p1_dev->isp_devs, module));
	dev_err(&pdev->dev, "dma_en:0x%x\n", dma_en);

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
					dev_err(&pdev->dev, "QueMode product = 0, DROP FRAME\n");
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
					dev_err(&pdev->dev,
						"Not QueMode product = 0, DROP FRAME\n");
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

	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct platform_device *pdev = p1_dev->pdev;
	struct isp_device *isp_devs = p1_dev->isp_devs;

	u32 usercount = atomic_read(&isp_ctx->isp_user_cnt);

	if (usercount < 1)
		return IRQ_HANDLED;

	/*
	 * Avoid touch hwmodule when clock is disable.
	 * DEVAPC will moniter this kind of err
	 */
	if (p1_dev->isp_ctx.enabled_clk_cnt == 0)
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
	default:
		dev_err(&pdev->dev,
			"Wrong IRQ module: %d\n", (unsigned int)module);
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

		push_irq_log(p1_dev, module, _LOG_INF,
			"%s HW_PASS1_DON_ST num:%d\n", __func__, num);
		if (num > 0) {
			num = atomic_dec_return(&isp_ctx->num_frame_composing);
			wake_up_interruptible(&isp_ctx->composing_frame_waitq);
		}

		if (p1_dev->ispinfo.debugmask & ISP_DBG_HW_DON) {
			push_irq_log(p1_dev, module, _LOG_INF,
				"CAM%c P1_HW_DON_%d\n",
				'A' + cardinalnum,
				(p1_dev->isp_ctx.sof_count[module]) ?
						(p1_dev->isp_ctx.sof_count[module] - 1) :
						(p1_dev->isp_ctx.sof_count[module]));
		}
	}

	if ((irqstatus & HW_PASS1_DON_ST) || (irqstatus & SOF_INT_ST))
		cur_v_cnt = ISP_RD32_TG_CAM_FRM_CNT(p1_dev, module, reg_module);
	/* sof , done order chech . */
	if ((irqstatus & HW_PASS1_DON_ST) && (irqstatus & SOF_INT_ST)) {
		if (cur_v_cnt != p1_dev->isp_ctx.sof_count[module])
			push_irq_log(p1_dev, module, _LOG_INF,
				"isp sof_don block, %d_%d\n",
				cur_v_cnt, p1_dev->isp_ctx.sof_count[module]);
	}

	spin_lock(&(p1_dev->ispinfo.spinlockirq[module]));
	if (irqstatus & VS_INT_ST)
		p1_dev->isp_ctx.vsync_cnt[cardinalnum]++;

	/* notify IRQ event and enque ready frame */
	if ((irqstatus & INT_DMA_ST_MASK_CAM) |
			(dmastatus & INT_DMA_ST_MASK_CAM)) {
		unsigned int magic_num;
		unsigned long flags;
		struct mtk_isp_queue_work *isp_composer_work = NULL;

		magic_num = ISP_RD32(REG_MAGIC_NUM(isp_devs, reg_module));
		isp_composer_work = kzalloc(sizeof(*isp_composer_work), GFP_ATOMIC);

		isp_composer_work->isp_ctx = isp_ctx;
		isp_composer_work->request_num = magic_num;
		isp_composer_work->irq_status = (irqstatus & INT_DMA_ST_MASK_CAM) |
			(dmastatus & INT_DMA_ST_MASK_CAM);

		spin_lock_irqsave(&isp_ctx->p1_dequeue_list.lock, flags);
		list_add_tail(&isp_composer_work->list_entry,
			&isp_ctx->p1_dequeue_list.queue);
		isp_ctx->p1_dequeue_list.queueCnt++;
		INIT_WORK(&isp_composer_work->frame_work, isp_dequeue_workqueue);
		queue_work(isp_ctx->p1_dequeue_workq, &isp_composer_work->frame_work);
		spin_unlock_irqrestore(&isp_ctx->p1_dequeue_list.lock, flags);

		push_irq_log(p1_dev, module, _LOG_INF,
				"%s IRQ status event(0x%x) magic_num: %d\n",
				__func__, isp_composer_work->irq_status, magic_num);

		if (irqstatus & SW_PASS1_DON_ST) {
			time = ktime_get();	/* ns */
			sec = time;
			do_div(sec, 1000);	/* usec */
			usec = do_div(sec, 1000000);	/* sec and usec */

			push_irq_log(p1_dev, module, _LOG_INF,
					"SW_PASS1_DON_ST magic_num: %d\n",
					magic_num);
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
					push_irq_log(p1_dev, module, _LOG_INF,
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
			push_irq_log(p1_dev, module, _LOG_INF,
				"%s SOF_INT_ST cq_num: %d, magic_num:%d, cq_baseaddress: %d\n",
				__func__, cq_num, magic_num, cq_baseaddress);
		} else {
			push_irq_log(p1_dev, module, _LOG_INF,
					"%s SOF_INT_ST cq_num: %d, magic_num:%d\n",
					__func__, cq_num, magic_num);
		}

		time = ktime_get();     /* ns */
		sec = time;
		do_div(sec, 1000);    /* usec */
		usec = do_div(sec, 1000000);    /* sec and usec */

		if (frmPeriod == 0) {
			push_irq_log(p1_dev, module, _LOG_ERR,
				"ERROR: Wrong sub-sample period: 0\n");
			goto LB_CAM_SOF_IGNORE;
		}

		/* chk this frame have EOF or not, dynimic dma port chk */
		p1_dev->isp_ctx.framestatus[module] =
			irq_cam_frame_status(p1_dev, reg_module, module, irqDelay);

		if (p1_dev->isp_ctx.framestatus[module] == CAM_FST_DROP_FRAME) {
			push_irq_log(p1_dev, module, _LOG_INF,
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

			push_irq_log(p1_dev, module, _LOG_INF,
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
			push_irq_log(p1_dev, module, _LOG_INF,
					"(0x%x,0x%x,%d)\n",
					ISP_RD32(REG_IMGO_BASE_ADDR(p1_dev->isp_devs,
						reg_module)),
					ISP_RD32(REG_RRZO_BASE_ADDR(p1_dev->isp_devs,
						reg_module)),
					magic_num);
			push_irq_log(p1_dev, module, _LOG_INF,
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
				push_irq_log(p1_dev, module, _LOG_INF,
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

	for (i = 0; i < ISP_ISR_MAX_NUM; i++) {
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
		}
	}

	spin_unlock(&(p1_dev->ispinfo.spinlockirq[module]));

	wake_up_interruptible(&p1_dev->ispinfo.waitqueuehead[module]);

	if (irqstatus & INT_ST_LOG_MASK_CAM || dmastatus & DMA_ST_LOG_MASK_CAM) {
		/* dump log */
		push_irq_log(p1_dev, module, _LOG_INF,
			"CAM%c SOF_%d vcnt(0x%x)\n",
			'A' + cardinalnum,
			p1_dev->isp_ctx.sof_count[module],
			cur_v_cnt);
		push_irq_log(p1_dev, module, _LOG_INF,
			"irqstatus(0x%x), dmastatus(0x%x)\n",
			irqstatus,
			dmastatus);
		push_irq_log(p1_dev, module, _LOG_INF,
			"warnstatus_2(0x%x), irqenstatus(0x%x)\n",
			warnstatus_2,
			irqenstatus);
		schedule_work(&isp_workque[module].isp_bh_work);
	}
	return IRQ_HANDLED;
}

static void isp_bh_workqueue(struct work_struct *pwork)
{
	struct isp_p1_device *p1_dev = search_p1_device();
	struct ispworkquetable *pWorkTable =
	    container_of(pwork, struct ispworkquetable, isp_bh_work);

	dump_irq_log(p1_dev, pWorkTable->module, _LOG_ERR);
	dump_irq_log(p1_dev, pWorkTable->module, _LOG_INF);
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
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct platform_device *pdev = p1_dev->pdev;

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
		dev_err(&pdev->dev, "framejob->request_num(%d) is abnormal\n",
			   framejob->request_num);

		return;
	}

	/* Send event to the usrsapce */
	if (isp_composer_work->irq_status) {
		event_data.frame_number = framejob->frameparam.frame_bundle->id;
		event_data.status_mask = isp_composer_work->irq_status;
		/* TODO: wait V4L2 enqueue buf fix */
		/* mtk_isp_ctx_param_queue_event_dev_state(&framejob->frameparam,
		 * &event_data);
		 */
	}

	/* Pass to user space */
	mtk_isp_notify(isp_ctx, &framejob->frameparam);
	dev_info(&pdev->dev,
		"framejob->request_num(%d) is finished\n", framejob->request_num);

	kfree(framejob);
}

static int isp_open_context(struct isp_p1_device *p1_dev)
{
	int ret = 0;
	struct platform_device *pdev = p1_dev->pdev;
	struct mtk_isp_p1_ctx *isp_ctx = &p1_dev->isp_ctx;

	dev_info(&pdev->dev, "%s\n", __func__);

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
	spin_lock_init(&isp_ctx->p1_dequeue_list.lock);
	isp_ctx->p1_dequeue_list.queueCnt = 0;

	return ret;
}

static int isp_release_context(struct isp_p1_device *p1_dev)
{
	struct mtk_isp_p1_ctx *isp_ctx;
	struct mtk_isp_queue_work *framejob, *tmp_framejob;
	struct isp_dequeue_num *framedonejob, *tmp_framedonejob;
	struct platform_device *pdev = p1_dev->pdev;

	dev_dbg(&pdev->dev, "%s\n", __func__);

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

static u32 query_fg_constraint(u32 size)
{
	return (size & 0x3) ? 0 : 1;
}

static u32 query_fg_align_size(u32 size)
{
	return ((size + 0x3) & ~0x3);
}

static u32 query_p2_constraint(u32 size)
{
	return (size & 0x1) ? 0 : 1;
}

static u32 query_p2_stride_constraint(u32 stride)
{
	return (stride + 0x3) & (~0x3);
}

static u32 query_pix_mode_constraint(struct platform_device *pdev,
				u32 size, u32 pix_mode)
{
	/*
	 *1 pix mode => 2n
	 *2 pix mode => 4n
	 *but current flow , user have no pix mode information, so fix 4n for safety
	 */
	u32 divisor = 0x3;

	switch (pix_mode) {
	case pix_mode_none:
	case pix_mode_4:
		divisor = 0x7;
		break;
	case pix_mode_2:
		divisor = 0x3;
		break;
	case pix_mode_1:
		divisor = 0x1;
		break;
	default:
		dev_err(&pdev->dev, "pix mode error(%d)", pix_mode);
		break;
	}
	if (size & divisor)
		return 0;
	else
		return 1;
}

static u32 query_pix_mode_align_size(struct platform_device *pdev,
				u32 size, u32 pix_mode)
{
	u32 divisor = 0x7, align_size = size;

	switch (pix_mode) {
	case pix_mode_none:
	case pix_mode_4:
		divisor = 0x7;
		break;
	case pix_mode_2:
		divisor = 0x3;
		break;
	case pix_mode_1:
		divisor = 0x1;
		break;
	default:
		dev_err(&pdev->dev, "pix mode error(%d)", pix_mode);
		break;
	}
	align_size = ((align_size + divisor) & ~divisor);
	return align_size;
}

static bool query_imgo_constraint(struct platform_device *pdev, u32 img_width,
				u32 img_format, u8 pix_mode,
				u32 *stride, u32 *xsize)
{
	if (img_width & 0x3)
		img_width += (4 - (img_width & 0x3));

	switch (img_format) {
	case img_fmt_bayer10:
		/* width need 4 alignment to make sure xsize is 8-alignment */
		if (img_width & 0x2) {
			dev_info(&pdev->dev,
				"WARNING: constraint: 4 align for img_width(%d)\n",
				img_width);
			img_width -= 2;
		}
		*xsize = (img_width * 10 + 7) / 8;
		*xsize += (*xsize & 0x1);

		/* expand stride, instead of shrink width */
		if (!((query_pix_mode_constraint(pdev, *xsize, pix_mode)
				&& query_p2_constraint(*xsize)))) {
			u32 aligned = query_pix_mode_align_size(pdev, *xsize,
								pix_mode);
			if (query_p2_constraint(aligned))
				dev_info(&pdev->dev,
					"constraint: align xsize(%d/%d)\n",
					*xsize, aligned);
			else
				dev_info(&pdev->dev,
					"cannot pass p2 constraint(%d)\n",
					*xsize);
			*xsize = aligned;
		}
		break;
	default:
		*xsize = img_width = 0;
		dev_err(&pdev->dev, "NOT SUPPORT img_format(%d)", img_format);
		return false;
	}

	*xsize = query_p2_stride_constraint(*xsize);
	*stride = *xsize;
	dev_info(&pdev->dev,
		"%s: img_width(%d), img_format(%d), pix_mode(%d), xsize(%d)\n",
		__func__, img_width, img_format, pix_mode, *xsize);
	return true;
}

static bool query_rrzo_constraint(struct platform_device *pdev, u32 img_width,
				u32 img_format, u8 pix_mode,
				u32 *stride, u32 *xsize)
{
	if (img_width&0x3)
		img_width += (4 - (img_width & 0x3));

	switch (img_format) {
	case img_fmt_fg_bayer10:
		*xsize = img_width*3>>1;
		*xsize = (*xsize*10 + 7) / 8;

		switch (pix_mode) {
		case pix_mode_none:
		case pix_mode_4:
			*xsize = (*xsize + 0xf) & (~0xf);
			break;
		case pix_mode_2:
			*xsize = (*xsize + 0x7) & (~0x7);
			break;
		case pix_mode_1:
		default:
			*xsize = (*xsize + 0x3) & (~0x3);
			break;
		}

		/* expand stride, instead of shrink width */
		if (!query_fg_constraint(*xsize)) {
			u32 aligned = query_fg_align_size(*xsize);

			dev_info(&pdev->dev, "align fg xsize(%d/%d)\n",
				*xsize, aligned);
			*xsize = aligned;
		}
		break;
	default:
		*xsize = img_width = 0;
		dev_info(&pdev->dev, "rrzo NOT SUPPORT img_format(%d)",
			img_format);
		return false;
	}

	*stride = *xsize;
	dev_info(&pdev->dev,
		"%s: img_width(%d), img_format(%d), pix_mode(%d), xsize(%d)\n",
		__func__, img_width, img_format, pix_mode, *xsize);
	return true;
}

/******* ISP P1 Interface ***********/
int mtk_isp_open(struct platform_device *pdev)
{
	s32 usercount;
	int ret = 0;
	struct isp_p1_device *p1_dev;
	struct mtk_isp_p1_ctx *isp_ctx;

	dev_info(&pdev->dev,
		"%s, devnode(%s)\n", __func__, pdev->dev.of_node->name);

	p1_dev = get_p1_device(&pdev->dev);
	isp_ctx = &p1_dev->isp_ctx;
	usercount = atomic_inc_return(&p1_dev->isp_ctx.isp_user_cnt);

	dev_info(&pdev->dev,
		"open isp_dev = 0x%p, usercount=%d\n", p1_dev, usercount);

	if (usercount == 1) {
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

		isp_open_context(p1_dev);
		/* Enable clock */
		isp_enableclock(MTRUE, isp_ctx);

		if (isp_composer_init(isp_ctx) < 0) {
			dev_err(&pdev->dev, "isp_composer_init fail\n");
			return -1;
		}

		/*ISP HW INIT */
		isp_ctx->isp_hw_module = ISP_CAM_B_IDX;
		isp_composer_hw_init(isp_ctx);

		/* Maybe need to set clock PMQoS enable memory bandwidth PMQoS*/

	}
	dev_info(&pdev->dev, "usercount = %d\n", usercount);
	return ret;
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

	dev_info(&pdev->dev, "%s, devnode(%s)\n",
		__func__, pdev->dev.of_node->name);

	if (!pdev) {
		dev_err(&pdev->dev, "platform device is NULL\n");
		return -EINVAL;
	}

	p1_dev = get_p1_device(&pdev->dev);
	isp_ctx = &p1_dev->isp_ctx;

	if (atomic_dec_and_test(&p1_dev->isp_ctx.isp_user_cnt)) {
		/* Maybe need to remove PMQoS request of clock and memory bandwidth */
		isp_composer_hw_deinit(isp_ctx, composer_deinit_done_cb);
		isp_release_context(p1_dev);
	}
	dev_info(&pdev->dev, "[camera_isp]%s usercount = %d\n", __func__,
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

	dev_dbg(&pdev->dev, "[camera_isp]%s, enabled_dma_ports(0x%x)\n", __func__,
		isp_ctx->enabled_dma_ports);
	return ret;
}
EXPORT_SYMBOL(mtk_isp_prepare);

int mtk_isp_streamon(struct platform_device *pdev, u16 id)
{
	struct isp_p1_device *p1_dev;
	struct mtk_isp_p1_ctx *isp_ctx;
	s32 count;
	int enable_dma = 0, i = 0;
	struct p1_config_param config_param;

	dev_info(&pdev->dev, "[camera_isp]%s\n", __func__);

	p1_dev = get_p1_device(&pdev->dev);
	isp_ctx = &p1_dev->isp_ctx;

	/* Config CQ */
	enable_dma = isp_ctx->enabled_dma_ports;
	dev_info(&pdev->dev, "[camera_isp] enabled_dma_ports=0x%x\n", enable_dma);

	/* sensor config */
	/* TODO: read sensor configuration */
	/* OV5695 preview 2592x1944@30fps; */
	/* Preview config */
	config_param.cfg_in_param.continuous = 0x1;	/* fixed */
	config_param.cfg_in_param.subsample = 0x0;	/* no subsample */
	config_param.cfg_in_param.pixel_mode = pix_mode_1;/* _1_pix_, fixed */
	config_param.cfg_in_param.data_pattern = 0x0;	/* normal, fixed */
	/* img_fmt_bayer10, by sensor */
	config_param.cfg_in_param.img_fmt = img_fmt_bayer10;
	/* ERawPxlID_B => B_G_G_R, by sensor */
	config_param.cfg_in_param.raw_pixel_id = 0;
	config_param.cfg_in_param.crop.left = 0x0;
	config_param.cfg_in_param.crop.top = 0x0;
	config_param.cfg_in_param.crop.width = 2592;	/* by sensor */
	config_param.cfg_in_param.crop.height = 1944;	/* by sensor */

	if ((enable_dma & R_IMGO) == R_IMGO) {
		u32 stride = 0, xsize = 0;

		config_param.cfg_main_param.pure_raw = 0;
		config_param.cfg_main_param.pure_raw_pack = 0;
		config_param.cfg_main_param.bypass = 0;
		/* EPortIndex_IMGO */
		config_param.cfg_main_param.output.dma_port = 6;
		/* TODO: from v4l2 user */
		config_param.cfg_main_param.output.img_fmt =
			get_img_fmt(V4L2_PIX_FMT_MTISP_B10);
		config_param.cfg_main_param.output.pixel_byte = 10;
		/* TODO: from v4l2 user */
		config_param.cfg_main_param.output.size.w = 2592;
		/* TODO: from v4l2 user */
		config_param.cfg_main_param.output.size.h = 1944;

		query_imgo_constraint(pdev,
				config_param.cfg_main_param.output.size.w,
				config_param.cfg_main_param.output.img_fmt,
				config_param.cfg_in_param.pixel_mode,
				&stride, &xsize);
		config_param.cfg_main_param.output.size.stride = stride;
		config_param.cfg_main_param.output.size.xsize = xsize;

		config_param.cfg_main_param.output.crop.left = 0x0;
		config_param.cfg_main_param.output.crop.top = 0x0;

		/* TODO: from v4l2 user */
		config_param.cfg_main_param.output.crop.width = 2592;
		/* TODO: from v4l2 user */
		config_param.cfg_main_param.output.crop.height = 1944;

		dev_info(&pdev->dev,
			"imgo pixel_byte:%d img_fmt:0x%x\n",
			config_param.cfg_main_param.output.pixel_byte,
			config_param.cfg_main_param.output.img_fmt);
		dev_info(&pdev->dev,
			"imgo param size: w * h = (%0d x %0d) stride:%d\n",
			config_param.cfg_main_param.output.size.w,
			config_param.cfg_main_param.output.size.h,
			config_param.cfg_main_param.output.size.stride);
		dev_info(&pdev->dev,
			"imgo param size: xsize:%d crop: w * h = (%0d x %0d)\n",
			config_param.cfg_main_param.output.size.xsize,
			config_param.cfg_main_param.output.crop.width,
			config_param.cfg_main_param.output.crop.height);
	}

	if ((enable_dma & R_RRZO) == R_RRZO) {
		u32 stride = 0, xsize = 0;

		config_param.cfg_resize_param.bypass = 0;
		/* EPortIndex_RRZO */
		config_param.cfg_resize_param.output.dma_port = 8;
		config_param.cfg_resize_param.output.img_fmt =
			get_img_fmt(V4L2_PIX_FMT_MTISP_F10);
		config_param.cfg_resize_param.output.pixel_byte = 10;
		/* TODO: from v4l2 user */
		config_param.cfg_resize_param.output.size.w = 1280;
		/* TODO: from v4l2 user */
		config_param.cfg_resize_param.output.size.h = 720;

		query_rrzo_constraint(pdev,
				config_param.cfg_resize_param.output.size.w,
				config_param.cfg_resize_param.output.img_fmt,
				config_param.cfg_in_param.pixel_mode,
				&stride, &xsize);
		config_param.cfg_resize_param.output.size.stride = stride;
		config_param.cfg_resize_param.output.size.xsize = xsize;

		config_param.cfg_resize_param.output.crop.left = 0x0;
		config_param.cfg_resize_param.output.crop.top = 0x0;
		/* TODO: from v4l2 user */
		config_param.cfg_resize_param.output.crop.width = 1280;
		/* TODO: from v4l2 user */
		config_param.cfg_resize_param.output.crop.height = 720;

		dev_dbg(&pdev->dev, "rrzo pixel_byte:%d img_fmt:0x%x\n",
			config_param.cfg_resize_param.output.pixel_byte,
			config_param.cfg_resize_param.output.img_fmt);
		dev_dbg(&pdev->dev,
			"rrzo param size:w*h=(%0d x %0d) stride:%d,xsize:%d crop:w*h=(%0d x %0d)\n",
			config_param.cfg_resize_param.output.size.w,
			config_param.cfg_resize_param.output.size.h,
			config_param.cfg_resize_param.output.size.stride,
			config_param.cfg_resize_param.output.size.xsize,
			config_param.cfg_resize_param.output.crop.width,
			config_param.cfg_resize_param.output.crop.height);
	}

	/* TODO: META buffer config */
	if ((enable_dma & R_AAO) == R_AAO)
		config_param.cfg_meta_param.meta_dmas[i++] = PORT_AAO;

	if ((enable_dma & R_FLKO) == R_FLKO)
		config_param.cfg_meta_param.meta_dmas[i++] = PORT_FLKO;

	if ((enable_dma & R_PSO) == R_PSO)
		config_param.cfg_meta_param.meta_dmas[i++] = PORT_PSO;

	config_param.cfg_meta_param.meta_dmas[i] = PORT_UNKNOWN;

	isp_composer_hw_config(isp_ctx, &config_param);

	/* Stream on */
	count = atomic_inc_return(&isp_ctx->isp_stream_cnt);
	dev_info(&pdev->dev, "[camera_isp]%s count:%d\n", __func__, count);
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
	dev_info(&pdev->dev, "[camera_isp]%s\n", __func__);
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

	dev_info(&pdev->dev, "[camera_isp]%s\n", __func__);

	p1_dev = get_p1_device(&pdev->dev);
	isp_ctx = &p1_dev->isp_ctx;

	framejob = kzalloc(sizeof(*framejob), GFP_ATOMIC);
	framejob->irq_status = 0;
	memcpy(&framejob->frameparam,
			frameparamsbase, sizeof(framejob->frameparam));
	bundle_buffers = &frameparamsbase->frame_bundle->buffers[0];
	memset(&frameparams, 0, sizeof(frameparams));

	if (bundle_buffers[MTK_ISP_CTX_P1_META_IN_0]) {
		frameparams.tuning_addr.iova =
			bundle_buffers[MTK_ISP_CTX_P1_META_IN_0]->daddr;
		frameparams.tuning_addr.pa =
			bundle_buffers[MTK_ISP_CTX_P1_META_IN_0]->paddr;
		dev_info(&pdev->dev, "frameparams.tuning_addr.pa:0x%x iova:0x%x\n",
			frameparams.tuning_addr.pa, frameparams.tuning_addr.iova);
	}

	/* Image output */
	if (bundle_buffers[MTK_ISP_CTX_P1_MAIN_STREAM_OUT]) {
		frameparams.sof_idx =
			isp_ctx->sof_count[ISP_IRQ_TYPE_CAMB_ST];

		frameparams.magic_num =
			bundle_buffers[MTK_ISP_CTX_P1_MAIN_STREAM_OUT]->user_sequence;

		dev_dbg(&pdev->dev, "sof(%d), user_sequence/magic_num(%d)\n",
			frameparams.sof_idx,
			frameparams.magic_num);

		frameparams.img_dma_buffers[0].buffer.iova =
			bundle_buffers[MTK_ISP_CTX_P1_MAIN_STREAM_OUT]->daddr;
		frameparams.img_dma_buffers[0].buffer.pa =
			bundle_buffers[MTK_ISP_CTX_P1_MAIN_STREAM_OUT]->paddr;
		dev_dbg(&pdev->dev, "main stream address pa:0x%x iova:0x%x\n",
			frameparams.img_dma_buffers[0].buffer.pa,
			frameparams.img_dma_buffers[0].buffer.iova);


		/* FIXME: test data */
		frameparams.img_dma_buffers[0].img_fmt = 0x2201;
		/* TODO: IMGO image format */
		dev_dbg(&pdev->dev, "main stream image format:0x%x\n",
			frameparams.img_dma_buffers[0].img_fmt);

		/* FIXME: test data */
		frameparams.img_dma_buffers[0].pixel_byte = 10;
		/* TODO: IMGO pixel byte */
		dev_dbg(&pdev->dev, "main stream pixel byte:%d\n",
			frameparams.img_dma_buffers[0].pixel_byte);
	}

	framejob->request_num = frameparams.magic_num;
	mutex_lock(&isp_ctx->p1_enqueue_list.queuelock);
	list_add_tail(&framejob->list_entry, &isp_ctx->p1_enqueue_list.queue);
	isp_ctx->p1_enqueue_list.queueCnt++;
	mutex_unlock(&isp_ctx->p1_enqueue_list.queuelock);

	/* Resize output */
	if (bundle_buffers[MTK_ISP_CTX_P1_PACKED_BIN_OUT]) {
		frameparams.img_dma_buffers[1].buffer.iova =
			bundle_buffers[MTK_ISP_CTX_P1_PACKED_BIN_OUT]->daddr;
		frameparams.img_dma_buffers[1].buffer.pa =
			bundle_buffers[MTK_ISP_CTX_P1_PACKED_BIN_OUT]->paddr;
		dev_dbg(&pdev->dev, "packed out address:0x%x iova:0x%x\n",
			frameparams.img_dma_buffers[1].buffer.pa,
			frameparams.img_dma_buffers[1].buffer.iova);


		/* FIXME: test data */
		frameparams.img_dma_buffers[1].img_fmt = 0x2205;
		/* TODO: RRZO image format */
		dev_dbg(&pdev->dev, "packed out image format:0x%x\n",
			frameparams.img_dma_buffers[1].img_fmt);

		/* FIXME: test data */
		frameparams.img_dma_buffers[1].pixel_byte = 10;
		/* TODO: RRZO pixel byte */
		dev_dbg(&pdev->dev, "packed out pixel byte:%d\n",
			frameparams.img_dma_buffers[1].pixel_byte);
	}

	if (bundle_buffers[MTK_ISP_CTX_P1_META_OUT_0]) {
		frameparams.meta1_addr.iova =
			bundle_buffers[MTK_ISP_CTX_P1_META_OUT_0]->daddr;
		frameparams.meta1_addr.pa =
			bundle_buffers[MTK_ISP_CTX_P1_META_OUT_0]->paddr;
	}

	if (bundle_buffers[MTK_ISP_CTX_P1_META_OUT_1]) {
		frameparams.meta2_addr.iova =
			bundle_buffers[MTK_ISP_CTX_P1_META_OUT_1]->daddr;
		frameparams.meta2_addr.pa =
			bundle_buffers[MTK_ISP_CTX_P1_META_OUT_1]->paddr;
	}

	isp_composer_enqueue(isp_ctx, &frameparams, VPU_ISP_FRAME);
	dev_info(&pdev->dev, "frame_no(0x%x)/frame_bundle id(0x%x) is queued\n"
		"magic_num(%d) (user sequence) is queued\n",
		frameparamsbase->frame_bundle->id,
		framejob->frameparam.frame_bundle->id,
		frameparams.magic_num);

	return 0;
}
EXPORT_SYMBOL(mtk_isp_enqueue);

static const struct dev_pm_ops mtk_isp_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(mtk_isp_suspend, mtk_isp_resume)
	SET_RUNTIME_PM_OPS(mtk_isp_suspend, mtk_isp_resume, NULL)
};

static struct platform_driver mtk_isp_driver = {
	.probe   = mtk_isp_probe,
	.remove  = mtk_isp_remove,
	.driver  = {
		.name  = ISP_DEV_NAME,
		.owner = THIS_MODULE,
		.of_match_table = mtk_isp_of_ids,
		.pm     = &mtk_isp_pm_ops,
	}
};

module_platform_driver(mtk_isp_driver);


MODULE_DESCRIPTION("Camera ISP driver");
MODULE_LICENSE("GPL");
