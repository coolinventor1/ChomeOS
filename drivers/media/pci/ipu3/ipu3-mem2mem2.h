/*
 * Copyright (c) 2017 Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version
 * 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#ifndef __IPU3_MEM2MEM2_H
#define __IPU3_MEM2MEM2_H

#include <media/v4l2-device.h>
#include <media/videobuf2-v4l2.h>


/**
 * struct ipu3_mem2mem2_node - represent the CSS instance
 * each node registers as video device and maintains its
 * own vb2_queue.
 */
struct ipu3_mem2mem2_node {
	/* Public fields, fill before registering */
	const char *name;
	bool output;		/* Frames to the driver? */
	bool immutable;		/* Can not be enabled/disabled */
	bool enabled;
	int queued;		/* Buffers already queued */
	struct v4l2_format vdev_fmt;	/* Currently set format */

	/* Private fields */
	struct video_device vdev;
	struct media_pad vdev_pad;
	struct v4l2_mbus_framefmt pad_fmt[2];
	struct vb2_queue vbq;
	struct list_head buffers;
	struct mutex lock;
	atomic_t sequence;
};

/**
 * struct ipu3_mem2mem2_device - mem2mem device
 * this is the top level helper struct used by parent PCI device
 * to bind everything together for media operations.
 */
struct ipu3_mem2mem2_device {
	/* Public fields, fill before registering */
	const char *name;
	const char *model;
	struct device *dev;
	int num_nodes;
	struct ipu3_mem2mem2_node *nodes;
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	void *vb2_alloc_ctx;
#else
	struct device *vb2_alloc_dev;
#endif
	const struct vb2_mem_ops *vb2_mem_ops;
	const struct ipu3_mem2mem2_ops *ops;
	unsigned int buf_struct_size;
	bool streaming;		/* Public read only */
	struct v4l2_ctrl_handler *ctrl_handler;

	/* Private fields */
	struct v4l2_device v4l2_dev;
	struct media_device media_dev;
	struct media_pipeline pipeline;
	struct v4l2_subdev subdev;
	struct media_pad *subdev_pads;
	struct v4l2_file_operations v4l2_file_ops;
};

struct ipu3_mem2mem2_buffer {
	/* Public fields */
	struct vb2_v4l2_buffer vbb;	/* Must be the first field */

	/* Private fields */
	struct list_head list;
};

/**
 * struct ipu3_mem2mem2_ops - mem2mem2 ops
 * defines buffer handling and other driver specific
 * callback APIs like set format and start stream.
 */
struct ipu3_mem2mem2_ops {
	struct module *owner;

	int (*fmt)(struct ipu3_mem2mem2_device *m2m2_dev,
		int node, struct v4l2_format *f, bool try);
	int (*g_selection)(struct ipu3_mem2mem2_device *m2m2_dev,
		int node, struct v4l2_selection *s);
	int (*s_selection)(struct ipu3_mem2mem2_device *m2m2_dev,
		int node, struct v4l2_selection *s);
	int (*buf_init)(struct ipu3_mem2mem2_device *m2m2_dev,
			int node, struct vb2_buffer *vb);
	int (*buf_prepare)(struct ipu3_mem2mem2_device *m2m2_dev,
			int node, struct vb2_buffer *vb);
	void (*buf_queue)(struct ipu3_mem2mem2_device *m2m2_dev,
			int node, struct vb2_buffer *vb);
	void (*buf_finish)(struct ipu3_mem2mem2_device *m2m2_dev,
			int node, struct vb2_buffer *vb);
	void (*buf_cleanup)(struct ipu3_mem2mem2_device *m2m2_dev,
			int node, struct vb2_buffer *vb);

	int (*s_stream)(struct ipu3_mem2mem2_device *m2m2_dev, int enable);
};

int ipu3_mem2mem2_register(struct ipu3_mem2mem2_device *m2m2_dev);
int ipu3_mem2mem2_unregister(struct ipu3_mem2mem2_device *m2m2_dev);
void ipu3_mem2mem2_buffer_done(struct vb2_buffer *vb,
			       enum vb2_buffer_state state);

#endif
