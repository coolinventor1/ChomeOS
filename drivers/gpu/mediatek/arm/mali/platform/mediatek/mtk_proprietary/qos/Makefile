ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/sspm
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/tinysys_scmi
ccflags-y += -DMTK_SCMI
ccflags-y += -I$(src)

obj-$(CONFIG_MALI_MTK_MTK_QOS_FRAMEWORK) += mtk_qos.o
mtk_qos-objs := mtk_qos_common.o  mtk_qos_bound.o  mtk_qos_sysfs.o mtk_qos_share.o qos-mt8196.o
mtk_qos-objs += mtk_qos_scmi.o
