/* SPDX-License-Identifier: GPL-2.0 */
#undef TRACE_SYSTEM
#define TRACE_SYSTEM udp

#if !defined(_TRACE_UDP_H) || defined(TRACE_HEADER_MULTI_READ)
#define _TRACE_UDP_H

#include <linux/udp.h>
#include <linux/tracepoint.h>

TRACE_EVENT(udp_fail_queue_rcv_skb,

	TP_PROTO(int rc, struct sock *sk, struct sk_buff *skb),

	TP_ARGS(rc, sk, skb),

	TP_STRUCT__entry(
		__field(int, rc)
		__field(__be16, dport)
		__field(__u16, lport)
		__field(__be32, saddr)
		__field(__be16, sport)
		__field(__u16, smp_len)
		__field(__u32, data_len)
		__dynamic_array(__u8, buf, skb->data_len > 32 ? 32 : skb->data_len)
	),

	TP_fast_assign(
		__entry->rc = rc;
		__entry->dport = inet_sk(sk)->inet_dport;
		__entry->lport = inet_sk(sk)->inet_num;
		__entry->saddr = inet_sk(sk)->inet_saddr;
		__entry->sport = inet_sk(sk)->inet_sport;
		__entry->smp_len = skb->data_len > 32 ? 32 : skb->data_len;
		__entry->data_len = skb->data_len;
		memcpy(__get_dynamic_array(buf), skb->data, __entry->smp_len)
	),

	TP_printk("# rc=%d port=%hu\n000000 %*ph", __entry->rc, __entry->lport, __entry->smp_len,
		__get_dynamic_array(buf))
);

TRACE_EVENT(udp_queue_rcv_one_skb,

	TP_PROTO(struct sock *sk, struct sk_buff *skb),

	TP_ARGS(sk, skb),

	TP_STRUCT__entry(
		__field(__be16, dport)
		__field(__u16, lport)
		__field(__be32, saddr)
		__field(__be16, sport)
		__field(__u16, smp_len)
		__field(__u32, data_len)
		__dynamic_array(__u8, buf, skb->data_len > 32 ? 32 : skb->data_len)
	),

	TP_fast_assign(
		__entry->dport = inet_sk(sk)->inet_dport;
		__entry->lport = inet_sk(sk)->inet_num;
		__entry->saddr = inet_sk(sk)->inet_saddr;
		__entry->sport = inet_sk(sk)->inet_sport;
		__entry->smp_len = skb->data_len > 32 ? 32 : skb->data_len;
		__entry->data_len = skb->data_len;
		memcpy(__get_dynamic_array(buf), skb->data, __entry->smp_len)
	),

	TP_printk("# port=%hu\n000000 %*ph", __entry->lport, __entry->smp_len,
		__get_dynamic_array(buf))
);

TRACE_EVENT(udp_drop_queue_rcv_one_skb,

	TP_PROTO(struct sock *sk, struct sk_buff *skb),

	TP_ARGS(sk, skb),

	TP_STRUCT__entry(
		__field(__be16, dport)
		__field(__u16, lport)
		__field(__be32, saddr)
		__field(__be16, sport)
		__field(__u16, smp_len)
		__field(__u32, data_len)
		__dynamic_array(__u8, buf, skb->data_len > 32 ? 32 : skb->data_len)
	),

	TP_fast_assign(
		__entry->dport = inet_sk(sk)->inet_dport;
		__entry->lport = inet_sk(sk)->inet_num;
		__entry->saddr = inet_sk(sk)->inet_saddr;
		__entry->sport = inet_sk(sk)->inet_sport;
		__entry->smp_len = skb->data_len > 32 ? 32 : skb->data_len;
		__entry->data_len = skb->data_len;
		memcpy(__get_dynamic_array(buf), skb->data, __entry->smp_len)
	),

	TP_printk("# port=%hu\n000000 %*ph", __entry->lport, __entry->smp_len,
		__get_dynamic_array(buf))
);

#endif /* _TRACE_UDP_H */

/* This part must be outside protection */
#include <trace/define_trace.h>
