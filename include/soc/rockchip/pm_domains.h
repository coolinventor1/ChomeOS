/* SPDX-License-Identifier: GPL-2.0 */

#ifndef __SOC_ROCKCHIP_PM_DOMAINS_H__
#define __SOC_ROCKCHIP_PM_DOMAINS_H__

struct rockchip_pmu;

#ifdef CONFIG_ROCKCHIP_PM_DOMAINS

struct rockchip_pmu *rockchip_pmu_get(void);
int rockchip_pmu_block(struct rockchip_pmu *pmu);
void rockchip_pmu_unblock(struct rockchip_pmu *pmu);

#else /* CONFIG_ROCKCHIP_PM_DOMAINS */

static inline struct rockchip_pmu *rockchip_pmu_get(void)
{
	return NULL;
}

static inline int rockchip_pmu_block(struct rockchip_pmu *pmu)
{
	return 0;
}

static inline void rockchip_pmu_unblock(struct rockchip_pmu *pmu) { }

#endif /* CONFIG_ROCKCHIP_PM_DOMAINS */

#endif /* __SOC_ROCKCHIP_PM_DOMAINS_H__ */
