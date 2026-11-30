# SPDX-License-Identifier: GPL-2.0-only
# drm/tegra depends on host1x, so if both drivers are built-in care must be
# taken to initialize them in the correct order. Link order is the only way
# to ensure this currently.
<<<<<<< HEAD   (fece7c19ed9cf307756a65e6163527750e3e5062 CHROMIUM: gpu: mali: GPUCORE-45392 Reject queue bind with st)
obj-y			+= host1x/ drm/ vga/ arm/
||||||| BASE   (52a355b23cd2dd77b683ed1a1bbe2b7408bd9c74 Linux 6.12.100)
obj-y			+= host1x/ drm/ vga/
=======
# Similarly, buddy must come first since it is used by other drivers.
obj-$(CONFIG_GPU_BUDDY)	+= buddy.o
obj-y			+= host1x/ drm/ vga/ tests/
>>>>>>> BRANCH (833291ee77846538926c990bcb468f6f54e9af50 Linux 6.12.101)
obj-$(CONFIG_IMX_IPUV3_CORE)	+= ipu-v3/
obj-$(CONFIG_TRACE_GPU_MEM)		+= trace/
