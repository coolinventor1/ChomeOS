// SPDX-License-Identifier: (GPL-2.0+)
/*
 * XHCI Compliance Driver - IOCTL handling functions
 *
 * Copyright (C) 2026 USB-IF
 * Author: USB-IF <admin@usb.org>
 */

#include <linux/uaccess.h>
#include <linux/completion.h>
#include <linux/dma-mapping.h>
#include <linux/align.h>

#include "xhcicv.h"
#include "xhcicv-ioctl.h"

/*
 * struct xhcicv_dma_buf - Data struct storing allocated DMA info
 */
struct xhcicv_dma_buf {
	void			*virt_addr;
	dma_addr_t		phy_addr;
	uint32_t		size;
	uint32_t		start_offset;
};

int xhcicv_read_write_register32(struct xhcicv *xhcicv, unsigned long arg, bool read)
{
	struct xhcicv_32bit_register reg;
	void __user *user_ptr = (void __user *)arg;
	void __iomem *addr = NULL;

	if (copy_from_user(&reg, user_ptr, sizeof(reg)))
		return -EFAULT;

	switch (reg.reg_sel) {
	case XHCI_CAP:
		addr = xhcicv->cap_regs + reg.reg_offset;
		break;
	case XHCI_OP:
		addr = xhcicv->op_regs + reg.reg_offset;
		break;
	case XHCI_RUNTIME:
		addr = xhcicv->runtime_regs + reg.reg_offset;
		break;
	case XHCI_DOORBELL:
		addr = xhcicv->db_regs + reg.reg_offset;
		break;
	default:
		dev_err(xhcicv->dev, "%s: Invalid Reg type = %d", __func__, reg.reg_sel);
		return -EIO;
	}

	if (read) {
		reg.reg_value = readl(addr);
		if (copy_to_user(user_ptr, &reg, sizeof(reg)))
			return -EFAULT;
	} else {
		writel(reg.reg_value, addr);
	}

	dev_dbg(xhcicv->dev, "32-bit REG %s: Type:%u Offset:0x%x Value:0x%x", read?"Read":"Write",
				reg.reg_sel, reg.reg_offset, reg.reg_value);

	return 0;
}

int xhcicv_read_write_register64(struct xhcicv *xhcicv, unsigned long arg, bool read)
{
	struct xhcicv_64bit_register reg;
	void __user *user_ptr = (void __user *)arg;
	void __iomem *addr = NULL;

	if (copy_from_user(&reg, user_ptr, sizeof(reg)))
		return -EFAULT;

	switch (reg.reg_sel) {
	case XHCI_CAP:
		addr = xhcicv->cap_regs + reg.reg_offset;
		break;
	case XHCI_OP:
		addr = xhcicv->op_regs + reg.reg_offset;
		break;
	case XHCI_RUNTIME:
		addr = xhcicv->runtime_regs + reg.reg_offset;
		break;
	case XHCI_DOORBELL:
		addr = xhcicv->db_regs + reg.reg_offset;
		break;
	default:
		dev_err(xhcicv->dev, "%s: Invalid Reg type = %d", __func__, reg.reg_sel);
		return -EIO;
	}

	if (read) {
		reg.reg_value = readq(addr);
		if (copy_to_user(user_ptr, &reg, sizeof(reg)))
			return -EFAULT;
	} else {
		writeq(reg.reg_value, addr);
	}

	dev_dbg(xhcicv->dev, "64-Bit REG %s: Type:%u Offset:0x%x Value:0x%llx", read?"Read":"Write",
				reg.reg_sel, reg.reg_offset, reg.reg_value);
	return 0;
}

int xhcicv_allocate_buffer(struct xhcicv *xhcicv, unsigned long arg)
{
	struct xhcicv_dma_buf *buf;
	struct xhcicv_allocate_buffer params;
	void __user *user_ptr = (void __user *)arg;
	int status = 0;

	if (copy_from_user(&params, user_ptr, sizeof(params)))
		return -EFAULT;

	buf = devm_kzalloc(xhcicv->dev, sizeof(struct xhcicv_dma_buf), GFP_KERNEL);
	if (!buf)
		return -ENOMEM;

	buf->size = params.length + params.alignment;

	buf->virt_addr = dma_alloc_coherent(xhcicv->dev, buf->size,
						&buf->phy_addr, GFP_KERNEL);
	if (!buf->virt_addr) {
		status = -ENOMEM;
		goto free;
	}

	params.buf_handle = buf;

	if (!IS_ALIGNED((uint64_t)buf->virt_addr, params.alignment))
		buf->start_offset = (uint64_t)buf->virt_addr & (params.alignment - 1);

	/* Store offset adjusted addresses in struct */
	buf->virt_addr += buf->start_offset;
	buf->phy_addr += buf->start_offset;

	params.virt_addr = buf->virt_addr;
	params.phy_addr = buf->phy_addr;

	if (copy_to_user(user_ptr, &params, sizeof(params))) {
		status = -EFAULT;
		goto dma_free;
	}

	return 0;

dma_free:
	dma_free_coherent(xhcicv->dev, buf->size, buf->virt_addr - buf->start_offset,
				buf->phy_addr - buf->start_offset);

free:
	devm_kfree(xhcicv->dev, buf);
	return status;
}

int xhcicv_free_buffer(struct xhcicv *xhcicv, unsigned long arg)
{
	struct xhcicv_dma_buf *buf = NULL;
	void __user *user_ptr = (void __user *)arg;

	if (copy_from_user(&buf, user_ptr, sizeof(buf)))
		return -EFAULT;

	if (!buf)
		return -EFAULT;

	dma_free_coherent(xhcicv->dev, buf->size, buf->virt_addr - buf->start_offset,
				buf->phy_addr - buf->start_offset);

	devm_kfree(xhcicv->dev, buf);
	return 0;
}

int xhcicv_read_buffer(struct xhcicv *xhcicv, unsigned long arg)
{
	void __user *user_ptr = (void __user *)arg;
	struct xhcicv_read_write_buffer params;
	struct xhcicv_dma_buf *buf;

	if (copy_from_user(&params, user_ptr, sizeof(params)))
		return -EFAULT;

	buf = (struct xhcicv_dma_buf *)params.buf_handle;

	if (!buf)
		return -EFAULT;

	if (copy_to_user(params.data, buf->virt_addr + params.offset, params.length)) {
		dev_err(xhcicv->dev, "Failed to copy data to user space");
		return -EFAULT;
	}

	dev_info(xhcicv->dev, "Reading %u bytes data from buffer: Addr = 0x%llx (PHY: 0x%llx), Offset = %u",
				params.length, (uint64_t)buf->virt_addr, buf->phy_addr, params.offset);

	if (copy_to_user(user_ptr, &params, sizeof(params)))
		return -EFAULT;

	return 0;
}

int xhcicv_write_buffer(struct xhcicv *xhcicv, unsigned long arg)
{
	void __user *user_ptr = (void __user *)arg;
	struct xhcicv_read_write_buffer params;
	struct xhcicv_dma_buf *buf;

	if (copy_from_user(&params, user_ptr, sizeof(params)))
		return -EFAULT;

	buf = (struct xhcicv_dma_buf *)params.buf_handle;

	if (!buf)
		return -EFAULT;

	if (copy_from_user(buf->virt_addr + params.offset, params.data, params.length)) {
		dev_err(xhcicv->dev, "Failed to copy data from user space");
		return -EFAULT;
	}

	dev_info(xhcicv->dev, "Writing %u bytes data to buffer: Addr = 0x%llx (PHY: 0x%llx), Offset = %u",
				params.length, (uint64_t)buf->virt_addr, buf->phy_addr, params.offset);

	if (copy_to_user(user_ptr, &params, sizeof(params)))
		return -EFAULT;

	return 0;
}

