/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2018 MediaTek Inc.
 *
 * Author: Frederic Chen <frederic.chen@mediatek.com>
 *
 */

#ifndef _MTK_IMGSYS_DEV_H_
#define _MTK_IMGSYS_DEV_H_

#include <linux/completion.h>
#include <linux/types.h>
#include <linux/time.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/platform_device.h>
#include <linux/pm_opp.h>
#include <linux/regulator/consumer.h>
#include <media/v4l2-ctrls.h>
#include <media/v4l2-subdev.h>
#include <media/v4l2-device.h>
#include <linux/videodev2.h>
#include <media/videobuf2-core.h>
#include <media/videobuf2-v4l2.h>

#include "mtk_header_desc.h"
#include "mtk_imgsys-work_buf.h"
#include "mtk_imgsys-module.h"
#include "mtk-img-ipi.h"

#define MTK_IMGSYS_MEDIA_MODEL_NAME	"MTK-ISP-DIP-V4L2"

#define MTK_IMGSYS_OUTPUT_MIN_WIDTH			1U
#define MTK_IMGSYS_OUTPUT_MIN_HEIGHT		1U
#define MTK_IMGSYS_OUTPUT_MAX_WIDTH			5376U
#define MTK_IMGSYS_OUTPUT_MAX_HEIGHT		4032U

#define MTK_IMGSYS_CAPTURE_MIN_WIDTH		1U
#define MTK_IMGSYS_CAPTURE_MIN_HEIGHT		1U
#define MTK_IMGSYS_CAPTURE_MAX_WIDTH		5376U
#define MTK_IMGSYS_CAPTURE_MAX_HEIGHT		4032U

/**
 * MTK_IMGSYS_JOB_TIMEOUT_IN_IN_MSEC - Defines the job timeout in milliseconds.
 * 
 * This macro calculates the timeout for image system jobs based on the frame rate
 * (30 frames per second) and the number of working buffers. The timeout is set to 
 * three times the duration of all working buffers.
 */
#define MTK_IMGSYS_JOB_TIMEOUT_IN_IN_MSEC	(1000 / 30 * IMGSYS_WORKING_BUF_NUM * 3)

#define MTK_IMGSYS_GCE_CB_MAX_WORK_ITEMS	60

enum mtk_imgsys_gce_cb_work_state {
	WORK_INIT,
	WORK_ALLOC,
	WORK_COMPLETED,
	WORK_FREE
};

/**
 * struct mtk_imgsys_dev_format - Device format for MediaTek Image System
 * @fmt: Pointer to the image system format structure
 * @align: Alignment requirement
 * @scan_align: Scan alignment requirement
 *
 * This structure defines the format used by the MediaTek Image System device.
 * It includes a pointer to the format structure, and alignment and scan
 * alignment requirements.
 */
struct mtk_imgsys_dev_format {
	const struct mtk_imgsys_format *fmt;
	u32 align;
	u32 scan_align;
};

struct mtk_imgsys_dev_buffer {
	struct vb2_v4l2_buffer vbb;
	struct v4l2_format fmt;
	const struct mtk_imgsys_dev_format *dev_fmt;
	dma_addr_t isp_daddr[VB2_MAX_PLANES];
	dma_addr_t scp_daddr[VB2_MAX_PLANES];
	struct mtk_imgsys_crop crop;
	struct v4l2_rect compose;
	__u32 rotation;
	__u32 hflip;
	__u32 vflip;
	__u32 resize_ratio;
	__u32 dataofst;
	struct list_head list;
};

/**
 * struct mtk_imgsys_pipe_desc - Description of an image processing pipeline
 * @name: Name of the pipeline
 * @id: Identifier for the pipeline
 * @queue_descs: Pointer to an array of video device descriptors
 * @total_queues: Total number of queues in the pipeline
 *
 * This structure describes an image processing pipeline within the MediaTek
 * image system. It includes the name and identifier of the pipeline, and
 * an array of video device descriptors along with the total number of queues.
 */
struct mtk_imgsys_pipe_desc {
	char *name;
	int id;
	struct mtk_imgsys_video_device_desc *queue_descs;
	int total_queues;
};

/**
 * struct mtk_imgsys_video_device_desc - Description of a video device
 * @id: Identifier for the video device
 * @name: Name of the video device
 * @buf_type: Buffer type used by the video device
 * @cap: Capabilities of the video device
 * @smem_alloc: Using the smem_dev as alloc device or not
 * @supports_ctrls: Flag indicating if the device supports controls
 * @fmts: Pointer to an array of supported formats
 * @num_fmts: Number of supported formats
 * @description: Description of the video device
 * @default_width: Default width of the video frames
 * @default_height: Default height of the video frames
 * @dma_port: DMA port used by the video device
 * @frmsizeenum: Pointer to an array of frame size enumerations
 * @flags: Additional flags for the video device
 *
 * This structure describes a video device within the MediaTek image system.
 * It includes various properties such as the identifier, name, buffer type,
 * capabilities, supported formats, and other relevant details.
 */
struct mtk_imgsys_video_device_desc {
	int id;
	char *name;
	u32 buf_type;
	u32 cap;
	int smem_alloc;
	int supports_ctrls;
	const struct mtk_imgsys_dev_format *fmts;
	int num_fmts;
	char *description;
	int default_width;
	int default_height;
	unsigned int dma_port;
	const struct v4l2_frmsizeenum *frmsizeenum;
	u32 flags;
};

/**
 * struct mtk_imgsys_dev_queue - Device queue structure for image system
 * @vbq: VB2 queue structure
 * @lock: Mutex to serialize vb2 queue and video device operations
 * @dev_fmt: Pointer to the device format structure
 *
 * This structure defines the device queue for the image system, including the VB2 queue,
 * a mutex for serializing operations, and a pointer to the device format.
 */
struct mtk_imgsys_dev_queue {
	struct vb2_queue vbq;
	struct mutex lock;
	const struct mtk_imgsys_dev_format *dev_fmt;
};

struct mtk_imgsys_video_device {
	struct video_device vdev;
	struct mtk_imgsys_dev_queue dev_q;
	struct v4l2_format vdev_fmt;
	struct media_pad vdev_pad;
	struct v4l2_mbus_framefmt pad_fmt;
	struct v4l2_ctrl_handler ctrl_handler;
	struct v4l2_ctrl *resize_ratio_ctrl;
	u32 flags;//[OOO] Link attribute flags, e.g. MEDIA_LNK_FL_ENABLED
	const struct mtk_imgsys_video_device_desc *desc;
	struct list_head buf_list;
	struct v4l2_rect crop;
	struct v4l2_rect compose;
	int rotation;
	bool vflip;
	bool hflip;
	int resize_ratio;
	/* protect the in-device buffer list */
	spinlock_t buf_list_lock;
};

struct mtk_imgsys_pipe {
	struct mtk_imgsys_dev *imgsys_dev;
	struct mtk_imgsys_video_device *nodes;
	unsigned long long nodes_streaming;
	unsigned long long nodes_enabled;
	int streaming;
	struct media_pad *subdev_pads;
	struct media_pipeline pipeline;
	struct v4l2_subdev subdev;
	struct v4l2_subdev_fh *fh;
	atomic_t pipe_job_sequence;
	struct list_head pipe_job_pending_list;
	int num_pending_jobs;
	/* protect pipe_job_pending_list and num_pending_jobs */
	spinlock_t pending_job_lock;
	struct list_head pipe_job_running_list;
	/* protect pipe_job_running_list */
	spinlock_t running_job_lock;
	int num_jobs;
	/* Serializes pipe's stream on/off and buffers enqueue operations */
	struct mutex lock;
	const struct mtk_imgsys_pipe_desc *desc;
};

typedef void (*debug_dump)(struct mtk_imgsys_dev *imgsys_dev,
			   const struct module_ops *imgsys_modules,
			   int imgsys_module_num,
			   unsigned int hw_comb);

/**
 * struct mtk_imgsys_dev - MediaTek Image System Device Structure
 * @dev: Pointer to the device structure.
 * @imgsys_resource: Resource descriptor for image system hardware.
 * @mdev: Media device structure for media controller framework integration.
 * @v4l2_dev: V4L2 device structure for video device operations.
 * @imgsys_pipe: Image system pipeline configuration structure.
 * @clks: Array of clock bulk data for managing multiple clocks.
 * @num_clks: Number of clocks in the clock array.
 * @num_mods: Number of modules in the image system.
 * @composer_wq: Workqueue for composing tasks in image processing.
 * @runner_wq: Workqueue for running tasks in image processing.
 * @larbs: Array of device pointers for managing larb (local arbiter).
 * @num_larbs: Number of larbs in the system.
 * @gcecb_wq: Workqueue for handling GCE callback tasks.
 * @work_pool: Pool of GCE callback work structures.
 * @scp: Pointer to the SCP (System Control Processor) structure.
 * @rproc_handle: Handle for remote processor interface.
 * @smem_dev: Device structure for shared memory operations.
 * @working_bufs: Array of hardware working buffers.
 * @free_working_bufs: List of free working buffers.
 * @imgsys_enqueue_cnt: Atomic counter for enqueued image system requests.
 * @stream_cnt: Counter for active streams, increased on stream on.
 * @hw_op_lock: Mutex for serializing hardware operations.
 * @sem: Semaphore to limit the maximum number of requests sent to SCP.
 * @cust_pipes: Pointer to custom pipeline descriptors.
 * @modules: Pointer to image system module operations.
 * @flushing_waitq: Wait queue for flushing operations.
 * @num_composing: Atomic counter for tracking composing operations.
 * @init_kref: Reference counter for initialization tracking.
 * @dump: Debug dump structure for logging and diagnostics.
 */
struct mtk_imgsys_dev {
	/* Device and Resource Information */
	struct device *dev;
	struct resource *imgsys_resource;
	/* Media and V4L2 Device Management */
	struct media_device mdev;
	struct v4l2_device v4l2_dev;
	struct mtk_imgsys_pipe imgsys_pipe;
	/* Clock Information */
	struct clk_bulk_data *clks;
	int num_clks;
	int num_mods;
	/* Workqueues */
	struct workqueue_struct *composer_wq;
	struct workqueue_struct *runner_wq;
	 /* LARB (Local Arbitration) Control */
	struct device **larbs;
	unsigned int num_larbs;
	/* GCE (Generic Command Engine) Callback Workqueue */
	struct workqueue_struct *gcecb_wq;
	struct gce_cb_work_pool *work_pool;
	/* SCP (System Control Processor) Integration */
	struct mtk_scp *scp;
	struct rproc *rproc_handle;
	struct device *smem_dev;
	/* Working Buffers */
	struct mtk_imgsys_hw_working_buf *working_bufs;
	struct mtk_imgsys_hw_working_buf_list free_working_bufs;
	/* Enqueued Frame Counter */
	atomic_t imgsys_enqueue_cnt;
	/* Active Streams Counter */
	int stream_cnt;
	/* Synchronization and Control */
	struct mutex hw_op_lock;
	struct semaphore sem;
	/* Custom Pipes and Modules */
	const struct mtk_imgsys_pipe_desc *cust_pipes;
	const struct module_ops *modules;
	/* Flow Control */
	wait_queue_head_t flushing_waitq;
	atomic_t num_composing;
	struct kref init_kref;
	/* Debugging */
	debug_dump dump;
};

struct gce_cb_work {
	struct work_struct work;
	atomic_t state;
	u32 work_idx;
	u32 reqfd;
	void *req_sbuf_kva;
	void *pipe;
	struct list_head list;
	wait_queue_head_t wait_queue;
};

struct gce_cb_work_pool {
	struct gce_cb_work work_items[MTK_IMGSYS_GCE_CB_MAX_WORK_ITEMS];
	struct list_head free_list;
	spinlock_t lock; /* protect the free_list */
};

struct req_frameparam {
	u32		index;
	u32		frame_no;
	u64		timestamp;
	u8		state;
	u8		num_inputs;
	u8		num_outputs;
} __packed;

struct mtk_imgsys_request {
	struct media_request req;
	struct mtk_imgsys_pipe *imgsys_pipe;
	int id;
	struct mtk_imgsys_dev_buffer **buf_map;
	struct list_head list;
	struct req_frameparam img_fparam;
	struct work_struct composer_work;
	struct work_struct runner_work;
	struct mtk_imgsys_hw_working_buf *working_buf;
	struct swfrm_info *swfrm_info;
	atomic_t buf_count;
	int request_fd;
};

/**
 * struct swfrm_info - Information about software frame
 * @req_sbuf_goft: GCE buffer offset
 * @req_sbuf_kva: GCE buffer virtual address
 * @swfrminfo_ridx: Ring index of the swfrminfo (referenced by SCP)
 * @request_fd: Enqueued request file descriptor in V4L2 kernel framework
 * @request_no: Request number from middleware
 * @frame_no: Frame number from middleware
 * @frm_owner: Frame owner identifier from middleware
 * @fps: Frames per second
 * @cb_frmcnt: Frame counter
 * @total_taskcnt: Total task count
 * @req_vaddr: Kernel request virtual address
 * @sync_id: Synchronization identifier for camera/image synchronization
 * @total_frmnum: Total frame number in the current request
 * @user_info: Array of user information from SCP to kernel
 * @is_earlycb: Indicates if the request is separated by early callback hint
 * @earlycb_idx: Frame index for early callback
 * @is_lastfrm: Indicates if the request is separated by last frame
 * @group_id: Group identifier for selecting GCE thread
 * @req: Pointer to mtk_imgsys_request
 * @pipe: Pointer to pipe mtk_imgsys_pipe
 * @fail_uinfo_idx: Failed index in user_info
 * @hw_hang: Indicates if the current failure is caused by hardware hang
 * @ndd_swfrm_info: Pointer to NDD (Normal data dump) software frame information
 *
 * This structure contains detailed information about a software frame,
 * including various identifiers, addresses, and status flags.
 */
struct swfrm_info {
	u32 req_sbuf_goft;
	void *req_sbuf_kva;
	int swfrminfo_ridx;
	int request_fd;
	int request_no;
	int frame_no;
	u64 frm_owner;
	int fps;
	int cb_frmcnt;
	int total_taskcnt;
	u64 req_vaddr;
	int sync_id;
	int total_frmnum;
	struct img_swfrm_info user_info[TMAX];
	u8 is_earlycb;
	int earlycb_idx;
	u8 is_lastfrm;
	s8 group_id;
	void *req;
	void *pipe;
	u32 fail_uinfo_idx;
	s8 hw_hang;
	void *ndd_swfrm_info;
} __attribute((__packed__));

void mtk_imgsys_dev_v4l2_release(struct mtk_imgsys_dev *imgsys_dev);

int mtk_imgsys_pipe_v4l2_register(struct mtk_imgsys_pipe *pipe,
				  struct media_device *media_dev,
				  struct v4l2_device *v4l2_dev);

void mtk_imgsys_pipe_v4l2_unregister(struct mtk_imgsys_pipe *pipe);

int mtk_imgsys_pipe_init(struct mtk_imgsys_dev *imgsys_dev,
			 struct mtk_imgsys_pipe *pipe,
			 const struct mtk_imgsys_pipe_desc *setting);

int mtk_imgsys_pipe_release(struct mtk_imgsys_pipe *pipe);

struct mtk_imgsys_request *
mtk_imgsys_pipe_get_running_job(struct mtk_imgsys_pipe *pipe, int id);

void mtk_imgsys_pipe_remove_job(struct mtk_imgsys_request *req);

int mtk_imgsys_pipe_next_job_id(struct mtk_imgsys_pipe *pipe);

void mtk_imgsys_pipe_debug_job(struct mtk_imgsys_pipe *pipe,
			       struct mtk_imgsys_request *req);

void mtk_imgsys_pipe_job_finish(struct mtk_imgsys_request *req,
				enum vb2_buffer_state vbf_state);

const struct mtk_imgsys_dev_format *
mtk_imgsys_pipe_find_fmt(struct mtk_imgsys_pipe *pipe,
			 struct mtk_imgsys_video_device *node,
			 u32 format);

void mtk_imgsys_pipe_try_fmt(struct mtk_imgsys_video_device *node,
			     struct v4l2_format *fmt,
			     const struct v4l2_format *ufmt,
			     const struct mtk_imgsys_dev_format *dfmt);

void mtk_imgsys_pipe_load_default_fmt(struct mtk_imgsys_pipe *pipe,
				      struct mtk_imgsys_video_device *node,
				      struct v4l2_format *fmt_to_fill);

void mtk_imgsys_singledevice_ipi_params_config(struct mtk_imgsys_request *req);

void mtk_imgsys_pipe_try_enqueue(struct mtk_imgsys_pipe *pipe);

void mtk_imgsys_hw_enqueue(struct mtk_imgsys_dev *imgsys_dev,
			   struct mtk_imgsys_request *req);

int mtk_imgsys_hw_streamoff(struct mtk_imgsys_pipe *pipe);

int mtk_imgsys_hw_streamon(struct mtk_imgsys_pipe *pipe);

static inline struct mtk_imgsys_pipe*
mtk_imgsys_dev_get_pipe(struct mtk_imgsys_dev *imgsys_dev)
{
	return &imgsys_dev->imgsys_pipe;
}

static inline struct mtk_imgsys_video_device*
mtk_imgsys_file_to_node(struct file *file)
{
	return container_of(video_devdata(file),
			    struct mtk_imgsys_video_device, vdev);
}

static inline struct mtk_imgsys_pipe*
mtk_imgsys_subdev_to_pipe(struct v4l2_subdev *sd)
{
	return container_of(sd, struct mtk_imgsys_pipe, subdev);
}

static inline struct mtk_imgsys_dev*
mtk_imgsys_mdev_to_dev(struct media_device *mdev)
{
	return container_of(mdev, struct mtk_imgsys_dev, mdev);
}

static inline struct mtk_imgsys_video_device*
mtk_imgsys_vbq_to_node(struct vb2_queue *vq)
{
	return container_of(vq, struct mtk_imgsys_video_device, dev_q.vbq);
}

static inline struct mtk_imgsys_dev_buffer*
mtk_imgsys_vb2_buf_to_dev_buf(struct vb2_buffer *vb)
{
	return container_of(vb, struct mtk_imgsys_dev_buffer, vbb.vb2_buf);
}

static inline struct mtk_imgsys_request*
mtk_imgsys_media_req_to_imgsys_req(struct media_request *req)
{
	return container_of(req, struct mtk_imgsys_request, req);
}

static inline struct mtk_imgsys_request*
mtk_imgsys_composer_work_to_req(struct work_struct *composer_work)
{
	return container_of(composer_work, struct mtk_imgsys_request, composer_work);
}

static inline struct mtk_imgsys_request*
mtk_imgsys_runner_work_to_req(struct work_struct *runner_work)
{
	return container_of(runner_work, struct mtk_imgsys_request, runner_work);
}

static inline int mtk_imgsys_buf_is_meta(u32 type)
{
	return type == V4L2_BUF_TYPE_META_CAPTURE ||
	       type == V4L2_BUF_TYPE_META_OUTPUT;
}

static inline int mtk_imgsys_pipe_get_pipe_from_job_id(int id)
{
	return (id >> 16) & 0x0000FFFF;
}

int gce_cb_work_pool_init(struct mtk_imgsys_dev *imgsys_dev);
struct gce_cb_work *gce_cb_work_allocate(struct gce_cb_work_pool *pool);
void gce_cb_work_free(struct gce_cb_work_pool *pool, struct gce_cb_work *gwork);
void gce_cb_work_pool_release(struct mtk_imgsys_dev *imgsys_dev);

int mtk_imgsys_hw_working_buf_pool_init(struct mtk_imgsys_dev *imgsys_dev);
void mtk_imgsys_hw_working_buf_pool_release(struct mtk_imgsys_dev *imgsys_dev);

#endif /* _MTK_IMGSYS_DEV_H_ */
