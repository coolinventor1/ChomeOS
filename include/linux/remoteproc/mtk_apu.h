/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2025 MediaTek Inc.
 */

#ifndef MTK_APU_H
#define MTK_APU_H

#include <linux/platform_device.h>
#include <linux/spinlock.h>
#include <linux/mailbox_client.h>
#include <linux/regmap.h>

#include <linux/remoteproc/mtk_apu_config.h>
#include <linux/remoteproc/mtk_apu_ipi.h>

struct apusys_secure_info_t {
	unsigned int total_sz;
	unsigned int up_code_buf_ofs;
	unsigned int up_code_buf_sz;

	unsigned int up_fw_ofs;
	unsigned int up_fw_sz;
	unsigned int up_xfile_ofs;
	unsigned int up_xfile_sz;
	unsigned int mdla_fw_boot_ofs;
	unsigned int mdla_fw_boot_sz;
	unsigned int mdla_fw_main_ofs;
	unsigned int mdla_fw_main_sz;
	unsigned int mdla_xfile_ofs;
	unsigned int mdla_xfile_sz;
	unsigned int mvpu_fw_ofs;
	unsigned int mvpu_fw_sz;
	unsigned int mvpu_xfile_ofs;
	unsigned int mvpu_xfile_sz;
	unsigned int mvpu_sec_fw_ofs;
	unsigned int mvpu_sec_fw_sz;
	unsigned int mvpu_sec_xfile_ofs;
	unsigned int mvpu_sec_xfile_sz;

	unsigned int up_coredump_ofs;
	unsigned int up_coredump_sz;
	unsigned int mdla_coredump_ofs;
	unsigned int mdla_coredump_sz;
	unsigned int mvpu_coredump_ofs;
	unsigned int mvpu_coredump_sz;
	unsigned int mvpu_sec_coredump_ofs;
	unsigned int mvpu_sec_coredump_sz;

	unsigned int ce_bin_ofs;
	unsigned int ce_bin_sz;
};

int mtk_apu_config_setup(struct mtk_apu *apu);
void mtk_apu_config_remove(struct mtk_apu *apu);
int mtk_apu_ipi_init(struct platform_device *pdev, struct mtk_apu *apu);
void mtk_apu_ipi_remove(struct mtk_apu *apu);
int mtk_apu_ipi_register(struct mtk_apu *apu, u32 id, ipi_top_handler_t top_handler,
			 ipi_handler_t handler, void *priv);
void mtk_apu_ipi_unregister(struct mtk_apu *apu, u32 id);
int mtk_apu_ipi_send(struct mtk_apu *apu, u32 id, void *data, u32 len, u32 wait_ms);
int mtk_apu_timesync_init(struct mtk_apu *apu);
void mtk_apu_timesync_remove(struct mtk_apu *apu);
int mtk_apu_mem_init(struct mtk_apu *apu);

int mtk_apu_load(struct rproc *rproc, const struct firmware *fw);

#endif /* MTK_APU_H */
