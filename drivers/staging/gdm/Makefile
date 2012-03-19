GDM_CFLAGS-y :=

GDM_CFLAGS-$(CONFIG_GDM_QOS) += -DCONFIG_GDM_QOS
GDM_CFLAGS-$(CONFIG_GDM_USB_PM) += -DCONFIG_GDM_USB_PM
GDM_CFLAGS-$(CONFIG_GDM_K_MODE) += -DCONFIG_K_MODE
GDM_CFLAGS-$(CONFIG_GDM_WIMAX2) += -DCONFIG_WIMAX2

EXTRA_CFLAGS := $(GDM_CFLAGS-$(CONFIG_GCT_GDM))

obj-$(CONFIG_GCT_GDM) += gdmwm.o

gdmwm-objs := gdm_wimax.o netlink_k.o

ifeq ("$(CONFIG_GDM_HIF)", "sdio")
gdmwm-objs += gdm_sdio.o sdio_boot.o
else
gdmwm-objs += gdm_usb.o usb_boot.o
endif

ifeq ("$(CONFIG_GDM_QOS)", "y")
gdmwm-objs += gdm_qos.o
endif
