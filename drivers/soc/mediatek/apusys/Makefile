# SPDX-License-Identifier: GPL-2.0
obj-$(CONFIG_MTK_APU_PM) += mtk-apu-pm.o

obj-$(CONFIG_MTK_APU) += apu.o

obj-$(CONFIG_MTK_APU) += mtk_apu_pwr.o
mtk_apu_pwr-objs += apu-pwr.o
mtk_apu_pwr-objs += apu-pwr-ipi.o
mtk_apu_pwr-$(CONFIG_MTK_APU_DEBUG) += apu-pwr-dbg.o

apu-objs += apu-rproc.o
apu-objs += apu-ipi.o

obj-$(CONFIG_MTK_APU) += mtk_apu_logger.o
mtk_apu_logger-objs += apu-sw-logger.o

apu-objs += mdw-drv.o
apu-objs += mdw-ioctl.o
apu-objs += mdw-mem.o
apu-objs += mdw-cmd.o
apu-objs += mdw-rv.o
apu-objs += mdw-rv-cmd.o
apu-objs += mdw-rv-dev.o
apu-$(CONFIG_DEBUG_FS) += mdw-sysfs.o
