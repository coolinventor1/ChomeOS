ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_core/
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_cpas/
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_cpas/include/
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_cpas/cpas_top/
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_req_mgr/
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_smmu/
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_utils/
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_sensor_module/cam_sensor_utils/
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_sensor_module/cam_csiphy/

obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_common_util.o cam_compat.o
obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_debug_util.o cam_io_util.o
obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_packet_util.o cam_soc_util.o cam_trace.o

ifneq (,$(filter $(CONFIG_QCOM_CX_IPEAK),y m))
	obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_cx_ipeak.o
endif

ifneq (,$(filter $(CONFIG_QCOM_BUS_SCALING),y m))
	obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_soc_bus.o
endif

ifneq (,$(filter $(CONFIG_INTERCONNECT_QCOM),y m))
	obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += cam_soc_icc.o
endif
