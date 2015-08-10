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
#include <linux/types.h>
#include <ps8640_rom_update.h>
#include <linux/kthread.h>


u8 ReadHex[262144];
u8 ps8640_rom_upload_start = 0;

u8 ps8640_regr_rval(struct i2c_client *client, u16 i2c_addr, u8 reg)
{
	u8 val;

	ps8640_regr(client, i2c_addr, reg, &val);
	return val;
}
u8 ReadPage(struct i2c_client *client, u16 i2c_addr,
			     u8 reg, int len, u8 *buf)
{

	ps8640_read_bytes(client, i2c_addr,
					 reg, buf, len);
	return 0;
}


void stop_mcu_rst_spd(struct ps8640 *ps_bridge)
{
	struct i2c_client *client = ps_bridge->client;
	u8 page2_address = ps_bridge->base_reg + 2;

	printk("stop_mcu_rst_spd \n");

	gpiod_set_value(ps_bridge->gpio_mode_sel_n, 0); /* switch ps8640 mode to spi dl mode */

	ps8640_regw(client, page2_address, 0xbc, 0xc0);
	ps8640_regw(client, page2_address, 0xbc, 0x40);  /* stop MPU */
	ps8640_regw(client, page2_address, 0xb0, 0xc0);  /* set WP pin?high */
	ps8640_regw(client, page2_address, 0x90, 0x04);  /*  Write-Disable */
	ps8640_regw(client, page2_address, 0x92, 0x00);
	ps8640_regw(client, page2_address, 0x93, 0x05);
	ps8640_regw(client, page2_address, 0xb0, 0x80);  /*  set WP pin?low */
	}

void chip_erase(struct ps8640 *ps_bridge)
{
	struct i2c_client *client = ps_bridge->client;
	u16 page2_address = ps_bridge->base_reg + 2;

	printk("chip_erase \n");

	ps8640_regw(client, page2_address, 0xb0, 0xc0);
	ps8640_regw(client, page2_address, 0x90, 0x06);  /*  Enable-Write-Status-Register */
	ps8640_regw(client, page2_address, 0x92, 0x00);
	ps8640_regw(client, page2_address, 0x93, 0x05);
	ps8640_regw(client, page2_address, 0xb0, 0x80);

	/* disable all protection */
	ps8640_regw(client, page2_address, 0xb0, 0xc0);
	ps8640_regw(client, page2_address, 0x90, 0x01);  /* Write-Status-Register */
	ps8640_regw(client, page2_address, 0x90, 0x00);  /* Status Register */
	ps8640_regw(client, page2_address, 0x92, 0x01);
	ps8640_regw(client, page2_address, 0x93, 0x05);
	ps8640_regw(client, page2_address, 0xb0, 0x80);

	/* wait for SPI module ready */
	while (ps8640_regr_rval(client, page2_address, 0x9e) & 0x0c);

	do {
		ps8640_regw(client, page2_address, 0x90, 0x05);	/*  0x05 RDSR; command of flash */
		ps8640_regw(client, page2_address, 0x92, 0x00);	/*  command length */
		ps8640_regw(client, page2_address, 0x93, 0x01);	/*  trigger read */
		while(ps8640_regr_rval(client, page2_address, 0x93) & 0x01 );/*  wait for SPI command done */
	}while(ps8640_regr_rval(client, page2_address, 0x91) & 0x01 );

 printk("chip_erase 2\n");


 	/* enable PS8640 mapping function */
	ps8640_regw(client, page2_address, 0xb0, 0xc0);
	ps8640_regw(client, page2_address, 0xda, 0xaa);
	ps8640_regw(client, page2_address, 0xda, 0x55);
	ps8640_regw(client, page2_address, 0xda, 0x50);
	ps8640_regw(client, page2_address, 0xda, 0x41);
	ps8640_regw(client, page2_address, 0xda, 0x52);
	ps8640_regw(client, page2_address, 0xda, 0x44);

	/* write enable */
	ps8640_regw(client, page2_address, 0xb0, 0xc0);
	ps8640_regw(client, page2_address, 0x90, 0x06);    /*  Write-Enable command */
	ps8640_regw(client, page2_address, 0x92, 0x00);
	ps8640_regw(client, page2_address, 0x93, 0x05);
	ps8640_regw(client, page2_address, 0xb0, 0x80);

	/* chip erase (Below function can be replaced by Block erase) */
	ps8640_regw(client, page2_address, 0xb0, 0xc0);
	ps8640_regw(client, page2_address, 0x90, 0xC7);   /* chip erase command */
	ps8640_regw(client, page2_address, 0x92, 0x00);
	ps8640_regw(client, page2_address, 0x93, 0x05);

	/* wait for SPI interface ready */
      while(ps8640_regr_rval(client, page2_address,0x9e)&0x0c);
	/* wait for SPI ROM until not busy */
	do {
		ps8640_regw(client, page2_address, 0x90, 0x05);	/*  0x05 RDSR; Read-Status-Register */
		ps8640_regw(client, page2_address, 0x92, 0x00);	/*  command length */
		ps8640_regw(client, page2_address, 0x93, 0x01);	/*  trigger read */
		while(ps8640_regr_rval(client, page2_address, 0x93) & 0x01);/*  wait for SPI command done */
	}while(ps8640_regr_rval(client, page2_address, 0x91) & 0x01);

	ps8640_regw(client, page2_address, 0xb0, 0x80);

	printk("chip_erase end\n");
}

int load_spi_rom(struct ps8640 *ps_bridge)
{
	u32 k, j, i;
	struct i2c_client *client = ps_bridge->client;
	u16 page2_address = ps_bridge->base_reg + 2;
	u16 page7_address = ps_bridge->base_reg + 7;

	printk("load_spi_rom\n");

	ps8640_regw(client, page2_address, 0x82, 0x20);
	msleep(100);
	ps8640_regw(client, page2_address, 0x82, 0x00);

	for(k = 0; k < 4; k++) {
		for(j=0;j<256;j++) {
			ps8640_regw(client, page2_address, 0x8e, j);
			ps8640_regw(client, page2_address, 0x8f, k);
			msleep(10);
			for( i = 0; i < 256; i++) {
				ps8640_regw(client, page7_address, i, hex_bin[(k<<16) + j*256 + i]);
				if (ps8640_rom_upload_start == 0)
					return -1;
			}
			printk("load_spi_rom %d percents\n", (j + k * 256) * 100 / (4 * 256));
		}
	}
	printk("load_spi_rom end\n");
	return 0;
}

int verify_spi_rom(struct ps8640 *ps_bridge)
{
	u32 m, k, j, fail = 0;
	struct i2c_client *client = ps_bridge->client;
	u16 page2_address = ps_bridge->base_reg + 2;
	u16 page7_address = ps_bridge->base_reg + 7;

	printk("verify_spi_rom\n");

	for (k = 0; k < 4; k++) {
		for (j = 0; j < 256; j++) {
			if (ps8640_rom_upload_start == 0)
				return -1;

			ps8640_regw(client, page2_address, 0x8e, j);
			ps8640_regw(client, page2_address, 0x8f, k);
			ReadPage(client, page7_address, 0, 256, ReadHex + (k << 16) + j * 256);
		}
		m = 0;
		while ((m < 65536) && (fail == 0)) {
			if (ReadHex[m + (k << 16)] != hex_bin[m + (k << 16)])
				fail = 1;

			if (ps8640_rom_upload_start == 0)
				return -1;

			m += 1;

		if (m % 255 == 0)
			printk("verify_spi_rom %d percents\n", (m + (k << 16)) * 100 / (4 << 16));

		}
		if(fail == 1) {
			printk("ROM verify error \n");
			return -1;
		}
	}

	printk("load_spi_rom end\n");
	return 0;
}

int enable_protection(struct ps8640 *ps_bridge)
{
	struct i2c_client *client = ps_bridge->client;
	u16 page2_address = ps_bridge->base_reg + 2;

	printk("enable_protection\n");

	/* write enable */
	ps8640_regw(client, page2_address, 0xb0, 0xc0 );
	ps8640_regw(client, page2_address, 0x90, 0x06 );  /*  Enable-Write-Status-Register */
	ps8640_regw(client, page2_address, 0x92, 0x00 );
	ps8640_regw(client, page2_address, 0x93, 0x05 );
	ps8640_regw(client, page2_address, 0xb0, 0x80 );
	/* enable write register protection */
	ps8640_regw(client, page2_address, 0xb0, 0xc0 );
	ps8640_regw(client, page2_address, 0x90, 0x01 ); /* write status register value */
	ps8640_regw(client, page2_address, 0x90, 0x8C ); /* protect BPL/BP0/BP1 */
	ps8640_regw(client, page2_address, 0x92, 0x01 );
	ps8640_regw(client, page2_address, 0x93, 0x05 );
	ps8640_regw(client, page2_address, 0xb0, 0x80 );

	/* wait for SPI module ready */
	while(ps8640_regr_rval(client, page2_address,0x9e)&0x0c);

	do {
		if (ps8640_rom_upload_start == 0)
			return -1;
		ps8640_regw(client, page2_address, 0x90, 0x05);	/*  0x05 RDSR; command of flash */
		ps8640_regw(client, page2_address, 0x92, 0x00);	/*  command length */
		ps8640_regw(client, page2_address, 0x93, 0x01);	/*  trigger read */

		while(ps8640_regr_rval(client, page2_address, 0x93) & 0x01) {
			if (ps8640_rom_upload_start == 0)
				return -1;
		}/*  wait for SPI command done */
	}while(ps8640_regr_rval(client, page2_address, 0x91) & 0x01 );
     /* disable PS8640 mapping function */
	ps8640_regw(client, page2_address, 0xda, 0x00);

	gpiod_set_value(ps_bridge->gpio_mode_sel_n, 1);
	printk("enable_protection end\n");
	return 0;
}

u8 no_need_check_again = 0;
u8 ps8640_ver0, ps8640_ver1, ps8640_ver2, ps8640_ver3, ps8640_ver4, ps8640_ver5;
void upload_ps8640_rom_fw(struct ps8640 *ps_bridge)
{
	struct i2c_client *client = ps_bridge->client;
	u16 page5_address = ps_bridge->base_reg + 5;
	int ret;

	if (no_need_check_again == 0) {
		ps8640_regr(client, page5_address, 0x0, &ps8640_ver0);
		ps8640_regr(client, page5_address, 0x1, &ps8640_ver1);
		ps8640_regr(client, page5_address, 0x2, &ps8640_ver2);
		ps8640_regr(client, page5_address, 0x3, &ps8640_ver3);
		ps8640_regr(client, page5_address, 0x4, &ps8640_ver4);
		ps8640_regr(client, page5_address, 0x5, &ps8640_ver5);

		printk("ps8640 rom fw is ps8640_ver0 %d \n", ps8640_ver0);
		printk("ps8640 rom fw is ps8640_ver1 %d \n", ps8640_ver1);
		printk("ps8640 rom fw is ps8640_ver2 %d \n", ps8640_ver2);
		printk("ps8640 rom fw is ps8640_ver3 %d \n", ps8640_ver3);
		printk("ps8640 rom fw is ps8640_ver4 %d \n", ps8640_ver4);
		printk("ps8640 rom fw is ps8640_ver5 %d \n", ps8640_ver5);
	}

	if ((ps8640_ver5 < 6) || (ps8640_ver4 != 1) || (ps8640_ver0 != 1)) {
		stop_mcu_rst_spd(ps_bridge);
		chip_erase(ps_bridge);
		ret += load_spi_rom(ps_bridge);
		ret += verify_spi_rom(ps_bridge);
		ret += enable_protection(ps_bridge);
		if(ret == 0) {
			no_need_check_again = 1;
			printk("ps8640 rom fw version done\n");
			printk("**********************************************\n");
			printk("\n \n \n \n \n");
			printk("please restart platform\n");
			printk("\n \n \n \n \n");
			printk("**********************************************\n");
		}
	} else {
		printk("ps8640 rom fw version is already v1.6 \n");
		no_need_check_again = 1;
	}
}

struct ps8640 *ps_bridge_state;

void set_ps8640_bridge_info(struct ps8640 *ps_bridge)
{
	ps_bridge_state = ps_bridge;
}

static int ps8640_rom_thread(void)
{
	while(!kthread_should_stop()) {
		if(ps8640_rom_upload_start == 1)
		upload_ps8640_rom_fw(ps_bridge_state);
		msleep(6000);
		if (no_need_check_again)
			break;
	}
	return 0;
}

static struct task_struct *ps_rom_thread;
void ps8640_rom_thread_init(void)
{
	if(ps_bridge_state == NULL) {
		printk("ps8640_rom_thread_init == NULL \n");
		return;
	}
	ps_rom_thread = kthread_create(ps8640_rom_thread, NULL, "ps8640_rom_update");

	wake_up_process(ps_rom_thread);
}

