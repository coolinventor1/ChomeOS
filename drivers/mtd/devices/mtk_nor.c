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

#define sflash_cmd_reg			((u32)0x00)
#define sflash_cnt_reg			((u32)0x04)
#define sflash_rdsr_reg			((u32)0x08)
#define sflash_rdata_reg		((u32)0x0C)
#define sflash_radr0_reg		((u32)0x10)
#define sflash_radr1_reg		((u32)0x14)
#define sflash_radr2_reg		((u32)0x18)
#define sflash_wdata_reg		((u32)0x1C)
#define sflash_prgdata0_reg		((u32)0x20)
#define sflash_prgdata1_reg		((u32)0x24)
#define sflash_prgdata2_reg		((u32)0x28)
#define sflash_prgdata3_reg		((u32)0x2C)
#define sflash_prgdata4_reg		((u32)0x30)
#define sflash_prgdata5_reg		((u32)0x34)
#define sflash_shreg0_reg		((u32)0x38)
#define sflash_shreg1_reg		((u32)0x3C)
#define sflash_shreg2_reg		((u32)0x40)
#define sflash_shreg3_reg		((u32)0x44)
#define sflash_shreg4_reg		((u32)0x48)
#define sflash_shreg5_reg		((u32)0x4C)
#define sflash_shreg6_reg		((u32)0x50)
#define sflash_shreg7_reg		((u32)0x54)
#define sflash_shreg8_reg		((u32)0x58)
#define sflash_shreg9_reg		((u32)0x5C)
#define sflash_flhcfg_reg		((u32)0x84)
#define sflash_pp_data_reg		((u32)0x98)
#define sflash_prebuf_stus_reg	((u32)0x9C)
#define sflash_sf_intrstus_reg	((u32)0xA8)
#define sflash_sf_intren_reg	((u32)0xAC)
#define sflash_sf_time_reg		((u32)0x94)
#define sflash_chksum_ctl_reg	((u32)0xB8)
#define sflash_checksum_reg		((u32)0xBC)
#define sflash_cmd2_reg			((u32)0xC0)
#define sflash_wrppot_reg		((u32)0xC4)
#define sflash_radr3_reg		((u32)0xC8)
#define sflash_dual_reg			((u32)0xCC)
#define sflash_delsel0_reg		((u32)0xA0)
#define sflash_delsel1_reg		((u32)0xA4)
#define sflash_delsel2_reg		((u32)0xD0)
#define sflash_delsel3_reg		((u32)0xD4)
#define sflash_delsel4_reg		((u32)0xD8)
#define sflash_cfg1_reg			((u32)0x60)
#define sflash_cfg2_reg			((u32)0x64)
#define sflash_cfg3_reg			((u32)0x68)
#define sflash_status0_reg		((u32)0x70)
#define sflash_status1_reg		((u32)0x74)
#define sflash_status2_reg		((u32)0x78)
#define sflash_status3_reg		((u32)0x7C)

#define SFLASH_WRBUF_SIZE			128
#define MAX_FLASHCOUNT				1
#define SFLASHHWNAME_LEN			48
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
#define LOCAL_BUF_SIZE (SFLASH_MAX_DMA_SIZE*20)

int max_size=0;
u8 menu_identify=0;
int add_mtd_device(struct mtd_info *mtd);
int del_mtd_device (struct mtd_info *mtd);

typedef struct
{
	u8	menu_id;
    u8	device_id1;
    u8	device_id2;
    u8	pp_type;
    u32	chip_size;
    u32	sector_size;
    u32	erase_timeout_msec;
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
} SFLASHHW_VENDOR_T;

struct mt8173_nor
{
	struct mutex lock;
	struct mtd_info mtd;
	SFLASHHW_VENDOR_T *flash_info;
	struct device *dev;
	void __iomem *base;	/* nor flash base address */
	u32 timeout_ns;		/* data timeout ns */
	u32 timeout_clks;	/* data timeout clks */
	struct pinctrl *pinctrl;
	struct pinctrl_state *pins_default;
	struct clk *src_clk;
	u32 total_sz;
	u8 flash_num;
	u8 cur_flash_index;
	u8 cur_cmd_val;
	u8 host_act_attr;
	u32 cur_sector_index;
	u32 cur_addr_offset;
};
static struct mt8173_nor *mt8173_nor;

static SFLASHHW_VENDOR_T vendor_flash_list[] =
{
//  MenuID     ID1      ID2   PPType  ChipSize   SecSize   EraseTime WREN WRDI  RDSR  WRSR  READ  FASTR  READI SERASE CHERAS PAGEPR AAIPR DualRE  Protection
    { 0xC2, 0x20, 0x16, 0x0, 0x400000,  0x10000, 60000, 0x06, 0x04, 0x05, 0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x3B, 0x00, "MXIC(25L320)" },
    { 0xC2, 0x20, 0x17, 0x0, 0x800000,  0x10000, 60000, 0x06, 0x04, 0x05, 0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x3B, 0x00, "MXIC(25L640)" },
    { 0xC2, 0x20, 0x18, 0x0, 0x1000000, 0x10000, 60000, 0x06, 0x04, 0x05, 0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0xBB, 0x00, "MXIC(25L128)" },
    { 0xC2, 0x5E, 0x16, 0x0, 0x400000,  0x10000, 60000, 0x06, 0x04, 0x05, 0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x00, 0x00, "MXIC(25L3235D)" },
	{ 0xEF, 0x60, 0x16, 0x0, 0x400000,  0x10000, 60000, 0x06, 0x04, 0x05, 0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x00, 0x00, "MXIC(W25X32)" },
    { 0xEF, 0x30, 0x16, 0x0, 0x400000,  0x10000, 60000, 0x06, 0x04, 0x05, 0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x00, 0x00, "WINBOND(W25X32)" },
    { 0xEF, 0x30, 0x17, 0x0, 0x800000,  0x10000, 60000, 0x06, 0x04, 0x05, 0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x00, 0x00, "WINBOND(W25X64)" },
	{ 0xEF, 0x40, 0x15, 0x0, 0x200000,	0x10000, 60000, 0x06, 0x04, 0x05, 0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0xBB, 0x00, "WINBOND(W25Q16FV)" },
	{ 0xEF, 0x40, 0x16, 0x0, 0x400000,  0x10000, 60000, 0x06, 0x04, 0x05, 0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x00, 0x00, "WINBOND(W25Q32BV)" },
    { 0xEF, 0x40, 0x17, 0x0, 0x800000,  0x10000, 60000, 0x06, 0x04, 0x05, 0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0xBB, 0x00, "WINBOND(W25Q64FV)" },
    { 0xEF, 0x40, 0x18, 0x0, 0x1000000,  0x10000, 60000, 0x06, 0x04, 0x05, 0x01, 0x03, 0x0B, 0x9F, 0xD8, 0xC7, 0x02, 0x00, 0x00,0x00, "WINBOND(W25Q128BV)" },
    { 0x00, 0x00, 0x00, 0x0, 0x000000,  0x00000, 0x000, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, "NULL Device" },
};

static inline struct mt8173_nor *mtd_to_mt8173_nor(struct mtd_info *mtd)
{
	return container_of(mtd, struct mt8173_nor, mtd);
}

static void mt8173_nor_set_dual_read(struct mt8173_nor *mt8173_nor)
{
	u8 attr = mt8173_nor->host_act_attr;
	u8 dualread = mt8173_nor->flash_info[0].dual_read_cmd;
	if((attr & SFLASH_USE_DUAL_READ) &&(dualread != 0x00))
	{
		writel(dualread ,mt8173_nor->base + sflash_prgdata3_reg);
		writel( (dualread == 0xbb) ? 0x3 : 0x1,mt8173_nor->base + sflash_dual_reg);
	}
	else
		writel(0x0 ,mt8173_nor->base + sflash_dual_reg);
}

static void mt8173_nor_disable_dual_read(struct mt8173_nor *mt8173_nor)
{
	u8 attr = mt8173_nor->host_act_attr;
	u8 dualread = mt8173_nor->flash_info[0].dual_read_cmd;

	if((attr & SFLASH_USE_DUAL_READ) &&(dualread != 0x00))
	{
		writel( 0x0 ,mt8173_nor->base + sflash_prgdata3_reg);
		writel( 0x0 ,mt8173_nor->base + sflash_dual_reg);
	}
}

static void mt8173_nor_send_cmd(struct mt8173_nor *mt8173_nor)
{
	u8 cmdval = mt8173_nor->cur_cmd_val;
	writel( cmdval ,mt8173_nor->base + sflash_cmd_reg);
}

static u32 mt8173_nor_polling_reg( u32 u8Compare)
{
	u32 polling = 0;
	u32 reg;

	while(1)
	{
		reg = readl(mt8173_nor->base + sflash_cmd_reg);
		if (0x00 == (reg & u8Compare))
			break;

		polling++;
		if(polling > SFLASH_POLLINGREG_COUNT)
		{
			printk("polling reg%02X using compare val%02X timeout!\n", mt8173_nor->base + sflash_cmd_reg, u8Compare);
			return -1;
		}
	}
	return 0;
}

static u32 mt8173_nor_execute_cmd(struct mt8173_nor *mt8173_nor)
{
	u8 val = (mt8173_nor->cur_cmd_val) & 0x1F;
	mt8173_nor_send_cmd(mt8173_nor);
	return mt8173_nor_polling_reg( val);
}

static void mt8173_nor_setcfg1(struct mt8173_nor *mt8173_nor,u8 sf_num, u32 first_sf_cap)
{
	u8 reg;
	reg = readb(mt8173_nor->base + sflash_cfg1_reg);
	reg &= (~0x1C);
	writel( reg ,mt8173_nor->base + sflash_cfg1_reg);
	return;
}

static u32 mt8173_nor_get_flash_info(SFLASHHW_VENDOR_T *tmp_flash_info)
{
	u32 i = 0;
	while(vendor_flash_list[i].menu_id != 0x00)
	{
		if((vendor_flash_list[i].menu_id == tmp_flash_info->menu_id) &&(vendor_flash_list[i].device_id1 == tmp_flash_info->device_id1) &&(vendor_flash_list[i].device_id2 == tmp_flash_info->device_id2))
		{
			memcpy((void*)tmp_flash_info, (void*)&(vendor_flash_list[i]), sizeof(SFLASHHW_VENDOR_T));
			printk(KERN_ERR "Setup flash information successful, support list index: %d\n", i);
			return 0;
		}
	i++;
	}
	return -1;
}

static u32 mt8173_nor_get_id(struct mt8173_nor *mt8173_nor)
{
	u32 index, ret;
	u8 cmdval;
	SFLASHHW_VENDOR_T *tmp_flash_info;
	mt8173_nor->flash_num = 0;
	mt8173_nor->total_sz = 0;

	for(index = 0;index < MAX_FLASHCOUNT;index++)
	{
		cmdval = 0x9F;
		writel( cmdval ,mt8173_nor->base + sflash_prgdata5_reg);
		writel( 0x00 ,mt8173_nor->base + sflash_prgdata4_reg);
		writel( 0x00 ,mt8173_nor->base + sflash_prgdata3_reg);
		writel( 0x00 ,mt8173_nor->base + sflash_prgdata2_reg);
		writel( 32 ,mt8173_nor->base + sflash_cnt_reg);
		tmp_flash_info = mt8173_nor->flash_info + index;
		mt8173_nor->cur_flash_index = index;
		mt8173_nor->cur_cmd_val = 0x04;
		if(0 != mt8173_nor_execute_cmd(mt8173_nor))
			break;

		tmp_flash_info->device_id2 = readb(mt8173_nor->base + sflash_shreg0_reg);
		tmp_flash_info->device_id1 = readb(mt8173_nor->base + sflash_shreg1_reg);
		tmp_flash_info->menu_id = readb(mt8173_nor->base + sflash_shreg2_reg);
		menu_identify=tmp_flash_info->menu_id;
		mt8173_nor->cur_cmd_val = 0x00;
		mt8173_nor_send_cmd(mt8173_nor);
		printk(KERN_ERR "Flash Index: %d, MenuID: %02x, DevID1: %02x, DevID2: %02x\n",
                                   index, tmp_flash_info->menu_id,
                                            tmp_flash_info->device_id1,
                                            tmp_flash_info->device_id2);

		ret = mt8173_nor_get_flash_info(tmp_flash_info);
		if(0 == ret)
		{
			mt8173_nor->flash_num++;
			mt8173_nor->total_sz += tmp_flash_info->chip_size;
		}
		else
			break;
	}
	if(0 == mt8173_nor->flash_num)
	{
		printk(KERN_ERR "any flash is not found!\n");
		return -1;
	}
	mt8173_nor_setcfg1(mt8173_nor,mt8173_nor->flash_num, mt8173_nor->flash_info[0].chip_size);
	return 0;
}

static u32 mt8173_nor_read_status(struct mt8173_nor *mt8173_nor, u8 *status)
{
	if(status == NULL)
		return -1;
	mt8173_nor->cur_cmd_val = 0x02;
	if(-1 == mt8173_nor_execute_cmd(mt8173_nor))
	{
		printk(KERN_ERR "read status failed!\n");
		return -1;
	}
	*status = readb(mt8173_nor->base + sflash_rdsr_reg);
	return 0;
}

static u32 mt8173_nor_write_status(struct mt8173_nor *mt8173_nor, u8 status)
{
	writel( status ,mt8173_nor->base + sflash_prgdata5_reg);
	writel( 8 ,mt8173_nor->base + sflash_cnt_reg);
	mt8173_nor->cur_cmd_val = 0x20;
	if(-1 == mt8173_nor_execute_cmd(mt8173_nor))
	{
		printk(KERN_ERR "write status failed!\n");
		return -1;
	}
	return 0;
}

static u32 mt8173_nor_wait_busy(struct mt8173_nor *mt8173_nor, u32 timeout)
{
	u32 count;
	u8 reg;
	count = 0;
	while(1)
	{
		if(mt8173_nor_read_status(mt8173_nor, &reg) != 0)
			return -1;

		if(0 == (reg & 0x1))
			break;

		count++;
		if(count > timeout)
		{
			printk(KERN_ERR "wait write busy timeout, failed!\n");
			return -1;
		}
		udelay(5);
	}
	return 0;
}

static u32 mt8173_nor_wait_busy_sleep(struct mt8173_nor *mt8173_nor, u32 timeout)
{
	u32 count;
	u8 reg;
	count = 0;
	while(1)
	{
		if(mt8173_nor_read_status(mt8173_nor, &reg) != 0)
			return -1;

		if(0 == (reg & 0x1))
			break;

		count++;
		if(count > timeout)
		{
			printk(KERN_ERR "wait write busy timeout, failed!\n");
			return -1;
		}
		msleep(5);
	}
	return 0;
}

static u32 mt8173_nor_write_enable(struct mt8173_nor *mt8173_nor)
{
	u8 cur_flash_index, val;
	cur_flash_index = mt8173_nor->cur_flash_index;
	val = mt8173_nor->flash_info[cur_flash_index].wren_cmd;
	writel( val,mt8173_nor->base + sflash_prgdata5_reg);
	writel(8 ,mt8173_nor->base + sflash_cnt_reg);
	mt8173_nor->cur_cmd_val = 0x04;
	if(-1 == mt8173_nor_execute_cmd(mt8173_nor))
	{
		printk(KERN_ERR "write enable failed!\n");
		return -1;
	}
	return 0;
}

static u32 mt8173_nor_write_buffer_enable(struct mt8173_nor *mt8173_nor)
{
	u32 polling;
	u8 reg;
	writel( 0x0D ,mt8173_nor->base + sflash_cfg2_reg);
	polling = 0;
	while(1)
	{
		reg = readb(mt8173_nor->base + sflash_cfg2_reg);
		if (0x01 == (reg & 0x01))
			break;

		polling++;
		if(polling > SFLASH_POLLINGREG_COUNT)
			return -1;

	}
	return 0;
}

static u32 mt8173_nor_write_buffer_disable(struct mt8173_nor *mt8173_nor)
{
	u32 polling;
	u8 reg;
	writel( 0xC ,mt8173_nor->base + sflash_cfg2_reg);
	polling = 0;
	while(1)
	{
		reg = readb(mt8173_nor->base + sflash_cfg2_reg);
		if (0x0C == (reg & 0xF))
			break;

		polling++;
		if(polling > SFLASH_POLLINGREG_COUNT)
			return -1;

	}
	return 0;
}

static int mt8173_nor_write_protect(struct mt8173_nor *mt8173_nor, u32 fgEn)
{
	u8 val = fgEn ;//?0x3C:0x00;

	if(0 != mt8173_nor_wait_busy(mt8173_nor, SFLASH_WRITEBUSY_TIMEOUT))
	{
		printk(KERN_ERR, "wait write busy #1 failed in write protect process!\n");
		return -1;
	}
	if(0 != mt8173_nor_write_enable(mt8173_nor))
	{
		printk(KERN_ERR, "write enable failed in write protect process!\n");
		return -1;
	}
	if (0 != mt8173_nor_write_status(mt8173_nor, val))
	{
		printk(KERN_ERR, "write status failed in write protect process!\n");
		return -1;
	}
	if(mt8173_nor_wait_busy(mt8173_nor, SFLASH_WRITEBUSY_TIMEOUT) != 0)
	{
		printk(KERN_ERR, "wait write busy #2 failed in write protect process!\n");
		return -1;
	}
	return 0;
}

static u32 mt8173_nor_write_protect_all_chips(struct mt8173_nor *mt8173_nor, u32 fgEn)
{
	u8 index, cur_index = 0;
	for(index = 0; index < mt8173_nor->flash_num; index++)
	{
		mt8173_nor->cur_flash_index = index;
		if(0 != mt8173_nor_write_protect(mt8173_nor, fgEn))
		{
			printk(KERN_ERR, "Flash #%d: write protect disable failed!\n", index);
			mt8173_nor->cur_flash_index = cur_index;
			return -1;
		}
	else
		printk(KERN_ERR, "Flash #%d: write protect disable successfully!\n", index);
	}
	mt8173_nor->cur_flash_index = cur_index;
	return 0;
}

static u32 mt8173_nor_erase_sector(struct mt8173_nor *mt8173_nor, u32 offset)
{
	u32 polling, addr;
	u8 reg, cmdval, index;
	if(0 != mt8173_nor_wait_busy_sleep(mt8173_nor, SFLASH_WRITEBUSY_TIMEOUT))
	{
		printk(KERN_ERR, "wait write busy #1 failed in erase sector process!\n");
		return -1;
	}
	if(0 != mt8173_nor_write_enable(mt8173_nor))
	{
		printk(KERN_ERR, "write enable failed in erase sector process!\n");
		return -1;
	}
	index = mt8173_nor->cur_flash_index;
	addr = offset;
	cmdval = mt8173_nor->flash_info[index].sector_erase_cmd;
	writeb( cmdval,mt8173_nor->base + sflash_prgdata5_reg);

	writeb( LoByte(HiWord(addr)) ,mt8173_nor->base + sflash_prgdata4_reg);
	writeb( HiByte(LoWord(addr)) ,mt8173_nor->base + sflash_prgdata3_reg);
	writeb( LoByte(LoWord(addr)) ,mt8173_nor->base + sflash_prgdata2_reg);
	writeb( 32 ,mt8173_nor->base + sflash_cnt_reg);
	mt8173_nor->cur_cmd_val = 0x04;
	if(0 != mt8173_nor_execute_cmd(mt8173_nor))
	{
		printk(KERN_ERR "erase sector(offset:%08x flash#%d, sector index:%d, offset:%08x) failed!\n", offset, index, mt8173_nor->cur_sector_index, mt8173_nor->cur_addr_offset);
		return -1;
	}
	if(0 != mt8173_nor_wait_busy_sleep(mt8173_nor, SFLASH_ERASESECTOR_TIMEOUT))
	{
		printk(KERN_ERR, "wait write busy #2 failed in erase sector process!\n");
		return -1;
	}
	mt8173_nor->cur_cmd_val = 0x00;
	mt8173_nor_send_cmd(mt8173_nor);
	return 0;
}

static u32 mt8173_nor_erase(struct mtd_info *mtd, struct erase_info *instr)
{
	struct mt8173_nor *mt8173_nor = mtd_to_mt8173_nor(mtd);
	u32 addr, len, rem, first_chip_sz, total_sz, ret = 0;
	u8 info;
	addr = instr->addr;
	len = instr->len;
	first_chip_sz = mt8173_nor->flash_info[0].chip_size;
	total_sz = mt8173_nor->total_sz;
	printk(KERN_ERR "%s addr=0x%x,len=0x%x mt8173_nor->total_sz= 0x%x \n",__FUNCTION__,addr,len,mt8173_nor->total_sz);
	if(addr + len > mt8173_nor->total_sz)
	{
		printk(KERN_ERR "Error: nor erase address at 0x%x ",addr + len);
		return -EINVAL;
	}
	rem = len - (len & (~(mtd->erasesize - 1)));
	if(rem)
		return -EINVAL;

	mutex_lock(&mt8173_nor->lock);

	mt8173_nor->cur_flash_index = 0;
	if(0 != mt8173_nor_write_protect(mt8173_nor, 0))
	{
		printk(KERN_ERR "disable write protect of flash#0 failed!\n");
		ret = -1;
		goto done;
	}

	mt8173_nor->cur_flash_index = 0;
	while((len)&&(addr < first_chip_sz))
	{
		if(mt8173_nor_erase_sector(mt8173_nor, addr))
		{
			printk(KERN_ERR "erase part of flash#0 failed!\n");
			ret = -EIO;
			goto done;
		}
		else
			printk(KERN_ERR "erase part flash#0 successful!\n");

		addr += mtd->erasesize;
		len -= mtd->erasesize;
	}

done:

	mutex_unlock(&mt8173_nor->lock);
	if(ret)
		instr->state = MTD_ERASE_FAILED;

	else
		instr->state = MTD_ERASE_DONE;

	return ret;
}

static u32 mt8173_nor_read_pio(struct mt8173_nor *mt8173_nor, u32 addr, u32 len, u32 *retlen, u8 *buf)
{
	u32 i = 0, ret = 0;

	writel( HiByte(HiWord(addr)) ,mt8173_nor->base + sflash_radr3_reg);
	writel( LoByte(HiWord(addr)) ,mt8173_nor->base + sflash_radr2_reg);
	writel( HiByte(LoWord(addr)) ,mt8173_nor->base + sflash_radr1_reg);
	writel( LoByte(LoWord(addr)) ,mt8173_nor->base + sflash_radr0_reg);

	for (i=0; i<len; i++, (*retlen)++)
	{
		mt8173_nor->cur_cmd_val = 0x81;
		if(0 != mt8173_nor_execute_cmd(mt8173_nor))
		{
			printk(KERN_ERR "read flash failed!\n");
			ret = -1;
			goto done;
		}
		buf[i] = readb(mt8173_nor->base + sflash_rdata_reg); // Get data
	}
	mt8173_nor->cur_cmd_val = 0x00;
	mt8173_nor_send_cmd(mt8173_nor);
done:
	return ret;
}

static u32 mt8173_nor_read_hw(struct mt8173_nor *mt8173_nor, u32 addr, u32 len, u32 *retlen, u8 *buf)
{
	u32 ret = 0 , len_align = 0, i;
	u8 info;

	mt8173_nor_set_dual_read(mt8173_nor);
    mt8173_nor->cur_flash_index = 0;
	if(0 != mt8173_nor_wait_busy(mt8173_nor, SFLASH_WRITEBUSY_TIMEOUT))
	{
		printk(KERN_ERR "Read Wait Busy of flash#0 failed!\n");
		ret = -1;
		goto done;
	}
	if(0 != mt8173_nor_write_buffer_disable(mt8173_nor))
	{
		printk(KERN_ERR "disable write buffer in read process failed!\n");
		ret = -1;
		goto done;
	}
	if(len > 0)
	{
		len_align = len;
		if(0 != mt8173_nor_read_pio(mt8173_nor, addr, len_align, retlen, buf))
		{
			printk(KERN_ERR "read in pio mode #2 failed!\n");
			ret = -1;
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

static u32 mt8173_nor_read(struct mtd_info *mtd, loff_t from, size_t len, size_t *retlen, u_char *buf)
{
	struct mt8173_nor *mt8173_nor = mtd_to_mt8173_nor(mtd);
	static u8 nor_data_buf[LOCAL_BUF_SIZE]  __attribute__((aligned(0x20)));
	u32 ret = 0, i;
	u32 phyaddr;
	u8 *readBuf;
	u32 readLen;

	if (!len)
		return 0;
	if (from + len > mt8173_nor->mtd.size)
		return -EINVAL;

	*retlen = 0;
	mutex_lock(&mt8173_nor->lock);

MultiRead:

	readBuf=nor_data_buf;
	if(len<(LOCAL_BUF_SIZE-64))
	{
		readLen =((len/0x10)+4)*0x10;
		if((readLen+from)>mt8173_nor->total_sz)  //out of total size
			readLen=len;
	}
	else
	{
		readLen =len;
		readBuf=buf;
	}

	if(len>max_size) //collect the max_size
		max_size=len;

	if(0 != mt8173_nor_read_hw(mt8173_nor, (u32)from, (u32)readLen, (u32 *)retlen, (u8 *)readBuf))
	{
		printk(KERN_ERR "read failed(addr = %08x, len = %08x, retlen = %08x)\n", (u32)from,
		                                                                     (u32)readLen,
		                                                                     (u32)(*retlen));
		ret = -1;
	}
	else
	{
		memcpy(buf, readBuf, len);
		*retlen=len;
	}

done:
  mutex_unlock(&mt8173_nor->lock);
  return ret;

}

static u32 mt8173_nor_write_single_byte(struct mt8173_nor *mt8173_nor, u32 u4addr, u8 u1data)
{
	u32 addr;
	u8 index;
	if(u4addr >= mt8173_nor->total_sz)
	{
		printk(KERN_ERR "invalid write address exceeds MAX possible address!\n");
		return -1;
	}

	index = mt8173_nor->cur_flash_index;
	addr = mt8173_nor->cur_addr_offset;

	writel( u1data ,mt8173_nor->base + sflash_wdata_reg);
	writel( HiByte(HiWord(addr)) ,mt8173_nor->base + sflash_radr3_reg);
	writel( LoByte(HiWord(addr)) ,mt8173_nor->base + sflash_radr2_reg);
	writel( HiByte(LoWord(addr)) ,mt8173_nor->base + sflash_radr1_reg);
	writel( LoByte(LoWord(addr)) ,mt8173_nor->base + sflash_radr0_reg);

	mt8173_nor->cur_cmd_val = 0x10;
	if(0 != mt8173_nor_execute_cmd(mt8173_nor))
	{
		printk(KERN_ERR "write byte(offset:%08x flash#%d, sector index:%d, offset:%08x) failed!\n",
		                                                      u4addr, index,
		                                                      mt8173_nor->cur_sector_index,
		                                                      mt8173_nor->cur_addr_offset);
		return -1;
	}

	mt8173_nor->cur_cmd_val = 0x00;
	mt8173_nor_send_cmd(mt8173_nor);

	if(0 != mt8173_nor_wait_busy(mt8173_nor, SFLASH_WRITEBUSY_TIMEOUT))
	{
		printk(KERN_ERR, "wait write busy failed in write byte process!\n");
		return -1;
	}
	return 0;
}

static u32 mt8173_nor_write_buffer(struct mt8173_nor *mt8173_nor, u32 u4addr, u32 u4len, const u8 *buf)
{
	u32 i, j, bufidx, data, addr;
	u8 index;
	if(buf == NULL)
		return -1;

	index = mt8173_nor->cur_flash_index;
	addr = mt8173_nor->cur_addr_offset;
	writel( HiByte(HiWord(u4addr)) ,mt8173_nor->base + sflash_radr3_reg);
	writel( LoByte(HiWord(u4addr)) ,mt8173_nor->base + sflash_radr2_reg);
	writel( HiByte(LoWord(u4addr)) ,mt8173_nor->base + sflash_radr1_reg);
	writel( LoByte(LoWord(u4addr)) ,mt8173_nor->base + sflash_radr0_reg);

	bufidx = 0;
	for(i=0; i<u4len; i+=4)
	{
		for(j=0; j<4; j++)
		{
			(*((u8 *)&data + j)) = buf[bufidx];
			bufidx++;
		}
		writel( data,mt8173_nor->base + sflash_pp_data_reg);
	}

	mt8173_nor->cur_cmd_val = 0x10;
	if(0 != mt8173_nor_execute_cmd(mt8173_nor))
	{
		printk(KERN_ERR "write buffer(offset:%08x flash#%d, sector index:%d, offset:%08x) failed!\n",
		                                                      u4addr, index,
		                                                      mt8173_nor->cur_sector_index,
		                                                      mt8173_nor->cur_addr_offset);
		return -1;
	}

	mt8173_nor->cur_cmd_val = 0x00;
	mt8173_nor_send_cmd(mt8173_nor);

	if(0 != mt8173_nor_wait_busy(mt8173_nor, SFLASH_WRITEBUSY_TIMEOUT))
	{
		printk(KERN_ERR, "wait write buffer failed in write buffer process!\n");
		return -1;
	}
	return 0;

}

static u32 mt8173_nor_write_hw(struct mt8173_nor *mt8173_nor, u32 addr, u32 len, u32 *retlen, const u8 *buf)
{
	u32 i, ret = 0;
	u32 count, pgalign = 0;
	mt8173_nor->cur_flash_index = 0;
	if(0 != mt8173_nor_write_protect(mt8173_nor, 0))
	{
		printk(KERN_ERR "disable write protect of flash#0 failed!\n");
		ret = -1;
		goto done;
	}
	if(0 != mt8173_nor_wait_busy(mt8173_nor, SFLASH_WRITEBUSY_TIMEOUT))
	{
		printk(KERN_ERR "wait write busy of flash#0 failed!\n");
		ret = -1;
		goto done;
	}
	if(0 != mt8173_nor_write_enable(mt8173_nor))
	{
		printk(KERN_ERR "write enable of flash#0 failed!\n");
		ret = -1;
		goto done;
	}

	pgalign = addr % SFLASH_WRBUF_SIZE;
	if(pgalign != 0)
	{
		for(i=0; i<(SFLASH_WRBUF_SIZE - pgalign); i++)
		{
			if(mt8173_nor_write_single_byte(mt8173_nor, addr, *buf) != 0)
			{
				ret = -1;
				goto done;
			}
			addr++;
			buf++;
			len--;
			(*retlen)++;

			if(len == 0)
			{
				ret = 0;
				len = (u32)len;
				goto done;
			}
		}
	}

	if(mt8173_nor_write_buffer_enable(mt8173_nor) != 0)
		return -1;
	while((u32)len > 0)
	{
		if(len >= SFLASH_WRBUF_SIZE)
			count = SFLASH_WRBUF_SIZE;
		else
			break;

		if(mt8173_nor_write_buffer(mt8173_nor, addr, count, buf) != 0)
		{
			if(mt8173_nor_write_buffer_disable(mt8173_nor) != 0)
				ret = -1;

			ret = -1;
			goto done;
		}
		len -= count;
		(*retlen) += count;
		addr += count;
		buf += count;
	}
	if(mt8173_nor_write_buffer_disable(mt8173_nor) != 0)
	{
		ret = -1;
		goto done;
	}

/* handle remain case */
	if((int)len > 0)
	{
		for(i=0; i<len; i++,  (*retlen)++)
		{
			if(mt8173_nor_write_single_byte(mt8173_nor, addr, *buf) != 0)
			{
				if(mt8173_nor_write_buffer_disable(mt8173_nor) != 0)
					ret =  -1;

				ret =  -1;
				goto done;
			}
			addr++;
			buf++;
		}
	}

done:
	return ret;
}

static u32 mt8173_nor_write(struct mtd_info *mtd, loff_t to, size_t len, size_t *retlen, const u_char *buf)
{
	struct mt8173_nor *mt8173_nor = mtd_to_mt8173_nor(mtd);
	u32 addr, ret = 0;

	if (retlen)
		*retlen = 0;

	if (!len)
		return 0;

	if (to + len > mt8173_nor->mtd.size)
	{
		printk(KERN_ERR "Error: nor write address to +len at 0x%x >0xc00000\n",(u32)(to+len));
		return -EINVAL;
	}
	*retlen = 0;
	mutex_lock(&mt8173_nor->lock);
	if(0 != mt8173_nor_write_hw(mt8173_nor, (u32)to, (u32)len, (u32 *)retlen, (u8 *)buf))
	{
		printk(KERN_ERR "write failed(addr = %08x, len = %08x, retlen = %08x)\n", (u32)to,(u32)len,(u32)(*retlen)); 
		ret = -1;
	}
done:
	mutex_unlock(&mt8173_nor->lock);
	return ret;
}

static int region_transfer(loff_t offset, uint64_t length)
{
	int value, lock_addr = offset + length;
	if (lock_addr < 0x10000)  //Lower 1/64
		value = 0x24;
	else if (lock_addr < 0x20000)  //Lower 1/32
		value = 0x28;
	else if (lock_addr < 0x40000)  //Lower 1/16
		value = 0x2C;
	else if (lock_addr < 0x80000)  //Lower 1/8
		value = 0x30;
	else if (lock_addr < 0x100000)  //Lower 1/4
		value = 0x34;
	else if (lock_addr < 0x200000)  //Lower 1/2
		value = 0x38;
	else if (lock_addr < 0x400000)  //ALL
		value = 0x3C;
	return value ;
}

static int mt8173_nor_lock(struct mtd_info *mtd, loff_t ofs, uint64_t len)
{
	int value ,ret =0;
	struct mt8173_nor *mt8173_nor = mtd_to_mt8173_nor(mtd);
	if (!len || !ofs)
		return 0;

	if (ofs + len > mt8173_nor->mtd.size)
	{
		printk(KERN_ERR "Error: nor write address ofs +len at 0x%x >0xc00000\n",(u32)(ofs+len));
		return -EINVAL;
	}
	value = region_transfer(ofs,len);

	if(0 != mt8173_nor_write_protect(mt8173_nor, value))
	{
		printk(KERN_ERR "disable write protect of flash#0 failed!\n");
		ret = -1;
	}
	return 0 ;
}

static int mt8173_nor_unlock(struct mtd_info *mtd, loff_t ofs, uint64_t len)
{
	int ret =0;
	struct mt8173_nor *mt8173_nor = mtd_to_mt8173_nor(mtd);
	if (!len || !ofs)
		return 0;

	if (ofs + len > mt8173_nor->mtd.size)
	{
		printk(KERN_ERR "Error: nor write address ofs +len at 0x%x >0xc00000\n",(u32)(ofs+len));
		return -EINVAL;
	}
	if(0 != mt8173_nor_write_protect(mt8173_nor, 0))
	{
		printk(KERN_ERR "disable write protect of flash#0 failed!\n");
		ret = -1;
	}
	return ret;
}
static int __init mt8173_nor_init(void)
{
	int ret = -ENODEV;
	u8 status;

	mt8173_nor->flash_info = kzalloc(MAX_FLASHCOUNT*sizeof( SFLASHHW_VENDOR_T), GFP_KERNEL);
	if(!mt8173_nor->flash_info)
	{
		kfree(mt8173_nor);
		return -ENOMEM;
	}

	printk(KERN_ERR " mt8173_nor_init ...\n");
	mutex_init(&mt8173_nor->lock);
	mt8173_nor->cur_flash_index = 0;
	mt8173_nor->cur_cmd_val = 0;
	writel( 0x30,mt8173_nor->base + sflash_wrppot_reg);
	mt8173_nor_get_id(mt8173_nor);
	mt8173_nor_write_protect_all_chips(mt8173_nor, 0);
	mt8173_nor->cur_flash_index = 0;
	if(0 != mt8173_nor_write_protect(mt8173_nor, 1))
		printk(KERN_ERR, "Flash #%d: write protect disable failed!\n", mt8173_nor->cur_flash_index);
	else
		printk(KERN_ERR, "Flash #%d: write protect enable successfully\n", mt8173_nor->cur_flash_index);

	mt8173_nor->host_act_attr =  SFLASH_USE_DUAL_READ;
	mt8173_nor->mtd.type = MTD_NORFLASH;
	mt8173_nor->mtd.flags = MTD_CAP_NORFLASH;
	mt8173_nor->mtd.size = mt8173_nor->total_sz;
	mt8173_nor->mtd._erase = mt8173_nor_erase;
	mt8173_nor->mtd._read = mt8173_nor_read;
	mt8173_nor->mtd._write = mt8173_nor_write;
	mt8173_nor->mtd.owner = THIS_MODULE;
	mt8173_nor->mtd.priv = NULL;
	mt8173_nor->mtd.writebufsize = 0x1000;
	mt8173_nor->mtd.writesize = 0x100;
	mt8173_nor->mtd.erasesize = 0x10000;
	mt8173_nor->mtd.name = "nand0";
	mt8173_nor->mtd._lock = mt8173_nor_lock;
	mt8173_nor->mtd._unlock = mt8173_nor_unlock;

	printk("mt8173_nor->total_sz =0x%x !\n",mt8173_nor->total_sz);
	//test code
 #if 0
	int i= 0;
	size_t retlen;
	struct erase_info instr;
	instr.addr = 0x380000;
	instr.len  = 0x40000;

	u_char * w_buf = kmalloc(0x10000, GFP_KERNEL);
	u_char * r_buf = kmalloc(0x10000, GFP_KERNEL);
	u_char * r_buf_1 = kmalloc(0x400000, GFP_KERNEL);
	printk("nor buf w_buf=0x%08x , r_buf=0x%08x!\n",w_buf,r_buf);

	printk("read test strat  !\n");
	mt8173_nor_read(&(mt8173_nor->mtd), 0x0, 0x400000, &retlen, r_buf_1);
	for(i=0;i<100;i++)
		printk(" 0x%x",r_buf_1[i]);
	printk("\n read test over \n");

	mt8173_nor_erase(&(mt8173_nor->mtd), &instr);
	for(i=0; i<0x10000; i++)
	{
		w_buf[i] = 0x8A;
	}
	mt8173_nor_write(&(mt8173_nor->mtd), 0x380000, 0x10000, &retlen, w_buf);

	mt8173_nor_read(&(mt8173_nor->mtd), 0x380000, 0x10000, &retlen, r_buf);
	for(i=0;i<1000;i++)
		printk(" 0x%x",r_buf[i]);

	if(memcmp((void*)w_buf, (void*)r_buf, 0x10000) != 0)
		printk("nor RW test fail!!! buf w_buf=0x%08x , r_buf=0x%08x!\n",w_buf,r_buf);

	mt8173_nor_erase(&(mt8173_nor->mtd), &instr);

	memset(r_buf,0x0,0x10000);
	mt8173_nor_read(&(mt8173_nor->mtd), 0x380000, 0x10000, &retlen, r_buf);
	for(i=0;i<1000;i++)
		printk(" 0x%x",r_buf[i]);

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

	mt8173_nor->pins_default = pinctrl_lookup_state(mt8173_nor->pinctrl, "default");
	if (IS_ERR(mt8173_nor->pins_default)) {
		ret = PTR_ERR(mt8173_nor->pins_default);
		dev_err(&pdev->dev, "Cannot find mt8173_nor pinctrl default!\n");
		goto nor_free;
	}

	mt8173_nor->dev = &pdev->dev;
	mt8173_nor->timeout_clks = 3 * 1048576;
	mt8173_nor_init();

	return 0;

nor_free:
	return ret;
}

static int nor_drv_remove(struct platform_device *pdev)
{
	return 0;
}

static const struct of_device_id nor_of_ids[] = {
	{   .compatible = "mediatek,mt8173-nor", },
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
