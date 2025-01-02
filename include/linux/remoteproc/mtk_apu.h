/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2024 MediaTek Inc.
 */

#ifndef __MEDIATEK_APU_H__
#define __MEDIATEK_APU_H__

struct apusys_secure_info_t {
	u32 total_sz;
	u32 up_code_buf_ofs;
	u32 up_code_buf_sz;

	u32 up_fw_ofs;
	u32 up_fw_sz;
	u32 up_xfile_ofs;
	u32 up_xfile_sz;
	u32 mdla_fw_boot_ofs;
	u32 mdla_fw_boot_sz;
	u32 mdla_fw_main_ofs;
	u32 mdla_fw_main_sz;
	u32 mdla_xfile_ofs;
	u32 mdla_xfile_sz;
	u32 mvpu_fw_ofs;
	u32 mvpu_fw_sz;
	u32 mvpu_xfile_ofs;
	u32 mvpu_xfile_sz;
	u32 mvpu_sec_fw_ofs;
	u32 mvpu_sec_fw_sz;
	u32 mvpu_sec_xfile_ofs;
	u32 mvpu_sec_xfile_sz;

	u32 up_coredump_ofs;
	u32 up_coredump_sz;
	u32 mdla_coredump_ofs;
	u32 mdla_coredump_sz;
	u32 mvpu_coredump_ofs;
	u32 mvpu_coredump_sz;
	u32 mvpu_sec_coredump_ofs;
	u32 mvpu_sec_coredump_sz;

	u32 ce_bin_ofs;
	u32 ce_bin_sz;
};

#endif /* __MEDIATEK_APU_H__ */
