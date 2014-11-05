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

#endif /* _ARCH_ROCKCHIP_EFUSE_H_ */
