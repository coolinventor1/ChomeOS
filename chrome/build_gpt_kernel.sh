#!/bin/sh
PATH=$PATH:chrome
mkimage -D "-I dts -O dtb -p 1024" -f chrome/its_script \
	chrome/kernel.tmp || exit
./chrome/scripts/build_kernel_image.sh --board=veyron \
	--enable_serial ttyS2 --noenable_rootfs_verification \
	--arch arm --keys_dir chrome/devkeys/ \
	--vmlinuz chrome/kernel.tmp \
	--to chrome/kernel.img

./chrome/scripts/build_kernel_image.sh \
    --board=veyron \
    --arch=arm \
    --to=chrome/kernel_recovery.img \
    --vmlinuz=chrome/kernel.tmp \
    --boot_args="noinitrd panic=60 cros_recovery " \
    --keep_work \
    --keys_dir=chrome/devkeys/ \
    --enable_serial ttyS2 --noenable_rootfs_verification \
    --public="recovery_key.vbpubk" \
    --private="recovery_kernel_data_key.vbprivk" \
    --keyblock="recovery_kernel.keyblock"

