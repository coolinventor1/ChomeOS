ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_cpas/include
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_core
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_req_mgr
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_sensor_module/cam_res_mgr
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_sensor_module/cam_cci
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_sensor_module/cam_sensor_io
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_sensor_module/cam_sensor_utils
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_smmu/
ccflags-y += -I$(srctree)/drivers/media/platform/camx-gen3/cam_utils

ifneq (,$(filter $(CONFIG_QTI_ACTUATOR_GEN3),y m))
	obj-$(CONFIG_QTI_SENSORS_GEN3) += \
		cam_actuator_dev.o \
		cam_actuator_core.o \
		cam_actuator_soc.o
endif
