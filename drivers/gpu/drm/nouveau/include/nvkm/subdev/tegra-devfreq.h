#ifndef __NOUVEAU_TEGRA_DEVFREQ_H__
#define __NOUVEAU_TEGRA_DEVFREQ_H__

struct nvkm_clk;
struct nvkm_pstate;

/* Devfreq events */
#define DEVFREQ_GOV_START			0x1
#define DEVFREQ_GOV_STOP			0x2
#define DEVFREQ_GOV_INTERVAL			0x3
#define DEVFREQ_GOV_SUSPEND			0x4
#define DEVFREQ_GOV_RESUME			0x5

struct tegra_devfreq {
	struct devfreq *devfreq;
	struct devfreq_dev_profile profile;
	unsigned long *freq_table;
};

/* Caution: devfreq->lock must be locked before calling update_devfreq */
extern int update_devfreq(struct devfreq *devfreq);

extern void devfreq_monitor_start(struct devfreq *devfreq);
extern void devfreq_monitor_stop(struct devfreq *devfreq);
extern void devfreq_monitor_suspend(struct devfreq *devfreq);
extern void devfreq_monitor_resume(struct devfreq *devfreq);
extern void devfreq_interval_update(struct devfreq *devfreq,
					unsigned int *delay);

extern int devfreq_add_governor(struct devfreq_governor *governor);
extern int devfreq_remove_governor(struct devfreq_governor *governor);


int tegra_devfreq_ctor(struct nvkm_clk *clk, struct nvkm_pstate *pstate,
		int num_pstates);
void tegra_devfreq_dtor(struct nvkm_clk *clk);

#endif /* __NOUVEAU_TEGRA_DEVFREQ_H__ */
