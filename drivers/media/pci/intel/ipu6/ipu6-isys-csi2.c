// SPDX-License-Identifier: GPL-2.0
// Copyright (C) 2018 Intel Corporation

#include <linux/delay.h>
#include <linux/spinlock.h>
#include <media/ipu-isys.h>
#include "ipu.h"
#include "ipu-buttress.h"
#include "ipu-isys.h"
#include "ipu-platform-regs.h"
#include "ipu-platform-isys-csi2-reg.h"
#include "ipu6-isys-csi2.h"
#include "ipu6-isys-phy.h"
#include "ipu-isys-csi2.h"

#define IPU6_CSI2_PHY_POWER_UP_ACK_FAILURE_WA 1

struct ipu6_csi2_error {
	const char *error_string;
	bool is_info_only;
};

struct ipu6_csi_irq_info_map {
	u32 irq_error_mask;
	u32 irq_num;
	unsigned int irq_base;
	unsigned int irq_base_ctrl2;
	struct ipu6_csi2_error *errors;
};

/*
 * Strings corresponding to CSI-2 receiver errors are here.
 * Corresponding macros are defined in the header file.
 */
static struct ipu6_csi2_error dphy_rx_errors[] = {
	{"Single packet header error corrected", true},
	{"Multiple packet header errors detected", true},
	{"Payload checksum (CRC) error", true},
	{"Transfer FIFO overflow", false},
	{"Reserved short packet data type detected", true},
	{"Reserved long packet data type detected", true},
	{"Incomplete long packet detected", false},
	{"Frame sync error", false},
	{"Line sync error", false},
	{"DPHY recoverable synchronization error", true},
	{"DPHY fatal error", false},
	{"DPHY elastic FIFO overflow", false},
	{"Inter-frame short packet discarded", true},
	{"Inter-frame long packet discarded", true},
	{"MIPI pktgen overflow", false},
	{"MIPI pktgen data loss", false},
	{"FIFO overflow", false},
	{"Lane deskew", false},
	{"SOT sync error", false},
	{"Reserved Pin tieoff0", false}
};

static refcount_t phy_power_ref_count[IPU_ISYS_CSI_PHY_NUM];

static int ipu6_csi2_phy_power_set(struct ipu_isys *isys,
				struct ipu_isys_csi2_config *cfg, bool on)
{
	int ret = 0;
	unsigned int port, phy_id;
	refcount_t *ref;
	void __iomem *isys_base = isys->pdata->base;

	port = cfg->port;
	phy_id = port / 4;
	ref = &phy_power_ref_count[phy_id];
	dev_dbg(&isys->adev->dev, "for phy %d port %d\n",
		phy_id, port);

	if (!isys_base || port >= IPU_ISYS_CSI_PORT_NUM) {
		dev_warn(&isys->adev->dev, "invalid port ID %d\n", port);
		return -EINVAL;
	}

	if (on) {
		if (refcount_read(ref)) {
			/* already up */
			dev_warn(&isys->adev->dev, "for phy %d is already UP",
				 phy_id);
			refcount_inc(ref);
			return 0;
		}

		ret = ipu6_isys_phy_powerup_ack(isys, phy_id);
		if (ret)
			return ret;

		dev_dbg(&isys->adev->dev, "phy reset assert\n");
		ipu6_isys_phy_reset(isys, phy_id, 0);
		dev_dbg(&isys->adev->dev, "phy common init\n");
		ipu6_isys_phy_common_init(isys, cfg);
		/* only used for PO */
		dev_dbg(&isys->adev->dev, "phy x4x4 config\n");
		ipu6_isys_phy_x4x4_config(isys, cfg);
		dev_dbg(&isys->adev->dev, "phy reset de-assert\n");
		ipu6_isys_phy_reset(isys, phy_id, 1);
		dev_dbg(&isys->adev->dev, "phy check ready\n");
		ret = ipu6_isys_phy_ready(isys, phy_id);
		if (ret)
			return ret;

		dev_dbg(&isys->adev->dev, "phy is ready now\n");
		refcount_inc(ref);
	return 0;
	}

       /* power off process */
	if (refcount_dec_and_test(ref))
		ret = ipu6_isys_phy_powerdown_ack(isys, phy_id);
	if (ret)
		dev_err(&isys->adev->dev, "phy poweroff failed!");

	return ret;
}

static void ipu6_isys_register_errors(struct ipu_isys_csi2 *csi2)
{
	u32 irq = readl(csi2->base + CSI_PORT_REG_BASE_IRQ_CSI +
			    CSI_PORT_REG_BASE_IRQ_STATUS_OFFSET);

	writel(irq & IPU_CSI_RX_ERROR_IRQ_MASK,
		   csi2->base + CSI_PORT_REG_BASE_IRQ_CSI +
		   CSI_PORT_REG_BASE_IRQ_CLEAR_OFFSET);
	csi2->receiver_errors |= irq & IPU_CSI_RX_ERROR_IRQ_MASK;
}

void ipu_isys_csi2_error(struct ipu_isys_csi2 *csi2)
{
	struct ipu6_csi2_error *errors;
	u32 status;
	unsigned int i;

	/* Register errors once more in case of error interrupts are disabled */
	ipu6_isys_register_errors(csi2);
	status = csi2->receiver_errors;
	csi2->receiver_errors = 0;
	errors = dphy_rx_errors;

	for (i = 0; i < CSI_RX_NUM_ERRORS_IN_IRQ; i++) {
		if (status & BIT(i))
			dev_err_ratelimited(&csi2->isys->adev->dev,
					    "csi2-%i error: %s\n",
					    csi2->index,
					    errors[i].error_string);
	}
}

int ipu_isys_csi2_set_stream(struct v4l2_subdev *sd,
			     struct ipu_isys_csi2_timing timing,
			     unsigned int nlanes, int enable)
{
	struct ipu_isys_csi2 *csi2 = to_ipu_isys_csi2(sd);
	struct ipu_isys *isys = csi2->isys;
	struct ipu_isys_pipeline *ip = container_of(sd->entity.pipe,
						    struct ipu_isys_pipeline,
						    pipe);
	struct ipu_isys_csi2_config *cfg =
	    v4l2_get_subdev_hostdata(media_entity_to_v4l2_subdev
				     (ip->external->entity));
	unsigned int port;
	int ret;

	port = cfg->port;
	dev_dbg(&isys->adev->dev, "for port %u\n", port);
	if (!enable) {
		ipu_isys_csi2_error(csi2);
		writel(0, csi2->base + CSI_REG_CSI_FE_ENABLE);
		writel(0, csi2->base + CSI_REG_PPI2CSI_ENABLE);

		/* Disable interrupts */
		writel(0,
			   csi2->base + CSI_PORT_REG_BASE_IRQ_CSI +
			   CSI_PORT_REG_BASE_IRQ_ENABLE_OFFSET);
		writel(IPU_CSI_RX_ERROR_IRQ_MASK,
			   csi2->base + CSI_PORT_REG_BASE_IRQ_CSI +
			   CSI_PORT_REG_BASE_IRQ_CLEAR_OFFSET);
		writel(0,
			   csi2->base + CSI_PORT_REG_BASE_IRQ_CSI_SYNC +
			   CSI_PORT_REG_BASE_IRQ_ENABLE_OFFSET);
		writel(0xffffffff,
			   csi2->base + CSI_PORT_REG_BASE_IRQ_CSI_SYNC +
			   CSI_PORT_REG_BASE_IRQ_CLEAR_OFFSET);

		/* Disable clock */
		writel(0, isys->pdata->base +
			   CSI_REG_HUB_FW_ACCESS_PORT(port));
		writel(0, isys->pdata->base +
			   CSI_REG_HUB_DRV_ACCESS_PORT(port));

		/* power down */
		return ipu6_csi2_phy_power_set(isys, cfg, false);
	}

	/* Enable DPHY power */
	ret = ipu6_csi2_phy_power_set(isys, cfg, true);
	if (ret) {
		dev_err(&isys->adev->dev, "CSI-%d PHY power up failed %d\n",
			cfg->port, ret);
		return ret;
	}

	/* reset port reset */
	dev_dbg(&isys->adev->dev, "csi port reset assert\n");
	writel(0x1, csi2->base + CSI_REG_PORT_GPREG_SRST);
	usleep_range(100, 200);
	dev_dbg(&isys->adev->dev, "csi port reset de-assert\n");
	writel(0x0, csi2->base + CSI_REG_PORT_GPREG_SRST);

	/* Enable port clock */
	writel(1, isys->pdata->base + CSI_REG_HUB_DRV_ACCESS_PORT(port));
	writel(1, isys->pdata->base + CSI_REG_HUB_FW_ACCESS_PORT(port));

	/* enable all error related irq */
	writel(IPU_CSI_RX_ERROR_IRQ_MASK,
		   csi2->base + CSI_PORT_REG_BASE_IRQ_CSI +
		   CSI_PORT_REG_BASE_IRQ_STATUS_OFFSET);
	writel(IPU_CSI_RX_ERROR_IRQ_MASK,
		   csi2->base + CSI_PORT_REG_BASE_IRQ_CSI +
		   CSI_PORT_REG_BASE_IRQ_MASK_OFFSET);
	writel(IPU_CSI_RX_ERROR_IRQ_MASK,
		   csi2->base + CSI_PORT_REG_BASE_IRQ_CSI +
		   CSI_PORT_REG_BASE_IRQ_CLEAR_OFFSET);
	writel(IPU_CSI_RX_ERROR_IRQ_MASK,
		   csi2->base + CSI_PORT_REG_BASE_IRQ_CSI +
		   CSI_PORT_REG_BASE_IRQ_LEVEL_NOT_PULSE_OFFSET);
	writel(IPU_CSI_RX_ERROR_IRQ_MASK,
		   csi2->base + CSI_PORT_REG_BASE_IRQ_CSI +
		   CSI_PORT_REG_BASE_IRQ_ENABLE_OFFSET);

	/* To save CPU wakeups, disable CSI SOF/EOF irq */
	writel(0xffffffff, csi2->base + CSI_PORT_REG_BASE_IRQ_CSI_SYNC +
		   CSI_PORT_REG_BASE_IRQ_STATUS_OFFSET);
	writel(0, csi2->base + CSI_PORT_REG_BASE_IRQ_CSI_SYNC +
		   CSI_PORT_REG_BASE_IRQ_MASK_OFFSET);
	writel(0xffffffff, csi2->base + CSI_PORT_REG_BASE_IRQ_CSI_SYNC +
		   CSI_PORT_REG_BASE_IRQ_CLEAR_OFFSET);
	writel(0, csi2->base + CSI_PORT_REG_BASE_IRQ_CSI_SYNC +
		   CSI_PORT_REG_BASE_IRQ_LEVEL_NOT_PULSE_OFFSET);
	writel(0xffffffff, csi2->base + CSI_PORT_REG_BASE_IRQ_CSI_SYNC +
		   CSI_PORT_REG_BASE_IRQ_ENABLE_OFFSET);

	/* Configure FE/PPI2CSI and enable FE/ PPI2CSI */
	writel(0, csi2->base + CSI_REG_CSI_FE_MODE);
	writel(CSI_SENSOR_INPUT, csi2->base + CSI_REG_CSI_FE_MUX_CTRL);
	writel(CSI_CNTR_SENSOR_LINE_ID | CSI_CNTR_SENSOR_FRAME_ID,
		   csi2->base + CSI_REG_CSI_FE_SYNC_CNTR_SEL);
	writel(((nlanes - 1) <<
		    PPI_INTF_CONFIG_NOF_ENABLED_DATALANES_SHIFT) |
		   (0 << PPI_INTF_CONFIG_RX_AUTO_CLKGATING_SHIFT),
		   csi2->base + CSI_REG_PPI2CSI_CONFIG_PPI_INTF);
	writel(0x06, csi2->base + CSI_REG_PPI2CSI_CONFIG_CSI_FEATURE);
	writel(1, csi2->base + CSI_REG_PPI2CSI_ENABLE);
	writel(1, csi2->base + CSI_REG_CSI_FE_ENABLE);

	ipu6_isys_phy_ppi_tinit_done(isys, cfg);

	return 0;
}

void ipu_isys_csi2_isr(struct ipu_isys_csi2 *csi2)
{
	u32 status;
	unsigned int i;

	ipu6_isys_register_errors(csi2);

	status = readl(csi2->base + CSI_PORT_REG_BASE_IRQ_CSI_SYNC +
			   CSI_PORT_REG_BASE_IRQ_STATUS_OFFSET);

	writel(status, csi2->base + CSI_PORT_REG_BASE_IRQ_CSI_SYNC +
		   CSI_PORT_REG_BASE_IRQ_CLEAR_OFFSET);

	if (status & IPU_CSI_RX_IRQ_FS_VC)
		ipu_isys_csi2_sof_event(csi2);
	if (status & IPU_CSI_RX_IRQ_FE_VC)
		ipu_isys_csi2_eof_event(csi2);

	return;
}

unsigned int ipu_isys_csi2_get_current_field(struct ipu_isys_pipeline *ip,
					     unsigned int *timestamp)
{
	struct ipu_isys_video *av = container_of(ip, struct ipu_isys_video, ip);
	struct ipu_isys *isys = av->isys;
	unsigned int field = V4L2_FIELD_TOP;

	struct ipu_isys_buffer *short_packet_ib =
	    list_last_entry(&ip->short_packet_active,
			    struct ipu_isys_buffer, head);
	struct ipu_isys_private_buffer *pb =
	    ipu_isys_buffer_to_private_buffer(short_packet_ib);
	struct ipu_isys_mipi_packet_header *ph =
	    (struct ipu_isys_mipi_packet_header *)
	    pb->buffer;

	/* Check if the first SOF packet is received. */
	if ((ph->dtype & IPU_ISYS_SHORT_PACKET_DTYPE_MASK) != 0)
		dev_warn(&isys->adev->dev, "First short packet is not SOF.\n");
	field = (ph->word_count % 2) ? V4L2_FIELD_TOP : V4L2_FIELD_BOTTOM;
	dev_dbg(&isys->adev->dev,
		"Interlaced field ready. frame_num = %d field = %d\n",
		ph->word_count, field);

	return field;
}

bool ipu_isys_csi2_skew_cal_required(struct ipu_isys_csi2 *csi2)
{
	/*
	 * TODO
	 */
	return false;
}

int ipu_isys_csi2_set_skew_cal(struct ipu_isys_csi2 *csi2, int enable)
{
	/*
	 * TODO
	 */
	return 0;
}
