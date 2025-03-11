# SPDX-License-Identifier: GPL-2.0

obj-$(CONFIG_DRM_ACCEL_MTK_APU) += mtk_apu_mdw.o

# midwaredrivers/accel/mtk_apu/
ccflags-y += -I$(srctree)/drivers/accel/mtk_apu/
ccflags-y += -I$(srctree)/drivers/accel/mtk_apu/rv/
ccflags-y += -I$(srctree)/drivers/accel/mtk_apu/ext/
ccflags-y += -I$(srctree)/drivers/accel/mtk_apu/cmd/

mtk_apu_mdw-objs += mdw_mem_drv.o
mtk_apu_mdw-objs += mdw_mem_rsc.o
mtk_apu_mdw-objs += mdw_drv.o
mtk_apu_mdw-objs += mdw_ctx.o
mtk_apu_mdw-objs += mdw_dev.o
mtk_apu_mdw-objs += mdw_ioctl.o
mtk_apu_mdw-objs += mdw_mem.o
mtk_apu_mdw-objs += mdw_mem_dma.o
mtk_apu_mdw-objs += mdw_mem_pool.o
mtk_apu_mdw-objs += mdw_cmd.o
mtk_apu_mdw-objs += cmd/mdw_cmd_v2.o
mtk_apu_mdw-objs += cmd/mdw_cmd_v3.o
mtk_apu_mdw-objs += cmd/mdw_cmd_v4.o
mtk_apu_mdw-objs += cmd/mdw_cmd_cmn.o
mtk_apu_mdw-objs += mdw_cmn.o
mtk_apu_mdw-objs += mdw_hs.o
mtk_apu_mdw-objs += mdw_sysfs.o
mtk_apu_mdw-objs += mdw_dbg.o
mtk_apu_mdw-objs += mdw_import.o
mtk_apu_mdw-objs += mdw_util.o
mtk_apu_mdw-objs += rv/mdw_rv.o
mtk_apu_mdw-objs += rv/mdw_rv_cmd_v2.o
mtk_apu_mdw-objs += rv/mdw_rv_cmd_v3.o
mtk_apu_mdw-objs += rv/mdw_rv_cmd_v4.o
mtk_apu_mdw-objs += rv/mdw_rv_dev.o
mtk_apu_mdw-objs += rv/mdw_rv_tag.o

