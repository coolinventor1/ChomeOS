ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_req_mgr
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_utils
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_sync
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cdm/
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_core
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_smmu
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_jpeg/jpeg_hw/
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_jpeg/jpeg_hw/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_jpeg/jpeg_hw/jpeg_enc_hw
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cpas/include/

obj-$(CONFIG_CAMX_JPEG) += jpeg_hw/

camx_jpeg-objs := cam_jpeg_dev.o cam_jpeg_context.o
camx_jpeg-objs += jpeg_hw/cam_jpeg_hw_mgr.o
obj-$(CONFIG_CAMX_JPEG) += camx_jpeg.o
