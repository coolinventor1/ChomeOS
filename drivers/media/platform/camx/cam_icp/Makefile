ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_utils
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_req_mgr
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_core
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_sync
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_icp
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_icp/icp_hw/a5_hw/
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_icp/icp_hw/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_icp/icp_hw/icp_hw_mgr
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_icp/icp_hw/icp_hw_mgr/include/
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_icp/fw_inc
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cpas/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_smmu/

obj-$(CONFIG_CAMX_ICP) += icp_hw/

camx_icp-objs := cam_icp_subdev.o cam_icp_context.o hfi.o
camx_icp-objs += icp_hw/icp_hw_mgr/cam_icp_hw_mgr.o
obj-$(CONFIG_CAMX_ICP) += camx_icp.o
