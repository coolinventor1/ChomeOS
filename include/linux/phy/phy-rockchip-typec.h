#ifndef PHY_ROCKCHIP_TYPEC_H_
#define PHY_ROCKCHIP_TYPEC_H_

#define PIN_MAP_A	BIT(0)
#define PIN_MAP_B	BIT(1)
#define PIN_MAP_C	BIT(2)
#define PIN_MAP_D	BIT(3)
#define PIN_MAP_E	BIT(4)
#define PIN_MAP_F	BIT(5)

#define SET_PIN_MAP(x)	(((x) & 0xff) << 24)
#define SET_FLIP(x)	(((x) & 0xff) << 16)
#define SET_DFP(x)	(((x) & 0xff) << 8)
#define SET_PLUGGED(x)	((x) & 0xff)
#define GET_PIN_MAP(x)	(((x) >> 24) & 0xff)
#define GET_FLIP(x)	(((x) >> 16) & 0xff)
#define GET_DFP(x)	(((x) >> 8) & 0xff)
#define GET_PLUGGED(x)	((x) & 0xff)

#endif
