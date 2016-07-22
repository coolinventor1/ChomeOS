zram-y	:=	zcomp_lzo.o zcomp.o zram_drv.o

zram-$(CONFIG_ZRAM_LZ4_COMPRESS) += zcomp_lz4.o

obj-$(CONFIG_ZRAM)	+=	zram.o
obj-$(CONFIG_HWZRAM_IMPL)      +=  hwzram_impl_probe.o hwzram_impl.o
obj-$(CONFIG_HWZRAM_IMPL_TEST) += hwzram_impl_test.o zram_test.o zram_test_kernel_api.o
obj-$(CONFIG_HWZRAM_DRV)       += hwzram_drv.o

# Vendors for ZRAM accelerator
+obj-$(CONFIG_HWZRAM_IMPL)      += vendor/
