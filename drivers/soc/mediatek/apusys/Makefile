# SPDX-License-Identifier: GPL-2.0
obj-$(CONFIG_MTK_APU_PM) += mtk-apu-pm.o

obj-$(CONFIG_MTK_APU) += mtk_apu_pwr.o
mtk_apu_pwr-objs += apu-pwr.o
mtk_apu_pwr-objs += apu-pwr-ipi.o
mtk_apu_pwr-$(CONFIG_MTK_APU_DEBUG) += apu-pwr-dbg.o

obj-$(CONFIG_MTK_APU_DEBUG) += apu-excep.o
obj-$(CONFIG_MTK_APU_DEBUG) += apu-procfs.o

obj-$(CONFIG_MTK_APU) += mtk_apu_logger.o
mtk_apu_logger-objs += apu-sw-logger.o

obj-$(CONFIG_MTK_APU) += mtk_apu_mdw.o
mtk_apu_mdw-objs += mdw-drv.o
mtk_apu_mdw-objs += mdw-ioctl.o
mtk_apu_mdw-objs += mdw-mem.o
mtk_apu_mdw-objs += mdw-cmd.o
mtk_apu_mdw-objs += mdw-rv.o
mtk_apu_mdw-objs += mdw-rv-cmd.o
mtk_apu_mdw-objs += mdw-rv-dev.o
mtk_apu_mdw-$(CONFIG_DEBUG_FS) += mdw-sysfs.o

obj-$(CONFIG_MTK_APU_VPU) += vpu.o
vpu-objs += vpu/5.0/vpu_debug.o
vpu-objs += vpu/5.0/vpu_main.o
vpu-objs += vpu/5.0/vpu_mem.o
vpu-objs += vpu/5.0/vpu_cfg.o
vpu-objs += vpu/5.0/vpu_algo.o
vpu-objs += vpu/5.0/vpu_hw.o
vpu-objs += vpu/5.0/vpu_loadimage.o
