#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/i2c.h>
#include <linux/gpio.h>
#include <linux/delay.h>
#include <linux/regulator/consumer.h>

#include <drm/drmP.h>
#include <drm/drm_crtc_helper.h>
#include <drm/drm_crtc.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_panel.h>
#include <drm/drm_atomic_helper.h>

struct ps8640 {
	struct drm_connector connector;
	struct drm_bridge bridge;
	struct i2c_client *client;
	struct ps8640_driver_data *driver_data;
	struct regulator *power_supplies;
	struct drm_panel *panel;
	struct gpio_desc *gpio_rst_n;
	struct gpio_desc *gpio_pwr_n;
	struct gpio_desc *gpio_pwr_1v2_n;
	struct gpio_desc *gpio_mode_sel_n;
	void *edid;
	u16 base_reg;
	bool enabled;
};


extern u8 hex_bin[262144];
extern u8 ps8640_rom_upload_start;

extern void upload_ps8640_rom_fw(struct ps8640 *ps_bridge);
extern int ps8640_regr(struct i2c_client *client, u16 i2c_addr,
		       u8 reg, u8 *value);
extern int ps8640_read_bytes(struct i2c_client *client, u16 i2c_addr,
			     u8 reg, u8 *buf, int len);
extern int ps8640_regw(struct i2c_client *client, u16 i2c_addr,
				u8 reg, u8 value);
extern void set_ps8640_bridge_info(struct ps8640 *ps_bridge);
extern void ps8640_rom_thread_init(void);

