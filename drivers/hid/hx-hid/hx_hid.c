#include <linux/hid.h>
#include <uapi/linux/input.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/spi/spi.h>
#include <linux/delay.h>
#include "hx_core.h"

/**
 * hx_hid_parse() - hid-core .parse() callback
 * @hid:	hid device instance
 *
 * This function gets called during call to hid_add_device
 *
 * Return: 0 on success and non zero on error
 */
static int hx_hid_parse(struct hid_device *hid)
{
	struct himax_ts_data *ts = hid->driver_data;
	int ret;

	if (ts == NULL) {
		E("hid->driver_data is NULL");
		return -EINVAL;
	}

	ret = hid_parse_report(hid, ts->hid_rd_data.rd_data,
		ts->hid_rd_data.rd_length);
	if (ret) {
		E("failed parse report");
		return	ret;
	}
	I("rdesc parse success");
	return 0;
}

/* Empty callbacks with success return code */
static int hx_hid_start(struct hid_device *hid)
{
	I("hid start in");
	return 0;
}

static void hx_hid_stop(struct hid_device *hid)
{
	I("hid stop in");
}

static int hx_hid_open(struct hid_device *hid)
{
	I("hid open in");
	return 0;
}

static void hx_hid_close(struct hid_device *hid)
{
	I("hid stop in");
}

void hx_hid_update_info(void)
{
#if 0
	g_himax_ts->hid_info.passwd = cpu_to_be16(0xA55A);
	g_himax_ts->hid_info.cid =
		cpu_to_be16((g_hx_ic_data->vendor_cid_maj_ver << 8
			| g_hx_ic_data->vendor_cid_min_ver));
	g_himax_ts->hid_info.panel_ver = g_hx_ic_data->vendor_panel_ver;
	g_himax_ts->hid_info.fw_ver = cpu_to_be16(g_hx_ic_data->vendor_fw_ver);
	g_himax_ts->hid_info.ic_sign = (g_hx_ic_data->icid)&0xFF + '0';
	memcpy(g_himax_ts->hid_info.customer, g_hx_ic_data->vendor_cus_info,
		sizeof(g_himax_ts->hid_info.customer));
	memcpy(g_himax_ts->hid_info.project, g_hx_ic_data->vendor_proj_info,
		sizeof(g_himax_ts->hid_info.project));
	memset(g_himax_ts->hid_info.fw_major, 0,
		sizeof(g_himax_ts->hid_info.fw_major));
	memset(g_himax_ts->hid_info.fw_minor, 0,
		sizeof(g_himax_ts->hid_info.fw_minor));
	memset(g_himax_ts->hid_info.date, 0,
		sizeof(g_himax_ts->hid_info.date));
	snprintf(g_himax_ts->hid_info.ic_sign_2, sizeof(g_himax_ts->hid_info.ic_sign_2), "HX%06X-%X",
		g_hx_ic_data->icid / 0x100, g_hx_ic_data->icid % 0x100);
#endif
	memcpy(&g_himax_ts->hid_info.fw_bin_desc, &g_fw_bin_desc, sizeof(g_fw_bin_desc));
	g_himax_ts->hid_info.vid = cpu_to_be16(g_himax_ts->hid_desc.vendor_id);
	g_himax_ts->hid_info.pid = cpu_to_be16(g_himax_ts->hid_desc.product_id);
	g_himax_ts->hid_info.cfg_version = g_hx_ic_data->vendor_touch_cfg_ver;
	g_himax_ts->hid_info.disp_version = g_hx_ic_data->vendor_display_cfg_ver;
	g_himax_ts->hid_info.rx = g_hx_ic_data->HX_RX_NUM;
	g_himax_ts->hid_info.tx = g_hx_ic_data->HX_TX_NUM;
	g_himax_ts->hid_info.yres = cpu_to_be16(g_hx_ic_data->HX_Y_RES);
	g_himax_ts->hid_info.xres = cpu_to_be16(g_hx_ic_data->HX_X_RES);
	// I("HX_Y_RES = %d, HX_X_RES = %d", g_hx_ic_data->HX_Y_RES, g_hx_ic_data->HX_X_RES);
	g_himax_ts->hid_info.pt_num = g_hx_ic_data->HX_MAX_PT;
	g_himax_ts->hid_info.mkey_num = g_hx_ic_data->HX_BT_NUM;

	// firmware table parameters, use only bl part.
	g_himax_ts->hid_info.bl_mapping.cmd = HID_FW_UPDATE_BL_CMD;
	g_himax_ts->hid_info.bl_mapping.bin_start_offset = 0;
	if (g_himax_ts->pdata->dt_fw_size != 0)
		g_himax_ts->hid_info.bl_mapping.unit_sz = g_himax_ts->pdata->dt_fw_size / 1024;
	else
		g_himax_ts->hid_info.bl_mapping.unit_sz = g_hx_ic_data->flash_size / 1024;
}

static int hx_hid_get_raw_report(struct hid_device *hid, unsigned char reportnum,
			     __u8 *buf, size_t len, unsigned char report_type)
{
	struct himax_ts_data *ts = hid->driver_data;
	int ret;

	I("reportnum:%d, len:%lu, report_type:%d", reportnum, len, report_type);

	switch (reportnum) {
		case ID_CONTACT_COUNT:
			buf[1] = g_hx_ic_data->HX_MAX_PT;
			ret = len;
			break;
		case ID_CFG:
			memcpy(buf + 1, &ts->hid_info, sizeof(hx_hid_info_t));
			ret = len;
			break;
		case ID_FW_UPDATE_HANDSHAKING:
			switch(ts->hid_req_cfg.handshake_set) {
				case HID_FW_UPDATE_TYPE_BL:
					buf[1] = ts->hid_req_cfg.handshake_get;
					break;
				default:
					buf[1] = FWUP_ERROR_NO_ERROR;
					break;
			}
			ret = len;
			break;
		case ID_REG_RW:
		case ID_TOUCH_MONITOR_SEL:
		case ID_TOUCH_MONITOR:
		case ID_TOUCH_MONITOR_PARTIAL:
		case ID_FW_UPDATE:
		case ID_SELF_TEST:
		case ID_INPUT_RD_EN:
		    ret = 0;
			break;
		default:
			ret = -EINVAL;
	};

	if (ret > 0)
		I("ret:%d", ret);

	return ret;
}

static int hx_hid_load_user_firmware(uint8_t *fwdata, size_t sz)
{
	if (g_himax_ts->hid_req_cfg.fw != NULL) {
		I("free old fw");
		kfree(g_himax_ts->hid_req_cfg.fw->data);
		if (g_himax_ts->hid_req_cfg.fw->priv != NULL)
			kfree(g_himax_ts->hid_req_cfg.fw->priv);

		kfree(g_himax_ts->hid_req_cfg.fw);
		g_himax_ts->hid_req_cfg.fw = NULL;
	}

	g_himax_ts->hid_req_cfg.fw = kzalloc(sizeof(struct firmware), GFP_KERNEL);
	if (g_himax_ts->hid_req_cfg.fw == NULL) {
		E("kzalloc failed");
		return -ENOMEM;
	}

	if (g_himax_ts->pdata->dt_fw_size != 0) {
		g_himax_ts->hid_req_cfg.fw->size = g_himax_ts->pdata->dt_fw_size;
		g_himax_ts->hid_req_cfg.fw->data = kzalloc(g_himax_ts->hid_req_cfg.fw->size, GFP_KERNEL);
		if (g_himax_ts->hid_req_cfg.fw->data == NULL) {
			E("kzalloc failed");
			kfree(g_himax_ts->hid_req_cfg.fw);
			g_himax_ts->hid_req_cfg.fw = NULL;
			return -ENOMEM;
		}
		memcpy((void *)g_himax_ts->hid_req_cfg.fw->data, (void *)fwdata, g_himax_ts->hid_req_cfg.fw->size);
	} else {
		g_himax_ts->hid_req_cfg.fw->size = g_hx_ic_data->flash_size;
		g_himax_ts->hid_req_cfg.fw->data = kzalloc(g_himax_ts->hid_req_cfg.fw->size, GFP_KERNEL);
		if (g_himax_ts->hid_req_cfg.fw->data == NULL) {
			E("kzalloc failed");
			kfree(g_himax_ts->hid_req_cfg.fw);
			g_himax_ts->hid_req_cfg.fw = NULL;
			return -ENOMEM;
		}
		memcpy((void *)g_himax_ts->hid_req_cfg.fw->data, (void *)fwdata, g_himax_ts->hid_req_cfg.fw->size);
	}

	return 0;
}

static int hx_hid_set_raw_report(struct hid_device *hid, unsigned char reportnum,
					 __u8 *buf, size_t len,
					unsigned char report_type)
{
	int ret = 0;
	struct himax_ts_data *ts = g_himax_ts;

	I("reportnum:%d, len:%lu, report_type:%d", reportnum, len, report_type);

	switch (reportnum) {
		case ID_FW_UPDATE:
			ret = hx_hid_load_user_firmware(buf, len);
			if (ret < 0) {
				E("load user firmware failed");
				return ret;
			}
			ts->hid_req_cfg.processing_id = ID_FW_UPDATE;
			ts->hid_req_cfg.handshake_get = FWUP_ERROR_FLASH_PROGRAMMING;
			queue_delayed_work(ts->himax_boot_upgrade_wq, &ts->work_boot_upgrade,
				msecs_to_jiffies(0));
			break;
		case ID_FW_UPDATE_HANDSHAKING:
			ts->hid_req_cfg.processing_id = ID_FW_UPDATE_HANDSHAKING;
			ts->hid_req_cfg.handshake_set = buf[1];
			break;
		case ID_CONTACT_COUNT:
		case ID_CFG:
		case ID_REG_RW:
		case ID_TOUCH_MONITOR_SEL:
		case ID_TOUCH_MONITOR:
		case ID_TOUCH_MONITOR_PARTIAL:
		case ID_SELF_TEST:
		case ID_INPUT_RD_EN:
		    ret = 0;
			break;
		default:
			ret = -EINVAL;
	};

	return ret;
}

static int hx_raw_request(struct hid_device *hid, unsigned char reportnum,
			     __u8 *buf, size_t len, unsigned char rtype,
			     int reqtype)
{
	I("report num %d, len %lu, rtype %d, reqtype %d", reportnum, len, rtype, reqtype);
	switch (reqtype) {
	case HID_REQ_GET_REPORT:
		return hx_hid_get_raw_report(hid, reportnum, buf, len, rtype);
	case HID_REQ_SET_REPORT:
		if (buf[0] != reportnum)
			return -EINVAL;
		return hx_hid_set_raw_report(hid, reportnum, buf, len, rtype);
	default:
		return -EIO;
	}

	return -EINVAL;
}

static struct hid_ll_driver hx_hid_ll_driver = {
	.parse = hx_hid_parse,
	.start = hx_hid_start,
	.stop = hx_hid_stop,
	.open = hx_hid_open,
	.close = hx_hid_close,
	.raw_request = hx_raw_request
};

#define HX_HID_HEADER_LEN	3
#define HX_HID_COOR_LEN	84
#define HX_HID_DIFF_LEN	(4083 + 12)
#define HX_HID_MAX_INPUT_LEN  (HX_HID_HEADER_LEN + HX_HID_COOR_LEN + HX_HID_DIFF_LEN)

int hx_hid_report(struct himax_ts_data *ts, uint8_t *data, int32_t len)
{
	int ret = 0;

	if (ts->hid)
		ret = hid_input_report(ts->hid, HID_INPUT_REPORT, data, len , 1);

	return ret;
}

static int hx_hid_desc_fetch(struct himax_ts_data *ts)
{
	I("desc_length:           %d", ts->hid_desc.desc_length);
	I("bcd_version:           0x%x", ts->hid_desc.bcd_version);
	I("report_desc_length:    %d", ts->hid_desc.report_desc_lenght);
	I("max_input_length:      %d", ts->hid_desc.max_input_length);
	I("max_output_length:     %d", ts->hid_desc.max_output_length);
	I("max fragment length:   %d", ts->hid_desc.max_fragment_length);
	I("vendor_id:             0x%x", ts->hid_desc.vendor_id);
	I("product_id:            0x%x", ts->hid_desc.product_id);
	I("version_id:            0x%x", ts->hid_desc.version_id);
	I("flags:                 0x%x", ts->hid_desc.flags);

	return 0;
}

/**
 * hx_hid_probe() - hid register ll driver
 * @cd:	Client data pointer
 *
 * This function is used to allocate and add HID device.
 *
 * Return: 0 on success, non zero on error
 */
int hx_hid_probe(struct himax_ts_data *ts)
{
	int ret;
	struct hid_device *hid = NULL;

	ret = hx_hid_desc_fetch(ts);
	if (ret) {
		E("failed get hid desc");
		return ret;
	}

	if (hid) {
		hid_destroy_device(hid);
		hid = NULL;
	}

	hid = hid_allocate_device();
	if (IS_ERR(hid)) {
		ret = PTR_ERR(hid);
		return	-ENOMEM;
	}

	hid->driver_data = ts;
	hid->ll_driver = &hx_hid_ll_driver;
	hid->bus = BUS_SPI;
	hid->dev.parent = &ts->spi->dev;

	hid->version = ts->hid_desc.bcd_version;
	hid->vendor = ts->hid_desc.vendor_id;
	hid->product = ts->hid_desc.product_id;
	snprintf(hid->name, sizeof(hid->name), "%s %04X:%04X", "hid-hxtp",
		hid->vendor, hid->product);

	ret = hid_add_device(hid);
	if (ret) {
		E("failed add hid device");
		goto err_hid_data;
	}
	I("hid init success");
	ts->hid = hid;
	return 0;

err_hid_data:
	hid_destroy_device(hid);
	return ret;
}

/**
 * hx_hid_remove() - Remove registered hid device
 * @cd:	client data pointer
 *
 * This function is used to destroy allocatd HID device.
 */
void hx_hid_remove(struct himax_ts_data *ts)
{
	hid_destroy_device(ts->hid);

	if (ts->hid_req_cfg.fw != NULL) {
		I("free fw");
		kfree(ts->hid_req_cfg.fw->data);
		if (ts->hid_req_cfg.fw->priv != NULL)
			kfree(ts->hid_req_cfg.fw->priv);

		kfree(ts->hid_req_cfg.fw);
		ts->hid_req_cfg.fw = NULL;
	}
}
