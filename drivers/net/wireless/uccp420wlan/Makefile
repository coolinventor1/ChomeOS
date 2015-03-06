# TODO: Should we get rid of these options?
ccflags-y += -DCONFIG_HAL_HOSTPORT
ccflags-y += -DFWLDR_SUPPORT
ccflags-y += -DCONFIG_VHT_SUPPORT

uccp420wlan-y += 80211_if.o
uccp420wlan-y += core.o
uccp420wlan-y += umac_if.o
uccp420wlan-y += tx.o
uccp420wlan-y += hal_hostport.o
uccp420wlan-y += fwldr.o

obj-$(CONFIG_UCCP420WLAN) += uccp420wlan.o
