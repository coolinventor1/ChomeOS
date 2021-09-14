# SPDX-License-Identifier: GPL-2.0-only

PDIR = mt8192

ccflags-y += -I$(srctree)/include/
ccflags-y += -I$(srctree)/drivers/soc/mediatek/apusys/
ccflags-y += -I$(srctree)/drivers/soc/mediatek/apusys/power/
ccflags-y += -I$(srctree)/drivers/soc/mediatek/apusys/power/$(PDIR)

obj-y := apusys_power.o
apusys_power-y += apusys_power_driver.o \
		apusys_power_table.o \
		$(PDIR)/apusys_platform_driver.o \
		$(PDIR)/apusys_dvfs_table.o \
		$(PDIR)/apu_power_table.o \
		$(PDIR)/apusys_power_clock.o \
		$(PDIR)/apusys_power_regulator.o \
		$(PDIR)/apusys_power_debug.o

