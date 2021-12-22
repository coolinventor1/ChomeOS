ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_utils
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_req_mgr
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_core
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cpas
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cpas/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cpas/cpas_top
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_cpas/camss_top

camx_cpas-objs := cam_cpas_soc.o cam_cpas_intf.o cam_cpas_hw.o
camx_cpas-objs += cpas_top/cam_cpastop_hw.o
camx_cpas-objs += camss_top/cam_camsstop_hw.o
obj-$(CONFIG_CAMX_CPAS) += camx_cpas.o
