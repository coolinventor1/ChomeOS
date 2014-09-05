dts-dirs += apm
dts-dirs += arm

dtb-$(CONFIG_ARCH_TEGRA) += tegra132-norrin.dtb
dtb-$(CONFIG_ARCH_TEGRA) += tegra132-ryu-p0.dtb
dtb-$(CONFIG_ARCH_TEGRA) += tegra132-ryu-p1.dtb

always		:= $(dtb-y)
subdir-y	:= $(dts-dirs)
clean-files	:= *.dtb
