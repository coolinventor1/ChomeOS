ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_smmu
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_utils
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_core
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cpas/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_req_mgr

camx_cdm-objs := cam_cdm_soc.o cam_cdm_util.o cam_cdm_intf.o \
		 cam_cdm_core_common.o cam_cdm_virtual_core.o \
		 cam_cdm_hw_core.o

obj-$(CONFIG_CAMX_CDM) += camx_cdm.o

camx_cdm_hw_core_driver-objs := cam_cdm_hw_core_driver.o
obj-$(CONFIG_CAMX_CDM) += camx_cdm_hw_core_driver.o
