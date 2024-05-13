/* SPDX-License-Identifier: GPL-2.0 */

#undef TRACE_SYSTEM
#define TRACE_SYSTEM cros_ec_ucsi

#if !defined(__CROS_EC_UCSI_TRACE_H) || defined(TRACE_HEADER_MULTI_READ)
#define __CROS_EC_UCSI_TRACE_H

#include <linux/tracepoint.h>

const char *ucsi_offset_str(u16 offset);
const char *ucsi_cmd_str(u64 raw_cmd);

DECLARE_EVENT_CLASS(cros_ec_opm_to_ppm,
	TP_PROTO(u16 offset, const void *value, size_t length),
	TP_ARGS(offset, value, length),
	TP_STRUCT__entry(
		__field(u16, offset)
		__field(size_t, length)
		__dynamic_array(char, msg, length)
	),
	TP_fast_assign(
		__entry->offset = offset;
		__entry->length = length;
		memcpy(__get_dynamic_array(msg), value, length);
	),
	TP_printk("(%s) %s: %s",
		ucsi_offset_str(__entry->offset),
		__entry->offset == UCSI_CONTROL ?
		ucsi_cmd_str(*((u64 *)__get_str(msg))) : "",
		__print_hex(__get_dynamic_array(msg), __entry->length))
);

DEFINE_EVENT(cros_ec_opm_to_ppm, cros_ec_opm_to_ppm_rd,
	TP_PROTO(u16 offset, const void *value, size_t length),
	TP_ARGS(offset, value, length)
);

DEFINE_EVENT(cros_ec_opm_to_ppm, cros_ec_opm_to_ppm_wr,
	TP_PROTO(u16 offset, const void *value, size_t length),
	TP_ARGS(offset, value, length)
);

TRACE_EVENT(cros_ec_ppm_to_opm,
	TP_PROTO(int x),
	TP_ARGS(x),
	TP_STRUCT__entry(__array(char, x, 0)),
	TP_fast_assign((void)x),
	TP_printk("notification%s", "")
);

#endif /* __CROS_EC_UCSI_TRACE_H */

/* This part must be outside protection */

#undef TRACE_INCLUDE_PATH
#define TRACE_INCLUDE_PATH .

#undef TRACE_INCLUDE_FILE
#define TRACE_INCLUDE_FILE cros_ec_ucsi_trace

#include <trace/define_trace.h>
