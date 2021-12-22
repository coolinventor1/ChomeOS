ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_utils
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_core
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cpas/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_isp/isp_hw_mgr/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_isp/isp_hw_mgr/hw_utils/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_isp/isp_hw_mgr/hw_utils/irq_controller
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_isp/isp_hw_mgr/isp_hw/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_smmu/
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_req_mgr/

camx_csid_ppi170-objs := cam_csid_ppi170.o
obj-$(CONFIG_CAMX_ISP) += camx_csid_ppi170.o

camx_ife_csid_lite17x-objs := cam_ife_csid17x.o
obj-$(CONFIG_CAMX_ISP) += camx_ife_csid17x.o

camx_ife_csid17x-objs := cam_ife_csid_lite17x.o
obj-$(CONFIG_CAMX_ISP) += camx_ife_csid_lite17x.o
