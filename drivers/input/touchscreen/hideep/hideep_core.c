/*******************************************************************************************
 * Copyright (C) 2012 Hideep, Inc.
 * kim.liao@hideep.com
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 *******************************************************************************/

#include "hideep.h"

#define DEVICE_NAME	"elants_i2c"

unsigned int logflags;

static int hideep_pwr_on(struct hideep_t *ts)
{
	struct hideep_platform_data_t *pdata;
	int ret = 0;

	pdata = ts->p_data;

#if defined(CONFIG_ARM) || defined(CONFIG_ARM64)
	if ((!IS_ERR(pdata->vcc_vdd)) && (pdata->regulator_vdd != NULL)) {
		ts_log_info("hideep:vcc_vdd is enable");
		ret = regulator_enable(pdata->vcc_vdd);
		if (ret) {
			ts_log_err("Regulator vdd enable failed ret=%d", ret);
		}
	}
	msleep(1);

	if ((!IS_ERR(pdata->vcc_vid)) && (pdata->regulator_vid != NULL)) {
		ts_log_info("hideep:vcc_vid is enable");
		ret = regulator_enable( pdata->vcc_vid );
		if(ret) {
			ts_log_err("Regulator vcc_vid enable failed ret=%d", ret);
		}
	}
	msleep(3);

	if (pdata->reset_gpio > 0) {
		ts_log_info("hideep:enable the reset_gpio");
#if (LINUX_VERSION_CODE > KERNEL_VERSION(3, 4, 0))
		ret = pinctrl_select_state(pdata->pinctrl, pdata->reset_up);
		if (ret < 0) {
			ts_log_err("can not reset pin control!!!");
		}
#else
		gpio_set_value(pdata->reset_gpio, 1);
#endif
	}
#endif

	return ret;
}

static int hideep_pwr_off(struct hideep_t *ts)
{
	struct hideep_platform_data_t *pdata;
	int ret = 0;

	pdata = ts->p_data;

#if defined(CONFIG_ARM) || defined(CONFIG_ARM64)
	if (pdata->reset_gpio > 0) {
		ts_log_info("hideep:disable the reset_gpio");

#if (LINUX_VERSION_CODE > KERNEL_VERSION(3, 4, 0))
		ret = pinctrl_select_state(pdata->pinctrl, pdata->reset_down);
		if (ret < 0) {
			ts_log_err("can not reset pin control!!!");
		}
#else
		gpio_set_value(pdata->reset_gpio, 0);
#endif
	}

	if (!IS_ERR(pdata->vcc_vid) && (pdata->regulator_vid!=NULL)) {
		ts_log_info("hideep:vcc_vid is disable");
		ret = regulator_disable(pdata->vcc_vid);
		if (ret) {
			ts_log_err("Regulator vcc_vid enable failed ret=%d", ret);
		}
	}

	if (!IS_ERR(pdata->vcc_vdd) && (pdata->regulator_vdd!=NULL)) {
		ts_log_info("hideep:vcc_vdd is disable");
		ret = regulator_disable(pdata->vcc_vdd);
		if(ret) {
			ts_log_err("Regulator vdd disable failed ret=%d", ret);
		}
	}
#endif
	return ret;
}

static void hideep_power(struct hideep_t *ts, int on)
{
	int ret = 0;

	if (on) {
		ts_log_info("power on");
		ret = hideep_pwr_on(ts);
	} else {
		ts_log_info("power off");
		ret = hideep_pwr_off(ts);
	}
}

static int hideep_i2c_read(struct hideep_t *ts, unsigned short addr, unsigned short len, unsigned char *buf)
{
	int ret = -1;

	ts_log_i2c("addr = 0x%02x, len = %d", addr, len);
	mutex_lock(&ts->i2c_mutex);
	ret = i2c_master_send(ts->client, (char *)&addr, 2);

	if (ret < 0) {
		goto i2c_err;
	}

	ret = i2c_master_recv(ts->client, (char *)buf, len);

	mutex_unlock(&ts->i2c_mutex);

	if (ret < 0) {
		goto i2c_err;
	}

	return  0;
i2c_err:
	return -1;
}

static int hideep_i2c_write(struct hideep_t *ts, unsigned short addr, unsigned short len, unsigned char *buf)
{
	int ret = -1;
	int i;

	ts_log_i2c("addr = 0x%02x, len = %d", addr, len);
	for (i = 0; i < len; i++) {
		ts_log_i2c("data=0x%02x", buf[i]);
	}

	mutex_lock(&ts->i2c_mutex);

	// data mangling..
	ts->i2c_buf[0] = (addr >> 0) & 0xFF;
	ts->i2c_buf[1] = (addr >> 8) & 0xFF;
	memcpy( &ts->i2c_buf[2], buf, len);

	ret = i2c_master_send(ts->client, (char *)ts->i2c_buf, len + 2);

	if (ret < 0){
		goto i2c_err;
	}

	mutex_unlock(&ts->i2c_mutex);
	return  0;

i2c_err:
	mutex_unlock(&ts->i2c_mutex);
	return -1;
}

#define __GET_MT_TOOL_TYPE(X) ((X == 0x01) ? MT_TOOL_FINGER : MT_TOOL_PEN)

static void pops_mt(struct hideep_t *ts)
{
#ifdef HIDEEP_TYPE_B_PROTOCOL
	int id;
	int i;
	for (i = 0; i < ts->tch_count; i++) {
		id = (ts->touch_evt[i].index >> 0) & 0x0F;
		input_mt_slot(ts->input_dev, id);
		input_mt_report_slot_state(ts->input_dev, __GET_MT_TOOL_TYPE(ts->touch_evt[i].type), false);
		input_report_key(ts->input_dev, BTN_TOUCH, false);
	}
#else
	input_report_key(ts->input_dev, BTN_TOUCH, false);
	input_mt_sync(ts->input_dev);
#endif

	input_sync(ts->input_dev);
	return;
}

static void push_mt(struct hideep_t *ts)
{
	int id;
	int i;
	bool btn_up = 0;
	bool btn_dn = 0;
	bool btn_mv = 0;
	int evt = 0;

	/* load multi-touch event to input system */
	for (i = 0; i < ts->tch_count; i++) {
		id = (ts->touch_evt[i].index >> 0 ) & 0x0F;
		btn_up = (ts->touch_evt[i].flag >> HIDEEP_MT_RELEASED) & 0x01;
		btn_dn = (ts->touch_evt[i].flag >> HIDEEP_MT_FIRST_CONTACT) & 0x01;
		btn_mv = (ts->touch_evt[i].flag >> HIDEEP_MT_DRAG_MOVE) & 0x01;

		if(btn_up)
			clear_bit(id, &ts->tch_bit);
		else
			__set_bit(id, &ts->tch_bit);

		ts_log_coord("type = %d, id = %d, i = %d, x = %d, y = %d, z = %d", ts->touch_evt[i].type, ts->touch_evt[i].index, i, ts->touch_evt[i].x, ts->touch_evt[i].y, ts->touch_evt[i].z);

#ifdef HIDEEP_TYPE_B_PROTOCOL
		input_mt_slot(ts->input_dev, id);
		input_mt_report_slot_state(ts->input_dev, __GET_MT_TOOL_TYPE(ts->touch_evt[i].type), (btn_up==0));

		if (btn_up == 0) {
			input_event(ts->input_dev, EV_ABS, ABS_MT_POSITION_X, ts->touch_evt[i].x);
			input_event(ts->input_dev, EV_ABS, ABS_MT_POSITION_Y, ts->touch_evt[i].y);
			input_event(ts->input_dev, EV_ABS, ABS_MT_PRESSURE,    ts->touch_evt[i].z);
			input_event(ts->input_dev, EV_ABS, ABS_MT_TOUCH_MAJOR, ts->touch_evt[i].w);
                evt++;
            }
#else
		if (btn_up) {
			input_mt_sync(ts->input_dev);
		} else {
			input_report_abs(ts->input_dev, ABS_MT_TRACKING_ID, id);
			input_report_abs(ts->input_dev, ABS_MT_POSITION_X, ts->touch_evt[i].x);
			input_report_abs(ts->input_dev, ABS_MT_POSITION_Y, ts->touch_evt[i].y);		
			input_report_abs(ts->input_dev, ABS_MT_PRESSURE,   ts->touch_evt[i].z);
			input_report_abs(ts->input_dev, ABS_MT_TOUCH_MAJOR,ts->touch_evt[i].w);
			input_mt_sync(ts->input_dev);
			evt++;
        }
#endif		

    }

	if (ts->tch_bit == 0)
		evt = 0;

//	input_report_key(ts->input_dev, BTN_TOUCH, evt);

	input_mt_sync_frame(ts->input_dev);
	input_sync(ts->input_dev);

	return;
}

#ifdef HIDEEP_SUPPORT_KEY
static void pops_ky(struct hideep_t *ts)
{
	int i;

	for (i = 0; i < ts->tch_count; i++) {
		input_report_key(ts->input_dev, ts->key_codes[i], false);
		input_report_key(ts->input_dev, BTN_TOUCH, false);
	}

	input_sync(ts->input_dev);

	return;
}

static void push_ky(struct hideep_t *ts)
{
	int i;
	int pressed ;
	int key_code;
	int key_status;

	for (i = 0; i < ts->key_count; i++) {
		key_code = ts->key_evt[i].flag & 0x0F;
		key_status = ts->key_evt[i].flag & 0xF0;
		pressed = false;

		if (key_status & HIDEEP_KEY_PRESSED_MASK)
			pressed = true;
		else
			pressed = false;

		input_report_key(ts->input_dev, ts->key_codes[key_code], pressed);
		input_report_key(ts->input_dev, BTN_TOUCH, pressed);
	}

	input_sync(ts->input_dev);

	return;
}
#endif

#ifdef CONFIG_HIDEEP_AULU_Z
static void hideep_iio_push_event(struct hideep_t *ts)
{
	struct iio_dev *indio_dev = ts->h_iio->hideep_iio;
	struct hideep_mt_t *touch = ts->touch_evt;
	bool btn_up = false;

	btn_up = (touch[0].flag >> HIDEEP_MT_RELEASED) & 0x01;

	if (btn_up == false) {
		ts->h_iio->iio_buff[0] = touch[0].z;
		iio_push_to_buffers(indio_dev, (unsigned char*)ts->h_iio->iio_buff);
	}
}
#endif

static void hideep_put_event(struct hideep_t *ts)
{
	/* mangling touch informations */
	if(ts->tch_count > 0) {
		push_mt(ts);
#ifdef CONFIG_HIDEEP_AULU_Z
		//push iio buffer, z cal interface
		if (ts->cal_enable == true) {
			hideep_iio_push_event(ts);
		}
#endif
	}

#ifdef HIDEEP_SUPPORT_KEY
	if(ts->key_count > 0)
		push_ky(ts);
#endif

	return;
}

static int hideep_get_event(struct hideep_t *ts)
{
	int ret;
	int touch_count;
	int info_size;


	/* get touch event count */
	ts_log_coord();

	ts_log_coord("mt = %d, key = %d, lpm = %02x", ts->tch_count, ts->key_count, ts->lpm_count);

	/* get touch event information */
	if(ts->tch_count > HIDEEP_MT_MAX)
		ts->tch_count = 0;

	if(ts->key_count > HIDEEP_KEY_MAX)
		ts->key_count = 0;

	touch_count = ts->tch_count + ts->key_count;

	if (ts->tch_count > 0) {
		info_size = ts->tch_count * sizeof(struct hideep_mt_t);
		ret = hideep_i2c_read(ts, HIDEEP_TOUCH_DATA_ADDR, info_size, (u8*)ts->touch_evt);
		if (ret < 0) {
			ts_log_err("read I2C error.");
			goto i2c_err;
		}
	}

#ifdef HIDEEP_SUPPORT_KEY
	if (ts->key_count > 0) {
		info_size = ts->key_count * sizeof(struct hideep_key_t);
		ret = hideep_i2c_read(ts, HIDEEP_KEY_DATA_ADDR, info_size, (unsigned char*)ts->key_evt);
		if (ret < 0) {
			ts_log_err("read I2C error.");
			goto i2c_err;
		}
	}
#endif

	return touch_count;

i2c_err:
	ts_log_err("I2C error.");
	return -1;
}

static int hideep_event_thread(void *arg)
{
	int t_evt;

	struct hideep_t *ts = arg;

	ts_log_info("start event thread");
	sched_setscheduler(current, SCHED_FIFO, &ts->hthread_sched);

	while (!kthread_should_stop()) {
		set_current_state(TASK_INTERRUPTIBLE);

		schedule();

		if (ts->dev_state != state_uninit) {
			t_evt = hideep_get_event(ts);

			if (t_evt >= 0) {
				hideep_put_event(ts);
			}
		}
		if (kthread_should_stop()) {
			ts_log_info("");
			break;
		}
	}

	ts_log_info("end thread");
	return 0;
}

static irqreturn_t hideep_irq_task(int irq, void *handle)
{
	unsigned char i2c_buff[2];
	int ret;

	struct hideep_t *ts = (struct hideep_t *) handle;

	ts_log_coord("hideep_irq_task, state = 0x%x, debug = %d", ts->dev_state, ts->debug_dev.debug_enable);

	if (ts->debug_dev.debug_enable == false && ts->dev_state == state_normal) {
		ret = hideep_i2c_read(ts, HIDEEP_EVENT_COUNT_ADDR, 2, (u8*)&i2c_buff);
		if (ret < 0) {
			disable_irq(ts->client->irq);
			return IRQ_HANDLED;
		}

		ts->tch_count = i2c_buff[0];
		ts->key_count = i2c_buff[1] & 0x0f;
		ts->lpm_count = i2c_buff[1] & 0xf0;

		wake_up_process(ts->hthread_event);

	} else if (ts->debug_dev.debug_enable == true && ts->dev_state == state_debugging) {
		ret = ts->hideep_api->i2c_read(ts, HIDEEP_RAW_DATA_ADDR, ts->debug_dev.vr_size, ts->debug_dev.img_buff);
		ts->debug_dev.ready = 1;
		wake_up_interruptible(&ts->debug_dev.i_packet);
	}

	ts_log_coord("end.");

	return IRQ_HANDLED;
}

static int hideep_update_thread(void *arg)
{
	int ret = 0;
	struct hideep_t *ts = arg;
	char *fw_name;

	ts_log_info("start fw update thread");
	sched_setscheduler(current, SCHED_FIFO, &ts->hthread_sched);

	while (!kthread_should_stop()) {
		set_current_state(TASK_INTERRUPTIBLE);

		schedule();

		if (ts->dev_state != state_uninit) {
			disable_irq(ts->client->irq);

			fw_name = kasprintf(GFP_KERNEL, "hideep_ts_%04x.bin", ts->dwz_info->product_id);
			if (!fw_name) {
				ts_log_err("can't allocate memory");
				if (ts->dev_state == state_updating)
					ts->dev_state = state_normal;
			} else {
				ret = ts->hideep_api->update_all(ts, fw_name);
				kfree(fw_name);
			}

			enable_irq(ts->client->irq);

			if (ret) {
				ts_log_err("The firmware update failed(%d)", ret);
			}
		}

		if (kthread_should_stop()) {
			ts_log_info("");
			break;
		}
	}

	return ret;
}

static int hideep_capability(struct hideep_t *ts)
{
#ifdef HIDEEP_SUPPORT_KEY
	int i;
	ts->key_codes[0] = KEY_MENU;
	ts->key_codes[1] = KEY_HOME;
	ts->key_codes[2] = KEY_BACK;
	for (i = 0; i < HIDEEP_KEY_MAX; i++)
		set_bit(ts->key_codes[i], ts->input_dev->keybit);
#endif

	ts->input_dev->name = HIDEEP_TS_NAME;
	ts->input_dev->id.bustype = BUS_I2C;

	set_bit(EV_ABS, ts->input_dev->evbit);
	set_bit(EV_KEY, ts->input_dev->evbit);
	set_bit(EV_SYN, ts->input_dev->evbit);
	set_bit(BTN_TOUCH, ts->input_dev->keybit);
	set_bit(MT_TOOL_FINGER, ts->input_dev->keybit);
	set_bit(INPUT_PROP_DIRECT, ts->input_dev->propbit);

	/* Single touch input params setup */
	input_set_abs_params(ts->input_dev, ABS_X, 0, ts->p_data->max_x, 0, 0);
	input_set_abs_params(ts->input_dev, ABS_Y, 0, ts->p_data->max_y, 0, 0);
	input_set_abs_params(ts->input_dev, ABS_PRESSURE, 0, 255, 0, 0);
	input_abs_set_res(ts->input_dev, ABS_X, 5);
	input_abs_set_res(ts->input_dev, ABS_Y, 5);

#ifdef HIDEEP_TYPE_B_PROTOCOL
	input_mt_init_slots(ts->input_dev, HIDEEP_MT_MAX, INPUT_MT_DIRECT);
#else
	input_set_abs_params(ts->input_dev, ABS_MT_TRACKING_ID, 0, 10, 0, 0);
#endif
	input_set_abs_params(ts->input_dev, ABS_MT_TOOL_TYPE, 0, MT_TOOL_MAX, 0, 0);
	input_set_abs_params(ts->input_dev, ABS_MT_POSITION_X, 0, ts->p_data->max_x - 1, 0, 0);
	input_set_abs_params(ts->input_dev, ABS_MT_POSITION_Y, 0, ts->p_data->max_y - 1, 0, 0);	
	input_abs_set_res(ts->input_dev, ABS_MT_POSITION_X, 5);
	input_abs_set_res(ts->input_dev, ABS_MT_POSITION_Y, 5);
	input_set_abs_params(ts->input_dev, ABS_MT_PRESSURE, 0, ts->p_data->max_z, 0, 0);
	input_set_abs_params(ts->input_dev, ABS_MT_TOUCH_MAJOR, 0, ts->p_data->max_w, 0, 0);

    return 0;
}

static void hideep_reset_ic(struct hideep_t *ts)
{
	struct hideep_platform_data_t *pdata;

	int ret;
	unsigned char cmd = 0x01;
	pdata = ts->p_data;

	ts_log_info("start!!");

#if defined(CONFIG_ARM) || defined(CONFIG_ARM64)
	if (pdata->reset_gpio > 0) {
		ts_log_info("hideep:enable the reset_gpio");
#if (LINUX_VERSION_CODE > KERNEL_VERSION(3, 4, 0))
		// up, down, up
		ret = pinctrl_select_state(pdata->pinctrl, pdata->reset_up);
		if (ret < 0) {
			ts_log_err("can not reset pin control!!!");
		} else {
			mdelay(1);	//modified
			ret = pinctrl_select_state(pdata->pinctrl, pdata->reset_down);
			if (ret < 0) {
				ts_log_err("can not reset pin control!!!");
			} else {
				mdelay(20);	//modified
				ret = pinctrl_select_state(pdata->pinctrl, pdata->reset_up);
				if (ret < 0) {
					ts_log_err("can not reset pin control!!!");
				}
			}
		}
#else
		gpio_set_value(pdata->reset_gpio, 1);
		mdelay(1);
		gpio_set_value(pdata->reset_gpio, 0);
		mdelay(20);
		gpio_set_vaule(pdata->reset_gpio, 1);
#endif
	} else
#endif
	{
		ret = hideep_i2c_write(ts, HIDEEP_RESET_CMD, 1, &cmd);
	}
	mdelay(50);
	ts_log_info("end!!");
}

static void hideep_init_ic(struct hideep_t *ts)
{
#if defined(CONFIG_ARM) || defined(CONFIG_ARM64)
	int ret = 0;
#endif
	struct hideep_platform_data_t *pdata;
	struct device dev;

	pdata = ts->p_data;
	dev = ts->client->dev;

#if defined(CONFIG_ARM) || defined(CONFIG_ARM64)
	/* regulator get */
	if (pdata->regulator_vdd != NULL) {
		pdata->vcc_vdd = regulator_get(&dev, pdata->regulator_vdd);   // main valtage
		if (IS_ERR(pdata->vcc_vdd)) {
			ret = PTR_ERR(pdata->vcc_vdd);
			ts_log_err("Regulator get vcc_vdd ret=%d", ret);
		}
	}

	if (pdata->regulator_vid != NULL) {
		pdata->vcc_vid = regulator_get(&dev, pdata->regulator_vid);   // I/O voltage
		if (IS_ERR(pdata->vcc_vid)) {
			ret = PTR_ERR(pdata->vcc_vid);
			ts_log_info("Regulator get vcc_vid ret=%d", ret);
		}
	}

	if (pdata->reset_gpio > 0) {
		if (gpio_is_valid(pdata->reset_gpio)) {
			ret = gpio_request(pdata->reset_gpio, "reset_gpio");
			if (ret) {
				ts_log_err("unable to request gpio [%d]", pdata->reset_gpio);
			}
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
			gpio_direction_output(pdata->reset_gpio, 1);
#endif
		} else {
			ts_log_err("reset[%d] is used by other device", pdata->reset_gpio);
		}
	}
#endif

	/* power on */
	ts->hideep_api->power(ts, true);
	ts->dev_state = state_init;
	mdelay(30);		// modified

#if defined(CONFIG_ARM) || defined(CONFIG_ARM64)
#if (LINUX_VERSION_CODE > KERNEL_VERSION(3, 4, 0))
	/* interrupt pin set */
	ret = pinctrl_select_state(pdata->pinctrl, pdata->intb_ctrl);
	if (ret < 0) {
		ts_log_err("can not intb pin setting!!!!");
	}
#else
	if (pdata->irq_gpio > 0) {
		if (gpio_is_valid(pdata->irq_gpio)) {
			ret = gpio_request(pdata->irq_gpio, "irq_gpio");
			if (ret) {
				HIDEEP_ERR("unable to request gpio [%d]", pdata->irq_gpio);
			}
		} else {
			HIDEEP_WARN("irq[%d] is used by other device", pdata->irq_gpio);
		}
		gpio_direction_input(pdata->irq_gpio);
	}
#endif
#endif
	/* ic reset */
	ts->hideep_api->reset_ic(ts);
}

#ifdef CONFIG_HAS_EARLYSUSPEND
static void hideep_early_suspend(struct early_suspend *h)
{
	struct hideep_t *ts = container_of(h, struct hideep_t, early_suspend);

	ts_log_info("enter");

	hideep_suspend(&ts->client->dev);
	//To do : please implement some code different with hideep(resume);
	//...

hideep_early_suspend_exit:
	mutex_unlock(&ts->dev_mutex);

	ts_log_info("exit.");
    return;
}

static void hideep_late_resume(struct early_suspend *h)
{
	struct hideep_t *ts = container_of(h, struct hideep_t, early_suspend);

	ts_log_info("enter");

	hideep_resume(&ts->client->dev);

	//To do : please implement some code different with hideep(resume);
	//...

	ts_log_info("exit.");
	return;
}
#endif

static int hideep_resume(struct device *dev)
{
	struct hideep_t *ts = dev_get_drvdata(dev);
	unsigned char sleep_cmd = 0x00;

	ts_log_info("enter");

	mutex_lock(&ts->dev_mutex);

	if(ts->dev_state == state_normal)
		goto hideep_resume_exit;

	ts_log_info("not waiting.");
	ts->dev_state = state_normal;

	hideep_i2c_write(ts, HIDEEP_SLEEP_CMD, 1, &sleep_cmd);
	enable_irq(ts->client->irq);

hideep_resume_exit:
	mdelay(10);
	ts->hideep_api->reset_ic(ts);

	mutex_unlock(&ts->dev_mutex);
	ts_log_info("exit.");
	return 0;
}

static int hideep_suspend(struct device *dev)
{
	struct hideep_t *ts = dev_get_drvdata(dev);
	unsigned char sleep_cmd = 0x01;

	ts_log_info("enter");

	mutex_lock(&ts->dev_mutex);
	if(ts->dev_state == state_sleep)
		goto hideep_suspend_exit;

	ts_log_info("not waiting.");
	ts->dev_state = state_sleep;

	/* send sleep command.. */
	pops_mt(ts);
#ifdef HIDEEP_SUPPORT_KEY
	pops_ky(ts);
#endif

	/* default deep sleep */
	hideep_i2c_write(ts, HIDEEP_SLEEP_CMD, 1, &sleep_cmd);
	disable_irq(ts->client->irq);

hideep_suspend_exit:
	mutex_unlock(&ts->dev_mutex);
	ts_log_info("exit.");
	return 0;
}

#ifdef CONFIG_FB
static int fb_notifier_callback(struct notifier_block *self, unsigned long event, void *data)
{
	struct fb_event *evdata = data;
	int *blank;

	struct hideep_t *ts = container_of(self, struct hideep_t, fb_notif);

	if ((evdata) && (evdata->data) && (event == FB_EVENT_BLANK) && (ts) && (ts->client)) {
		blank = evdata->data;
		if (*blank == FB_BLANK_UNBLANK) {
			ts_log_info("resume");
			if (ts->suspended == 1) {
				hideep_resume(&ts->client->dev);
				ts->suspended = 0;
			}
		} else if (*blank == FB_BLANK_POWERDOWN) {
			ts_log_info("suspend");
			if (ts->suspended == 0) {
				ts->suspended = 1;
				hideep_suspend(&ts->client->dev);
			}
		}
	}

	return 0;
}
#endif

#if defined(CONFIG_ARM) || defined(CONFIG_ARM64)
static int hideep_parse_dts(struct device *dev, struct hideep_platform_data_t *pdata)
{
	int ret = 0;
	unsigned int coords[4];
	struct device_node *np;

	ts_log_info("enter");
	np = dev->of_node;

	ret = of_property_read_u32_array(np, "hideep,max_coords", coords, 4);
	if (ret) {
		ts_log_err("Failed to get max_coords property\n");
		return ret;
	}

	pdata->max_x = coords[0];
	pdata->max_y = coords[1];
	pdata->max_w = coords[2];
	pdata->max_z = coords[3];

	ts_log_info("max coord data x : %d\n", pdata->max_x);
	ts_log_info("max coord data y : %d\n", pdata->max_y);
	ts_log_info("max coord data w : %d\n", pdata->max_w);
	ts_log_info("max coord data z : %d\n", pdata->max_z);

	/* device tree infomation get */
	pdata->irq_gpio = of_get_named_gpio(np, "hideep,irq_gpio", 0);
	ts_log_info("irq_gpio = %d, is %s specified", pdata->irq_gpio, pdata->irq_gpio < 0 ? "not" : "");

	pdata->reset_gpio = of_get_named_gpio(np, "hideep,reset_gpio", 0);
	ts_log_info("reset_gpio = %d, is %s specified", pdata->reset_gpio, pdata->reset_gpio < 0 ? "not" : "");

	ret = of_property_read_string(np, "hideep,regulator_vid", &pdata->regulator_vid);
	if (ret) {
		ts_log_err("Failed to get regulator vid");
	} else
		ts_log_info("p_data->regulator_vid = %s", pdata->regulator_vid);

	ret = of_property_read_string(np, "hideep,regulator_vdd", &pdata->regulator_vdd);
	if (ret) {
		ts_log_err("Failed to get regulator vdd");
	} else
		ts_log_info("p_data->regulator_vdd = %s", pdata->regulator_vdd);

	ret = of_property_read_string(np, "hideep,interrupt_mode", &pdata->int_mode);
	if (ret) {
		ts_log_err("Not set interrupt mode!!");
		pdata->int_mode = "trigger";
	} else {
		ts_log_info("p_data->int_mode = %s", pdata->int_mode);
	}

#if (LINUX_VERSION_CODE > KERNEL_VERSION(3, 4, 0))
	pdata->pinctrl = devm_pinctrl_get(dev);

	if (IS_ERR(pdata->pinctrl)) {
		ts_log_err("can not get pinctrl!!!");
		return PTR_ERR(pdata->pinctrl);
	}

	pdata->reset_down = pinctrl_lookup_state(pdata->pinctrl, "reset-down");
	if (IS_ERR(pdata->reset_down)) {
		ts_log_err("can not get reset_down state");
	}

	pdata->reset_up = pinctrl_lookup_state(pdata->pinctrl, "reset-up");
	if (IS_ERR(pdata->reset_up)) {
		ts_log_err("can not get reset_up state");
	}

	pdata->intb_ctrl = pinctrl_lookup_state(pdata->pinctrl, "intb-ctrl");
	if (IS_ERR(pdata->intb_ctrl)) {
		ts_log_err("can not get intb-ctrl state");
	}
#endif
	return ret;
}
#endif

static int hideep_probe(struct i2c_client *client, const struct i2c_device_id *id)
{
	int ret = 0;
	struct hideep_platform_data_t *p_data;
	struct dwz_info_t *dwz;
	struct hideep_function_list_t *function;
	struct hideep_t *ts;
	logflags = HIDEEP_LOG_SETTING;

	ts_log_info("enter");

	/* check i2c bus */
	if (!i2c_check_functionality(client->adapter, I2C_FUNC_I2C)) {
		ts_log_err("check i2c device error");
		ret = -ENODEV;
		return ret;
	}

	/* init platform data */
	p_data = devm_kzalloc(&client->dev, sizeof(struct hideep_platform_data_t), GFP_KERNEL);
	if(!p_data) {
		ts_log_err("can't allocate  memory for p_data");
		ret = -ENOMEM;
		goto hideep_probe_pdata_memory_err;
	}

#if defined(CONFIG_ARM) || defined(CONFIG_ARM64)
	if (client->dev.of_node) {
		ret = hideep_parse_dts(&client->dev, p_data);
    		if (ret)
	return ret;
	} else
#endif
	{
		/* init resolution */
		p_data->max_x = 1366;
		p_data->max_y = 768;
		p_data->max_w = 255;
		p_data->max_z = 255;
		p_data->int_mode = "low-level";
	}

	/* init hideep_t */
	ts = devm_kzalloc(&client->dev, sizeof(struct hideep_t), GFP_KERNEL);
	if (!ts){
		ts_log_err("can't allocate  memory for ts");
		ret = -ENOMEM;
		goto hideep_probe_ts_memory_err;
	}
	dwz = devm_kzalloc(&client->dev, sizeof(struct dwz_info_t), GFP_KERNEL);
	function = devm_kzalloc(&client->dev, sizeof(struct hideep_function_list_t), GFP_KERNEL);

	ts->client = client;
	ts->p_data = p_data;
	ts->dwz_info = dwz;
	ts->hideep_api = function;

	ts->hideep_api->i2c_read = hideep_i2c_read;
	ts->hideep_api->i2c_write = hideep_i2c_write;
	ts->hideep_api->reset_ic = hideep_reset_ic;
	ts->hideep_api->power = hideep_power;

#ifdef CONFIG_HIDEEP_AULU_Z
	ts->cal_enable = false;
#endif

	/* init for isp function */
	hideep_isp_init(ts);

	i2c_set_clientdata(client, ts);

	mutex_init(&ts->i2c_mutex);
	mutex_init(&ts->dev_mutex);

	/* hardware init */
	hideep_init_ic(ts);

#ifdef HIDEEP_DWZ_VERSION_CHECK
	/* read info */
	ret = ts->hideep_api->get_dwz_info(ts);
	if (ret < 0) {
		ts_log_err("fail to load dwz, ret = 0x%x", ret);
		goto hideep_probe_read_dwz_err;
	}
#endif

	/* init input device */
	ts->input_dev = devm_input_allocate_device(&client->dev);
	if (!ts->input_dev) {
		ts_log_err("can't allocate memory for input_dev");
		ret = -ENOMEM;
		goto hideep_probe_input_dev_memory_err;
	}

	hideep_capability(ts);

	ret = input_register_device(ts->input_dev);
	if (ret) {
		ts_log_err("can't register input_dev");
		ret = -ENOMEM;
		goto hideep_probe_register_input_dev_err;
	}

	input_set_drvdata(ts->input_dev, ts);

	/* init event thread */
	ts->hthread_sched.sched_priority = MAX_USER_RT_PRIO / 2;
	ts->hthread_event = kthread_run(hideep_event_thread, ts, "hideep_event_thread");
	if (IS_ERR(ts->hthread_event)) {
		ts_log_err("can't create event thread !!!");
		ret = PTR_ERR(ts->hthread_event);
		goto hideep_probe_create_thread_err;
	}

	/* init firmware thread */
	ts->hthread_fw_update = kthread_run(hideep_update_thread, ts, "hideep_update_thread");
	if (IS_ERR(ts->hthread_fw_update)) {
		ts_log_err("can't create fw update thread !!!");
		ret = PTR_ERR(ts->hthread_fw_update);
		goto hideep_probe_create_thread_err;
	}

#if defined(CONFIG_ARM) || defined(CONFIG_ARM64)
	/* interrupt set */
	ts->client->irq = gpio_to_irq(p_data->irq_gpio);
#endif

	ts_log_info("ts irq: %d", ts->client->irq);
	if (ts->client->irq <= 0) {
		ts_log_err("can't be assigned irq");
		goto hideep_probe_assigned_irq_err;
	}

	if (ts->client->irq) {
		if (!strcmp(ts->p_data->int_mode, "trigger")) {
			ret = request_threaded_irq(ts->client->irq, NULL, hideep_irq_task,
						(IRQF_TRIGGER_FALLING | IRQF_ONESHOT),
						ts->client->name,
						ts);
		} else {
			ret = request_threaded_irq(ts->client->irq, NULL, hideep_irq_task,
						(IRQF_TRIGGER_LOW | IRQF_ONESHOT),
						ts->client->name,
						ts);
		}
		disable_irq(ts->client->irq);
		if (ret < 0) {
			ts_log_err("fail to get irq, ret = 0x%08x", ret);
			goto hideep_probe_request_irq_err;
		}
	}

	ret = hideep_debug_init(ts);
	if (ret) {
		ts_log_err("fail init debug, ret = 0x%x", ret);
		ret = -1;
		goto hideep_probe_debug_init_err;
	}

	ret = hideep_sysfs_init(ts);
	if (ret) {
		ts_log_err("fail init sys, ret = 0x%x", ret);
		ret = -1;
		goto hideep_probe_sysfs_init_err;
	}

#ifdef CONFIG_HIDEEP_AULU_Z
	// z cal interface
	ret = hideep_iio_register(ts);
	if (ret < 0) {
		ts_log_err("IIO Device register fail");
	}
#endif

#ifdef CONFIG_FB
	ts->suspended = 0;
	ts->fb_notif.notifier_call = fb_notifier_callback;
	ret = fb_register_client(&ts->fb_notif);
	if (ret) {
		ts_log_err("Unable to register fb_notifier: ret = %d", ret);
		ret = -1;
		goto hideep_probe_register_fb_err;
	}
#endif

#ifdef CONFIG_HAS_EARLYSUSPEND
	ts->early_suspend.level = EARLY_SUSPEND_LEVEL_BLANK_SCREEN + 1;
	ts->early_suspend.suspend = hideep_early_suspend;
	ts->early_suspend.resume = hideep_late_resume;
	register_early_suspend(&ts->early_suspend);
#endif

	ts->dev_state = state_normal;
	enable_irq(ts->client->irq);
#if 0
	/* run auto fw update */
	ts->manually_update = false;
	wake_up_process(ts->hthread_fw_update);
#endif	

	ts_log_err("probe is ok!");
	return 0;

hideep_probe_register_fb_err:
	hideep_sysfs_exit(ts);

hideep_probe_sysfs_init_err:
	hideep_debug_uninit();

hideep_probe_debug_init_err:
hideep_probe_request_irq_err:
	free_irq(ts->client->irq, ts);

hideep_probe_assigned_irq_err:
hideep_probe_create_thread_err:
	input_unregister_device(ts->input_dev);
	if (ts->hthread_event)
		kthread_stop(ts->hthread_event);
	if (ts->hthread_fw_update)
		kthread_stop(ts->hthread_fw_update);

hideep_probe_register_input_dev_err:
	if(ts->input_dev)
		input_free_device(ts->input_dev);

hideep_probe_input_dev_memory_err:
#ifdef HIDEEP_DWZ_VERSION_CHECK
hideep_probe_read_dwz_err:
#endif

#if defined(CONFIG_ARM) || defined(CONFIG_ARM64)
	if (ts->p_data->regulator_vid != NULL || ts->p_data->regulator_vdd != NULL)
		ts->hideep_api->power(ts, false);
#endif

hideep_probe_ts_memory_err:
hideep_probe_pdata_memory_err:
	ts_log_err("probe err!");
	return ret;
}

static int hideep_remove(struct i2c_client *client)
{
	struct hideep_t *ts = i2c_get_clientdata(client);

	ts->dev_state = state_uninit;

	if (ts->hthread_event)
		kthread_stop(ts->hthread_event);
	if (ts->hthread_fw_update)
		kthread_stop(ts->hthread_fw_update);

#ifdef CONFIG_FB
	if (fb_unregister_client(&ts->fb_notif))
		ts_log_info("Error occurred while unregistering fb_notifier");
#endif

#if defined(CONFIG_ARM) || defined(CONFIG_ARM64)
	if (ts->p_data->regulator_vid != NULL || ts->p_data->regulator_vdd != NULL)
		ts->hideep_api->power(ts, false);
#endif
//	ts->hideep_api->reset_ic(ts);
	free_irq(client->irq, ts);

#ifdef CONFIG_HAS_EARLYSUSPEND
	unregister_early_suspend(&ts->early_suspend);
#endif
	input_unregister_device(ts->input_dev);
	hideep_sysfs_exit(ts);

	hideep_debug_uninit();
	devm_kfree(&client->dev, ts);
	return 0;
}

#ifdef CONFIG_ACPI
#if 0
static const struct acpi_device_id elants_acpi_id[] = {
	{ "ELAN0001", 0 },
	{ }
};
MODULE_DEVICE_TABLE(acpi, elants_acpi_id);
#else
static const struct acpi_device_id hideep_acpi_id[] = {
	{ "HIDP0001", 0 },
	{ }
};
MODULE_DEVICE_TABLE(acpi, hideep_acpi_id);
#endif
#endif

#if 1
static const struct i2c_device_id hideep_dev_idtable[] = {
	{ HIDEEP_I2C_NAME, 0 },
	{}
};
MODULE_DEVICE_TABLE(i2c, hideep_dev_idtable);
#else
static const struct i2c_device_id elants_i2c_id[] = {
	{ DEVICE_NAME, 0 },
	{ }
};
MODULE_DEVICE_TABLE(i2c, elants_i2c_id);
#endif

#ifdef CONFIG_OF
#if 1
static struct of_device_id hideep_match_table[] = {
	{.compatible = "hideep,hideep_ts"},
	{},
};
MODULE_DEVICE_TABLE(of, hideep_match_table);
#else
static const struct of_device_id elants_of_match[] = {
	{ .compatible = "elan,ekth3500" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, elants_of_match);
#endif
#endif

#ifdef CONFIG_PM
static const struct dev_pm_ops hideep_pm_ops = {
	.suspend = hideep_suspend,
	.resume = hideep_resume,
};
#endif

static struct i2c_driver hideep_driver = {
	.probe = hideep_probe,
	.remove = hideep_remove,
#if 1
	.id_table = hideep_dev_idtable,
#else
	.id_table = elants_i2c_id,
#endif
	.driver = {
#if 1
		.name = HIDEEP_I2C_NAME,
#else
		.name = DEVICE_NAME,
#endif
		.owner = THIS_MODULE,
#if 1
		.acpi_match_table = ACPI_PTR(hideep_acpi_id),
		.of_match_table = of_match_ptr(hideep_match_table),
#else
		.acpi_match_table = ACPI_PTR(elants_acpi_id),
		.of_match_table = of_match_ptr(elants_of_match),
#endif
#ifdef CONFIG_PM
		.pm = &hideep_pm_ops,
#endif
	},
};

static int hideep_init(void)
{
	int ret;

	ts_log_info("enter");
	ret = i2c_add_driver(&hideep_driver);
	if (ret != 0) {
		ts_log_err("unable to add i2c driver.");
	}
	return ret;
}

static void hideep_exit(void)
{
	ts_log_info("enter");
	i2c_del_driver(&hideep_driver);

	return;
}

module_init(hideep_init);
module_exit(hideep_exit);

MODULE_DESCRIPTION("Driver for HiDeep Touchscreen Controller");
MODULE_AUTHOR("anthony.kim@hideep.com");
MODULE_VERSION("1.2");
MODULE_LICENSE("GPL");
