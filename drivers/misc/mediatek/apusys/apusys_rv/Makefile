# SPDX-License-Identifier: GPL-2.0

ccflags-y += -I$(srctree)/drivers/misc/mediatek/apusys/ipi
ccflags-y += -I$(srctree)/drivers/misc/mediatek/apusys/sw_logger
ccflags-y += -I$(srctree)/drivers/iommu/
ccflags-y += -I$(srctree)/drivers/misc/mediatek/apusys/include
ccflags-y += -I$(srctree)/drivers/misc/mediatek/apusys/midware/2.0/

obj-m := apu.o
apu-y := apu_rproc.o apu_procfs.o apu_mem.o apu_coredump.o apu_excep.o apu_config.o apu_ipi.o apu_mbox.o
apu-y += apu_timesync.o
apu-y += apu_deepidle.o
apu-y += mt8192_plat.o
apu-y += mt8195_plat.o
