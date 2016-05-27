#ifndef PHY_ROCKCHIP_TYPEC_H_
#define PHY_ROCKCHIP_TYPEC_H_
#include <linux/notifier.h>

struct tcphy_grf_reg {
	u32 usb3phy_con0;
	u32 usb3phy_con0_shift;
	u32 usb3phy_con0_mask;
	u32 usb3phy_con1;
	u32 usb3phy_con1_shift;
	u32 usb3phy_con1_mask;
	u32 usb3phy_con2;
	u32 usb3phy_con2_shift;
	u32 usb3phy_con2_mask;
	u32 usb3phy_status0;
	u32 usb3phy_status0_shift;
	u32 usb3phy_status0_mask;
	u32 usb3phy_status1;
	u32 usb3phy_status1_shift;
	u32 usb3phy_status1_mask;
};

enum phy_num {
	TYPEC_PHY0,
	TYPEC_PHY1,
};

#define	PIN_MAP_A	BIT(0)
#define	PIN_MAP_B	BIT(1)
#define	PIN_MAP_C	BIT(2)
#define	PIN_MAP_D	BIT(3)
#define	PIN_MAP_E	BIT(4)
#define	PIN_MAP_F	BIT(5)

#define SET_PIN_MAP(x)	(((x) & 0xff) << 24)
#define SET_DP(x)	(((x) & 0xff) << 16)
#define SET_DFP(x)	(((x) & 0xff) << 8)
#define SET_FLIP(x)	((x) & 0xff)
#define GET_PIN_MAP(x)	(((x) >> 24) & 0xff)
#define GET_DP(x)	(((x) >> 16) & 0xff)
#define GET_DFP(x)	(((x) >> 8) & 0xff)
#define GET_FLIP(x)	((x) & 0xff)

struct rockchip_typec_phy {
	struct device *dev;
	void __iomem *base;
	struct phy	*phy;
	struct regmap *grf_regs;
	struct tcphy_grf_reg exregs;
	struct clk	*clk_core;
	struct clk	*clk_ref;
	struct reset_control *phy_rst;
	struct reset_control *pipe_rst;
	struct reset_control *uphy_rst;

	/* to receive notifier from PD */
	struct atomic_notifier_head     notifier;
	struct notifier_block	event_nb;
	struct delayed_work	event_wq;

	bool flip;
	unsigned int mode;
	enum phy_num num;
	int map;
};

int tcphy_register_notifier(struct phy *_phy, struct notifier_block *nb);
void tcphy_unregister_notifier(struct phy *_phy, struct notifier_block *nb);
struct rockchip_typec_phy *get_tcphy(void);
void tcphy_notifier_call_chain(struct rockchip_typec_phy *x,
			       unsigned long val, void *v);
#endif
