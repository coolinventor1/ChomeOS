LPM_MODULES_FOLDER=$(srctree)/drivers/lpm/modules/

MTK_LPM_DBG_VERSION = v2

ccflags-y += -I$(srctree)/drivers/lpm/inc/lpm_trace_event/
ccflags-y += -I$(srctree)/drivers/lpm/modules/include/
ccflags-y += -I$(srctree)/drivers/lpm/modules/debug/$(MTK_LPM_DBG_VERSION)/
ccflags-y += -I$(srctree)/drivers/lpm/modules/debug/$(MTK_LPM_DBG_VERSION)/cpc/
ccflags-y += -I$(LPM_MODULES_FOLDER)/debug/mt8196/
ccflags-y += -I$(LPM_MODULES_FOLDER)/include/mt8196/

BUILD_LPM_DBG_MODUDLE_NAME=mtk-lpm-dbg-mt8196
obj-$(CONFIG_MTK_LOW_POWER_MODULE) += ${BUILD_LPM_DBG_MODUDLE_NAME}.o

${BUILD_LPM_DBG_MODUDLE_NAME}-objs += lpm_logger.o
