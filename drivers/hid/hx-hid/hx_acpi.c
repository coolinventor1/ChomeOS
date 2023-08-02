#include "hx_core.h"

// static const char default_fw_name[] = BOOT_UPGRADE_FWNAME;
// #define STRLEN(x)	(sizeof(x)/sizeof(x[0]))

int himax_parse_acpi(struct himax_ts_data *ts, struct himax_platform_data *pdata)
{
    struct device* dev = ts->dev;
	struct gpio_desc *desc;
    const uint32_t interrupt_pin_idx = 0;
    // const uint32_t reset_pin_idx = 1;
    // const uint32_t power3v3_pin_idx = 2;
    const char *interrupt_pin_dsd_name = "irq"; // to name "irq-gpios"
    const char *reset_pin_dsd_name = "reset"; // to name "reset-gpios"
    const char *power3v3_pin_dsd_name = "power"; // to name "power-gpios"

	D("Entered");
    desc = gpiod_get(dev, interrupt_pin_dsd_name, GPIOD_IN);
    if (IS_ERR(desc)) {
        E(" ACPI: gpiod_get(%s) failed : %ld", interrupt_pin_dsd_name,
            PTR_ERR(desc));
        I("Try to get by index");
        desc = gpiod_get_index(dev, NULL, interrupt_pin_idx, GPIOD_IN);
        if (IS_ERR(desc)) {
            E(" ACPI: gpiod_get_index(%d) failed : %ld", interrupt_pin_idx,
                PTR_ERR(desc));
            return -EINVAL;
        } else if (desc_to_gpio(desc) == 0) {
            E(" ACPI: gpio_irq value is not valid : %d", desc_to_gpio(desc));
            return -EINVAL;
        } else {
            pdata->gpio_irq = desc_to_gpio(desc);
        }
    } else if (desc_to_gpio(desc) == 0) {
        E(" ACPI: gpio_irq value is not valid : %d", desc_to_gpio(desc));
        return -EINVAL;
    } else {
        pdata->gpio_irq = desc_to_gpio(desc);
    }

	desc = gpiod_get(dev, reset_pin_dsd_name, GPIOD_OUT_LOW);
    if (IS_ERR(desc)) {
        E(" ACPI: gpiod_get(%s) failed : %ld", reset_pin_dsd_name,
            PTR_ERR(desc));
        return -EINVAL;
    } else if (desc_to_gpio(desc) == 0) {
        E(" ACPI: gpio-reset value is not valid : %d", desc_to_gpio(desc));
        return -EINVAL;
    } else {
        pdata->gpio_reset = desc_to_gpio(desc);
    }

    desc = gpiod_get(dev, power3v3_pin_dsd_name, GPIOD_OUT_HIGH);
    if (IS_ERR(desc)) {
        E(" ACPI: gpiod_get(%s) failed : %ld", power3v3_pin_dsd_name,
            PTR_ERR(desc));
        pdata->gpio_3v3_en = -1;
    } else if (desc_to_gpio(desc) == 0) {
        E(" ACPI: gpio_3v3_en value is not valid : %d", desc_to_gpio(desc));
        pdata->gpio_3v3_en = -1;
    } else {
        pdata->gpio_3v3_en = desc_to_gpio(desc);
    }
	
	I("[ACPI]irq gpio %d, reset gpio %d, 3v3_en gpio %d",
		pdata->gpio_irq, pdata->gpio_reset, pdata->gpio_3v3_en);

	return 0;
}