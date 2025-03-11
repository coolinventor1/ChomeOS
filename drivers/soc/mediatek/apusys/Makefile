# SPDX-License-Identifier: GPL-2.0

obj-$(CONFIG_MTK_APUSYS_SUPPORT) += mtk_apu_mem.o
obj-$(CONFIG_MTK_APUSYS_SUPPORT) += power/

APUSYS_PATH="$(srctree)/$(DEVICE_MODULES_REL_DIR)/drivers/soc/mediatek/apusys"

# apummu
ccflags-y += -I$(srctree)/$(src)/
mtk_apu_mem-objs += apu_mem/apu_mem_export.o
mtk_apu_mem-objs += apu_mem/apummu/common/apummu_boot.o
mtk_apu_mem-objs += apu_mem/apummu/common/apummu_drv.o
mtk_apu_mem-objs += apu_mem/apummu/common/apummu_dbg.o
mtk_apu_mem-objs += apu_mem/apummu/common/apummu_export.o
mtk_apu_mem-objs += apu_mem/apummu/common/apummu_import.o
mtk_apu_mem-objs += apu_mem/apummu/common/apummu_mem.o
mtk_apu_mem-objs += apu_mem/apummu/common/apummu_remote.o
mtk_apu_mem-objs += apu_mem/apummu/common/apummu_remote_cmd.o
mtk_apu_mem-objs += apu_mem/apummu/common/apummu_mgt.o
mtk_apu_mem-objs += apu_mem/apummu/platform/apummu_device.o
mtk_apu_mem-objs += apu_mem/apummu/platform/apummu_plat.o

