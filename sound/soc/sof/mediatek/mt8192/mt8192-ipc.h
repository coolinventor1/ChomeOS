// SPDX-License-Identifier: (GPL-2.0-only OR BSD-3-Clause)
//
// Copyright(c) 2021 Mediatek Inc. All rights reserved.
//
// Authors: Allen-KH Cheng <allen-kh.cheng@mediatek.com>
//

#ifndef MT8192_IPC_H
#define MT8192_IPC_H
#include "../../sof-priv.h"

#define demo_ipc_test 1

#if defined(demo_ipc_test)
#include <sound/sof/header.h>

struct sof_ipc_test {
        struct sof_ipc_reply rhdr;
        int count;
} __packed;

struct sof_ipi_test_msg {
        struct sof_ipc_cmd_hdr hdr;
        u32 count;
} __packed;
#endif

int mt8192_mbox_init(struct snd_sof_dev *sdev);

#endif /* MT8192_IPC_H */
