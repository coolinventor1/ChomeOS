export CPTCFG_MAC80211=m
export CPTCFG_MAC80211_LEDS=y
export CPTCFG_ATH10K=m
export CPTCFG_ATH10K_PCI=m
export CPTCFG_ATH10K_TRACING=y
export CPTCFG_ATH10K_DEBUGFS=y
export CPTCFG_ATH_COMMON=m
export CPTCFG_MAC80211_DEBUGFS=y
export CPTCFG_MAC80211_RC_MINSTREL=y
export CPTCFG_MAC80211_RC_MINSTREL_HT=y

# FIXME: debug and DFS

subdir-ccflags-y += -I$(src)/backports/backport-include/
subdir-ccflags-y += -I$(src)
subdir-ccflags-y += -include "backports/backport-include/linux/version.h"
subdir-ccflags-y += -include "backports/backport-include/backport/backport.h"
subdir-ccflags-y += -include "hdrs/ath-chrome.h"

obj-$(CONFIG_AR10K) += backports/
obj-$(CONFIG_AR10K) += ath/
obj-$(CONFIG_AR10K) += mac80211/
