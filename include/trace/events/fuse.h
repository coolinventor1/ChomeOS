#undef TRACE_SYSTEM
#define TRACE_SYSTEM fuse

#if !defined(_TRACE_FUSE_H) || defined(TRACE_HEADER_MULTI_READ)
#define _TRACE_FUSE_H

#include <linux/writeback.h>
#include <linux/tracepoint.h>

struct fuse_req;

TRACE_EVENT(fuse_request_send,
	    TP_PROTO(struct fuse_req *req),

	    TP_ARGS(req),

	    TP_STRUCT__entry(
			     __field(	struct fuse_req*,	req)
			     ),

	    TP_fast_assign(
			   __entry->req		= req;
			   ),

	    TP_printk("opcode=%u,unique=%#llx,nodeid=%#llx,len=%u\n",
		      __entry->req->in.h.opcode,
		      __entry->req->in.h.unique,
		      __entry->req->in.h.nodeid,
		      __entry->req->in.h.len
		      )
	    );

TRACE_EVENT(fuse_request_end,
	    TP_PROTO(struct fuse_req *req),

	    TP_ARGS(req),

	    TP_STRUCT__entry(
			     __field(	struct fuse_req*,	req)
			     ),

	    TP_fast_assign(
			   __entry->req		= req;
			   ),

	    TP_printk("opcode=%u,unique=%#llx,nodeid=%#llx,len=%u\n",
		      __entry->req->in.h.opcode,
		      __entry->req->in.h.unique,
		      __entry->req->in.h.nodeid,
		      __entry->req->in.h.len
		      )
	    );

#endif /* _TRACE_FUSE_H */

/* This part must be outside protection */
#include <trace/define_trace.h>
