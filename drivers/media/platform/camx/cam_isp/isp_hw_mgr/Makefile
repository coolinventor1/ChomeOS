ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_req_mgr
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_utils
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_core
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cdm
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_isp/isp_hw_mgr
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_isp/isp_hw_mgr/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_isp/isp_hw_mgr/hw_utils/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_isp/isp_hw_mgr/hw_utils/irq_controller
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_isp/isp_hw_mgr/isp_hw/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cpas/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cpas
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_sensor_module/cam_csiphy
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_sensor_module/cam_sensor_utils
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_req_mgr
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_smmu
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cpas/cpas_top

obj-$(CONFIG_SPECTRA_CAMERA) += hw_utils/ isp_hw/
obj-$(CONFIG_SPECTRA_CAMERA) += cam_isp_hw_mgr.o cam_ife_hw_mgr.o
obj-$(CONFIG_SPECTRA_CAMERA) += cam_ife_hw_mgr.o cam_isp_hw_mgr.o

ifneq (,$(filter $(CONFIG_SPECTRA_TFE),y m))
	obj-$(CONFIG_SPECTRA_CAMERA) += cam_tfe_hw_mgr.o
endif
