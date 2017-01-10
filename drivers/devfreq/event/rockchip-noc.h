#ifndef __SOC_ROCKCHIP_NOC_H
#define __SOC_ROCKCHIP_NOC_H

#include <linux/bitops.h>

#define GENBITSMASK(mask)		GENMASK(mask, 0)
#define GETBITS(var, mask)		((var) & GENBITSMASK(mask))
#define GETBITSTR(val, from, to)	((GETBITS(val, ((from) - (to)))) << (to))

#define CHECKSUM_VAL		(0x0d8670)
#define CHECKSUM_MASK		GENMASK(31, 8)
#define TYPEID_MASK		GENMASK(7, 0)
#define REVERSIONID_MASK	GENMASK(31, 0)

/* Internal packet event */
enum {
	OFF = 0,
	CYCLES,
	IDLE,
	XFER,
	BUSY,
	WAIT,
	PKT,
	BYTE = 0x8,
	PRESS0,
	PRESS1,
	PRESS2,
	CHAIN = 0x10,
	MASK = 0xff
};

#define COUNTERS_x_VAL_MASK	GENMASK(15, 0)
#define INT_EVENT(val)		GETBITSTR(val, 4, 0)
#define START_EN		BIT(3)
#define GLOBAL_EN		BIT(0)
#define START_GO		BIT(0)

/* RK3399 Probe registers */
#define PROBE_ID_COREID		0x0000
#define PROBE_ID_REVERSIONID	0x0004
#define PROBE_MAINCTL		0x0008
#define PROBE_CFGCTL		0x000c
#define PROBE_STATPERIOD	0x0024
#define PROBE_STATGO		0x0028
#define PROBE_COUNTERS_0_SRC	0x0138
#define PROBE_COUNTERS_0_VAL	0x013c
#define PROBE_COUNTERS_1_SRC	0x014c
#define PROBE_COUNTERS_1_VAL	0x0150
#define PROBE_COUNTERS_2_SRC	0x0160
#define PROBE_COUNTERS_2_VAL	0x0164
#define PROBE_COUNTERS_3_SRC	0x0174
#define PROBE_COUNTERS_3_VAL	0x0178

#define MAX_PROBE_MAX_NUM	7

struct rockchip_noc_info {
	struct device *dev;
	struct regmap *regmap;

	u32 num;
	u32 *regs;
	u32 bw[MAX_PROBE_MAX_NUM];

	struct devfreq_event_dev *edev;
	struct devfreq_event_desc *desc;

	struct timer_list timer;
	unsigned int polling_ms;
};

#endif /* __SOC_ROCKCHIP_NOC_H */
