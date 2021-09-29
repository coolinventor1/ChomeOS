/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef APU_PWR_IPI
#define APU_PWR_IPI

/* request send from AP to uP */
enum request_id_AP {
	DVFS_STAT_UPDATE = 0,
	OPP_LIMIT_THERM,
	OPP_LIMIT_FIX_OPP,
	OPP_LIMIT_DVFS_DEBUG,
	CHANGE_LOG_LEVEL,
	STRESS_TEST,
};

/* request send from uP to AP */
enum request_id_uP {
	CHANGE_DEV_CLKSRC = 0,
	CHANGE_DEV_CLOCK,
	CHANGE_SYS_VCORE,
	SYNC_STAT_UP_POWER,
	SYNC_STAT_DEV_POWER,
	DUMP_POWER_INFO,
};

/*
 *
 * 1. cmd receiver should follow sender's cmd format.
 * 2. receiver reply to sender by power_ipi_cmd_reply.
 * 3. IPI cmd size can not larger than 256 bytes.
 *
 */
/* power cmd format (from AP to uP) */
struct power_cmd_AP {
	u32 req_id:4,
		reserved0:4,
		reserved1:4,
		reserved2:4,
		reserved3:4,
		reserved4:4,
		reserved5:4,
		need_handle_ack:4;
};

/* ipi cmd format (from AP to uP) */
struct power_ipi_cmd_AP {
	u32 cmd_sn;
	struct power_cmd_AP pwr_cmd;
	u32 data0;
	u32 data1;
};

/*power cmd format (from uP to AP) */
struct power_cmd_uP {
	u32 req_id:4,
		dev_id:4,
		target_opp:4,
		reserved0:4,
		reserved1:4,
		reserved2:4,
		reserved3:4,
		 need_handle_ack:4;
};

/* ipi cmd format (from uP to AP) */
struct power_ipi_cmd_uP {
	u32 cmd_sn;
	struct power_cmd_uP pwr_cmd;
	u32 data0;
	u32 data1;
};

/* reply to remote that we are completed */
struct power_ipi_cmd_reply {
	u32 cmd_sn;
	u32 data0;
	u32 data1;
	u32 reserved3[61];
};

void apu_power_set_ulog_level(struct apu_power *apupwr,
			      int level);
void apu_power_notify_uP_opp_limit(struct apu_power *apu_power,
				   enum request_id_AP req);
#endif
