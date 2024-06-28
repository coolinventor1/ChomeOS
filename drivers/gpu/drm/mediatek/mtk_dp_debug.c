// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#include <linux/fs.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/uaccess.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <linux/io.h>
#include <linux/regmap.h>
#include <linux/file.h>

#if IS_ENABLED(CONFIG_DEBUG_FS)
#include <linux/debugfs.h>
#endif
#if IS_ENABLED(CONFIG_PROC_FS)
#include <linux/proc_fs.h>
#endif
#include "mtk_dp_debug.h"
#include "mtk_dp_reg.h"
#include "mtk_dp.h"

#define	MTK_DP_DEBUG_PROC_PATH		"/proc/mtk_dpdbg"
#define MTK_DP_DEBUG_SYS_PATH		"/sys/kernel/debug/mtk_dpdbg"
#define	MAX_DEBUGFS_SIZE 512

struct mtk_dp_debug_info {
	char *name;
	u8 index;
};

enum mtk_dp_debug_index {
	DP_DEBUG_HDCP      = 0,
	DP_DEBUG_PHY       = 1,
	DP_DEBUG_PATTERN   = 2,
	DP_DEBUG_MAX
};

static struct mtk_dp_debug_info dp_info[DP_DEBUG_MAX] = {
	{"hdcp", DP_DEBUG_HDCP},
	{"phy", DP_DEBUG_PHY},
	{"pattern", DP_DEBUG_PATTERN},
};

enum mtk_dp_pattern_index {
	PATTERN_D10_2      = 0,
	PATTERN_CP2520       = 1,
	PATTERN_TPS3          = 2,
	PATTERN_TPS4	      = 3,
	DP_PATTERN_MAX
};

static struct mtk_dp_debug_info pattern_info[DP_PATTERN_MAX] = {
	{"d10.2", PATTERN_D10_2},
	{"cp2520", PATTERN_CP2520},
	{"tps3", PATTERN_TPS3},
	{"tps4", PATTERN_TPS4},
};

static const struct regmap_config dp_phyd_regmap_config = {
	.reg_bits = 32,
	.val_bits = 32,
	.reg_stride = 4,
};

static void __iomem *dp_base;
static struct regmap *dp_regmap;
static void __iomem *dp_mac_base;
static struct regmap *dp_mac_regmap;
static void __iomem *dp_intf0_base;
static struct regmap *dp_intf0_regmap;

static unsigned int mtk_dp_debug_reg_read(unsigned int reg_addr)
{
	unsigned int reg_value = 0;
	int ret = 0;

	DPTXMSG("%s %x\n", __func__, reg_addr);
	if (reg_addr >= DP_PHY_ADDRESS && reg_addr < DP_PHY_ADDRESS + DP_PHY_SIZE) {
		ret = regmap_read(dp_regmap, (reg_addr - DP_PHY_ADDRESS), &reg_value);
	} else if (reg_addr >= VDO0_DP_INTF0_BASE &&
		reg_addr < VDO0_DP_INTF0_BASE + VDO0_DP_INTF0_SIZE) {
		ret = regmap_read(dp_intf0_regmap, (reg_addr - VDO0_DP_INTF0_BASE), &reg_value);
	} else {
		pr_info("Failed reg addr 0x%x\n", reg_addr);
		return -EINVAL;
	}

	if (ret)
		pr_info("Failed to read reg 0x%x %d\n", reg_addr, ret);

	return reg_value;
}

static void mtk_dp_debug_reg_write(unsigned int reg_addr, unsigned int val)
{
	int ret = 0;

	DPTXMSG("%s %x %x\n", __func__, reg_addr, val);
	if (reg_addr >= DP_PHY_ADDRESS && reg_addr < DP_PHY_ADDRESS + DP_PHY_SIZE) {
		DPTXMSG("%s %x %x\n", __func__, (reg_addr - DP_PHY_ADDRESS), val);
		ret = regmap_write(dp_regmap, (reg_addr - DP_PHY_ADDRESS), val);
	} else if (reg_addr >= VDO0_DP_INTF0_BASE &&
		reg_addr < VDO0_DP_INTF0_BASE + VDO0_DP_INTF0_SIZE) {
		DPTXMSG("%s %x %x\n", __func__, reg_addr - VDO0_DP_INTF0_BASE, val);
		ret = regmap_write(dp_intf0_regmap, (reg_addr - VDO0_DP_INTF0_BASE), val);
	} else {
		pr_info("Failed write addr 0x%x\n", reg_addr);
	}

	if (ret)
		pr_info("Failed to write reg 0x%x %d\n", reg_addr, ret);
}

static int set_lane_count(int lane_count)
{
	switch (lane_count) {
	case 1:
		return 0x1 << 0;
	case 2:
		return 0x3 << 0;
	case 4:
		return 0xF << 0;
	default:
		pr_info("[DP_DEBUG] Lane count set error\n");
		return -EINVAL;
	}
}

static uint32_t get_link_rate(int link_rate)
{
	switch (link_rate) {
	case 1620:
		return BIT_RATE_RBR;
	case 2700:
		return BIT_RATE_HBR;
	case 5400:
		return BIT_RATE_HBR2;
	case 8100:
		return BIT_RATE_HBR3;
	default:
		pr_info("[DP_DEBUG] Link rate set error\n");
		return -EINVAL;
	}
}

static uint8_t get_swing_level(int swing_level)
{
	switch (swing_level) {
	case 0:
		return 0x0;
	case 1:
		return 0x1;
	case 2:
		return 0x2;
	case 3:
		return 0x3;
	default:
		pr_info("[DP_DEBUG] Swing level set error\n");
		return -EINVAL;
	}
}

static uint8_t get_pre_emphasis(int pre_emphasis)
{
	switch (pre_emphasis) {
	case 0:
		return 0x0;
	case 1:
		return 0x1;
	case 2:
		return 0x2;
	case 3:
		return 0x3;
	default:
		pr_info("[DP_DEBUG] Pre-emphasis set error\n");
		return -EINVAL;
	}
}

static uint32_t get_pattern_type(int pattern_type)
{
	switch (pattern_type) {
	case PATTERN_D10_2:
		return 0x10e4;
	case PATTERN_CP2520:
		return 0x1;
	case PATTERN_TPS3:
		return 0x40e4;
	case PATTERN_TPS4:
		return 0x80e4;
	default:
		pr_info("[DP_DEBUG] Pattern type set error\n");
		return -EINVAL;
	}
}

static int mtk_dp_set_pattern_config(int ssc_enable, int pattern_type, int lane_count,
				     int link_rate, int swing_level, int pre_emphasis)
{
	u32 val_lane_count = set_lane_count(lane_count);
	u32 val_link_rate = get_link_rate(link_rate);
	u8 val_swing_level = get_swing_level(swing_level);
	u8 val_pre_emphasis = get_pre_emphasis(pre_emphasis);
	u32 val_pattern_type = get_pattern_type(pattern_type);

	if (val_lane_count == -EINVAL || val_link_rate == -EINVAL ||
	    val_swing_level == -EINVAL || val_pre_emphasis == -EINVAL ||
		val_pattern_type == -EINVAL) {
		return -EINVAL;
	}

	regmap_update_bits(dp_regmap, MTK_DP_PHY_DIG_TX_CTL_0, 0xF, val_lane_count);
	regmap_write(dp_regmap, MTK_DP_PHY_DIG_BIT_RATE, val_link_rate);

	pr_notice("[DP_DEBUG] lane=%d swing=%d val_swing_level=%d pre=%d pattern_type=%d val_pattern_type=0x%x\n",
		  lane_count, swing_level, val_swing_level,
		  val_pre_emphasis, pattern_type, val_pattern_type);
	if (lane_count >= 1) {
		pr_notice("[DP_DEBUG]1 lane=%d swing=%d pre=%d\n",
			  lane_count, val_swing_level, val_pre_emphasis);

		regmap_update_bits(dp_regmap, PHYD_DIG_LAN0_OFFSET + MTK_DRIVING_FORCE, 0x6,
				   val_swing_level << 1);
		regmap_update_bits(dp_regmap, PHYD_DIG_LAN0_OFFSET + MTK_DRIVING_FORCE, 0x18,
				   val_pre_emphasis << 3);
		if (lane_count >= 2) {
			pr_notice("[DP_DEBUG]2 lane=%d swing=%d pre=%d\n", lane_count,
				  val_swing_level, val_pre_emphasis);

			regmap_update_bits(dp_regmap, PHYD_DIG_LAN1_OFFSET + MTK_DRIVING_FORCE,
					   0x6, val_swing_level << 1);
			regmap_update_bits(dp_regmap, PHYD_DIG_LAN1_OFFSET + MTK_DRIVING_FORCE,
					   0x18, val_pre_emphasis << 3);
			if (lane_count == 4) {
				pr_notice("[DP_DEBUG]3 lane=%d swing=%d pre=%d\n", lane_count,
					  val_swing_level, val_pre_emphasis);

				regmap_update_bits(dp_regmap,
						   PHYD_DIG_LAN2_OFFSET + MTK_DRIVING_FORCE,
						   0x6, val_swing_level << 1);
				regmap_update_bits(dp_regmap,
						   PHYD_DIG_LAN2_OFFSET + MTK_DRIVING_FORCE,
						   0x18, val_pre_emphasis << 3);
				regmap_update_bits(dp_regmap,
						   PHYD_DIG_LAN3_OFFSET + MTK_DRIVING_FORCE,
						   0x6, val_swing_level << 1);
				regmap_update_bits(dp_regmap,
						   PHYD_DIG_LAN3_OFFSET + MTK_DRIVING_FORCE,
						   0x18, val_pre_emphasis << 3);
			}
		}
	}

	/* SSC */
		regmap_update_bits(dp_regmap, MTK_DP_PHY_DIG_PLL_CTL_1,
				   TPLL_SSC_EN, ssc_enable ? 0 : TPLL_SSC_EN);
	pr_notice("[DP_DEBUG] pattern_type=%d\n", pattern_type);

	//regmap_write(dp_regmap, MTK_DP_PHY_DIG_CTRL_00, val_pattern_type);
	switch (pattern_type) {
	case PATTERN_D10_2:
		pr_notice("[DP_DEBUG]PATTERN_D10_2 pattern_type=%d\n", pattern_type);
		regmap_write(dp_mac_regmap, MTK_DP_TRANS_P0_3478, 0);
		regmap_write(dp_mac_regmap, MTK_DP_TRANS_P0_3440, 0);
		regmap_update_bits(dp_mac_regmap, MTK_DP_TRANS_4P_3580, 0xf << 8, 0 << 8);
		regmap_write(dp_mac_regmap, MTK_DP_TRANS_P0_3400, val_pattern_type);
		break;
	case PATTERN_CP2520:
		pr_notice("[DP_DEBUG]PATTERN_CP2520 pattern_type=%d\n", pattern_type);
		regmap_write(dp_mac_regmap, MTK_DP_TRANS_P0_3400, 0xe4);
		regmap_write(dp_mac_regmap, MTK_DP_TRANS_P0_3440, val_lane_count);
		regmap_write(dp_mac_regmap, MTK_DP_TRANS_P0_3478, val_pattern_type);
		break;
	case PATTERN_TPS3:
		pr_notice("[DP_DEBUG]PATTERN_TPS3 pattern_type=%d\n", pattern_type);
		regmap_write(dp_mac_regmap, MTK_DP_TRANS_P0_3478, 0);
		regmap_write(dp_mac_regmap, MTK_DP_TRANS_P0_3440, 0);
		regmap_write(dp_mac_regmap, MTK_DP_TRANS_P0_3400, val_pattern_type);
		break;
	case PATTERN_TPS4:
		pr_notice("[DP_DEBUG]PATTERN_TPS4 pattern_type=%d\n", pattern_type);
		regmap_write(dp_mac_regmap, MTK_DP_TRANS_P0_3478, 0);
		regmap_write(dp_mac_regmap, MTK_DP_TRANS_P0_3440, 0);
		regmap_write(dp_mac_regmap, MTK_DP_TRANS_P0_3400, val_pattern_type);
		break;
	default:
		pr_info("[DP_DEBUG] Pattern type set error\n");
		break;
	}

	return 0;
}

#if IS_ENABLED(CONFIG_DEBUG_FS)
static struct dentry *mtkdp_dbgfs;
#endif
#if IS_ENABLED(CONFIG_PROC_FS)
static struct proc_dir_entry *mtkdp_procfs;
#endif
static u8 dbg_index = DP_DEBUG_MAX;

static void mtk_dp_debug_pattern_process(const char *opt)
{
	u8 i = 0;
	u8 ret = 0;
	u8 ssc_enable = 0;
	u32 pattern_type = 0;
	u8 lane_count = 0;
	u32 link_rate = 0;
	u8 swing_level = 0;
	u8 pre_emphasis = 0;
	char *token, *key, *p_rest, *rest;

	rest = kstrdup(opt, GFP_KERNEL);
	if (!rest) {
		DPTXERR("Memory allocation failed for rest\n");
		return;
	}

	p_rest = rest;
	DPTXMSG("%s\n", rest);
	token = strsep(&rest, " ");
	if (!token || !rest) {
		DPTXERR("test pattern_type Invalid1\n");
		goto err;
	}

	key = strsep(&token, ":");
	if (!key || !token) {
		DPTXERR("test pattern_type Invalid2\n");
		goto err;
	}

	if (strncasecmp(key, "pattern_type", 12)) {
		DPTXERR("test pattern_type Invalid 3\n");
		goto err;
	}

	for (i = 0; i < DP_PATTERN_MAX; i++) {
		if (!strncasecmp(token, pattern_info[i].name, strlen(pattern_info[i].name))) {
			pattern_type = pattern_info[i].index;
			break;
		}
	}

	while ((token = strsep(&rest, " "))) {
		unsigned long value;
		char *key_tmp = strsep(&token, ":");
		char *value_str = token;

		if (!key_tmp || !value_str) {
			pr_info("Invalid option format\n");
			goto err;
		}

		if (kstrtoul(value_str, 10, &value)) {
			pr_info("Invalid option format\n");
			goto err;
		}
		if (!strncasecmp(key_tmp, "ssc_enable", 10))
			ssc_enable = value;
		else if (!strncasecmp(key_tmp, "lane_count", 10))
			lane_count = value;
		else if (!strncasecmp(key_tmp, "link_rate", 9))
			link_rate = value;
		else if (!strncasecmp(key_tmp, "swing_level", 11))
			swing_level = value;
		else if (!strncasecmp(key_tmp, "pre_emphasis", 12))
			pre_emphasis = value;

		if (!rest)
			break;
	}

	ret = mtk_dp_set_pattern_config(ssc_enable, pattern_type, lane_count,
					link_rate, swing_level, pre_emphasis);
	if (ret)
		DPTXERR("Set pattern config fail, ret=%d\n", ret);

err:
	kfree(p_rest);
}

static void mtk_dp_process_dbg_opt(const char *opt)
{
	int i = 0;
	char *rest, *token, *key, *ptemp;

	pr_notice("[DP_DEBUG] DP_DEBUG debugfs %s\n", __func__);

	rest = kstrdup(opt, GFP_KERNEL);
	if (!rest) {
		DPTXERR("Memory allocation failed for rest\n");
		return;
	}

	ptemp = rest;
	token = strsep(&rest, " ");
	if (!token || !rest) {
		DPTXERR("opt Invalid: no token found\n");
		goto err;
	}

	if (!strncasecmp(token, "reg_write", 9)) {
		unsigned int reg, val;

		if (sscanf(rest, "%x %x", &reg, &val) != 2) {
			DPTXERR("Invalid reg_write format\n");
			goto err;
		}
		mtk_dp_debug_reg_write(reg, val);
	} else if (!strncasecmp(token, "reg_read", 8)) {
		unsigned long reg_addr;
		unsigned int data;

		if (kstrtoul(rest, 16, &reg_addr)) {
			DPTXERR("Invalid reg_read format\n");
			goto err;
		}

		data = mtk_dp_debug_reg_read(reg_addr);
		pr_info("[DP_DEBUG] reg_add:%lx value:%x\n", reg_addr, data);
	} else if (!strncasecmp(token, "aux_read", 8)) {
		u32 count;
		if (sscanf(rest, "%x", &count) != 1) {
			DPTXERR("Invalid aux_read count\n");
			goto err;
		}
		mtk_dp_aux_read_test(count);
	} else {
		key = strsep(&token, ":");
		if (key) {
			if (!strncasecmp(key, "test", 4)) {
				for (i = 0; i < DP_DEBUG_MAX; i++) {
					if (!strncasecmp(token, dp_info[i].name,
							 strlen(dp_info[i].name))) {
						dbg_index = dp_info[i].index;
						break;
					}
				}

				switch (dbg_index) {
				case DP_DEBUG_HDCP:
					break;
				case DP_DEBUG_PHY:
					break;
				case DP_DEBUG_PATTERN:
					mtk_dp_debug_pattern_process(rest);
					break;
				default:
					DPTXERR("Invalid debug index %d\n", dbg_index);
					break;
				}
			}
		} else {
			DPTXERR(" opt Invalid: key doesn't match 'keywords'\n");
			goto err;
		}
	}

	kfree(ptemp);
	return;

err:
	kfree(ptemp);
}

static int mtk_dp_debug_open(struct inode *inode, struct file *file)
{
	file->private_data = inode->i_private;

	return 0;
}

static ssize_t mtk_dp_debug_read(struct file *file, char __user *ubuf,
				 size_t count, loff_t *ppos)
{
	int ret = 0;
	char *buffer;

	buffer = kmalloc(PAGE_SIZE / 8, GFP_KERNEL);
	if (!buffer)
		return -ENOMEM;

	kfree(buffer);
	return ret;
}

static ssize_t mtk_dp_debug_write(struct file *file, const char __user *ubuf,
				  size_t count, loff_t *ppos)
{
	size_t ret;
	char cmd_buffer[MAX_DEBUGFS_SIZE];
	char *cmd = cmd_buffer;

	ret = count;
	if (count > MAX_DEBUGFS_SIZE)
		count = MAX_DEBUGFS_SIZE;

	if (copy_from_user(cmd_buffer, ubuf, count) != 0ULL)
		return -EFAULT;

	cmd_buffer[count] = '\0';

	DPTXMSG("mtkdp_dbg cmd is  %s\n", cmd_buffer);
	mtk_dp_process_dbg_opt(cmd);

	return count;
}

static const struct file_operations dp_debug_fops = {
	.read = mtk_dp_debug_read,
	.write = mtk_dp_debug_write,
	.open = mtk_dp_debug_open,
};

static const struct proc_ops dp_debug_proc_fops = {
	.proc_read = mtk_dp_debug_read,
	.proc_write = mtk_dp_debug_write,
	.proc_open = mtk_dp_debug_open,
};

int  mtk_dp_debugfs_init(void)
{
	pr_notice("[DP_DEBUG] DP_DEBUG debugfs %s\n", __func__);

	dp_base = ioremap(DP_PHY_ADDRESS, DP_PHY_SIZE);
	if (!dp_base) {
		pr_info("[DP_DEBUG] Failed to ioremap memory DP\n");
		return -EIO;
	}

	dp_mac_base = ioremap(DP_MAC_ADDRESS, DP_MAC_SIZE);
	if (!dp_mac_base) {
		pr_info("[DP_DEBUG] Failed to ioremap memory DP MAC\n");
		return -EIO;
	}

	dp_intf0_base = ioremap(VDO0_DP_INTF0_BASE, VDO0_DP_INTF0_SIZE);
	if (!dp_intf0_base) {
		pr_info("[DP_DEBUG] Failed to ioremap memory DP_INTF\n");
		return -EIO;
	}

	dp_regmap = regmap_init_mmio(NULL, dp_base, &dp_phyd_regmap_config);
	if (IS_ERR(dp_regmap)) {
		iounmap(dp_base);
		return PTR_ERR(dp_regmap);
	}

	dp_mac_regmap = regmap_init_mmio(NULL, dp_mac_base, &dp_phyd_regmap_config);
	if (IS_ERR(dp_mac_regmap)) {
		iounmap(dp_mac_base);
		return PTR_ERR(dp_mac_regmap);
	}

	dp_intf0_regmap = regmap_init_mmio(NULL, dp_intf0_base, &dp_phyd_regmap_config);
	if (IS_ERR(dp_intf0_regmap)) {
		iounmap(dp_intf0_base);
		return PTR_ERR(dp_intf0_regmap);
	}

#if IS_ENABLED(CONFIG_DEBUG_FS)
	mtkdp_dbgfs = debugfs_create_file("mtk_dpdbg", 0640,
					  NULL, NULL, &dp_debug_fops);
	if (!mtkdp_dbgfs)
		return -ENOMEM;
#endif
#if IS_ENABLED(CONFIG_PROC_FS)
	mtkdp_procfs = proc_create("mtk_dpdbg", 0640, NULL,
				   &dp_debug_proc_fops);
	if (!mtkdp_procfs)
		return -ENOMEM;
#endif

	return 0;
}

void  mtk_dp_debugfs_deinit(void)
{
#if IS_ENABLED(CONFIG_DEBUG_FS)
	debugfs_remove(mtkdp_dbgfs);
	mtkdp_dbgfs = NULL;
#endif
#if IS_ENABLED(CONFIG_PROC_FS)
	if (mtkdp_procfs) {
		proc_remove(mtkdp_procfs);
		mtkdp_procfs = NULL;
	}
#endif

	regmap_exit(dp_regmap);
	iounmap(dp_base);
	regmap_exit(dp_mac_regmap);
	iounmap(dp_mac_base);
	regmap_exit(dp_intf0_regmap);
	iounmap(dp_intf0_base);
}

