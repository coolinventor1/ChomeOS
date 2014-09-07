# Makefile for Tegra SoC camera driver

tegra_camera-objs += common.o

obj-$(CONFIG_VIDEO_TEGRA) += tegra_camera.o

obj-$(CONFIG_VIDEO_TEGRA_VI2) += vi2.o

ccflags-y += -I$(srctree)/drivers/video/tegra/host
