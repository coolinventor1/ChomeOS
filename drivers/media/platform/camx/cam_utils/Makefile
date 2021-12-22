ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_core/
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_req_mgr/
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_smmu/
ccflags-y += -I$(srctree)/drivers/media/platform/camx/cam_utils/

camx_utils-objs := cam_soc_util.o cam_io_util.o cam_packet_util.o cam_common_util.o cam_cx_ipeak.o
obj-$(CONFIG_CAMX_UTILS) += camx_utils.o

camx_trace-objs := cam_trace.o
obj-$(CONFIG_CAMX_TRACE) += camx_trace.o

camx_debug_util-objs := cam_debug_util.o
obj-$(CONFIG_CAMX_DEBUG_UTIL) += camx_debug_util.o
