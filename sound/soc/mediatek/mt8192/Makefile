# SPDX-License-Identifier: GPL-2.0

# platform driver
snd-soc-mt8192-afe-objs := \
	mt8192-afe-pcm.o \
	mt8192-afe-clk.o \
	mt8192-afe-gpio.o \
	mt8192-dai-adda.o \
	mt8192-afe-control.o \
	mt8192-dai-i2s.o \
	mt8192-dai-hw-gain.o \
	mt8192-dai-src.o \
	mt8192-dai-pcm.o \
	mt8192-dai-tdm.o \
	mt8192-dai-hostless.o
	
#mt8192-misc-control.o

obj-$(CONFIG_SND_SOC_MT8192) += snd-soc-mt8192-afe.o

# machine driver
obj-$(CONFIG_SND_SOC_MT8192_MT6359_TS3A227E_RT1015) += mt8192-mt6359-ts3a227-rt1015.o

# MENU Governor Predict(low power)
ifeq ($(CONFIG_MTK_ACAO_SUPPORT),y)
ccflags-y += -I$(srctree)/drivers/misc/mediatek/base/power/mcdi/include/
endif

ifeq ($(CONFIG_MTK_AUDIODSP_SUPPORT),y)
ccflags-y += -I$(srctree)/drivers/misc/mediatek/adsp/$(MTK_PLATFORM)
endif

# spm
ccflags-y += -I$(srctree)/drivers/misc/mediatek/base/power/include
ccflags-y += -I$(srctree)/drivers/misc/mediatek/include/mt-plat/$(MTK_PLATFORM)/include
