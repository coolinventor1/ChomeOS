# common KOs
obj-$(CONFIG_MTK_LOW_POWER_MODULE) += v2/

ifeq ($(CONFIG_MTK_LPM_MT8196),y)
ifneq ($(wildcard $(srctree)/$(src)/mt8196),)
obj-$(CONFIG_MTK_LPM_MT8196) += mt8196/
endif
endif
