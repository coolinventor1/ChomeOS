#undef TRACE_SYSTEM
#define TRACE_SYSTEM reservation

#if !defined(_TRACE_RESERVATION_H) || defined(TRACE_HEADER_MULTI_READ)
#define _TRACE_RESERVATION_H

#include <linux/tracepoint.h>
#include <linux/reservation.h>
#include <linux/fence.h>

DECLARE_EVENT_CLASS(reservation,

	TP_PROTO(struct reservation_object *resv),

	TP_ARGS(resv),

	TP_STRUCT__entry(
		__field(struct reservation_object *, resv)
		__field(unsigned int, shared_count)
		__field(bool, excl)
		__field(unsigned int, excl_context)
		__field(unsigned int, excl_seqno)
	),

	TP_fast_assign(
		__entry->resv = resv;
		__entry->shared_count = resv->fence ?
				resv->fence->shared_count : 0;
		__entry->excl = resv->fence_excl && !fence_is_signaled(resv->fence_excl);
		__entry->excl_context = __entry->excl ?
				resv->fence_excl->context : 0;
		__entry->excl_seqno = __entry->excl ?
				resv->fence_excl->seqno : 0;
	),

	TP_printk("resv=%pS shared_count=%u excl=%u %u-%u",
		  __entry->resv, __entry->shared_count, __entry->excl,
		  __entry->excl_context, __entry->excl_seqno)
);

DEFINE_EVENT(reservation, reservation_add_shared_fence,

	TP_PROTO(struct reservation_object *resv),

	TP_ARGS(resv)
);

DEFINE_EVENT(reservation, reservation_add_excl_fence,

	TP_PROTO(struct reservation_object *resv),

	TP_ARGS(resv)
);

DEFINE_EVENT(reservation, reservation_get_fences,

	TP_PROTO(struct reservation_object *resv),

	TP_ARGS(resv)
);

DEFINE_EVENT(reservation, reservation_wait_start,

	TP_PROTO(struct reservation_object *resv),

	TP_ARGS(resv)
);

DEFINE_EVENT(reservation, reservation_wait_end,

	TP_PROTO(struct reservation_object *resv),

	TP_ARGS(resv)
);

#endif /*  _TRACE_FENCE_H */

/* This part must be outside protection */
#include <trace/define_trace.h>
