// SPDX-License-Identifier: GPL-2.0
// Copyright (C) 2019 Intel Corporation

#include <linux/module.h>
#include <linux/device.h>
#include <linux/delay.h>
#include "ipu-isys.h"
#include "ipu-wrapper.h"
#include <ia_css_isysapi.h>
#include <regmem_access.h>
#include <vied_nci_tunit_config_dep.h>
#include <vied_nci_tunit_global.h>
#include <ipu_device_cell_properties.h>

#include "ipu-platform.h"

#define ipu_lib_call_notrace_unlocked(func, isys, ...)		\
	({								\
		int rval;						\
									\
		rval = -ia_css_isys_##func((isys)->fwcom, ##__VA_ARGS__); \
									\
		rval;							\
	})

#define ipu_lib_call_notrace(func, isys, ...)		\
	({							\
		int rval;					\
								\
		mutex_lock(&(isys)->lib_mutex);			\
								\
		rval = ipu_lib_call_notrace_unlocked(	\
			func, isys, ##__VA_ARGS__);		\
								\
		mutex_unlock(&(isys)->lib_mutex);		\
								\
		rval;						\
	})

#define ipu_lib_call(func, isys, ...)				\
	({								\
		int rval;						\
		dev_dbg(&(isys)->adev->dev, "hostlib: libcall %s\n", #func); \
		rval = ipu_lib_call_notrace(func, isys, ##__VA_ARGS__); \
									\
		rval;							\
	})

static int wrapper_init_done;

int ipu_fw_isys_close(struct ipu_isys *isys)
{
	struct device *dev = &isys->adev->dev;
	int timeout = IPU_ISYS_TURNOFF_TIMEOUT;
	int rval;

	/*
	 * Ask library to stop the isys fw. Actual close takes
	 * some time as the FW must stop its actions including code fetch
	 * to SP icache.
	 */
	rval = ipu_lib_call(device_close, isys);
	if (rval)
		dev_err(dev, "Device close failure: %d\n", rval);

	/* release probably fails if the close failed. Let's try still */
	do {
		usleep_range(IPU_ISYS_TURNOFF_DELAY_US,
				2 * IPU_ISYS_TURNOFF_DELAY_US);
		rval = ipu_lib_call_notrace(device_release, isys, 0);
		timeout--;
	} while (rval != 0 && timeout);

	if (!rval)
		isys->fwcom = NULL; /* No further actions needed */
	else
		dev_err(dev, "Device release time out %d\n", rval);
	return rval;
}
EXPORT_SYMBOL_GPL(ipu_fw_isys_close);

int ipu_fw_isys_init(struct ipu_isys *isys,
					unsigned int num_streams)
{
	int retry = IPU_ISYS_OPEN_RETRY;
	unsigned int i;

	struct ia_css_isys_device_cfg_data isys_cfg = {
		.driver_sys = {
			.ssid = ISYS_SSID,
			.mmid = ISYS_MMID,
			.num_send_queues = clamp_t(
				unsigned int, num_streams, 1,
				IPU_ISYS_NUM_STREAMS),
			.num_recv_queues = IPU_ISYS_NUM_RECV_QUEUE,
			.send_queue_size = IPU_ISYS_SIZE_SEND_QUEUE,
			.recv_queue_size = IPU_ISYS_SIZE_RECV_QUEUE,
			.icache_prefetch = isys->icache_prefetch,
		},
	};
	struct device *dev = &isys->adev->dev;
	unsigned int dmem_addr;
	int rval;

	if (!wrapper_init_done) {
		wrapper_init_done = true;
		ipu_wrapper_init(ISYS_MMID, &isys->adev->dev,
					isys->pdata->base);

		ipu_wrapper_init(BUTTRESS_MMID, &isys->adev->dev,
					isys->adev->isp->base);
	}

	/*
	 * SRAM partitioning. Initially equal partitioning is set
	 * TODO: Fine tune the partitining based on the stream pixel load
	 */
	for (i = 0; i < min(IPU_NOF_SRAM_BLOCKS_MAX,
			    NOF_SRAM_BLOCKS_MAX); i++) {
		if (i < isys_cfg.driver_sys.num_send_queues)
			isys_cfg.buffer_partition.num_gda_pages[i] =
				(IPU_DEVICE_GDA_NR_PAGES *
				 IPU_DEVICE_GDA_VIRT_FACTOR) /
				isys_cfg.driver_sys.num_send_queues;
		else
			isys_cfg.buffer_partition.num_gda_pages[i] = 0;
	}

	/*
	 * Disable tunit configuration by FW.
	 * This feature is used to configure tunit in secure mode.
	 */
	dmem_addr = ipu_device_cell_memory_address(SPC0, IPU_DEVICE_CELL_DMEM);
	regmem_store_32(dmem_addr, TUNIT_CFG_DWR_REG,
			TUNIT_MAGIC_PATTERN, isys_cfg.driver_sys.ssid);
	rval = -ia_css_isys_device_open(&isys->fwcom, &isys_cfg);
	if (rval < 0) {
		dev_err(dev, "isys device open failed %d\n", rval);
		return rval;
	}

	do {
		usleep_range(IPU_ISYS_OPEN_TIMEOUT_US,
			     IPU_ISYS_OPEN_TIMEOUT_US + 10);
		rval = ipu_lib_call(device_open_ready, isys);
		if (!rval)
			break;
		retry--;
	} while (retry > 0);

	if (!retry && rval) {
		dev_err(dev, "isys device open ready failed %d\n", rval);
		ipu_fw_isys_close(isys);
	}

	return rval;
}
EXPORT_SYMBOL_GPL(ipu_fw_isys_init);

void ipu_fw_isys_cleanup(struct ipu_isys *isys)
{
	ipu_lib_call(device_release, isys, 1);
	isys->fwcom = NULL;
}
EXPORT_SYMBOL_GPL(ipu_fw_isys_cleanup);

struct ipu_fw_isys_resp_info_abi *ipu_fw_isys_get_resp(
	void *context, unsigned int queue,
	struct ipu_fw_isys_resp_info_abi *response)
{
	struct ia_css_isys_resp_info apiresp;
	int rval;

	rval = -ia_css_isys_stream_handle_response(context, &apiresp);
	if (rval < 0)
		return NULL;

	response->buf_id = 0;
	response->type = apiresp.type;
	response->timestamp[0] = apiresp.timestamp[0];
	response->timestamp[1] = apiresp.timestamp[1];
	response->stream_handle = apiresp.stream_handle;
	response->error_info.error = (enum ipu_fw_isys_error) apiresp.error;
	response->error_info.error_details = apiresp.error_details;
	response->pin.out_buf_id = apiresp.pin.out_buf_id;
	response->pin.addr = apiresp.pin.addr;
	response->pin_id = apiresp.pin_id;

	return response;
}
EXPORT_SYMBOL_GPL(ipu_fw_isys_get_resp);

void ipu_fw_isys_put_resp(void *context, unsigned int queue)
{
	/* Nothing to do here really */
}
EXPORT_SYMBOL_GPL(ipu_fw_isys_put_resp);

int ipu_fw_isys_simple_cmd(struct ipu_isys *isys,
					  const unsigned int stream_handle,
					  enum ipu_fw_isys_send_type send_type)
{
	int rval;

	switch (send_type) {
	case IPU_FW_ISYS_SEND_TYPE_STREAM_START:
		rval = ipu_lib_call(stream_start, isys, stream_handle,
					   NULL);
		break;
	case IPU_FW_ISYS_SEND_TYPE_STREAM_FLUSH:
		rval = ipu_lib_call(stream_flush, isys, stream_handle);
		break;
	case IPU_FW_ISYS_SEND_TYPE_STREAM_STOP:
		rval = ipu_lib_call(stream_stop, isys, stream_handle);
		break;
	case IPU_FW_ISYS_SEND_TYPE_STREAM_CLOSE:
		rval = ipu_lib_call(stream_close, isys, stream_handle);
		break;
	default:
		BUG();
	}
	return rval;
}
EXPORT_SYMBOL_GPL(ipu_fw_isys_simple_cmd);

static void resolution_abi_to_api(const struct ipu_fw_isys_resolution_abi *abi,
				  struct ia_css_isys_resolution *api)
{
	api->width = abi->width;
	api->height = abi->height;
}

static void output_pin_payload_abi_to_api(
	struct ipu_fw_isys_output_pin_payload_abi *abi,
	struct ia_css_isys_output_pin_payload *api)
{
	api->out_buf_id = abi->out_buf_id;
	api->addr = abi->addr;
	api->compress = abi->compress;
}

static void output_pin_info_abi_to_api(
	struct ipu_fw_isys_output_pin_info_abi *abi,
	struct ia_css_isys_output_pin_info *api)
{
	api->input_pin_id = abi->input_pin_id;
	resolution_abi_to_api(&abi->output_res, &api->output_res);
	api->stride = abi->stride;
	api->pt = abi->pt;
	api->watermark_in_lines = abi->watermark_in_lines;
	api->send_irq = abi->send_irq;
	api->ft = abi->ft;
	api->reserve_compression = abi->reserve_compression;
	api->payload_buf_size = abi->payload_buf_size;
	memcpy(api->ts_offsets, abi->ts_offsets, sizeof(api->ts_offsets));
	api->s2m_pixel_soc_pixel_remapping = abi->s2m_pixel_soc_pixel_remapping;
	api->csi_be_soc_pixel_remapping = abi->csi_be_soc_pixel_remapping;
	api->snoopable = abi->snoopable;
	api->error_handling_enable = abi->error_handling_enable;
	api->sensor_type = abi->sensor_type;
}

static void input_pin_info_abi_to_api(
	struct ipu_fw_isys_input_pin_info_abi *abi,
	struct ia_css_isys_input_pin_info *api)
{
	resolution_abi_to_api(&abi->input_res, &api->input_res);
	api->dt = abi->dt;
	api->mipi_store_mode = abi->mipi_store_mode;
	api->mapped_dt = abi->mapped_dt;
	api->mipi_decompression = abi->mipi_decompression;
	api->crop_first_and_last_lines = abi->crop_first_and_last_lines;
}

static void cropping_abi_to_api(struct ipu_fw_isys_cropping_abi *abi,
				struct ia_css_isys_cropping *api)
{
	api->top_offset = abi->top_offset;
	api->left_offset = abi->left_offset;
	api->bottom_offset = abi->bottom_offset;
	api->right_offset = abi->right_offset;
}

static void stream_cfg_abi_to_api(struct ipu_fw_isys_stream_cfg_data_abi *abi,
				  struct ia_css_isys_stream_cfg_data *api)
{
	unsigned int i;

	api->src = abi->src;
	api->vc = abi->vc;
	api->isl_use = abi->isl_use;
	api->compfmt = abi->compfmt;

	cropping_abi_to_api(&abi->crop, &api->crop[0]);

	api->send_irq_sof_discarded = abi->send_irq_sof_discarded;
	api->send_irq_eof_discarded = abi->send_irq_eof_discarded;
	api->send_resp_sof_discarded = abi->send_irq_sof_discarded;
	api->send_resp_eof_discarded = abi->send_irq_eof_discarded;
	api->nof_input_pins = abi->nof_input_pins;
	api->nof_output_pins = abi->nof_output_pins;
	for (i = 0; i < abi->nof_input_pins; i++)
		input_pin_info_abi_to_api(&abi->input_pins[i],
					  &api->input_pins[i]);

	for (i = 0; i < abi->nof_output_pins; i++)
		output_pin_info_abi_to_api(&abi->output_pins[i],
					   &api->output_pins[i]);
}

static void frame_buff_set_abi_to_api(
	struct ipu_fw_isys_frame_buff_set_abi *abi,
	struct ia_css_isys_frame_buff_set *api)
{
	int i;

	for (i = 0; i < min(IPU_MAX_OPINS, MAX_OPINS); i++)
		output_pin_payload_abi_to_api(&abi->output_pins[i],
					      &api->output_pins[i]);

	api->send_irq_sof = abi->send_irq_sof;
	api->send_irq_eof = abi->send_irq_eof;
	api->send_irq_capture_ack = abi->send_irq_capture_ack;
	api->send_irq_capture_done = abi->send_irq_capture_done;
}

int ipu_fw_isys_complex_cmd(struct ipu_isys *isys,
					   const unsigned int stream_handle,
					   void *cpu_mapped_buf,
					   dma_addr_t dma_mapped_buf,
					   size_t size,
					   enum ipu_fw_isys_send_type send_type)
{
	union {
		struct ia_css_isys_stream_cfg_data stream_cfg;
		struct ia_css_isys_frame_buff_set buf;
	} param;
	int rval;

	memset(&param, 0, sizeof(param));

	switch (send_type) {
	case IPU_FW_ISYS_SEND_TYPE_STREAM_CAPTURE:
		frame_buff_set_abi_to_api(cpu_mapped_buf,
					  &param.buf);
		rval = ipu_lib_call(stream_capture_indication,
					   isys, stream_handle, &param.buf);
		break;
	case IPU_FW_ISYS_SEND_TYPE_STREAM_OPEN:
		stream_cfg_abi_to_api(cpu_mapped_buf, &param.stream_cfg);
		rval = ipu_lib_call(stream_open, isys, stream_handle,
					   &param.stream_cfg);
		break;
	case IPU_FW_ISYS_SEND_TYPE_STREAM_START_AND_CAPTURE:
		frame_buff_set_abi_to_api(cpu_mapped_buf,
					  &param.buf);
		rval = ipu_lib_call(stream_start, isys, stream_handle,
					   &param.buf);
		break;
	default:
		BUG();
	}

	return rval;
}
EXPORT_SYMBOL_GPL(ipu_fw_isys_complex_cmd);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Intel ipu css library");
