# SPDX-License-Identifier: GPL-2.0
#

ccflags-y += -I$(srctree)/drivers/media/platform/mtk-isp/isp_70/mtk-hcp
ccflags-y += -I$(srctree)/drivers/media/platform/mtk-isp/isp_70/imgsys/platforms/isp_70

obj-y += platforms/isp_70/

mtk_imgsys_util-objs := \
mtk_imgsys-dev.o \
mtk_imgsys-sys.o

obj-y += mtk_imgsys_util.o
obj-y += mtk_imgsys-v4l2.o
obj-y += mtk_imgsys-cmdq.o
obj-y += mtk_imgsys-of.o
obj-y += mtk_imgsys-trace.o
