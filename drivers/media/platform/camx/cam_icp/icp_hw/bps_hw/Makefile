ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_utils
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_req_mgr
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_core
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_icp
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_icp/icp_hw/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_icp/icp_hw/icp_hw_mgr/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_icp/icp_hw/bps_hw
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_icp/fw_inc
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cpas/include

camx_bps-objs := bps_dev.o bps_core.o bps_soc.o
obj-$(CONFIG_CAMX_ICP) += camx_bps.o
