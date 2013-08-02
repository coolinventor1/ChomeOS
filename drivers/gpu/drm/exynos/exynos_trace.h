#if !defined(_EXYNOS_TRACE_H_) || defined(TRACE_HEADER_MULTI_READ)
#define _EXYNOS_TRACE_H_

#include <linux/stringify.h>
#include <linux/types.h>
#include <linux/tracepoint.h>

#include <drm/drmP.h>

#undef TRACE_SYSTEM
#define TRACE_SYSTEM exynos
#define TRACE_SYSTEM_STRING __stringify(TRACE_SYSTEM)
#define TRACE_INCLUDE_FILE exynos_trace

/* object tracking */

TRACE_EVENT(exynos_flip_request,
	TP_PROTO(unsigned int pipe),
	TP_ARGS(pipe),

	TP_STRUCT__entry(
		__field(unsigned int, pipe)
	),

	TP_fast_assign(
		__entry->pipe = pipe;
	),

	TP_printk("pipe=%u", __entry->pipe)
);

TRACE_EVENT(exynos_flip_complete,
	TP_PROTO(unsigned int pipe),
	TP_ARGS(pipe),

	TP_STRUCT__entry(
		__field(unsigned int, pipe)
	),

	TP_fast_assign(
		__entry->pipe = pipe;
	),

	TP_printk("pipe=%u", __entry->pipe)
);

TRACE_EVENT(exynos_fake_flip_complete,
	TP_PROTO(unsigned int pipe),
	TP_ARGS(pipe),

	TP_STRUCT__entry(
		__field(unsigned int, pipe)
	),

	TP_fast_assign(
		__entry->pipe = pipe;
	),

	TP_printk("pipe=%u", __entry->pipe)
);

/*
 * exynos_page_flip_state exposes more detail of frame buffer when GPU is
 * rendering. This allows chrome://tracing to trace the states that a frame
 * buffer passes through while being flipped on particular crtc.
 *
 * There are two kinds of state transition:
 * 1. When flip_request is called when idle.
 *    (state diagram) idle -> crtc_wait_kds -> wait_apply -> wait_flip
 *                    -> on_screen -> idle
 *
 * 2. When flip_request is called when on_screen,
 *    crtc still holds kds (on_screen), for which both crtc and gpu are waiting.
 *    gpu is waiting for kds so that it can start rendering, and crtc is
 *    waiting for the same kds to be released by gpu when render completes.
 *    We use on_screen_gpu_wait_kds and crtc_wait_kds to denote
 *    these two situations, respectively.
 *    (state diagram) on_screen -> on_screen_gpu_wait_kds -> crtc_wait_kds
 *                    -> wait_apply -> wait_flip -> on_screen
 *
 * TODO(kao): These trace events describe the typical flipping cases,
 * but does not yet accurately describe the various flips scenarios
 * involving mode sets and dpms requests.
 */

TRACE_EVENT(exynos_page_flip_state,
	TP_PROTO(unsigned int pipe, unsigned int fb_id, const char *state),
	TP_ARGS(pipe, fb_id, state),

	TP_STRUCT__entry(
		__field(unsigned int, pipe)
		__field(unsigned int, fb_id)
		__field(const char *, state)
	),

	TP_fast_assign(
		__entry->pipe = pipe;
		__entry->fb_id = fb_id;
		__entry->state = state;
	),

	TP_printk("pipe=%u, fb_id=%u, state=%s",
			__entry->pipe, __entry->fb_id, __entry->state)
);

#endif /* _EXYNOS_TRACE_H_ */

/* This part must be outside protection */
#undef TRACE_INCLUDE_PATH
#define TRACE_INCLUDE_PATH .
#include <trace/define_trace.h>

