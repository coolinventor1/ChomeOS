# SPDX-License-Identifier: GPL-2.0

obj-$(CONFIG_MTK_APU_PM) += mtk-apu-pm.o
obj-$(CONFIG_MTK_APU_PM) += power/

ccflags-y += -I$(srctree)/drivers/soc/mediatek/apusys/apusys_rv/

obj-$(CONFIG_MTK_APU) += apu.o
apu-objs += apu-core.o
apu-objs += sw-logger.o

apu-objs += apusys_rv/apu_rproc.o
apu-objs += apusys_rv/apu_procfs.o
apu-objs += apusys_rv/apu_mem.o
apu-objs += apusys_rv/apu_coredump.o
apu-objs += apusys_rv/apu_excep.o
apu-objs += apusys_rv/apu_config.o
apu-objs += apusys_rv/apu_ipi.o
apu-objs += apusys_rv/apu_mbox.o
apu-objs += apusys_rv/apu_timesync.o
apu-objs += apusys_rv/apu_deepidle.o
apu-objs += apusys_rv/mt8192_plat.o

ccflags-y += -I$(srctree)/drivers/soc/mediatek/apusys/power/
ccflags-y += -I$(srctree)/drivers/soc/mediatek/apusys/power/mt8192/
apu-objs += apu-pwr-remote.o
