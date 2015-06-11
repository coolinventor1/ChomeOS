/*
 * Copyright (c) 2015 MediaTek Inc.
 * Author: Bayi.Cheng <bayi.cheng@mediatek.com>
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

#include <linux/delay.h>
#include <linux/device.h>
#include <linux/init.h>
#include <linux/ioport.h>
#include <linux/math64.h>
#include <linux/module.h>
#include <linux/mtd/mtd.h>
#include <linux/mutex.h>
#include <linux/of_gpio.h>
#include <linux/pinctrl/consumer.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <../mtdcore.h>

#define sflash_cmd_reg			0x00
#define sflash_cnt_reg			0x04
#define sflash_rdsr_reg			0x08
#define sflash_rdata_reg		0x0C
#define sflash_radr0_reg		0x10
#define sflash_radr1_reg		0x14
#define sflash_radr2_reg		0x18
#define sflash_wdata_reg		0x1C
#define sflash_prgdata0_reg		0x20
#define sflash_prgdata1_reg		0x24
#define sflash_prgdata2_reg		0x28
#define sflash_prgdata3_reg		0x2C
#define sflash_prgdata4_reg		0x30
#define sflash_prgdata5_reg		0x34
#define sflash_shreg0_reg		0x38
#define sflash_shreg1_reg		0x3C
#define sflash_shreg2_reg		0x40
#define sflash_shreg3_reg		0x44
#define sflash_shreg4_reg		0x48
#define sflash_shreg5_reg		0x4C
#define sflash_shreg6_reg		0x50
#define sflash_shreg7_reg		0x54
#define sflash_shreg8_reg		0x58
#define sflash_shreg9_reg		0x5C
#define sflash_flhcfg_reg		0x84
#define sflash_pp_data_reg		0x98
#define sflash_prebuf_stus_reg		0x9C
#define sflash_sf_intrstus_reg		0xA8
#define sflash_sf_intren_reg		0xAC
#define sflash_sf_time_reg		0x94
#define sflash_chksum_ctl_reg		0xB8
#define sflash_checksum_reg		0xBC
#define sflash_cmd2_reg			0xC0
#define sflash_wrppot_reg		0xC4
#define sflash_radr3_reg		0xC8
#define sflash_dual_reg			0xCC
#define sflash_delsel0_reg		0xA0
#define sflash_delsel1_reg		0xA4
#define sflash_delsel2_reg		0xD0
#define sflash_delsel3_reg		0xD4
#define sflash_delsel4_reg		0xD8
#define sflash_cfg1_reg			0x60
#define sflash_cfg2_reg			0x64
#define sflash_cfg3_reg			0x68
#define sflash_status0_reg		0x70
#define sflash_status1_reg		0x74
#define sflash_status2_reg		0x78
#define sflash_status3_reg		0x7C

#define SFLASH_WRBUF_SIZE		128
#define MAX_FLASHCOUNT			1
#define SFLASHHWNAME_LEN		48
#define SFLASH_POLLINGREG_COUNT		500000
#define SFLASH_WRITEBUSY_TIMEOUT	500000
#define SFLASH_ERASESECTOR_TIMEOUT	200000
#define SFLASH_CHIPERASE_TIMEOUT	500000
#define SFLASH_MAX_DMA_SIZE			(1024*8)
#define SFLASH_USE_DUAL_READ		(0x1<<2)

#define LoWord(d)		((u16)(d & 0x0000ffffL))
#define HiWord(d)		((u16)((d >> 16) & 0x0000ffffL))
#define LoByte(w)		((u8)(w & 0x00ff))
#define HiByte(w)		((u8)((w >> 8) & 0x00ff))
#define LOCAL_BUF_SIZE		(SFLASH_MAX_DMA_SIZE*20)
#define RETURN_OK		0
#define RETURN_FAIL		-1

struct sflashhw_vendor_t {
	u8	menu_id;
	u8	device_id1;
	u8	device_id2;
	u8	pp_type;
	int	chip_size;
	int	sector_size;
	int	erase_timeout_msec;
	u8	wren_cmd;
	u8	wrdi_cmd;
	u8	rdsr_cmd;
	u8	wrsr_cmd;
	u8	read_cmd;
	u8	fast_read_cmd;
	u8	read_id_cmd;
	u8	sector_erase_cmd;
	u8	chip_erase_cmd;
	u8	page_program_cmd;
	u8	aai_program_cmd;
	u8	dual_read_cmd;
	u8	u1Protection;
	char	flash_string[SFLASHHWNAME_LEN];
};

struct mt8173_nor {
	struct mutex lock;
	struct mtd_info mtd;
	struct sflashhw_vendor_t *flash_info;
	struct device *dev;
	void __iomem *base;	/* nor flash base address */
	int timeout_ns;		/* data timeout ns */
	int timeout_clks;	/* data timeout clks */
	struct pinctrl *pinctrl;
	struct pinctrl_state *pins_default;
	struct clk *src_clk;
	int total_sz;
	u8 flash_num;
	u8 cur_flash_index;
	u8 cur_cmd_val;
	u8 host_act_attr;
	int cur_sector_index;
	int cur_addr_offset;
};
static struct mt8173_nor *mt8173_nor;

static struct sflashhw_vendor_t vendor_nor_list[] = {
	{0xC2, 0x20, 0x16, 0x0, 0x400000,  0x10000, 60000, 0x06, 0x04, 0x05,
		0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x3B, 0x00,
		"(25L320)" },
	{0xC2, 0x20, 0x17, 0x0, 0x800000,  0x10000, 60000, 0x06, 0x04, 0x05,
		0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x3B, 0x00,
		"(25L640)" },
	{0xC2, 0x20, 0x18, 0x0, 0x1000000, 0x10000, 60000, 0x06, 0x04, 0x05,
		0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0xBB, 0x00,
		"(25L128)" },
	{0xC2, 0x5E, 0x16, 0x0, 0x400000,  0x10000, 60000, 0x06, 0x04, 0x05,
		0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x00, 0x00,
		"(25L3235D)" },
	{0xEF, 0x60, 0x16, 0x0, 0x400000,  0x10000, 60000, 0x06, 0x04, 0x05,
		0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x00, 0x00,
		"(W25X32)" },
	{0xEF, 0x30, 0x16, 0x0, 0x400000,  0x10000, 60000, 0x06, 0x04, 0x05,
		0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x00, 0x00,
		"(W25X32)" },
	{0xEF, 0x30, 0x17, 0x0, 0x800000,  0x10000, 60000, 0x06, 0x04, 0x05,
		0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x00, 0x00,
		"(W25X64)" },
	{0xEF, 0x40, 0x15, 0x0, 0x200000,  0x10000, 60000, 0x06, 0x04, 0x05,
		0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0xBB, 0x00,
		"(W25Q16FV)" },
	{0xEF, 0x40, 0x16, 0x0, 0x400000,  0x10000, 60000, 0x06, 0x04, 0x05,
		0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x00, 0x00,
		"(W25Q32BV)" },
	{0xEF, 0x40, 0x17, 0x0, 0x800000,  0x10000, 60000, 0x06, 0x04, 0x05,
		0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0xBB, 0x00,
		"(W25Q64FV)" },
	{0xEF, 0x40, 0x18, 0x0, 0x1000000, 0x10000, 60000, 0x06, 0x04, 0x05,
		0x01,	0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x00, 0x00,
		"(W25Q128BV)" },
	{0x00, 0x00, 0x00, 0x0, 0x000000,  0x00000, 0x000, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		"NULL Device" },
};

static inline struct mt8173_nor *mtd_to_mt8173_nor(struct mtd_info *mtd)
{
	return container_of(mtd, struct mt8173_nor, mtd);
}

static void mt8173_nor_set_dual_read(struct mt8173_nor *mt8173_nor)
{
	u8 attr = mt8173_nor->host_act_attr;
	u8 dualread = mt8173_nor->flash_info[0].dual_read_cmd;

	dev_err(mt8173_nor->dev, "Dual read attr: %d ,dualread %d\n",
		attr, dualread);
	if ((attr & SFLASH_USE_DUAL_READ) && (dualread != 0x00)) {
		writeb(dualread , mt8173_nor->base + sflash_prgdata3_reg);
		writeb((dualread == 0xbb) ? 0x3 : 0x1,
			mt8173_nor->base + sflash_dual_reg);
	} else
		writeb(0x0 , mt8173_nor->base + sflash_dual_reg);
}

static void mt8173_nor_disable_dual_read(struct mt8173_nor *mt8173_nor)
{
	u8 attr = mt8173_nor->host_act_attr;
	u8 dualread = mt8173_nor->flash_info[0].dual_read_cmd;

	if ((attr & SFLASH_USE_DUAL_READ) && (dualread != 0x00)) {
		writeb(0x0 , mt8173_nor->base + sflash_prgdata3_reg);
		writeb(0x0 , mt8173_nor->base + sflash_dual_reg);
	}
}

static void mt8173_nor_send_cmd(struct mt8173_nor *mt8173_nor)
{
	u8 cmdval = mt8173_nor->cur_cmd_val;

	writeb(cmdval , mt8173_nor->base + sflash_cmd_reg);
}

static int mt8173_nor_polling_reg(int u8Compare)
{
	int polling = 0;
	int reg;

	while (1) {
		reg = readl(mt8173_nor->base + sflash_cmd_reg);
		if (0x00 == (reg & u8Compare))
			break;

		polling++;
		if (polling > SFLASH_POLLINGREG_COUNT) {
			dev_err(mt8173_nor->dev, "compare val%02X timeout!\n",
				u8Compare);
			return RETURN_FAIL;
		}
	}
	return RETURN_OK;
}

static int mt8173_nor_execute_cmd(struct mt8173_nor *mt8173_nor)
{
	u8 val = (mt8173_nor->cur_cmd_val) & 0x1F;

	mt8173_nor_send_cmd(mt8173_nor);
	return mt8173_nor_polling_reg(val);
}

static void mt8173_nor_setcfg1(struct mt8173_nor *mt8173_nor,
	u8 sf_num, int first_sf_cap)
{
	u8 reg;

	reg = readb(mt8173_nor->base + sflash_cfg1_reg);
	reg &= (~0x1C);
	writel(reg , mt8173_nor->base + sflash_cfg1_reg);
}

static int mt8173_nor_get_flash_info(struct sflashhw_vendor_t *tmp_flash_info)
{
	int i = 0;
	int menu_id = tmp_flash_info->menu_id;
	int device_id1 = tmp_flash_info->device_id1;
	int device_id2 = tmp_flash_info->device_id2;
	struct sflashhw_vendor_t *nor_t = vendor_nor_list;

	while ((nor_t + i)->menu_id != 0x00) {
		if (((nor_t + i)->menu_id == menu_id) &&
			 ((nor_t + i)->device_id1 == device_id1) &&
			 ((nor_t + i)->device_id2 == device_id2)) {
			memcpy((void *)tmp_flash_info, (void *)(nor_t + i),
				sizeof(struct sflashhw_vendor_t));
			dev_err(mt8173_nor->dev,
				" support nor list index: %d\n", i);
				return RETURN_OK;
		}
		i++;
	}
	return RETURN_FAIL;
}

static int mt8173_nor_get_id(struct mt8173_nor *mt8173_nor)
{
	int index, ret;
	u8 cmdval;
	struct sflashhw_vendor_t *tmp_flash_info;

	mt8173_nor->flash_num = 0;
	mt8173_nor->total_sz = 0;
	for (index = 0; index < MAX_FLASHCOUNT; index++) {
		cmdval = 0x9F;
		writeb(cmdval , mt8173_nor->base + sflash_prgdata5_reg);
		writeb(0x00 , mt8173_nor->base + sflash_prgdata4_reg);
		writeb(0x00 , mt8173_nor->base + sflash_prgdata3_reg);
		writeb(0x00 , mt8173_nor->base + sflash_prgdata2_reg);
		writeb(32 , mt8173_nor->base + sflash_cnt_reg);
		tmp_flash_info = mt8173_nor->flash_info + index;
		mt8173_nor->cur_flash_index = index;
		mt8173_nor->cur_cmd_val = 0x04;
		if (0 != mt8173_nor_execute_cmd(mt8173_nor))
			break;

		tmp_flash_info->device_id2 = readb(mt8173_nor->base
			+ sflash_shreg0_reg);
		tmp_flash_info->device_id1 = readb(mt8173_nor->base
			+ sflash_shreg1_reg);
		tmp_flash_info->menu_id = readb(mt8173_nor->base
			+ sflash_shreg2_reg);
		mt8173_nor->cur_cmd_val = 0x00;
		mt8173_nor_send_cmd(mt8173_nor);
		dev_err(mt8173_nor->dev, "Flash Index: %d ", index);
		dev_err(mt8173_nor->dev, "MenuID %02x DevID1 %02x DevID2 %02x",
			tmp_flash_info->menu_id, tmp_flash_info->device_id1,
			tmp_flash_info->device_id2);
		ret = mt8173_nor_get_flash_info(tmp_flash_info);
		if (0 == ret) {
			mt8173_nor->flash_num++;
			mt8173_nor->total_sz += tmp_flash_info->chip_size;
		} else
			break;
	}
	if (0 == mt8173_nor->flash_num) {
		dev_err(mt8173_nor->dev, "any flash is not found!\n");
		return RETURN_FAIL;
	}
	mt8173_nor_setcfg1(mt8173_nor, mt8173_nor->flash_num,
		mt8173_nor->flash_info[0].chip_size);
	return RETURN_OK;
}

static int mt8173_nor_read_status(struct mt8173_nor *mt8173_nor, u8 *status)
{
	if (status == NULL)
		return RETURN_FAIL;
	mt8173_nor->cur_cmd_val = 0x02;
	if (RETURN_FAIL == mt8173_nor_execute_cmd(mt8173_nor)) {
		dev_err(mt8173_nor->dev, "read status failed!\n");
		return RETURN_FAIL;
	}
	*status = readb(mt8173_nor->base + sflash_rdsr_reg);
	return RETURN_OK;
}

static int mt8173_nor_write_status(struct mt8173_nor *mt8173_nor, u8 status)
{
	writel(status , mt8173_nor->base + sflash_prgdata5_reg);
	writel(8 , mt8173_nor->base + sflash_cnt_reg);
	mt8173_nor->cur_cmd_val = 0x20;
	if (RETURN_FAIL == mt8173_nor_execute_cmd(mt8173_nor)) {
		dev_err(mt8173_nor->dev, "write status failed!\n");
		return RETURN_FAIL;
	}
	return RETURN_OK;
}

static int mt8173_nor_wait_busy(struct mt8173_nor *mt8173_nor, int timeout)
{
	int count = 0;
	u8 reg;

	while (1) {
		if (mt8173_nor_read_status(mt8173_nor, &reg) != 0)
			return RETURN_FAIL;

		if (0 == (reg & 0x1))
			break;

		count++;
		if (count > timeout) {
			dev_err(mt8173_nor->dev,
				"wait write busy timeout, failed!\n");
			return RETURN_FAIL;
		}
		udelay(5);
	}
	return RETURN_OK;
}

static int mt8173_nor_wait_busy_sleep(struct mt8173_nor *mt8173_nor,
	int timeout)
{
	int count = 0;
	u8 reg;

	while (1) {
		if (mt8173_nor_read_status(mt8173_nor, &reg) != 0)
			return RETURN_FAIL;

		if (0 == (reg & 0x1))
			break;

		count++;
		if (count > timeout) {
			dev_err(mt8173_nor->dev,
				"wait write busy timeout, failed!\n");
			return RETURN_FAIL;
		}
		msleep(25);
	}
	return RETURN_OK;
}

static int mt8173_nor_write_enable(struct mt8173_nor *mt8173_nor)
{
	u8 cur_flash_index, val;

	cur_flash_index = mt8173_nor->cur_flash_index;
	val = mt8173_nor->flash_info[cur_flash_index].wren_cmd;
	writeb(val, mt8173_nor->base + sflash_prgdata5_reg);
	writeb(8 , mt8173_nor->base + sflash_cnt_reg);
	mt8173_nor->cur_cmd_val = 0x04;
	if (RETURN_FAIL == mt8173_nor_execute_cmd(mt8173_nor)) {
		dev_err(mt8173_nor->dev, "write enable failed!\n");
		return RETURN_FAIL;
	}
	return RETURN_OK;
}

static int mt8173_nor_write_buffer_enable(struct mt8173_nor *mt8173_nor)
{
	int polling;
	u8 reg;

	writel(0x0D , mt8173_nor->base + sflash_cfg2_reg);
	polling = 0;
	while (1) {
		reg = readb(mt8173_nor->base + sflash_cfg2_reg);
		if (0x01 == (reg & 0x01))
			break;

		polling++;
		if (polling > SFLASH_POLLINGREG_COUNT)
			return RETURN_FAIL;

	}
	return RETURN_OK;
}

static int mt8173_nor_write_buffer_disable(struct mt8173_nor *mt8173_nor)
{
	int polling;
	u8 reg;

	writel(0xC , mt8173_nor->base + sflash_cfg2_reg);
	polling = 0;
	while (1) {
		reg = readb(mt8173_nor->base + sflash_cfg2_reg);
		if (0x0C == (reg & 0xF))
			break;

		polling++;
		if (polling > SFLASH_POLLINGREG_COUNT)
			return RETURN_FAIL;

	}
	return RETURN_OK;
}

static int mt8173_nor_write_protect(struct mt8173_nor *mt8173_nor, int fgEn)
{
	u8 val = fgEn;

	if (0 != mt8173_nor_wait_busy(mt8173_nor, SFLASH_WRITEBUSY_TIMEOUT)) {
		dev_err(mt8173_nor->dev,
		"wait write busy #1 failed in write protect process!\n");
		return RETURN_FAIL;
	}
	if (0 != mt8173_nor_write_enable(mt8173_nor)) {
		dev_err(mt8173_nor->dev,
			"write enable failed in write protect!\n");
		return RETURN_FAIL;
	}
	if (0 != mt8173_nor_write_status(mt8173_nor, val)) {
		dev_err(mt8173_nor->dev,
		"write status failed in write protect process!\n");
		return RETURN_FAIL;
	}
	if (mt8173_nor_wait_busy(mt8173_nor, SFLASH_WRITEBUSY_TIMEOUT) != 0) {
		dev_err(mt8173_nor->dev,
		"wait write busy #2 failed in write protect process!\n");
		return RETURN_FAIL;
	}
	return RETURN_OK;
}

static int mt8173_nor_write_protect_all_chips(struct mt8173_nor *mt8173_nor,
	int fgEn)
{
	u8 index, cur_index = 0;

	for (index = 0; index < mt8173_nor->flash_num; index++) {
		mt8173_nor->cur_flash_index = index;
		if (0 != mt8173_nor_write_protect(mt8173_nor, fgEn)) {
			dev_err(mt8173_nor->dev,
				"Flash #%d: write protect disable failed!\n",
				index);
			mt8173_nor->cur_flash_index = cur_index;
			return RETURN_FAIL;
		}
	else
		dev_dbg(mt8173_nor->dev,
			"Flash #%d: write protect disable successfully!\n",
			index);
	}
	mt8173_nor->cur_flash_index = cur_index;
	return RETURN_OK;
}

static int mt8173_nor_erase_sector(struct mt8173_nor *mt8173_nor, int offset)
{
	int addr;
	u8 cmdval, index;

	if (0 != mt8173_nor_wait_busy_sleep
			(mt8173_nor, SFLASH_WRITEBUSY_TIMEOUT)) {
		dev_err(mt8173_nor->dev, "wait write busy #1 failed !\n");
		return RETURN_FAIL;
	}
	if (0 != mt8173_nor_write_enable(mt8173_nor)) {
		dev_err(mt8173_nor->dev,
			"write enable failed in erase sector!\n");
		return RETURN_FAIL;
	}
	index = mt8173_nor->cur_flash_index;
	addr = offset;
	cmdval = mt8173_nor->flash_info[index].sector_erase_cmd;
	writeb(cmdval, mt8173_nor->base + sflash_prgdata5_reg);
	writeb(LoByte(HiWord(addr)) , mt8173_nor->base + sflash_prgdata4_reg);
	writeb(HiByte(LoWord(addr)) , mt8173_nor->base + sflash_prgdata3_reg);
	writeb(LoByte(LoWord(addr)) , mt8173_nor->base + sflash_prgdata2_reg);
	writeb(32 , mt8173_nor->base + sflash_cnt_reg);
	mt8173_nor->cur_cmd_val = 0x04;
	if (0 != mt8173_nor_execute_cmd(mt8173_nor)) {
		dev_err(mt8173_nor->dev, "erase sector(offset:%08x failed!\n",
			offset);
		return RETURN_FAIL;
	}
	if (0 != mt8173_nor_wait_busy_sleep(mt8173_nor,
		SFLASH_ERASESECTOR_TIMEOUT)) {
		dev_err(mt8173_nor->dev,
			"wait write busy #2 failed in erase sector process!\n");
		return RETURN_FAIL;
	}
	mt8173_nor->cur_cmd_val = 0x00;
	mt8173_nor_send_cmd(mt8173_nor);
	return RETURN_OK;
}

static int mt8173_nor_erase(struct mtd_info *mtd, struct erase_info *instr)
{
	struct mt8173_nor *mt8173_nor = mtd_to_mt8173_nor(mtd);
	int addr, len, rem, first_chip_sz, total_sz, ret = 0;

	addr = instr->addr;
	len = instr->len;
	first_chip_sz = mt8173_nor->flash_info[0].chip_size;
	total_sz = mt8173_nor->total_sz;
	dev_err(mt8173_nor->dev, " addr=0x%x,len=0x%x\n", addr, len);
	if (addr + len > mt8173_nor->total_sz) {
		dev_err(mt8173_nor->dev, "Error: nor erase address at 0x%x ",
			addr + len);
		return -EINVAL;
	}
	rem = len - (len & (~(mtd->erasesize - 1)));
	if (rem)
		return -EINVAL;

	mutex_lock(&mt8173_nor->lock);

	mt8173_nor->cur_flash_index = 0;
	if (0 != mt8173_nor_write_protect(mt8173_nor, 0)) {
		dev_err(mt8173_nor->dev,
			"disable write protect of flash#0 failed!\n");
		ret = RETURN_FAIL;
		goto done;
	}

	mt8173_nor->cur_flash_index = 0;
	while ((len) && (addr < first_chip_sz)) {
		if (mt8173_nor_erase_sector(mt8173_nor, addr)) {
			dev_err(mt8173_nor->dev,
				"erase part of flash#0 failed!\n");
			ret = -EIO;
			goto done;
		} else
			dev_err(mt8173_nor->dev, "erase part flash#0 successful!\n");

		addr += mtd->erasesize;
		len -= mtd->erasesize;
	}

done:

	mutex_unlock(&mt8173_nor->lock);
	if (ret)
		instr->state = MTD_ERASE_FAILED;

	else
		instr->state = MTD_ERASE_DONE;

	return ret;
}

static int mt8173_nor_read_pio(struct mt8173_nor *mt8173_nor,
	int addr, int len, int *retlen, u8 *buf)
{
	int i = 0, ret = 0;

	writeb(HiByte(HiWord(addr)) , mt8173_nor->base + sflash_radr3_reg);
	writeb(LoByte(HiWord(addr)) , mt8173_nor->base + sflash_radr2_reg);
	writeb(HiByte(LoWord(addr)) , mt8173_nor->base + sflash_radr1_reg);
	writeb(LoByte(LoWord(addr)) , mt8173_nor->base + sflash_radr0_reg);

	for (i = 0; i < len; i++, (*retlen)++) {
		mt8173_nor->cur_cmd_val = 0x81;
		if (0 != mt8173_nor_execute_cmd(mt8173_nor)) {
			dev_err(mt8173_nor->dev, "read flash failed!\n");
			ret = RETURN_FAIL;
			goto done;
		}
		buf[i] = readb(mt8173_nor->base + sflash_rdata_reg);
	}
	mt8173_nor->cur_cmd_val = 0x00;
	mt8173_nor_send_cmd(mt8173_nor);
done:
	return ret;
}

static int mt8173_nor_read_hw(struct mt8173_nor *mt8173_nor,
	int addr, int len, int *retlen, u8 *buf)
{
	int ret = 0 , len_align = 0;

	mt8173_nor_set_dual_read(mt8173_nor);
	mt8173_nor->cur_flash_index = 0;
	if (0 != mt8173_nor_wait_busy(mt8173_nor, SFLASH_WRITEBUSY_TIMEOUT)) {
		dev_err(mt8173_nor->dev, "Read Wait Busy of flash#0 failed!\n");
		ret = RETURN_FAIL;
		goto done;
	}
	if (0 != mt8173_nor_write_buffer_disable(mt8173_nor)) {
		dev_err(mt8173_nor->dev,
			"disable write buffer in read process failed!\n");
		ret = RETURN_FAIL;
		goto done;
	}
	if (len > 0) {
		len_align = len;
		if (0 != mt8173_nor_read_pio(mt8173_nor, addr,
			len_align, retlen, buf)) {
			dev_err(mt8173_nor->dev, "read in pio mode #2 failed!\n");
			ret = RETURN_FAIL;
			goto done;
		}
		addr += len_align;
		len  -= len_align;
		buf += len_align;
	}
	mt8173_nor_disable_dual_read(mt8173_nor);
done:
	return ret;
}

static int mt8173_nor_read(struct mtd_info *mtd, loff_t from,
	size_t len, size_t *retlen, u_char *buf)
{
	struct mt8173_nor *mt8173_nor = mtd_to_mt8173_nor(mtd);
	static u8 nor_data_buf[LOCAL_BUF_SIZE];
	int ret = 0;
	u8 *readBuf;
	int readLen;

	if (!len)
		return RETURN_OK;
	if (from + len > mt8173_nor->mtd.size)
		return -EINVAL;

	*retlen = 0;
	mutex_lock(&mt8173_nor->lock);

	readBuf = nor_data_buf;
	if (len < (LOCAL_BUF_SIZE-64)) {
		readLen = ((len/0x10)+4)*0x10;
		if ((readLen+from) > mt8173_nor->total_sz)
			readLen = len;
	} else {
		readLen = len;
		readBuf = buf;
	}

	if (0 != mt8173_nor_read_hw(mt8173_nor, (int)from,
				 (int)readLen, (int *)retlen, (u8 *)readBuf)) {
		dev_err(mt8173_nor->dev, "read failed(addr = %08x, len = %08x, retlen = %08x)\n",
				(int)from, (int)readLen, (int)(*retlen));
		ret = RETURN_FAIL;
	} else {
		memcpy(buf, readBuf, len);
		*retlen = len;
	}

	mutex_unlock(&mt8173_nor->lock);
	return ret;
}

static int mt8173_nor_write_single_byte(struct mt8173_nor *mt8173_nor,
	int u4addr, u8 u1data)
{
	int addr;
	u8 index;

	if (u4addr >= mt8173_nor->total_sz) {
		dev_err(mt8173_nor->dev, "invalid write address exceeds MAX possible address!\n");
		return RETURN_FAIL;
	}

	index = mt8173_nor->cur_flash_index;
	addr = mt8173_nor->cur_addr_offset;
	writeb(u1data , mt8173_nor->base + sflash_wdata_reg);
	writeb(HiByte(HiWord(addr)) , mt8173_nor->base + sflash_radr3_reg);
	writeb(LoByte(HiWord(addr)) , mt8173_nor->base + sflash_radr2_reg);
	writeb(HiByte(LoWord(addr)) , mt8173_nor->base + sflash_radr1_reg);
	writeb(LoByte(LoWord(addr)) , mt8173_nor->base + sflash_radr0_reg);

	mt8173_nor->cur_cmd_val = 0x10;
	if (0 != mt8173_nor_execute_cmd(mt8173_nor)) {
		dev_err(mt8173_nor->dev, "write byte offset%08x\n", u4addr);
		return RETURN_FAIL;
	}

	mt8173_nor->cur_cmd_val = 0x00;
	mt8173_nor_send_cmd(mt8173_nor);

	if (0 != mt8173_nor_wait_busy(mt8173_nor, SFLASH_WRITEBUSY_TIMEOUT)) {
		dev_err(mt8173_nor->dev, "wait write busy failed !\n");
		return RETURN_FAIL;
	}
	return RETURN_OK;
}

static int mt8173_nor_write_buffer(struct mt8173_nor *mt8173_nor,
	int u4addr, int u4len, const u8 *buf)
{
	int i, j, bufidx, data, addr;
	u8 index;

	if (buf == NULL)
		return RETURN_FAIL;

	index = mt8173_nor->cur_flash_index;
	addr = mt8173_nor->cur_addr_offset;
	writeb(HiByte(HiWord(u4addr)) , mt8173_nor->base + sflash_radr3_reg);
	writeb(LoByte(HiWord(u4addr)) , mt8173_nor->base + sflash_radr2_reg);
	writeb(HiByte(LoWord(u4addr)) , mt8173_nor->base + sflash_radr1_reg);
	writeb(LoByte(LoWord(u4addr)) , mt8173_nor->base + sflash_radr0_reg);

	bufidx = 0;
	for (i = 0; i < u4len; i += 4) {
		for (j = 0; j < 4; j++) {
			(*((u8 *)&data + j)) = buf[bufidx];
			bufidx++;
		}
		writel(data, mt8173_nor->base + sflash_pp_data_reg);
	}

	mt8173_nor->cur_cmd_val = 0x10;
	if (0 != mt8173_nor_execute_cmd(mt8173_nor)) {
		dev_err(mt8173_nor->dev, "write buffer offset:%08x\n", u4addr);
		return RETURN_FAIL;
	}

	mt8173_nor->cur_cmd_val = 0x00;
	mt8173_nor_send_cmd(mt8173_nor);

	if (0 != mt8173_nor_wait_busy(mt8173_nor, SFLASH_WRITEBUSY_TIMEOUT)) {
		dev_err(mt8173_nor->dev, "wait write buffer failed !\n");
		return RETURN_FAIL;
	}
	return RETURN_OK;

}

static int mt8173_nor_write_hw(struct mt8173_nor *mt8173_nor,
	int addr, int len, int *retlen, const u8 *buf)
{
	int i, ret = 0;
	int count, pgalign = 0;

	mt8173_nor->cur_flash_index = 0;
	if (0 != mt8173_nor_write_protect(mt8173_nor, 0)) {
		dev_err(mt8173_nor->dev, "disable write protect failed!\n");
		ret = RETURN_FAIL;
		goto done;
	}
	if (0 != mt8173_nor_wait_busy(mt8173_nor, SFLASH_WRITEBUSY_TIMEOUT)) {
		dev_err(mt8173_nor->dev, "wait write busy failed!\n");
		ret = RETURN_FAIL;
		goto done;
	}
	if (0 != mt8173_nor_write_enable(mt8173_nor)) {
		dev_dbg(mt8173_nor->dev, "write enable failed!\n");
		ret = RETURN_FAIL;
		goto done;
	}

	pgalign = addr % SFLASH_WRBUF_SIZE;
	if (pgalign != 0) {
		for (i = 0; i < (SFLASH_WRBUF_SIZE - pgalign); i++) {
			if (mt8173_nor_write_single_byte(mt8173_nor, addr, *buf)
				!= 0) {
				ret = RETURN_FAIL;
				goto done;
			}
			addr++;
			buf++;
			len--;
			(*retlen)++;

			if (len == 0) {
				ret = 0;
				len = (int)len;
				goto done;
			}
		}
	}

	if (mt8173_nor_write_buffer_enable(mt8173_nor) != 0)
		return RETURN_FAIL;
	while ((int)len > 0) {
		if (len >= SFLASH_WRBUF_SIZE)
			count = SFLASH_WRBUF_SIZE;
		else
			break;

		if (mt8173_nor_write_buffer(mt8173_nor, addr, count, buf)
			!= 0) {
			if (mt8173_nor_write_buffer_disable(mt8173_nor) != 0)
				ret = RETURN_FAIL;

			ret = RETURN_FAIL;
			goto done;
		}
		len -= count;
		(*retlen) += count;
		addr += count;
		buf += count;
	}
	if (mt8173_nor_write_buffer_disable(mt8173_nor) != 0) {
		ret = RETURN_FAIL;
		goto done;
	}

/* handle remain case */
	if ((int)len > 0) {
		for (i = 0; i < len; i++,  (*retlen)++) {
			if (mt8173_nor_write_single_byte(mt8173_nor, addr, *buf)
				!= 0) {
				if (mt8173_nor_write_buffer_disable(mt8173_nor)
					!= 0)
					ret =  RETURN_FAIL;

				ret =  RETURN_FAIL;
				goto done;
			}
			addr++;
			buf++;
		}
	}

done:
	return ret;
}

static int mt8173_nor_write(struct mtd_info *mtd, loff_t to, size_t len,
	size_t *retlen, const u_char *buf)
{
	struct mt8173_nor *mt8173_nor = mtd_to_mt8173_nor(mtd);
	int ret = 0;

	if (retlen)
		*retlen = 0;

	if (!len)
		return RETURN_OK;

	if (to + len > mt8173_nor->mtd.size) {
		dev_err(mt8173_nor->dev, "Error: address +len at 0x%x >total\n",
			(int)(to+len));
		return -EINVAL;
	}
	*retlen = 0;
	mutex_lock(&mt8173_nor->lock);
	if (0 != mt8173_nor_write_hw(mt8173_nor, (int)to, (int)len,
		(int *)retlen, (u8 *)buf)) {
		dev_err(mt8173_nor->dev, "write failed(addr: %08x, len: %08x, retlen: %08x)\n",
			(int)to, (int)len, (int)(*retlen));
		ret = RETURN_FAIL;
	}
	mutex_unlock(&mt8173_nor->lock);
	return ret;
}

static int mt8173_nor_oob_write(struct mtd_info *mtd, loff_t to,
				 struct mtd_oob_ops *ops)
{
	size_t len = ops->len;
	size_t retlen = ops->retlen;
	const u_char *buf = ops->datbuf;

	mt8173_nor_write(mtd, to, len, &retlen, buf);
}

static int mt8173_nor_oob_read(struct mtd_info *mtd, loff_t to,
				 struct mtd_oob_ops *ops)
{
	size_t len = ops->len;
	size_t retlen = ops->retlen;
	const u_char *buf = ops->datbuf;

	mt8173_nor_read(mtd, to, len, &retlen, buf);
}

static int region_transfer(loff_t offset, uint64_t length)
{
	int value, lock_addr = offset + length;

	if (lock_addr < 0x10000)
		value = 0x24;
	else if (lock_addr < 0x20000)
		value = 0x28;
	else if (lock_addr < 0x40000)
		value = 0x2C;
	else if (lock_addr < 0x80000)
		value = 0x30;
	else if (lock_addr < 0x100000)
		value = 0x34;
	else if (lock_addr < 0x200000)
		value = 0x38;
	else if (lock_addr < 0x400000)
		value = 0x3C;
	return value;
}

static int mt8173_nor_lock(struct mtd_info *mtd, loff_t ofs, uint64_t len)
{
	int value , ret = 0;
	struct mt8173_nor *mt8173_nor = mtd_to_mt8173_nor(mtd);

	if (!len || !ofs)
		return RETURN_OK;

	if (ofs + len > mt8173_nor->mtd.size) {
		dev_err(mt8173_nor->dev, "Error:write address ofs +len at 0x%x >total\n",
			(int)(ofs+len));
		return -EINVAL;
	}
	value = region_transfer(ofs, len);

	if (0 != mt8173_nor_write_protect(mt8173_nor, value)) {
		dev_err(mt8173_nor->dev, "disable write protect of flash#0 failed!\n");
		ret = RETURN_FAIL;
	}
	return RETURN_OK;
}

static int mt8173_nor_unlock(struct mtd_info *mtd, loff_t ofs, uint64_t len)
{
	int ret = 0;
	struct mt8173_nor *mt8173_nor = mtd_to_mt8173_nor(mtd);

	if (!len || !ofs)
		return RETURN_OK;

	if (ofs + len > mt8173_nor->mtd.size) {
		dev_err(mt8173_nor->dev, "Error:write address ofs +len at 0x%x >total\n",
			(int)(ofs+len));
		return -EINVAL;
	}
	if (0 != mt8173_nor_write_protect(mt8173_nor, 0)) {
		dev_err(mt8173_nor->dev, "disable write protect of flash#0 failed!\n");
		ret = RETURN_FAIL;
	}
	return ret;
}

static int __init mt8173_nor_init(void)
{
	int ret = -ENODEV;

	mt8173_nor->flash_info = kzalloc(MAX_FLASHCOUNT*
				sizeof(struct sflashhw_vendor_t), GFP_KERNEL);
	if (!mt8173_nor->flash_info) {
		kfree(mt8173_nor);
		return -ENOMEM;
	}

	dev_err(mt8173_nor->dev, " mt8173_nor_init ...\n");
	mutex_init(&mt8173_nor->lock);
	mt8173_nor->cur_flash_index = 0;
	mt8173_nor->cur_cmd_val = 0;
	writel(0x30, mt8173_nor->base + sflash_wrppot_reg);
	mt8173_nor_get_id(mt8173_nor);
	mt8173_nor_write_protect_all_chips(mt8173_nor, 0);
	mt8173_nor->cur_flash_index = 0;
	if (0 != mt8173_nor_write_protect(mt8173_nor, 1))
		dev_err(mt8173_nor->dev, "Flash #%d: write protect disable failed!\n",
			mt8173_nor->cur_flash_index);
	else
		dev_dbg(mt8173_nor->dev, "Flash #%d: write protect enable successfully\n",
			mt8173_nor->cur_flash_index);

	mt8173_nor->host_act_attr =  SFLASH_USE_DUAL_READ;
	mt8173_nor->mtd.type = MTD_NORFLASH;
	mt8173_nor->mtd.flags = MTD_CAP_NORFLASH;
	mt8173_nor->mtd.size = mt8173_nor->total_sz;
	mt8173_nor->mtd._erase = mt8173_nor_erase;
	mt8173_nor->mtd._read = mt8173_nor_read;
	mt8173_nor->mtd._write = mt8173_nor_write;
	mt8173_nor->mtd._read_oob = mt8173_nor_oob_read;
	mt8173_nor->mtd._write_oob = mt8173_nor_oob_write;
	mt8173_nor->mtd.owner = THIS_MODULE;
	mt8173_nor->mtd.priv = NULL;
	mt8173_nor->mtd.writebufsize = 0x1000;
	mt8173_nor->mtd.writesize = 0x100;
	mt8173_nor->mtd.erasesize = 0x10000;
	mt8173_nor->mtd.name = "nand0";
	mt8173_nor->mtd._lock = mt8173_nor_lock;
	mt8173_nor->mtd._unlock = mt8173_nor_unlock;

	dev_dbg(mt8173_nor->dev, "mt8173_nor->total_sz =0x%x !\n",
		mt8173_nor->total_sz);
/* test code */
 #if 0
	int i = 0;
	size_t retlen;
	struct erase_info instr;

	instr.addr = 0x380000;
	instr.len  = 0x40000;

	u_char *w_buf = kmalloc(0x10000, GFP_KERNEL);
	u_char *r_buf = kmalloc(0x10000, GFP_KERNEL);
	u_char *r_buf_1 = kmalloc(0x400000, GFP_KERNEL);

	dev_err(mt8173_nor->dev, "w_buf=0x%08x , r_buf=0x%08x!\n",
				w_buf, r_buf);
	dev_err(mt8173_nor->dev, "read test strat  !\n");
	mt8173_nor->mtd._read(&(mt8173_nor->mtd),
				0x0, 0x400000, &retlen, r_buf_1);
	for (i = 0; i < 100; i++)
		dev_err(mt8173_nor->dev, " 0x%x", r_buf_1[i]);

	mt8173_nor->mtd._erase(&(mt8173_nor->mtd), &instr);
	for (i = 0; i < 0x10000; i++)
		w_buf[i] = 0x7A;

	mt8173_nor->mtd._write(&(mt8173_nor->mtd),
				0x380000, 0x10000, &retlen, w_buf);
	mt8173_nor->mtd._read(&(mt8173_nor->mtd),
				0x380000, 0x10000, &retlen, r_buf);
	for (i = 0 ; i < 1000 ; i++)
		dev_err(mt8173_nor->dev, " 0x%x", r_buf[i]);

	if (memcmp((void *)w_buf, (void *)r_buf, 0x10000) != 0)
		dev_err(mt8173_nor->dev, "RW fail!!! buf w_buf=0x%08x , r_buf=0x%08x!\n",
					 w_buf, r_buf);

	mt8173_nor->mtd._erase(&(mt8173_nor->mtd), &instr);

	memset(r_buf, 0x0, 0x10000);
	mt8173_nor_read(&(mt8173_nor->mtd), 0x380000, 0x10000, &retlen, r_buf);
	for (i = 0; i < 1000; i++)
		dev_err(mt8173_nor->dev, " 0x%x", r_buf[i]);

#endif

	add_mtd_device(&mt8173_nor->mtd);
	return ret;
}

static void __exit mt8173_nor_exit(void)
{
}

static int nor_drv_probe(struct platform_device *pdev)
{
	struct resource *res;
	int ret;

	if (!pdev->dev.of_node) {
		dev_err(&pdev->dev, "No DT found\n");
		return -EINVAL;
	}

	mt8173_nor = devm_kzalloc(&pdev->dev, sizeof(*mt8173_nor), GFP_KERNEL);
	if (!mt8173_nor)
		return -ENOMEM;
	platform_set_drvdata(pdev, mt8173_nor);

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	mt8173_nor->base = devm_ioremap_resource(&pdev->dev, res);
	mt8173_nor->base = mt8173_nor->base;
	if (IS_ERR(mt8173_nor->base)) {
		ret = PTR_ERR(mt8173_nor->base);
		goto nor_free;
	}

	mt8173_nor->pinctrl = devm_pinctrl_get(&pdev->dev);
	if (IS_ERR(mt8173_nor->pinctrl)) {
		ret = PTR_ERR(mt8173_nor->pinctrl);
		dev_err(&pdev->dev, "Cannot find mt8173_nor pinctrl!\n");
		goto nor_free;
	}

	mt8173_nor->pins_default = pinctrl_lookup_state(mt8173_nor->pinctrl,
		"default");
	if (IS_ERR(mt8173_nor->pins_default)) {
		ret = PTR_ERR(mt8173_nor->pins_default);
		dev_err(&pdev->dev, "Cannot find mt8173_nor pinctrl default!\n");
		goto nor_free;
	}

	mt8173_nor->dev = &pdev->dev;
	mt8173_nor->timeout_clks = 3 * 1048576;
	mt8173_nor_init();

	return RETURN_OK;

nor_free:
	return ret;
}

static int nor_drv_remove(struct platform_device *pdev)
{
	return RETURN_OK;
}

static const struct of_device_id nor_of_ids[] = {
	{	.compatible = "mediatek,mt8173-nor", },
	{}
};

static struct platform_driver mtk_nor_driver = {
	.probe = nor_drv_probe,
	.remove = nor_drv_remove,
	.driver = {
		.name = "mtk-nor",
		.of_match_table = nor_of_ids,
	},
};

module_platform_driver(mtk_nor_driver);
MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("MediaTek SPI NOR Flash Driver");
