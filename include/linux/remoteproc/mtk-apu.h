/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef APU_H
#define APU_H

#include <linux/spinlock.h>
#include <linux/remoteproc/mtk-apu-config.h>
#include <linux/rpmsg/mtk_rpmsg.h>
#include <linux/mailbox_client.h>

/* setup the SMC command ops */
#define MTK_SIP_APU_START_MCU	0x00
#define MTK_SIP_APU_STOP_MCU	0x01

/* md32_sysctrl register definition */
#define MD32_SYS_CTRL	0x0
#define MD32_MON_PC	0x838
#define MD32_MON_LR	0x83c
#define MD32_MON_SP	0x840
#define MD32_STATUS	0x844

/*wdt register */
#define WDT_INT		0x0
#define WDT_CTRL0	0x4
#define WDT_EN		BIT(31)

/* apu_mbox spare register: mbox 0..6, spare 0..3 */
#define REG_MBOX_SPARE(mbox, reg)	\
	((0x40 + (0x100 * (mbox))) + ((reg) * 0x4))

/* rv setup  */
#define HOST_CONFIG_ADDR	REG_MBOX_SPARE(0, 2)
#define F_PRELOAD_FIRMWARE	BIT(0)
#define F_AUTO_BOOT		BIT(1)

#define TCM_SIZE		(SZ_128 * SZ_1K)
#define CODE_BUF_SIZE		SZ_1M
#define DRAM_DUMP_SIZE		(CODE_BUF_SIZE - TCM_SIZE)
#define REG_SIZE		(4UL * 151UL)
#define TBUF_SIZE		(4UL * 32UL)
#define CACHE_DUMP_SIZE		(37UL * SZ_1K)
#define DRAM_OFFSET		(0x0UL)
#define DRAM_DUMP_OFFSET	(TCM_SIZE)
#define TCM_OFFSET		(0x1d700000UL)
#define CODE_BUF_DA		(DRAM_OFFSET)

/* ipi */
#define APU_FW_VER_LEN		32
#define APU_SHARE_BUFFER_SIZE	SZ_256

#define IPI_LOCKED		1
#define IPI_UNLOCKED		0

#define IPI_HOST_INITIATE	0
#define IPI_APU_INITIATE	1
#define IPI_WITH_ACK		1
#define IPI_WITHOUT_ACK		0

enum {
	APU_IPI_INIT = 0,
	APU_IPI_NS_SERVICE,
	APU_IPI_DEEP_IDLE,
	APU_IPI_CTRL_RPMSG,
	APU_IPI_MIDDLEWARE,
	APU_IPI_REVISER_RPMSG,
	APU_IPI_PWR_TX,
	APU_IPI_PWR_RX,
	APU_IPI_MDLA_TX,
	APU_IPI_MDLA_RX,
	APU_IPI_TIMESYNC,
	APU_IPI_EDMA_TX,
	APU_IPI_MNOC_TX,
	APU_IPI_MAX,
};

struct mtk_apu;

struct mtk_apu_hw_ops {
	int (*init)(struct mtk_apu *apu);
	int (*exit)(struct mtk_apu *apu);
	int (*start)(struct mtk_apu *apu);
	int (*stop)(struct mtk_apu *apu);
	int (*resume)(struct mtk_apu *apu);
	int (*apu_memmap_init)(struct mtk_apu *apu);
	void (*apu_memmap_remove)(struct mtk_apu *apu);
	void (*cg_gating)(struct mtk_apu *apu);
	void (*cg_ungating)(struct mtk_apu *apu);
	void (*rv_cachedump)(struct mtk_apu *apu);

	/* power related ops */
	int (*power_init)(struct mtk_apu *apu);
	int (*power_on)(struct mtk_apu *apu);
	int (*power_off)(struct mtk_apu *apu);
};

struct apu_ipi {
	char *name;
	unsigned int direction:1;
	unsigned int ack:1;
};

struct mtk_apu_platdata {
	u32 flags;
	struct mtk_apu_hw_ops ops;
	const struct apu_ipi *ipi_attrs;
};

struct dpidle_msg {
	u32 cmd;
	u32 ack;
};

struct apu_run {
	s8 fw_ver[APU_FW_VER_LEN];
	u32 signaled;
	wait_queue_head_t wq;
};

struct apu_ipi_desc {
	struct mutex lock; /*ipi handler mutex */
	ipi_handler_t handler;
	void *priv;
	/*
	 * positive: host-initiated ipi outstanding count
	 * negative: apu-initiated ipi outstanding count
	 */
	int usage_cnt;
};

struct mtk_share_obj {
	u8 share_buf[APU_SHARE_BUFFER_SIZE];
};

struct mtk_apu {
	struct rproc *rproc;
	struct device *dev;
	void __iomem *apu_mbox;
	void __iomem *md32_sysctrl;
	void __iomem *apu_wdt;
	int wdt_irq_number;
	spinlock_t reg_lock; /* register r/w lock */

	/* mailbox */
	struct mbox_client cl;
	struct mbox_chan *ch;

	/* Buffer to place execution area */
	void *code_buf;
	dma_addr_t code_da;

	/* Buffer to place config area */
	struct config_v1 *conf_buf;
	dma_addr_t conf_da;

	/* to synchronize boot status of remote processor */
	struct apu_run run;

	/* to prevent multiple ipi_send run concurrently */
	struct mutex send_lock;
	spinlock_t usage_cnt_lock; /* ipi occipued lock */
	struct apu_ipi_desc ipi_desc[APU_IPI_MAX];
	bool ipi_id_ack[APU_IPI_MAX]; /* per-ipi ack */
	bool ipi_inbound_locked;
	wait_queue_head_t ack_wq; /* for waiting for ipi ack */

	/* ipi */
	struct rproc_subdev *rpmsg_subdev;
	dma_addr_t recv_buf_da;
	struct mtk_share_obj *recv_buf;
	dma_addr_t send_buf_da;
	struct mtk_share_obj *send_buf;

	/* time sync */
	struct work_struct timesync_work;
	struct workqueue_struct *timesync_wq;
	u64 timesync_stamp;

	/*deep idle */
	struct dpidle_msg recv_msg;
	struct work_struct deepidle_work;
	struct workqueue_struct *apu_deepidle_workq;
	struct work_struct pwron_dbg_wk;

	struct mtk_apu_platdata	*platdata;

	/* power status */
	bool boot_done;
	struct work_struct pwr_work;
	bool top_genpd;

#if IS_ENABLED(CONFIG_MTK_APU_DEBUG)
	/* exception and coredump */
	void __iomem *md32_tcm;
	void __iomem *md32_debug_apb;
	void *coredump_buf;
	dma_addr_t coredump_da;
	struct work_struct coredump_work;
#endif
};

struct apu_coredump {
	char tcmdump[TCM_SIZE];
	char ramdump[DRAM_DUMP_SIZE];
	char regdump[REG_SIZE];
	char tbufdump[TBUF_SIZE];
	u32 cachedump[CACHE_DUMP_SIZE / sizeof(u32)];
} __packed;

int apu_ipi_config_init(struct mtk_apu *apu);
void apu_ipi_config_remove(struct mtk_apu *apu);
void apu_ipi_remove(struct mtk_apu *apu);
int apu_ipi_init(struct platform_device *pdev, struct mtk_apu *apu);
int apu_ipi_register(struct mtk_apu *apu, u32 id,
		     ipi_handler_t handler, void *priv);
void apu_ipi_unregister(struct mtk_apu *apu, u32 id);
int apu_ipi_send(struct mtk_apu *apu, u32 id, void *data, u32 len,
		 u32 wait_ms);
int apu_ipi_lock(struct mtk_apu *apu);
void apu_ipi_unlock(struct mtk_apu *apu);

void apu_deepidle_power_on_aputop(struct mtk_apu *apu);

#if (IS_ENABLED(CONFIG_DEBUG_FS) && IS_ENABLED(CONFIG_MTK_APU_DEBUG))
int sw_logger_config_init(struct config_v1 *conf);
void sw_logger_config_remove(void);
#else
static inline int sw_logger_config_init(struct config_v1 *conf) { return 0; }
static inline void sw_logger_config_remove(void) { }
#endif

#if IS_ENABLED(CONFIG_MTK_APU_DEBUG)
int apu_procfs_init(struct platform_device *pdev);
void apu_procfs_remove(struct platform_device *pdev);
int apu_coredump_init(struct mtk_apu *apu);
void apu_coredump_remove(struct mtk_apu *apu);
#endif

#if IS_ENABLED(CONFIG_MTK_APU_VPU)
int vpu_set_init_info(struct device *apu_dev, struct config_v1 *conf_buf);
int vpu_init_info_remove(void);
#endif

#endif /* APU_H */
