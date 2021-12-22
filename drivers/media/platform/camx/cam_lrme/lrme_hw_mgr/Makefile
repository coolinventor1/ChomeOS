ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_utils
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_req_mgr
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_core
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_sync
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_smmu
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cdm
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_lrme
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_lrme/lrme_hw_mgr
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_lrme/lrme_hw_mgr/lrme_hw
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cpas/include

obj-$(CONFIG_CAMX_LRME) += lrme_hw/

camx_lrme_hw_mgr-objs := cam_lrme_hw_mgr.o
obj-$(CONFIG_CAMX_LRME) += camx_lrme_hw_mgr.o
