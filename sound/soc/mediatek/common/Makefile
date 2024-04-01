# SPDX-License-Identifier: GPL-2.0
# platform driver
snd-soc-mtk-common-objs := mtk-afe-platform-driver.o mtk-afe-fe-dai.o mtk-dsp-sof-common.o mtk-soundcard-driver.o mtk-sp-pcm-ops.o mtk-afe-debug.o mtk-afe-external.o mtk-mmap-ion.o
obj-$(CONFIG_SND_SOC_MEDIATEK) += snd-soc-mtk-common.o

snd-soc-mtk-common-$(CONFIG_SND_SOC_MTK_SRAM) += mtk-sram-manager.o

obj-$(CONFIG_SND_SOC_MTK_BTCVSD) += mtk-btcvsd.o

