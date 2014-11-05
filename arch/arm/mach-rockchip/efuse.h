#ifndef _ARCH_ROCKCHIP_EFUSE_H_
#define _ARCH_ROCKCHIP_EFUSE_H_

/* Rockchip eFuse controller register */
#define EFUSE_A_SHIFT		(6)
#define EFUSE_A_MASK		(0x3FF)
#define EFUSE_PGENB		(1 << 3)
#define EFUSE_LOAD		(1 << 2)
#define EFUSE_STROBE		(1 << 1)
#define EFUSE_CSB		(1 << 0)

#define REG_EFUSE_CTRL		(0x0000)
#define REG_EFUSE_DOUT		(0x0004)

#define EFUSE_BUF_SIZE	(32)
#define EFUSE_BUF_CHIP_VERSION	(6)
#define CHIP_VERSION_MASK	(3)
#define EFUSE_BUF_LKG_CPU	(23)
#define EFUSE_BUF_LKG_GPU	(24)
#define EFUSE_BUF_LKG_LOG	(25)

struct platform_device;

int rockchip_efuse_get_leakage(struct platform_device *efuse,
			       unsigned int channel, unsigned int *value);
int rockchip_efuse_get_chip_version(struct platform_device *efuse,
				    unsigned int *version);

#endif /* _ARCH_ROCKCHIP_EFUSE_H_ */
