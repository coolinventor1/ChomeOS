#include "hx_ic_83102j.h"
#include "hx_plat.h"

// int HX_TOUCH_INFO_POINT_CNT;

struct himax_core_command_regs g_core_regs;
#if 0
static bool ic_sense_off(bool check_en)
{
    uint32_t cnt = 0;
    hx_reg_t tmp_addr;
    DEF_WORD_DATA(write_data);
    DEF_WORD_DATA(read_data);
    bool ret = false;

    do {
        if (cnt == 0 || (REG_GET_ARRAY(tmp_addr)[0] != 0xA5 &&
            REG_GET_ARRAY(tmp_addr)[0] != 0x00 &&
            REG_GET_ARRAY(tmp_addr)[0] != 0x87)) {
            WORD_REG(tmp_addr, 0x9000005C);
            *write_data.data.word = 0xA5;
            // ic_reg_write(&tmp_addr, &write_data);
            g_core_fp.fp_reg_write(&tmp_addr, &write_data);
        }
        msleep(20);

        WORD_REG(tmp_addr, 0x900000A8);
        *read_data.data.word = 0;
        // ic_reg_read(&tmp_addr, &read_data, 4);
        g_core_fp.fp_reg_read(&tmp_addr, &read_data);

        if (read_data.data.byte[0] != 0x05) {
            I("Do not need wait FW, Status = 0x%02X!", read_data.data.byte[0]);
            break;
        }

        WORD_REG(tmp_addr, 0x9000005C);
        g_core_fp.fp_reg_read(&tmp_addr, &read_data);
        I("cnt = %d, data[0] = 0x%02X!", cnt, read_data.data.byte[0]);
    } while (read_data.data.byte[0] != 0x87 && (++cnt < 50) &&
        check_en == true);

    cnt = 0;

    do {
		/**
		 *I2C_password[7:0] set Enter safe mode : 0x31 ==> 0x27
		 */
		// tmp_data[0] = 0x27;
        *write_data.data.word = 0x27;
		ret = himax_bus_write(0x31, NULL, write_data.data.byte, 1);
		if (ret < 0) {
			E("bus access fail!");
			return false;
		}

		/**
		 *I2C_password[15:8] set Enter safe mode :0x32 ==> 0x95
		 */
		// tmp_data[0] = 0x95;
        *write_data.data.word = 0x95;
		ret = himax_bus_write(0x32, NULL, write_data.data.byte, 1);
		if (ret < 0) {
			E("bus access fail!");
			return false;
		}

		/**
		 *Check enter_save_mode
		 */
        WORD_REG(tmp_addr, 0x900000A8);
		// hx83102_register_read(tmp_addr, tmp_data, ADDR_LEN_4);
        g_core_fp.fp_reg_read(&tmp_addr, &read_data);
		I("Check enter_save_mode data[0]=%X", read_data.data.byte[0]);

		if (read_data.data.byte[0] == 0x0C) {
			/**
			 *Reset TCON
			 */
			// tmp_addr[3] = 0x80;
			// tmp_addr[2] = 0x02;
			// tmp_addr[1] = 0x00;
			// tmp_addr[0] = 0x20;
            WORD_REG(tmp_addr, 0x80020020);
			// tmp_data[3] = 0x00;
			// tmp_data[2] = 0x00;
			// tmp_data[1] = 0x00;
			// tmp_data[0] = 0x00;
            *write_data.data.word = 0x00;
			// hx83102_register_write(tmp_addr, tmp_data);
            g_core_fp.fp_reg_write(&tmp_addr, &write_data);
			usleep_range(1000, 1001);
			/**
			 *Reset ADC
			 */
			// tmp_addr[3] = 0x80;
			// tmp_addr[2] = 0x02;
			// tmp_addr[1] = 0x00;
			// tmp_addr[0] = 0x94;
            WORD_REG(tmp_addr, 0x80020094);
			// tmp_data[3] = 0x00;
			// tmp_data[2] = 0x00;
			// tmp_data[1] = 0x00;
			// tmp_data[0] = 0x00;
            *write_data.data.word = 0x00;
			// hx83102_register_write(tmp_addr, tmp_data);
            g_core_fp.fp_reg_write(&tmp_addr, &write_data);
			usleep_range(1000, 1001);
			// tmp_data[3] = 0x00;
			// tmp_data[2] = 0x00;
			// tmp_data[1] = 0x00;
			// tmp_data[0] = 0x01;
            *write_data.data.word = 0x01;
			// hx83102_register_write(tmp_addr, tmp_data);
            g_core_fp.fp_reg_write(&tmp_addr, &write_data);

			return true;
		}
		usleep_range(10000, 10001);
#if defined(HX_RST_PIN_FUNC)
		// hx83102_pin_reset();
        g_core_fp.fp_pin_reset();
#endif

	} while (cnt++ < 15);

	return false;
}
#endif
#if defined(HX_ZERO_FLASH)
static void hx83102j_reload_to_active(void)
{
	// uint8_t addr[DATA_LEN_4] = {0};
	hx_reg_t addr = {0};
	// uint8_t data[DATA_LEN_4] = {0};
	DEF_WORD_DATA(data);
	uint8_t retry_cnt = 0;

	// addr[3] = 0x90;
	// addr[2] = 0x00;
	// addr[1] = 0x00;
	// addr[0] = 0x48;
	WORD_REG(addr, 0x90000048);

	do {
		// data[3] = 0x00;
		// data[2] = 0x00;
		// data[1] = 0x00;
		// data[0] = 0xEC;
		VAL_SET(data, 0xEC);
		g_core_fp.fp_reg_write(&addr, &data);
		usleep_range(1000, 1100);
		g_core_fp.fp_reg_read(&addr, &data);
		I("data[1]=%d, data[0]=%d, retry_cnt=%d",
				data.data.byte[1], data.data.byte[0], retry_cnt);
		retry_cnt++;
	} while ((data.data.byte[1] != 0x01
		|| data.data.byte[0] != 0xEC)
		&& retry_cnt < HIMAX_REG_RETRY_TIMES);
}

static void hx83102j_en_hw_crc(int en)
{
	// uint8_t addr[DATA_LEN_4] = {0};
	hx_reg_t addr = {0};
	// uint8_t data[DATA_LEN_4] = {0};
	DEF_WORD_DATA(data);
	// uint8_t wrt_data[DATA_LEN_4];
	DEF_WORD_DATA(wrt_data);
	uint8_t retry_cnt = 0;

	// himax_parse_assign_cmd(HX83102j_ic_addr_hw_crc,
	// 		addr,
	// 		DATA_LEN_4);
	WORD_REG(addr, HX83102j_ic_addr_hw_crc);

	if (en) {
		// himax_parse_assign_cmd(HX83102j_data_hw_crc,
		// 	data,
		// 	DATA_LEN_4);
		VAL_SET(data, HX83102j_data_hw_crc);
	} else {
		// himax_parse_assign_cmd(fw_data_clear,
		// 	data,
		// 	DATA_LEN_4);
		VAL_SET(data, fw_data_clear);
	}

	do {
		// wrt_data[3] = data[3];
		// wrt_data[2] = data[2];
		// wrt_data[1] = data[1];
		// wrt_data[0] = data[0];
		PTR_SET(wrt_data, data.data.byte, data.len);
		// g_core_fp.fp_register_write(addr, data, DATA_LEN_4);
		g_core_fp.fp_reg_write(&addr, &data);
		usleep_range(1000, 1100);
		// g_core_fp.fp_register_read(addr, data, DATA_LEN_4);
		g_core_fp.fp_reg_read(&addr, &data);
		I("ECC data[1]=%d, data[0]=%d, retry_cnt=%d",
				data.data.byte[1], data.data.byte[0], retry_cnt);
		retry_cnt++;
	} while ((data.data.byte[1] != wrt_data.data.byte[1]
		|| data.data.byte[0] != wrt_data.data.byte[0])
		&& retry_cnt < HIMAX_REG_RETRY_TIMES);
}
static void hx83102j_resume_ic_action(void)
{
#if !defined(HX_RESUME_HW_RESET)
	hx83102j_reload_to_active();
#endif
}
#endif

static bool hx83102j_chip_detect(void)
{
	// uint8_t tmp_data[DATA_LEN_4];
    DEF_WORD_DATA(tmp_data);
	// uint8_t tmp_addr[DATA_LEN_4];
    hx_reg_t tmp_addr;
	bool ret_data = false;
	int ret = 0;
	int i = 0;


#if defined(HX_RST_PIN_FUNC)
	g_core_fp.fp_pin_reset();
#endif

	ret = himax_bus_read(0x13, tmp_data.data.byte, 1);
	if (ret < 0) {
		E("bus access fail!");
		return false;
	}
#if defined(HX_ZERO_FLASH)
	// if (ic_sense_off(false) == false) {
	if (g_core_fp.fp_sense_off(false) == false) {
#else
	// if (ic_sense_off(true) == false) {
	if (g_core_fp.fp_sense_off(true) == false) {
#endif
		ret_data = false;
		E("hx83102_sense_off Fail!");
		return ret_data;
	}

	for (i = 0; i < 5; i++) {
		// tmp_addr[3] = 0x90;
		// tmp_addr[2] = 0x00;
		// tmp_addr[1] = 0x00;
		// tmp_addr[0] = 0xD0;
        WORD_REG(tmp_addr, 0x900000D0);
		ret = g_core_fp.fp_reg_read(&tmp_addr, &tmp_data);
		if (ret != 0) {
			ret_data = false;
			E("read ic id Fail");
			return ret_data;
		}

		// if ((tmp_data[3] == 0x83) && (tmp_data[2] == 0x10)
		// && ((tmp_data[1] == 0x2d)
		// || (tmp_data[1] == 0x2e) || (tmp_data[1] == 0x29))) {
        if (((*tmp_data.data.word)&0x83102900) == 0x83102900) {
			strlcpy(g_himax_ts->chip_name,
				HX_83102J_SERIES_PWON, 30);
			(g_hx_ic_data)->ic_adc_num =
				hx83102j_data_adc_num;
			g_hx_ic_data->flash_size = HX83102JA_FLASH_SIZE;
			g_hx_ic_data->icid = *tmp_data.data.word;
			I("detect IC HX83102J successfully");


			// ret = himax_mcu_in_cmd_struct_init();
            // ret = g_core_fp.fp_mcu_in_cmd_struct_init();
			// if (ret < 0) {
			// 	ret_data = false;
			// 	E("cmd_struct_init Fail");
			// 	return ret_data;
			// }

			// himax_mcu_in_cmd_init();
			// if (tmp_data[1] == 0x2d) {
			// 	himax_hx83102d_reg_re_init();
			// 	himax_hx83102d_func_re_init();
			// } else if (tmp_data[1] == 0x29) {
			// 	himax_hx83102j_reg_re_init();
			// 	himax_hx83102j_func_re_init();
			// } else {/* 0x2e */
			// 	himax_hx83102e_reg_re_init();
			// 	himax_hx83102e_func_re_init();
			// }
			ret_data = true;
			break;
		}
		E("Read driver IC ID = %X,%X,%X",
			tmp_data_array[3],
			tmp_data_array[2], tmp_data_array[1]); /*83,10,2X*/
		ret_data = false;
		E("Read driver ID register Fail!");
		E("Could NOT find Himax Chipset");
		E("Please check:\n1.VCCD,VCCA,VSP,VSN");
		E("2. LCM_RST,TP_RST");
		E("3. Power On Sequence");

	}

	return ret_data;
}

static void hx83102j_sense_on(uint8_t FlashMode)
{
	// uint8_t tmp_data[DATA_LEN_4] = {0};
    DEF_WORD_DATA(tmp_data);
	int ret = 0;

	I("Enter");
	g_himax_ts->notouch_frame = g_himax_ts->ic_notouch_frame;
	g_core_fp.fp_interface_on();
	g_core_fp.fp_register_write(FW_GET_ARRAY(addr_ctrl_fw_isr),
		FW_GET_ARRAY(data_clear), FW_GET_SZ(data_clear));
	/*msleep(20);*/
	usleep_range(10000, 11000);
	if (!FlashMode) {
#ifdef HX_RST_PIN_FUNC
		g_core_fp.fp_ic_reset(false, false);
#else
		g_core_fp.fp_system_reset();
#endif
	} else {

		ret = himax_bus_write(IC_GET_ARRAY(adr_i2c_psw_lb)[0], NULL, tmp_data.data.byte,
			1);
		if (ret < 0) {
			E("cmd=%x bus access fail!",
			IC_GET_ARRAY(adr_i2c_psw_lb)[0]);
		}

		ret = himax_bus_write(IC_GET_ARRAY(adr_i2c_psw_ub)[0], NULL, tmp_data.data.byte,
			1);
		if (ret < 0) {
			E("cmd=%x bus access fail!",
			IC_GET_ARRAY(adr_i2c_psw_ub)[0]);
		}
	}
#if defined(HX_ZERO_FLASH)
	if (g_core_fp._en_hw_crc != NULL)
		g_core_fp._en_hw_crc(1);
	hx83102j_reload_to_active();
#endif
}

static bool hx83102j_sense_off(bool check_en)
{
	uint32_t cnt = 0;
	// uint8_t tmp_addr[DATA_LEN_4];
	hx_reg_t tmp_addr = {0};
	// uint8_t tmp_data[DATA_LEN_4];
	DEF_WORD_DATA(tmp_data);
	int ret = 0;

	do {
		if (cnt == 0
		|| (tmp_data.data.byte[0] != 0xA5
		&& tmp_data.data.byte[0] != 0x00
		&& tmp_data.data.byte[0] != 0x87))
			// g_core_fp.fp_register_write(pfw_op->addr_ctrl_fw_isr,
			// 	pfw_op->data_fw_stop, DATA_LEN_4);
			g_core_fp.fp_register_write(FW_GET_ARRAY(addr_ctrl_fw_isr),
				FW_GET_ARRAY(data_fw_stop), FW_GET_SZ(data_fw_stop));
		/*msleep(20);*/
		usleep_range(10000, 10001);

		/* check fw status */
		// g_core_fp.fp_register_read(pic_op->addr_cs_central_state,
		// 	tmp_data, ADDR_LEN_4);
		g_core_fp.fp_register_read(IC_GET_ARRAY(addr_cs_central_state),
			tmp_data.data.byte, tmp_data.len);

		if (tmp_data.data.byte[0] != 0x05) {
			I("Do not need wait FW, Status = 0x%02X!",tmp_data.data.byte[0]);
			break;
		}

		// g_core_fp.fp_register_read(pfw_op->addr_ctrl_fw_isr, tmp_data,
		// 	4);
		g_core_fp.fp_register_read(FW_GET_ARRAY(addr_ctrl_fw_isr),
			tmp_data.data.byte, tmp_data.len);
		I("cnt = %d, data[0] = 0x%02X!", cnt, tmp_data.data.byte[0]);
	} while (tmp_data.data.byte[0] != 0x87 && (++cnt < 35) && check_en == true);

	cnt = 0;

	do {
		/**
		 *I2C_password[7:0] set Enter safe mode : 0x31 ==> 0x27
		 */
		// tmp_data[0] = 0x27;
		tmp_data.data.byte[0] = 0x27;
		ret = himax_bus_write(0x31, NULL, tmp_data.data.byte, 1);
		if (ret < 0) {
			E("bus access fail!");
			return false;
		}

		/**
		 *I2C_password[15:8] set Enter safe mode :0x32 ==> 0x95
		 */
		tmp_data.data.byte[0] = 0x95;
		ret = himax_bus_write(0x32, NULL, tmp_data.data.byte, 1);
		if (ret < 0) {
			E("bus access fail!");
			return false;
		}

		/**
		 *Check enter_save_mode
		 */
		// tmp_addr[3] = 0x90;
		// tmp_addr[2] = 0x00;
		// tmp_addr[1] = 0x00;
		// tmp_addr[0] = 0xA8;
		WORD_REG(tmp_addr, 0x900000A8);
		// g_core_fp.fp_register_read(tmp_addr, tmp_data, ADDR_LEN_4);
		g_core_fp.fp_reg_read(&tmp_addr, &tmp_data);
		I("Check enter_save_mode data[0]=%X", tmp_data.data.byte[0]);

		if (tmp_data.data.byte[0] == 0x0C) {
			/**
			 *Reset TCON
			 */
			// tmp_addr[3] = 0x80;
			// tmp_addr[2] = 0x02;
			// tmp_addr[1] = 0x00;
			// tmp_addr[0] = 0x04;
			WORD_REG(tmp_addr, 0x80020004);
			// tmp_data[3] = 0x00;
			// tmp_data[2] = 0x00;
			// tmp_data[1] = 0x00;
			// tmp_data[0] = 0x00;
			VAL_SET(tmp_data, 0x00000000);
			// g_core_fp.fp_register_write(tmp_addr, tmp_data, 4);
			g_core_fp.fp_reg_write(&tmp_addr, &tmp_data);
			usleep_range(1000, 1001);
			return true;
		}
		/*msleep(10);*/
		usleep_range(5000, 5001);
#if defined(HX_RST_PIN_FUNC)
		// himax_rst_gpio_set(private_ts->rst_gpio, 0);
		// msleep(20);
		// himax_rst_gpio_set(private_ts->rst_gpio, 1);
		// msleep(50);
		g_core_fp.fp_pin_reset();
#endif

	} while (cnt++ < 5);

	return false;
}

static bool hx83102j_read_event_stack(uint8_t *buf, uint32_t length)
{
	struct time_var t_start, t_end, t_delta;
	int len = length;
	int i2c_speed = 0;

	if (g_himax_ts->debug_log_level & BIT(2))
		time_func(&t_start);

	himax_bus_read(FW_GET_ARRAY(addr_event_addr)[0], buf, length);

	if (g_himax_ts->debug_log_level & BIT(2)) {
		time_func(&t_end);
		t_delta.tv_nsec = (t_end.tv_sec * 1000000000 + t_end.tv_nsec)
					- (t_start.tv_sec
					* 1000000000
					+ t_start.tv_nsec); /*ns*/

		i2c_speed = (len * 9 * 1000000
			/ (int)t_delta.tv_nsec) * 13 / 10;
		g_himax_ts->bus_speed = (int)i2c_speed;
		}
	return 1;
}

static void hx83102j_chip_init(void)
{
	g_himax_ts->chip_cell_type = CHIP_IS_IN_CELL;
	g_himax_ts->chip_max_dsram_size = 73728;
	I("IC cell type = %d", g_himax_ts->chip_cell_type);
	(IC_CHECKSUM) = HX_TP_BIN_CHECKSUM_CRC;
	/*Himax: Set FW and CFG Flash Address*/
	// (FW_VER_MAJ_FLASH_ADDR) = 59397;  /*0x00E805*/
	WORD_REG(g_core_regs.flash_ver_info.addr_fw_ver_major, 59397);	/*0x00E805*/
	// (FW_VER_MIN_FLASH_ADDR) = 59398;  /*0x00E806*/
	WORD_REG(g_core_regs.flash_ver_info.addr_fw_ver_minor, 59398);	/*0x00E806*/
	// (CFG_VER_MAJ_FLASH_ADDR) = 59648;  /*0x00E900*/
	WORD_REG(g_core_regs.flash_ver_info.addr_cfg_ver_major, 59648);	/*0x00E900*/
	// (CFG_VER_MIN_FLASH_ADDR) = 59649;  /*0x00E901*/
	WORD_REG(g_core_regs.flash_ver_info.addr_cfg_ver_minor, 59649);	/*0x00E901*/
	// (CID_VER_MAJ_FLASH_ADDR) = 59394;  /*0x00E802*/
	WORD_REG(g_core_regs.flash_ver_info.addr_cid_ver_major, 59394);	/*0x00E802*/
	// (CID_VER_MIN_FLASH_ADDR) = 59395;  /*0x00E803*/
	WORD_REG(g_core_regs.flash_ver_info.addr_cid_ver_minor, 59395);	/*0x00E803*/
	// (CFG_TABLE_FLASH_ADDR) = 0x10000;
	WORD_REG(g_core_regs.flash_ver_info.addr_cfg_table, 0x10000);	/*0x00E804*/
	/*PANEL_VERSION_ADDR = 59396;*/  /*0x00E804*/
	// (CFG_TABLE_FLASH_ADDR_T) = (CFG_TABLE_FLASH_ADDR);
	g_core_regs.flash_ver_info.addr_cfg_table_t.data.word =
		g_core_regs.flash_ver_info.addr_cfg_table.data.word;	/*0x00E804*/
}

static void himax_reg_overlay(void)
{
    I("Entering!");
	g_himax_ts->ic_notouch_frame = hx83102j_notouch_frame;
	// himax_parse_assign_cmd(hx83102j_fw_addr_raw_out_sel,
	// 		pfw_op->addr_raw_out_sel,
	// 		sizeof(pfw_op->addr_raw_out_sel));
    WORD_REG(g_core_regs.fw_op.addr_raw_out_sel, hx83102j_fw_addr_raw_out_sel);
	// himax_parse_assign_cmd(hx83102j_data_df_rx,
	// 		(pdriver_op)->data_df_rx,
	// 		sizeof((pdriver_op)->data_df_rx));
    WORD_REG(g_core_regs.driver_op.data_df_rx, hx83102j_data_df_rx);
	// himax_parse_assign_cmd(hx83102j_data_df_tx,
	// 		(pdriver_op)->data_df_tx,
	// 		sizeof((pdriver_op)->data_df_tx));
    WORD_REG(g_core_regs.driver_op.data_df_tx, hx83102j_data_df_tx);
	// himax_parse_assign_cmd(hx83102j_ic_adr_tcon_rst,
	// 		pic_op->addr_tcon_on_rst,
	// 		sizeof(pic_op->addr_tcon_on_rst));
    WORD_REG(g_core_regs.ic_op.addr_tcon_on_rst, hx83102j_ic_adr_tcon_rst);
}

static void hx83102j_pin_reset(void)
{
	I("Now reset the Touch chip.");
	himax_rst_gpio_set(g_himax_ts->rst_gpio, 0);
	usleep_range(100 * 100, 101 * 100);
	himax_rst_gpio_set(g_himax_ts->rst_gpio, 1);
	usleep_range(200 * 100, 201 * 100);
}

static void himax_fp_overlay(void)
{
    I("Entering!");
	g_core_fp.fp_chip_detect = hx83102j_chip_detect;
    g_core_fp.fp_chip_init = hx83102j_chip_init;
	g_core_fp.fp_sense_on = hx83102j_sense_on;
	g_core_fp.fp_sense_off = hx83102j_sense_off;
	g_core_fp.fp_read_event_stack = hx83102j_read_event_stack;
	g_core_fp.fp_pin_reset = hx83102j_pin_reset;

#if defined(HX_ZERO_FLASH)
	g_core_fp.fp_resume_ic_action = hx83102j_resume_ic_action;
	g_core_fp.fp_0f_reload_to_active = hx83102j_reload_to_active;
	g_core_fp._en_hw_crc = hx83102j_en_hw_crc;
#endif
}

int __init himax_ic_init(void)
{
	int ret = 0;
    // set default regs
    himax_ic_reg_init(&g_core_regs);
    himax_ic_fp_init();
	// basic struct init
	g_himax_ts = kzalloc(sizeof(struct himax_ts_data), GFP_KERNEL);
	if (g_himax_ts == NULL) {
		E("allocate himax_ts_data failed");
		ret = -ENOMEM;
		goto err_alloc_data_failed;
	}
    // init ic specific params
    himax_reg_overlay();
    himax_fp_overlay();

    // add to ic module list
	ret = himax_spi_drv_init();
	if (ret)
		E("himax_spi_drv_init failed");

err_alloc_data_failed:
	return ret;
}

void __exit himax_ic_exit(void)
{
    himax_spi_drv_exit();
}

#if defined(__HIMAX_MOD__)
module_init(himax_ic_init);
#else
late_initcall(himax_ic_init);
#endif
module_exit(himax_ic_exit);

MODULE_DESCRIPTION("Himax SPI driver for HID simulator");
MODULE_AUTHOR("Himax, Inc.");
MODULE_LICENSE("GPL v2");
MODULE_VERSION(HIMAX_DRIVER_VER);
