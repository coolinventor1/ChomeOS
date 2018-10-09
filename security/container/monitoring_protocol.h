/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */

/* Container security monitoring protocol definitions */

#include <linux/types.h>

enum csm_msgtype {
	CSM_MSG_TYPE_HEARTBEAT = 1,
	CSM_MSG_EVENT_PROTO = 2,
};

struct csm_msg_hdr {
	__le32 msg_type;
	__le32 msg_length;
};
