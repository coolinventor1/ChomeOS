#undef TRACE_SYSTEM
#define TRACE_SYSTEM virtio_fs

#if !defined(_TRACE_VIRTIO_FS_H) || defined(TRACE_HEADER_MULTI_READ)
#define _TRACE_VIRTIO_FS_H

#include <linux/writeback.h>
#include <linux/tracepoint.h>

struct fuse_req;

TRACE_EVENT(virtio_fs_enqueue_req,
	    TP_PROTO(char *tag, char *vq_name, struct fuse_req *req),

	    TP_ARGS(tag, vq_name, req),

	    TP_STRUCT__entry(
			     __field(	char*,		tag		)
			     __field(	char*,		vq_name	)
			     __field(	struct fuse_req*,	req)
			     ),

	    TP_fast_assign(
			   __entry->tag		= tag;
			   __entry->vq_name		= vq_name;
			   __entry->req		= req;
			   ),

	    TP_printk("tag=%s,vq_name=%s,opcode=%u,unique=%#llx,nodeid=%#llx,len=%u\n",
		      __entry->tag,
		      __entry->vq_name,
		      __entry->req->in.h.opcode,
		      __entry->req->in.h.unique,
		      __entry->req->in.h.nodeid,
		      __entry->req->in.h.len
		      )
	    );

TRACE_EVENT(virtio_fs_request_done,
	    TP_PROTO(char *tag, const char *vq_name, struct fuse_req *req),

	    TP_ARGS(tag, vq_name, req),

	    TP_STRUCT__entry(
			     __field(	char*,		tag		)
			     __field(	const char*,		vq_name	)
			     __field(	struct fuse_req*,	req)
			     ),

	    TP_fast_assign(
			   __entry->tag		= tag;
			   __entry->vq_name		= vq_name;
			   __entry->req		= req;
			   ),

	    TP_printk("tag=%s,vq_name=%s,opcode=%u,unique=%#llx,nodeid=%#llx,len=%u\n",
		      __entry->tag,
		      __entry->vq_name,
		      __entry->req->in.h.opcode,
		      __entry->req->in.h.unique,
		      __entry->req->in.h.nodeid,
		      __entry->req->in.h.len
		      )
	    );


#endif /* _TRACE_VIRTIO_FS_H */

/* This part must be outside protection */
#include <trace/define_trace.h>
