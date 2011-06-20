#include <linux/mm.h>
#include <linux/io.h>

#include <mach/hardware.h>
#include <mach/iomap.h>

#include <linux/bootstage.h>

unsigned long timer_get_us(void)
{

	struct timerus {
		unsigned int cntr_1us;
	} *timer_base;

	timer_base = (struct timerus *) IO_ADDRESS(TEGRA_TMRUS_BASE);
	return readl(&timer_base->cntr_1us);
}
