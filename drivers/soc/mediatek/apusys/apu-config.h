/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#ifndef APU_CONFIG_H
#define APU_CONFIG_H

struct apu_ipi_config {
	u64 in_buf_da;
	u64 out_buf_da;
} __attribute__((__packed__));

struct vpu_init_info {
	u32 vpu_num;
	u32 cfg_addr;
	u32 cfg_size;
	u32 algo_info_ptr[3 * 2];
	u32 rst_vec[3];
	u32 dmem_addr[3];
	u32 imem_addr[3];
	u32 iram_addr[3];
	u32 cmd_addr[3];
	u32 log_addr[3];
	u32 log_size[3];
} __attribute__((__packed__));

struct apusys_chip_data {
	u32 s_code;
	u32 b_code;
	u32 r_code;
	u32 a_code;
} __attribute__((__packed__));

struct logger_init_info {
	u32 iova;
} __attribute__((__packed__));

struct reviser_init_info {
	u32 boundary;
	u32 dram[32];
} __attribute__ ((__packed__));

enum user_config {
	APU_IPI_CONFIG = 0x0,
	VPU_INIT_INFO,
	APUSYS_CHIP_DATA,
	LOGGER_INIT_INFO,
	REVISER_INIT_INFO,
	USER_CONFIG_MAX
};

struct config_v1_entry_table {
	u32 user_entry[USER_CONFIG_MAX];
} __attribute__((__packed__));

struct config_v1 {
	/* header begin */
	u32 header_magic;
	u32 header_rev;
	u32 entry_offset;
	u32 config_size;
	/* header end */
	/* do not add new member before this line */

	/* system related config begin */
	u32 ramdump_offset;
	u32 ramdump_type;
	u64 time_offset;
	/* system related config end */

	/* entry table */
	u8 entry_tbl[sizeof(struct config_v1_entry_table)];

	/* user data payload begin */
	u8 user0_data[sizeof(struct apu_ipi_config)];
	u8 user1_data[sizeof(struct vpu_init_info)];
	u8 user2_data[sizeof(struct apusys_chip_data)];
	u8 user3_data[sizeof(struct logger_init_info)];
	u8 user4_data[sizeof(struct reviser_init_info)];
	/* user data payload end */
} __attribute__((__packed__));

static inline void *get_apu_config_user_ptr(struct config_v1 *conf,
					    enum user_config user_id)
{
	struct config_v1_entry_table *entry_tbl;

	if (!conf)
		return NULL;

	if (user_id >= USER_CONFIG_MAX)
		return NULL;

	entry_tbl = (struct config_v1_entry_table *)
		((void *)conf + conf->entry_offset);

	return (void *)conf + entry_tbl->user_entry[user_id];
}
#endif /* APU_CONFIG_H */
