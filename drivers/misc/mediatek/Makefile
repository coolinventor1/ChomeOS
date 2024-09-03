# SPDX-License-Identifier: GPL-2.0

obj-$(CONFIG_MTK_SLBC) += slbc/
obj-$(CONFIG_MTK_CM_MGR) += cm_mgr/
obj-$(CONFIG_MTK_VMM_NOTIFIER) += vmm/

obj-$(CONFIG_MTK_MMDVFS) += mmdvfs/
obj-$(CONFIG_MTK_MMDEBUG) += mmdebug/

export MTK_PLATFORM := $(subst ",,$(CONFIG_MTK_PLATFORM)")
obj-$(CONFIG_MTK_TINYSYS_SCMI) += tinysys_scmi/

export MTK_PLATFORM := $(subst ",,$(CONFIG_MTK_PLATFORM)")
obj-$(CONFIG_MTK_TINYSYS_SSPM_SUPPORT) += sspm/
