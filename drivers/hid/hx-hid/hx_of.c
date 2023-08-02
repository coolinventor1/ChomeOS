#include "hx_core.h"

#define UNUSED(x) (void)(x)
static const char default_fw_name[] = BOOT_UPGRADE_FWNAME;
#define STRLEN(x)	(sizeof(x)/sizeof(x[0]))

int himax_parse_dt(struct himax_ts_data *ts, struct himax_platform_data *pdata)
{
	static char pid_fw_name[STRLEN(default_fw_name) + 5 + 4 + 1] = {0};
	struct device_node *dt = ts->dev->of_node;
	uint32_t data = 0;

	UNUSED(default_fw_name);
	pdata->gpio_irq = of_get_named_gpio(dt, "himax,irq-gpio", 0);
	if (!gpio_is_valid(pdata->gpio_irq))
		I(" DT:gpio_irq value is not valid");

	pdata->gpio_reset = of_get_named_gpio(dt, "himax,rst-gpio", 0);
	if (!gpio_is_valid(pdata->gpio_reset))
		I(" DT:gpio_rst value is not valid");

	pdata->gpio_3v3_en = of_get_named_gpio(dt, "himax,3v3-gpio", 0);
	if (!gpio_is_valid(pdata->gpio_3v3_en))
		I(" DT:gpio_3v3_en value is not valid");

	I(" DT:gpio_irq=%d, gpio_rst=%d, gpio_3v3_en=%d",
			pdata->gpio_irq,
			pdata->gpio_reset,
			pdata->gpio_3v3_en);

	if (of_property_read_u32(dt, "himax,pid", &data)) {
		pdata->pid = 0;
		D(" DT:himax,pid not found");
	} else {
		g_fw_boot_upgrade_name = pid_fw_name;
		pdata->pid = data;
		snprintf(pid_fw_name, sizeof(pid_fw_name), "%s_%04X%s",
			BOOT_UPGRADE_FWNAME, pdata->pid, ".bin");
		I(" DT:himax,pid=%04X, fw_name=%s",
			pdata->pid, pid_fw_name);
	}

	if (of_property_read_u32(dt, "himax,fw_szie", &data)) {
		pdata->dt_fw_size = 0;
		D(" DT:himax,fw_szie not found");
	} else {
		pdata->dt_fw_size = data;
		I(" DT:himax,fw_szie=%d", pdata->dt_fw_size);
	}

#if defined(HX_TP_TRIGGER_LCM_RST)
	pdata->lcm_rst = of_get_named_gpio(dt, "himax,lcm-rst", 0);

	if (!gpio_is_valid(pdata->lcm_rst))
		I(" DT:tp-rst value is not valid");

	I(" DT:pdata->lcm_rst=%d",
		pdata->lcm_rst);
#endif

#if defined(HX_FIRMWARE_HEADER)
	mapping_panel_id_from_dt(dt);
#endif

	return 0;
}
