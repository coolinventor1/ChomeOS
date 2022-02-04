ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_utils/
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_req_mgr/
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_smmu/
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_core/

obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_debug_util.o
obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_common_util.o
obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_io_util.o
obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_soc_util.o
obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_packet_util.o
obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_trace.o

ifneq (,$(filter $(CONFIG_QCOM_CX_IPEAK),y m))
	obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_cx_ipeak.o
endif

ifneq (,$(filter $(CONFIG_QCOM_BUS_SCALING),y m))
	obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_soc_bus.o
endif

ifneq (,$(filter $(CONFIG_INTERCONNECT_QCOM),y m))
	obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_soc_icc.o
endif
