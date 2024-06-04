/* SPDX-License-Identifier: GPL-2.0 */
#undef TRACE_SYSTEM
#define TRACE_SYSTEM uvc_video

#if !defined(_TRACE_UVC_VIDEO_H) || defined(TRACE_HEADER_MULTI_READ)
#define _TRACE_UVC_VIDEO_H

#include <linux/tracepoint.h>
#include <media/videobuf2-v4l2.h>

DECLARE_EVENT_CLASS(uvc_video_decode,

	TP_PROTO(u32 sequence),

	TP_ARGS(sequence),

	TP_STRUCT__entry(
		__field(	unsigned int,	sequence	)
	),

	TP_fast_assign(
		__entry->sequence	= sequence;
	),

	TP_printk("sequence=%u", __entry->sequence)
);

DEFINE_EVENT(uvc_video_decode, uvc_video_decode_start,

	TP_PROTO(u32 sequence),

	TP_ARGS(sequence)
);

DEFINE_EVENT(uvc_video_decode, uvc_video_decode_end,

	TP_PROTO(u32 sequence),

	TP_ARGS(sequence)
);

#endif /* _TRACE_UVC_VIDEO_H */

/* This part must be outside protection */
#include <trace/define_trace.h>
