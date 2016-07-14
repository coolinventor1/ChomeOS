/*
 * Rockchip VPU codec driver
 *
 * Copyright (C) 2014 Google, Inc.
 *	Tomasz Figa <tfiga@chromium.org>
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include "rockchip_vpu_common.h"

#include "rk3399_vdec_regs.h"

/*
 * Interrupt handlers.
 */

irqreturn_t rk3399_vdec_irq(int irq, void *dev_id)
{
	struct rockchip_vpu_dev *vpu = dev_id;
	u32 status = vdpu_read(vpu, RKVDEC_REG_INTERRUPT);

	vpu_debug(5, "dec status %x\n", status);

	vdpu_write(vpu, 0, RKVDEC_REG_INTERRUPT);

	if (status & RKVDEC_IRQ)
		rockchip_vpu_irq_done(vpu);

	return IRQ_HANDLED;
}

/*
 * Initialization/clean-up.
 */

void rk3399_vdec_reset(struct rockchip_vpu_ctx *ctx)
{
	struct rockchip_vpu_dev *vpu = ctx->dev;

	vdpu_write(vpu, RKVDEC_IRQ_DIS, RKVDEC_REG_INTERRUPT);
	vdpu_write(vpu, 0, RKVDEC_REG_SYSCTRL);
}
