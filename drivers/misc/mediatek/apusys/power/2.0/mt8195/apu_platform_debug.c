// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2019 MediaTek Inc.
 */

#include <linux/types.h>
#include <linux/seq_file.h>
#include <linux/platform_device.h>

#include "apusys_power_ctl.h"
#include "hal_config_power.h"
#include "apu_log.h"
#include "apu_power_api.h"
#include "apusys_power.h"
#include "apusys_power_reg.h"
#include "apu_platform_debug.h"
#ifdef APUPWR_TAG_TP
#include "apu_power_tag.h"
#endif

void apu_power_dump_opp_table(struct seq_file *s)
{
	int opp_num;
	int buck_domain;

	seq_printf(s,
		"|opp| vpu0| vpu1|mdla0|mdla1| conn|iommu|\n");
	seq_printf(s,
		"|---------------------------------------|\n");
	for (opp_num = 0 ; opp_num < APUSYS_MAX_NUM_OPPS ; opp_num++) {
		seq_printf(s, "| %d |", opp_num);
		for (buck_domain = 0 ; buck_domain < APUSYS_BUCK_DOMAIN_NUM;
			buck_domain++) {
			seq_printf(s, " %d |",
			apusys_opps.opps[opp_num][buck_domain].freq / 1000);
		}
		seq_printf(s,
			"\n|---------------------------------------|\n");
	}
}

void _apu_power_dump_acc_status(struct seq_file *s,
				struct apu_power_info *info, int index)
{
	seq_printf(s,
		"| %3u | %3u | %3u | %3u | %3u | %3u | %3u | %3u | %3u | %3u | %3u | %3u |\n",
		index,
		(info->acc_status[index] & BIT(BIT_INVEN_OUT))        ? 1 : 0,
		(info->acc_status[index] & BIT(BIT_SEL_PARK_SRC_OUT)) ? 1 : 0,
		(info->acc_status[index] & BIT(BIT_SEL_APU))          ? 1 : 0,
		(info->acc_status[index] & BIT(BIT_SEL_APU_DIV2))     ? 1 : 0,
		(info->acc_status[index] & BIT(BIT_SEL_F26M))         ? 1 : 0,
		(info->acc_status[index] & BIT(BIT_SEL_PARK))         ? 1 : 0,
		(info->acc_status[index] & BIT(BIT_CGEN_OUT))         ? 1 : 0,
		(info->acc_status[index] & BIT(BIT_CGEN_APU))         ? 1 : 0,
		(info->acc_status[index] & BIT(BIT_CGEN_SOC))         ? 1 : 0,
		(info->acc_status[index] & BIT(BIT_CGEN_PARK))        ? 1 : 0,
		(info->acc_status[index] & BIT(BIT_CGEN_F26M))        ? 1 : 0);
}

int apu_power_dump_curr_status(struct seq_file *s, int oneline_str)
{
	struct apu_power_info info = {0};

	info.id = 0;
	info.type = 1;

	hal_config_power(PWR_CMD_GET_POWER_INFO, VPU0, &info);

	// for thermal request, we print vpu and mdla freq
	if (oneline_str) {
		seq_printf(s, "%03u,%03u,%03u,%03u\n",
			info.vpu0_freq,
			info.vpu1_freq,
			info.mdla0_freq,
			info.mdla1_freq);

		return 0;
	}

	seq_printf(s,
		"|curr|  vpu0 |  vpu1 | mdla0 | mdla1 |  conn | ipuif |\n");

	seq_printf(s,
		"|freq|  %03u  |  %03u  |  %03u  |  %03u  |  %03u  |  %03u  |\n",
		info.vpu0_freq, info.vpu1_freq,
		info.mdla0_freq, info.mdla1_freq,
		info.conn_freq, info.ipuif_freq);

	seq_printf(s,
		"| clk| npupll| npupll| apupll| apupll|apupll1|apupll2|\n(unit: MHz)\n\n");

	seq_printf(s,
		"apupll:%u(MHz), npupll:%u(MHz), apupll1:%u(MHz), apupll2:%u(MHz)\n\n",
		info.apupll_freq, info.npupll_freq,
		info.apupll1_freq, info.apupll2_freq);

	seq_printf(s,
		"| acc | INV | SEL | SEL | SEL | SEL | SEL | CGEN| CGEN| CGEN| CGEN| CGEN|\n"
		"|     | OUT | PARK| APU | APU | F26M| PARK| OUT | APU | SOC | PARK| F26M|\n"
		"|     |     | OUT |     | DIV2|     |     |     |     |     |     |     |\n"
		"|-----------------------------------------------------------------------|\n");
	_apu_power_dump_acc_status(s, &info, 0);
	_apu_power_dump_acc_status(s, &info, 1);
	_apu_power_dump_acc_status(s, &info, 2);
	_apu_power_dump_acc_status(s, &info, 4);
	_apu_power_dump_acc_status(s, &info, 5);
	_apu_power_dump_acc_status(s, &info, 7);

	seq_printf(s, "vvpu:%u(mV), vmdla:%u(mV), vsram:%u(mV)\n",
			info.vvpu, info.vmdla, info.vsram);

	seq_puts(s, "\n");
	seq_printf(s,
	"rpc_intf_rdy:0x%x, spm_wakeup:0x%x\nvcore_cg_con:0x%x, conn_cg_con:0x%x\nvpu0_cg_con:0x%x, vpu1_cg_con:0x%x, mdla0_cg_con:0x%x, mdla1_cg_con:0x%x\n",
		info.rpc_intf_rdy, info.spm_wakeup,
		info.vcore_cg_stat, info.conn_cg_stat,
		info.vpu0_cg_stat, info.vpu1_cg_stat,
		info.mdla0_cg_stat, info.mdla1_cg_stat);

	seq_puts(s, "\n");
	return 0;
}

int apusys_power_fail_show(struct seq_file *s, void *unused)
{
	char log_str[128];
	int ret;

	ret = snprintf(log_str, sizeof(log_str),
		"v[%u,%u,%u,%u]f[%u,%u,%u,%u,%u,%u]r[%x,%x,%x,%x,%x,%x,%x,%x]t[%lu.%06lu]",
		power_fail_record.pwr_info.vvpu,
		power_fail_record.pwr_info.vmdla,
		power_fail_record.pwr_info.vcore,
		power_fail_record.pwr_info.vsram,
		power_fail_record.pwr_info.conn_freq,
		power_fail_record.pwr_info.vpu0_freq,
		power_fail_record.pwr_info.vpu1_freq,
		power_fail_record.pwr_info.mdla0_freq,
		power_fail_record.pwr_info.mdla1_freq,
		power_fail_record.pwr_info.ipuif_freq,
		power_fail_record.pwr_info.spm_wakeup,
		power_fail_record.pwr_info.rpc_intf_rdy,
		power_fail_record.pwr_info.vcore_cg_stat,
		power_fail_record.pwr_info.conn_cg_stat,
		power_fail_record.pwr_info.vpu0_cg_stat,
		power_fail_record.pwr_info.vpu1_cg_stat,
		power_fail_record.pwr_info.mdla0_cg_stat,
		power_fail_record.pwr_info.mdla1_cg_stat,
		power_fail_record.time_sec, power_fail_record.time_nsec);

	if (ret < 0) {
		LOG_ERR("snprintf error\n");
		return 0;
	}

	seq_printf(s, "%s\n", log_str);

#ifdef APUPWR_TAG_TP
	seq_puts(s, "\n");
	seq_puts(s, "======== Tags ========\n");
	apupwr_tags_show(s);
#endif

	return 0;
}
