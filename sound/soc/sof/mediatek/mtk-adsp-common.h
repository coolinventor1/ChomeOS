/* SPDX-License-Identifier: (GPL-2.0-only OR BSD-3-Clause) */

#ifndef __MEDIATEK_ADSP_COMMON_H__
#define __MEDIATEK_ADSP_COMMON_H__

#define EXCEPT_MAX_HDR_SIZE	0x400
#define MTK_ADSP_STACK_DUMP_SIZE 32

/* common audio driver name */
#define AFE_PCM_NAME "mtk-afe-pcm"

void mtk_adsp_dump(struct snd_sof_dev *sdev, u32 flags);
int mtk_audio_pm_runtime_active(struct snd_sof_dev *sdev,
	struct snd_pcm_substream *substream);
#endif
