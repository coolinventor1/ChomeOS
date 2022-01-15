# SPDX-License-Identifier: (GPL-2.0-only)
#
# Copyright (C) 2020-21 Intel Corporation.
#

iosm-y = \
	iosm_ipc_task_queue.o	\
	iosm_ipc_imem.o			\
	iosm_ipc_imem_ops.o		\
	iosm_ipc_mmio.o			\
	iosm_ipc_port.o			\
	iosm_ipc_wwan.o			\
	iosm_ipc_uevent.o		\
	iosm_ipc_pm.o			\
	iosm_ipc_pcie.o			\
	iosm_ipc_irq.o			\
	iosm_ipc_chnl_cfg.o		\
	iosm_ipc_protocol.o		\
	iosm_ipc_protocol_ops.o	\
	iosm_ipc_mux.o			\
<<<<<<< HEAD   (ac9f0f UPSTREAM: ath11k: add support for WCN6855 hw2.1)
	iosm_ipc_mux_codec.o
=======
	iosm_ipc_mux_codec.o		\
	iosm_ipc_devlink.o		\
	iosm_ipc_flash.o		\
	iosm_ipc_coredump.o

iosm-$(CONFIG_WWAN_DEBUGFS) += \
	iosm_ipc_debugfs.o		\
	iosm_ipc_trace.o
>>>>>>> BRANCH (feb7a4 Merge tag 'irq-msi-2022-01-13' of git://git.kernel.org/pub/s)

obj-$(CONFIG_IOSM) := iosm.o
