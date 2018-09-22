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

#ifndef _MT_ISP_H
#define _MT_ISP_H

#include <linux/cdev.h>
#include <linux/clk.h>
#include <linux/ioctl.h>
#include <linux/miscdevice.h>
#include <linux/pm_qos.h>
#include <linux/scatterlist.h>

#include "mtk_isp-dev.h"
#include "mtk_isp-ctx.h"
#include "camera_isp-vpu.h"

#ifndef MTRUE
#define MTRUE               1
#endif
#ifndef MFALSE
#define MFALSE              0
#endif

#define ISP_DEV_NAME                "camera-isp"

/* dynamic log level */
#define ISP_DBG_INT (0x00000001)
#define ISP_DBG_HW_DON (0x00001000)

#define UNI_A_BASE_HW   0x1A003000
#define CAM_A_BASE_HW   0x1A004000
#define CAM_B_BASE_HW   0x1A006000
#define CAM_C_BASE_HW   0x1A008000
#define SENINF_BASE_HW  0x18040000
#define MIPI_RX_BASE_HW 0x10400000
#define GPIO_BASE_HW    0x102D0000

#define R_IMGO	(1L<<_imgo_)
#define R_RRZO	(1L<<_rrzo_)
#define R_AAO	(1L<<_aao_)
#define R_AFO	(1L<<_afo_)
#define R_LCSO	(1L<<_lcso_)
#define R_PDO	(1L<<_pdo_)
#define R_LMVO	(1L<<_lmvo_)
#define R_FLKO	(1L<<_flko_)
#define R_RSSO	(1L<<_rsso_)
#define R_PSO	(1L<<_pso_)

/* length of the two memory areas */
#define ISP_RT_BUF_SIZE 16

/* pass1 setting sync index */
/* how many clk levels */
#define ISP_CLK_LEVEL_CNT 10

/* maximum number for supporting user to do interrupt operation */
/* index 0 is for all the user that do not do register irq first */
#define MAX_IRQ_USERS 32

#define ISP_BUF_SIZE            (4096)
#define ISP_BUF_WRITE_AMOUNT    6

#define ISP_ISR_MAX_NUM 32
#define INT_ERR_WARN_TIMER_THREAS 1000
#define INT_ERR_WARN_MAX_TIME 1

#define USERKEY_STR_LEN 128

#define NORMAL_STR_LEN (512)
#define ERR_PAGE 2
#define DBG_PAGE 2
#define INF_PAGE 4

#ifdef ISP_HW_UT
#define ISP_HW_UT_P1_CONFIG           0xFFFF0001
#define ISP_HW_UT_P1_ENQUE            0xFFFF0002
#define ISP_HW_UT_P1_STREAM_ON        0xFFFF0003
#endif

#define ISP_MAGIC               'k'
#define ISP_COMPOSING_MAX_NUM		(4)
#define ISP_FRAME_COMPOSING_MAX_NUM		(3)

#define ISP_DEBUG
#ifdef ISP_DEBUG
#define LOG_DBG(format, args...) pr_info(MyTag "[%s] " format, __func__,\
	##args)
#else
#define LOG_DBG(format, args...)
#endif

#define LOG_INF(format, args...) pr_info(MyTag "[%s] " format, __func__,\
	##args)
#define LOG_NOTICE(format, args...)pr_notice(MyTag "[%s] " format, __func__,\
	##args)

#define ISP_WR32(addr, data) mt_reg_sync_writel(data, addr)
#define ISP_RD32(addr) ioread32((void *)addr)

/* reset ioctl */
#define ISP_RESET_BY_HWMODULE _IOW(ISP_MAGIC, ISP_CMD_RESET_BY_HWMODULE,\
	unsigned long)

#define ISP_GET_GLOBAL_TIME _IOWR(ISP_MAGIC, ISP_CMD_GET_GLOBAL_TIME,\
	unsigned long long)
#ifdef CONFIG_COMPAT
#define COMPAT_ISP_RESET_BY_HWMODULE _IOW(ISP_MAGIC,\
	ISP_CMD_RESET_BY_HWMODULE, compat_uptr_t)
#endif

#define CAM_MEM_BW	4429356
#define CAM_FPS	24

#define my_get_pow_idx(value)	\
	({\
		int i = 0, cnt = 0;	\
		for (i = 0; i < 32; i++) {	\
			if ((value>>i) & (0x00000001)) {	\
				break;	\
			} else {	\
				cnt++;	\
			}	\
		}	\
		cnt;	\
	})

/**
 *   for irq used,keep log until IRQ_LOG_PRINTER being involked,
 *   limited:
 *   each log must shorter than 512 bytes
 *   total log length in each irq/logtype can't over 1024 bytes
 */
#define IRQ_LOG_KEEPER(p1_dev, irq, logt, fmt, ...) do {\
	char *ptr; \
	char *pdes;\
	int avalen;\
	unsigned int *ptr2 = &p1_dev->isp_ctx.svlog[irq]._cnt[logt];\
	unsigned int str_leng;\
	unsigned int i;\
	struct sv_log_str *psrc = &p1_dev->isp_ctx.svlog[irq];\
	if (logt == _LOG_ERR) {\
		str_leng = NORMAL_STR_LEN*ERR_PAGE; \
	} else if (logt == _LOG_DBG) {\
		str_leng = NORMAL_STR_LEN*DBG_PAGE; \
	} else if (logt == _LOG_INF) {\
		str_leng = NORMAL_STR_LEN*INF_PAGE;\
	} else {\
		str_leng = 0;\
	} \
	ptr = pdes =\
		(char *)&(p1_dev->\
		isp_ctx.svlog[irq]._str[logt][p1_dev->isp_ctx.svlog[irq]._cnt[logt]]);\
	avalen = str_leng - 1 - p1_dev->isp_ctx.svlog[irq]._cnt[logt];\
	if (avalen > 1) {\
		snprintf((char *)(pdes), avalen, "[%d.%06d]" fmt,\
			p1_dev->isp_ctx.svlog[irq]._lastirqtime.sec,\
				p1_dev->isp_ctx.svlog[irq]._lastirqtime.usec,\
			##__VA_ARGS__);   \
		if ('\0' != p1_dev->isp_ctx.svlog[irq]._str[logt][str_leng - 1]) {\
			LOG_NOTICE("log str over flow(%d)", irq);\
		} \
		while (*ptr++ != '\0') {        \
			(*ptr2)++;\
		}     \
	} else { \
		LOG_INF("(%d)(%d)log str avalible=0, print log\n", irq, logt);\
		ptr = psrc->_str[logt];\
		if (psrc->_cnt[logt] != 0) {\
			if (logt == _LOG_DBG) {\
				for (i = 0; i < DBG_PAGE; i++) {\
					if (ptr[NORMAL_STR_LEN*(i+1) - 1] != '\0') {\
						ptr[NORMAL_STR_LEN*(i+1) - 1] = '\0';\
						LOG_DBG("%s", &ptr[NORMAL_STR_LEN*i]);\
					} else{\
						LOG_DBG("%s", &ptr[NORMAL_STR_LEN*i]);\
						break;\
					} \
				} \
			} \
			else if (logt == _LOG_INF) {\
				for (i = 0; i < INF_PAGE; i++) {\
					if (ptr[NORMAL_STR_LEN*(i+1) - 1] != '\0') {\
						ptr[NORMAL_STR_LEN*(i+1) - 1] = '\0';\
						LOG_INF("%s", &ptr[NORMAL_STR_LEN*i]);\
					} else{\
						LOG_INF("%s", &ptr[NORMAL_STR_LEN*i]);\
						break;\
					} \
				} \
			} \
			else if (logt == _LOG_ERR) {\
				for (i = 0; i < ERR_PAGE; i++) {\
					if (ptr[NORMAL_STR_LEN*(i+1) - 1] != '\0') {\
						ptr[NORMAL_STR_LEN*(i+1) - 1] = '\0';\
						LOG_NOTICE("%s", &ptr[NORMAL_STR_LEN*i]);\
					} else{\
						LOG_NOTICE("%s", &ptr[NORMAL_STR_LEN*i]);\
						break;\
					} \
				} \
			} \
			else {\
				LOG_NOTICE("N.S.%d", logt);\
			} \
			ptr[0] = '\0';\
			psrc->_cnt[logt] = 0;\
			avalen = str_leng - 1;\
			ptr = pdes = (char *)&(psrc->_str[logt][psrc->_cnt[logt]]);\
			ptr2 = &(psrc->_cnt[logt]);\
			snprintf((char *)(pdes), avalen, fmt, ##__VA_ARGS__);   \
			while (*ptr++ != '\0') {\
				(*ptr2)++;\
			} \
		} \
	} \
} while (0)

#define IRQ_LOG_PRINTER(p1_dev, irq, logt_in) do {\
		struct sv_log_str *psrc = &p1_dev->isp_ctx.svlog[irq];\
		char *ptr;\
		unsigned int i;\
		int logt = 0;\
		if (logt_in > _LOG_ERR) {\
			logt = _LOG_ERR;\
		} else{\
			logt = logt_in;\
		} \
		ptr = psrc->_str[logt];\
		if (psrc->_cnt[logt] != 0) {\
			if (logt == _LOG_DBG) {\
				for (i = 0; i < DBG_PAGE; i++) {\
					if (ptr[NORMAL_STR_LEN*(i+1) - 1] != '\0') {\
						ptr[NORMAL_STR_LEN*(i+1) - 1] = '\0';\
						LOG_DBG("%s", &ptr[NORMAL_STR_LEN*i]);\
					} else{\
						LOG_DBG("%s", &ptr[NORMAL_STR_LEN*i]);\
						break;\
					} \
				} \
			} \
			else if (logt == _LOG_INF) {\
				for (i = 0; i < INF_PAGE; i++) {\
					if (ptr[NORMAL_STR_LEN*(i+1) - 1] != '\0') {\
						ptr[NORMAL_STR_LEN*(i+1) - 1] = '\0';\
						LOG_INF("%s", &ptr[NORMAL_STR_LEN*i]);\
					} else{\
						LOG_INF("%s", &ptr[NORMAL_STR_LEN*i]);\
						break;\
					} \
				} \
			} \
			else if (logt == _LOG_ERR) {\
				for (i = 0; i < ERR_PAGE; i++) {\
					if (ptr[NORMAL_STR_LEN*(i+1) - 1] != '\0') {\
						ptr[NORMAL_STR_LEN*(i+1) - 1] = '\0';\
						LOG_NOTICE("%s", &ptr[NORMAL_STR_LEN*i]);\
					} else{\
						LOG_NOTICE("%s", &ptr[NORMAL_STR_LEN*i]);\
						break;\
					} \
				} \
			} \
			else {\
				LOG_NOTICE("N.S.%d", logt);\
			} \
			ptr[0] = '\0';\
			psrc->_cnt[logt] = 0;\
		} \
	} while (0)

struct _isp_bk_reg_t {
	unsigned int cam_tg_inter_st;	/* 453C */
};

/* if isp has been suspend, frame cnt needs to add previous value*/
#define ISP_RD32_TG_CAM_FRM_CNT(p1_dev, irqtype, reg_module) ({\
	unsigned int _regval;\
	_regval = ISP_RD32(REG_TG_INTER_ST(p1_dev->isp_devs, reg_module));\
	_regval = ((_regval & 0x00FF0000) >> 16) +\
	p1_dev->isp_ctx.bkreg[irqtype].cam_tg_inter_st;\
	if (_regval > 255) { \
		_regval -= 256;\
	} \
	_regval;\
})

/* Get HW modules' base address from device nodes */
#define ISP_CAMSYS_CONFIG_BASE(isp_devs)	(isp_devs[ISP_CAMSYS_CONFIG_IDX].regs)

/*
 * In order with the suquence of device nodes defined in dtsi
 * in dtsi rule, one hw module should mapping to one node
 */
enum ISP_DEV_NODE_ENUM {
	ISP_CAMSYS_CONFIG_IDX = 0,
	ISP_UNI_A_IDX,		/* CAMTOP in .dtsi */
	ISP_CAM_A_IDX,
	ISP_CAM_B_IDX,
	ISP_CAM_C_IDX,
	ISP_DEV_NODE_NUM
};

/* frame status */
enum CAM_FrameST {
	CAM_FST_NORMAL = 0,
	CAM_FST_DROP_FRAME = 1,
	CAM_FST_LAST_WORKING_FRAME = 2,
};

/* interrupt clear type */
enum ISP_IRQ_CLEAR_ENUM {
	ISP_IRQ_CLEAR_NONE,	/* non-clear wait, clear after wait */
	ISP_IRQ_CLEAR_WAIT,	/* clear wait, clear before and after wait */
	ISP_IRQ_CLEAR_STATUS,	/* clear specific status only */
	ISP_IRQ_CLEAR_ALL	/* clear all status */
};

/*
 * module's interrupt , each module should have its own isr.
 * note:
 * mapping to isr table,isr_table when using no device tree
 */
enum ISP_IRQ_TYPE_ENUM {
	ISP_IRQ_TYPE_CAMA_ST,
	ISP_IRQ_TYPE_CAMB_ST,
	ISP_IRQ_TYPE_CAMC_ST,
	ISP_IRQ_TYPE_UNIA_ST,
	ISP_IRQ_TYPE_MAX
};

enum ISP_ST_ENUM {
	SIGNAL_INT = 0,
	DMA_INT,
	ISP_IRQ_ST_MAX
};

struct isp_wait_irq_st {
	enum ISP_IRQ_CLEAR_ENUM clear_type;
	enum ISP_ST_ENUM st_type;
	/*ref. enum:ENUM_CAM_INT / ENUM_CAM_DMA_INT ...etc in isp_drv_stddef.h */
	unsigned int stat_info;
	int userkey;		/* user key for doing interrupt operation */
	unsigned int timeout;
};

struct isp_wait_irq_struct {
	enum ISP_IRQ_TYPE_ENUM type;
	unsigned int bdumpreg;
	struct isp_wait_irq_st eventinfo;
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
	eImgFmt_UNKNOWN		= 0x0000,
	eImgFmt_RAW_START	= 0x2200,
	eImgFmt_BAYER8		= eImgFmt_RAW_START,	/*!< Bayer format, 8-bit */
	eImgFmt_BAYER10,				/*!< Bayer format, 10-bit */
	eImgFmt_BAYER12,				/*!< Bayer format, 12-bit */
	eImgFmt_BAYER14,				/*!< Bayer format, 14-bit */

	eImgFmt_FG_BAYER8,				/*!< Full-G (8-bit) */
	eImgFmt_FG_BAYER10,				/*!< Full-G (10-bit) */
	eImgFmt_FG_BAYER12,				/*!< Full-G (12-bit) */
	eImgFmt_FG_BAYER14,				/*!< Full-G (14-bit) */
};

struct isp_rt_image_info_struct {
	unsigned int w;		/* tg size */
	unsigned int h;
	unsigned int xsize;	/* dmao xsize */
	unsigned int stride;
	unsigned int fmt;
	unsigned int pxl_id;
	unsigned int wbn;
	unsigned int ob;
	unsigned int lsc;
	unsigned int rpg;
	unsigned int m_num_0;
	unsigned int frm_cnt;
	unsigned int bus_size;
};

struct isp_rt_rrz_info_struct {
	unsigned int src_x;	/* crop window start point */
	unsigned int src_y;
	unsigned int src_w;	/* crop window size */
	unsigned int src_h;
	unsigned int dst_w;	/* rrz out size */
	unsigned int dst_h;
};

struct isp_rt_dmao_cropping_struct {
	unsigned int x;		/* in pix */
	unsigned int y;		/* in pix */
	unsigned int w;		/* in byte */
	unsigned int h;		/* in byte */
};

struct isp_rt_buf_info_struct {
	unsigned int mem_id;
	unsigned int size;
	long long base_vaddr;
	unsigned int base_paddr;
	unsigned int timestampsec;
	unsigned int timestampus;
	unsigned int bfilled;
	unsigned int bProcessRaw;
	struct isp_rt_image_info_struct image;
	struct isp_rt_rrz_info_struct rrzInfo;
	struct isp_rt_dmao_cropping_struct dmaocrop;
	unsigned int bdequeued;
	signed int bufIdx;	/* used for replace buffer */
};

struct isp_rt_ring_buf_info_struct {
	/* current DMA accessing buffer */
	unsigned int start;
	/* total buffer number.Include Filled and empty */
	unsigned int total_count;
	/* total empty buffer number include current DMA accessing buffer */
	unsigned int empty_count;
	/* previous total empty buffer number include current DMA accessing buffer */
	unsigned int pre_empty_count;
	unsigned int active;
	unsigned int read_idx;
	unsigned int img_cnt;	/* cnt for mapping to which sof */
	struct isp_rt_buf_info_struct data[ISP_RT_BUF_SIZE];
};

enum ISP_RT_BUF_CTRL_ENUM {
	ISP_RT_BUF_CTRL_DMA_EN, ISP_RT_BUF_CTRL_CLEAR, ISP_RT_BUF_CTRL_MAX
};

enum ISP_RTBC_STATE_ENUM {
	ISP_RTBC_STATE_INIT,
	ISP_RTBC_STATE_SOF,
	ISP_RTBC_STATE_DONE,
	ISP_RTBC_STATE_MAX
};

struct isp_rt_buf_struct {
	enum ISP_RTBC_STATE_ENUM state;
	unsigned long dropCnt;
	struct isp_rt_ring_buf_info_struct ring_buf[_cam_max_];
};

enum ISP_REF_CNT_CTRL_ENUM {
	ISP_REF_CNT_GET,
	ISP_REF_CNT_INC,
	ISP_REF_CNT_DEC,
	ISP_REF_CNT_DEC_AND_RESET_P1_P2_IF_LAST_ONE,
	ISP_REF_CNT_DEC_AND_RESET_P1_IF_LAST_ONE,
	ISP_REF_CNT_DEC_AND_RESET_P2_IF_LAST_ONE,
	ISP_REF_CNT_MAX
};

enum ISP_REF_CNT_ID_ENUM {
	ISP_REF_CNT_ID_IMEM,
	ISP_REF_CNT_ID_ISP_FUNC,
	ISP_REF_CNT_ID_GLOBAL_PIPE,
	ISP_REF_CNT_ID_P1_PIPE,
	ISP_REF_CNT_ID_P2_PIPE,
	ISP_REF_CNT_ID_MAX,
};

struct isp_ref_cnt_ctrl_struct {
	enum ISP_REF_CNT_CTRL_ENUM ctrl;
	enum ISP_REF_CNT_ID_ENUM id;
	signed int *data_ptr;
};

struct isp_clk_info {
	unsigned char clklevelcnt;	/* how many clk levels */
	unsigned int clklevel[ISP_CLK_LEVEL_CNT];	/* Reocrd each clk level */
};

struct isp_get_clk_info {
	unsigned int curclk;
	unsigned int targetclk;
};

struct isp_pm_qos_struct {
	unsigned int fps;
	unsigned int bw_sum;
};

struct isp_pm_qos_info_struct {
	unsigned int bw_value;
	unsigned int module;
	unsigned int fps;
};

struct isp_raw_int_status {
	unsigned int ispinterr;
	unsigned int ispint3err;
};

#ifdef CONFIG_COMPAT

struct compat_isp_buffer_ctrl_struct {
	enum ISP_RT_BUF_CTRL_ENUM ctrl;
	enum ISP_IRQ_TYPE_ENUM module;
	enum _isp_dma_enum_ buf_id;
	compat_uptr_t data_ptr;
	compat_uptr_t ex_data_ptr;
	compat_uptr_t extend_ptr;
};

struct compat_isp_ref_cnt_ctrl_struct {
	enum ISP_REF_CNT_CTRL_ENUM ctrl;
	enum ISP_REF_CNT_ID_ENUM id;
	compat_uptr_t data_ptr;
};
#endif

enum ISP_CMD_ENUM {
	ISP_CMD_RESET_BY_HWMODULE,
	ISP_CMD_GET_GLOBAL_TIME,	/* Get the global time */
};

typedef irqreturn_t(*irq_cb) (int, void *);

struct isr_table {
	irq_cb isr_fp;
	unsigned int int_number;
	char device_name[16];
};

typedef void (*tasklet_cb) (unsigned long);
struct tasklet_table {
	tasklet_cb tkt_cb;
	struct tasklet_struct *pisp_tkt;
};

struct ispworkquetable {
	enum ISP_IRQ_TYPE_ENUM module;
	struct work_struct isp_bh_work;
};

struct s_start_t {
	unsigned int sec;
	unsigned int usec;
};

struct isp_user_info_struct {
	pid_t pid;
	pid_t tid;
};

struct isp_irq_err_wan_cnt_struct {
	/* cnt for each err int # */
	unsigned int m_err_int_cnt[ISP_IRQ_TYPE_MAX][ISP_ISR_MAX_NUM];
	/* cnt for each warning int # */
	unsigned int m_warn_int_cnt[ISP_IRQ_TYPE_MAX][ISP_ISR_MAX_NUM];
	/* mark for err int, where its cnt > threshold */
	unsigned int m_err_int_mark[ISP_IRQ_TYPE_MAX];
	/* mark for warn int, where its cnt > threshold */
	unsigned int m_warn_int_mark[ISP_IRQ_TYPE_MAX];
	unsigned long m_int_usec[ISP_IRQ_TYPE_MAX];
};

struct userkeyinfo {
	/* name for the user that register a userKey */
	char userName[USERKEY_STR_LEN];

	/* the user key for that user */
	int userKey;
};

struct isp_irq_info_struct {
	unsigned int stat_info[ISP_IRQ_TYPE_MAX][ISP_IRQ_ST_MAX][MAX_IRQ_USERS];
	unsigned int mask[ISP_IRQ_TYPE_MAX][ISP_IRQ_ST_MAX];
	unsigned int errmask[ISP_IRQ_TYPE_MAX][ISP_IRQ_ST_MAX];
	unsigned int warnmask[ISP_IRQ_TYPE_MAX][ISP_IRQ_ST_MAX];
	/* flag for indicating that user do mark for a interrupt or not */
	unsigned int markedflag[ISP_IRQ_TYPE_MAX][ISP_IRQ_ST_MAX][MAX_IRQ_USERS];
	/* time for marking a specific interrupt */
	unsigned int markedtime_sec[ISP_IRQ_TYPE_MAX][32][MAX_IRQ_USERS];
	/* time for marking a specific interrupt */
	unsigned int markedtime_usec[ISP_IRQ_TYPE_MAX][32][MAX_IRQ_USERS];
	/* number of a specific signal that passed by */
	int passedbysigcnt[ISP_IRQ_TYPE_MAX][32][MAX_IRQ_USERS];

	unsigned int lastestsigtime_sec[ISP_IRQ_TYPE_MAX][32];
	/* latest time for each interrupt */
	unsigned int lastestsigtime_usec[ISP_IRQ_TYPE_MAX][32];
	/* latest time for each interrupt */
};

struct isp_info_struct {
	spinlock_t spinlockispref;
	spinlock_t spinlockisp;
	spinlock_t spinlockirq[ISP_IRQ_TYPE_MAX];
	spinlock_t spinlockirqcnt[ISP_IRQ_TYPE_MAX];
	spinlock_t spinlockrtbc;
	spinlock_t spinlockclock;
	wait_queue_head_t waitqueuehead[ISP_IRQ_TYPE_MAX];
	unsigned int usercount;
	unsigned int debugmask;
	int irqnum;
	struct isp_irq_info_struct irqinfo;
	struct isp_irq_err_wan_cnt_struct irqcntinfo;
};

enum eLOG_TYPE {
	/* currently, only used at ipl_buf_ctrl. to protect critical section */
	_LOG_DBG = 0,
	_LOG_INF = 1,
	_LOG_ERR = 2,
	_LOG_MAX = 3,
};

struct sv_log_str {
	unsigned int _cnt[_LOG_MAX];
	char *_str[_LOG_MAX];
	struct s_start_t _lastirqtime;
};

struct device_struct {
	struct platform_device *pdev;
	struct miscdevice mdev;
};

struct isp_dequeue_num {
	struct list_head list_entry;
	u32 request_num;
};

struct isp_queue {
	struct list_head queue;
	struct mutex queuelock;
	u32 queueCnt;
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
	u32 request_num;
	union {
		struct mtk_isp_vpu_cmd cmd;
		struct p1_frame_param frameparams;
		struct mtk_isp_ctx_start_param frameparam;
	};
	struct mtk_isp_p1_ctx *isp_ctx;
	enum mtk_isp_vpu_ipi_type type;
	u32 irq_status;
};

struct mtk_irqcb_work {
	struct work_struct frame_work;
	struct img_ipi_frameparam *frameparams;
};

struct isp_clk_struct {
	struct clk *isp_scp_sys_dis;
	struct clk *isp_scp_sys_isp;
	struct clk *isp_scp_sys_cam;
	struct clk *isp_cam_camsys;
	struct clk *isp_cam_camtg;

	struct device	*larbipu;
	struct device	*larbcam;
	struct device	*dev;
};

struct isp_device {
	void __iomem *regs;
	struct device *dev;
	int irq;
};

struct mtk_isp_p1_ctx {
	atomic_t vpu_state;
	struct isp_queue composer_eventlist;
	struct isp_queue composer_cmd_worklist;
	struct isp_queue composer_frame_worklist;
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

	struct isp_queue p1_enqueue_list;
	struct isp_queue p1_dequeue_list;
	struct workqueue_struct *p1_dequeue_workq;


	/* for V4L2 common driver  */
	void (*v4l2cb)(void *, struct platform_device *pdev);
	struct platform_device *v4l2_pdev;

	u32 isp_hw_module;
	phys_addr_t scp_mem_pa;
	u64 scp_mem_va;

	/* increase after Stream ON, decrease when Stream OFF */
	atomic_t isp_stream_cnt;
	/* increase after open, decrease when close */
	atomic_t isp_user_cnt;
	void (*composer_deinit_donecb)(void *);

	/* increase after probe */
	atomic_t nr_isp_devs;
	unsigned int u4enableclockcount;
	atomic_t u4devnodect;

	struct isp_clk_struct isp_clk;

#ifdef CONFIG_PM_WAKELOCKS
	struct wakeup_source isp_wake_lock;
#else
	struct wake_lock isp_wake_lock;
#endif
	int waitLockct;

#if defined(CONFIG_LOG_TOO_MUCH_WARNING)
	int pr_detect_count;
#endif

	int firstunusedirquserkey;

	/* array for recording the user name for a specific user key */
	struct userkeyinfo irquserkey_userinfo[MAX_IRQ_USERS];

	struct isp_raw_int_status ispintstatus[ISP_IRQ_TYPE_MAX];

	unsigned int dmaerr_cam[ISP_IRQ_TYPE_MAX][_cam_max_];

	bool suspnedrecord[ISP_DEV_NODE_NUM];

	struct _isp_bk_reg_t bkreg[ISP_IRQ_TYPE_MAX];

	/* isr dbg log , sw isr response counter , +1 when sw receive 1 sof isr. */
	unsigned int sof_count[ISP_IRQ_TYPE_MAX];
	int vsync_cnt[ISP_IRQ_TYPE_MAX];

	/* keep current frame status */
	enum CAM_FrameST framestatus[ISP_IRQ_TYPE_MAX];

	/* current invoked time is at 1st sof or not during */
	/* each streaming reset when streaming off */
	bool firstsof[ISP_IRQ_TYPE_MAX];

	struct s_start_t starttime[ISP_IRQ_TYPE_MAX];

	/* log buffer */
	struct isp_rt_buf_struct *pstrtbuf[ISP_IRQ_TYPE_MAX];
	void *plog_kmalloc;
	struct sv_log_str svlog[ISP_IRQ_TYPE_MAX];

	struct list_head list;

#ifdef ISP_HW_UT
	int magic_num;
#endif
	unsigned int enabled_dma_ports;
};


struct isp_p1_device {
	struct platform_device *pdev;

	/* for VPU driver  */
	struct platform_device *vpu_pdev;

	dev_t isp_devno;
	struct cdev isp_cdev;
	struct class *isp_class;

	struct mtk_isp_p1_ctx isp_ctx;
	u32 irq;
	struct miscdevice mdev;

	struct isp_info_struct ispinfo;
	struct isp_user_info_struct *puserinfo;
	struct isp_device *isp_devs;
	dev_t ispdevno;
	struct cdev *pispchardrv;
	struct class *pispclass;

};

struct mtk_isp_p1_drv_data {
	struct mtk_isp_dev isp_dev;
	struct isp_p1_device p1_dev;
};

static inline struct isp_p1_device *get_p1_device(struct device *dev)
{
	struct mtk_isp_p1_drv_data *drv_data =
		dev_get_drvdata(dev);

	if (drv_data)
		return &drv_data->p1_dev;
	else
		return NULL;
}

#define p1_dev_to_drv(__p1_dev) \
	container_of(__p1_dev, \
	struct mtk_isp_p1_drv_data, p1_dev)

#define p1_ctx_to_drv(__p1_ctx) \
	container_of(__p1_ctx, \
	struct mtk_isp_p1_drv_data, p1_dev.isp_ctx)


int mtk_isp_open(struct platform_device *pdev);
int mtk_isp_release(struct platform_device *pdev);
int mtk_isp_prepare(struct platform_device *pdev,
	struct mtk_isp_ctx_open_param *param);
int mtk_isp_streamon(struct platform_device *pdev, u16 id);
int mtk_isp_streamoff(struct platform_device *pdev, u16 id);
int mtk_isp_enqueue(struct platform_device *pdev,
	struct mtk_isp_ctx_start_param *frameparamsbase);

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
#endif
