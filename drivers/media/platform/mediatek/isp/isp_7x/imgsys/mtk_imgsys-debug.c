// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2018 MediaTek Inc.
 *
 * Author: Christopher Chen <christopher.chen@mediatek.com>
 *
 */

#include <linux/debugfs.h>
#include <linux/device.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/of_address.h>
#include <linux/pm_runtime.h>
#include <linux/remoteproc.h>
#include <linux/uaccess.h>
#include <soc/mediatek/smi.h>
#include "mtk_imgsys-engine.h"
#include "mtk_imgsys-debug.h"

#define DEBUGFS_DIR "mtk_imgsys_debug"
#define DEBUGFS_FILE "mtk_imgsys_ndd"
#define FILE_PERMISSIONS 0644

static struct dentry *debugfs_dir, *debugfs_file;

#define WPE_ENG_NUM	3
#define TRAW_ENG_NUM	3
#define DIP_ENG_NUM	1
#define PQDIP_ENG_NUM	2
#define ME_ENG_NUM	1

#define WPE_NDD_SIZE	0x1000
#define TRAW_NDD_SIZE	0xC000
#define DIP_NDD_SIZE	0x5F000
#define PQDIP_NDD_SIZE	0x6000
#define ME_NDD_SIZE	0xA20

struct ndd_request_t {
	int fd;
	struct list_head list;
} __packed;

struct user_ndd_requests_t {
	struct list_head ndd_req_list; /* ndd_request_t list */
	struct mutex lock; /* protect the ndd_req_list list*/
};

struct ndd_frame_info_t {
	struct list_head ndd_swfrm_list; /* ndd_swfrm_info_t list */
	struct mutex lock; /* protect the ndd_swfrm_list list*/
};

struct ndd_wpe_info_t {
	char fp[NDD_FP_SIZE];
	u8 data[WPE_NDD_SIZE];
};

struct ndd_traw_info_t {
	char fp[NDD_FP_SIZE];
	u8 data[TRAW_NDD_SIZE];
};

struct ndd_dip_info_t {
	char fp[NDD_FP_SIZE];
	u8 data[DIP_NDD_SIZE];
};

struct ndd_pqdip_info_t {
	char fp[NDD_FP_SIZE];
	u8 data[PQDIP_NDD_SIZE];
};

struct ndd_me_info_t {
	char fp[NDD_FP_SIZE];
	u8 data[ME_NDD_SIZE];
};

struct ndd_frm_info_t {
	struct ndd_wpe_info_t	wpe[WPE_ENG_NUM];
	struct ndd_traw_info_t	traw[TRAW_ENG_NUM];
	struct ndd_dip_info_t	dip[DIP_ENG_NUM];
	struct ndd_pqdip_info_t	pqdip[PQDIP_ENG_NUM];
	struct ndd_me_info_t	me[ME_ENG_NUM];
} __packed;

static struct user_ndd_requests_t *ndd_reqs;
static struct ndd_frame_info_t *ndd_frames;

static ssize_t debugfs_write(struct file *file, const char __user *user_buffer,
			     size_t count, loff_t *ppos)
{
	char buffer[64];
	int ret;
	struct ndd_request_t *current_request;

	if (count >= sizeof(buffer))
		return -EINVAL;

	if (copy_from_user(buffer, user_buffer, count))
		return -EFAULT;

	buffer[count] = '\0';

	current_request = kmalloc(sizeof(*current_request), GFP_KERNEL);
	if (!current_request)
		return -ENOMEM;

	ret = sscanf(buffer, "fd=%d", &current_request->fd);
	if (ret != 1)
		return -EINVAL;

	mutex_lock(&ndd_reqs->lock);
	list_add_tail(&current_request->list, &ndd_reqs->ndd_req_list);
	mutex_unlock(&ndd_reqs->lock);

	*ppos += count;

	return count;
}

static ssize_t debugfs_read(struct file *file, char __user *user_buffer, size_t count, loff_t *ppos)
{
	struct ndd_swfrm_info_t *cur_ndd_swfrm = NULL, *swfrm_temp = NULL;
	struct ndd_request_t *cur_user_req = NULL, *req_temp = NULL;
	struct img_swfrm_info *subfrm_info = NULL;
	struct imgsys_ndd_frm_dump_info frm_dump_info = { 0 };
	struct gce_cb_work_pool *work_pool = NULL;
	ssize_t read_count = 0;
	size_t buffer_size = count;
	bool found = false;
	int frm, ret = 0;
	u32 gce_cb_work_idx = MTK_IMGSYS_GCE_CB_MAX_WORK_ITEMS;

	mutex_lock(&ndd_frames->lock);

	list_for_each_entry_safe(cur_ndd_swfrm, swfrm_temp, &ndd_frames->ndd_swfrm_list, list) {
		mutex_lock(&ndd_reqs->lock);
		list_for_each_entry_safe(cur_user_req, req_temp, &ndd_reqs->ndd_req_list, list) {
			if (cur_ndd_swfrm->gwfrm_info &&
			    cur_ndd_swfrm->gwfrm_info->request_fd == cur_user_req->fd) {
				found = true;
				break;
			}
		}
		mutex_unlock(&ndd_reqs->lock);

		if (found) {
			for (frm = 0; frm < cur_ndd_swfrm->gwfrm_info->total_frmnum; frm++) {
				subfrm_info = &cur_ndd_swfrm->gwfrm_info->user_info[frm];
				memset(&frm_dump_info, 0, sizeof(frm_dump_info));

				if (buffer_size < sizeof(struct ndd_frm_info_t)) {
					ret = -ENOMEM;
					goto out;
				}

				if (subfrm_info->ndd_fp[0] == '\0')
					continue;

				frm_dump_info.user_buffer = user_buffer +
					sizeof(struct ndd_frm_info_t) * frm;
				frm_dump_info.hw_comb = subfrm_info->hw_comb;
				frm_dump_info.cq_ofst = subfrm_info->ndd_cq_ofst;
				frm_dump_info.wpe_psp_ofst = subfrm_info->ndd_wpe_psp_ofst;
				frm_dump_info.wpe_fp = subfrm_info->ndd_wpe_fp;
				frm_dump_info.fp = subfrm_info->ndd_fp;

				imgsys_ndd_dump_routine(cur_ndd_swfrm->imgsys_dev, &frm_dump_info);
				read_count += sizeof(struct ndd_frm_info_t);
				buffer_size -= sizeof(struct ndd_frm_info_t);
			}

			work_pool = cur_ndd_swfrm->imgsys_dev->work_pool;
			do {
				gce_cb_work_idx = atomic_read(&cur_ndd_swfrm->gce_cb_work_idx);
			} while (gce_cb_work_idx == MTK_IMGSYS_GCE_CB_MAX_WORK_ITEMS);
			atomic_set(&work_pool->work_items[gce_cb_work_idx].state, WORK_COMPLETED);
			wake_up(&work_pool->work_items[gce_cb_work_idx].wait_queue);

			list_del(&cur_ndd_swfrm->list);
			kfree(cur_ndd_swfrm);
			cur_ndd_swfrm = NULL;
			list_del(&cur_user_req->list);
			kfree(cur_user_req);
			cur_user_req = NULL;
			break;
		}
	}

	if (!found)
		ret = -ENOENT;
out:
	mutex_unlock(&ndd_frames->lock);

	return ret == 0 ? read_count : ret;
}

static const struct file_operations debugfs_fops = {
	.write = debugfs_write,
	.read = debugfs_read,
};

#define WPE_HW_SET    3
#define SW_RST   (0x000C)

static void __iomem *imgsys_main_reg_base;
static void __iomem *wpe_dip1_reg_base;
static void __iomem *wpe_dip2_reg_base;
static void __iomem *wpe_dip3_reg_base;
static void __iomem *dip_reg_base;
static void __iomem *dip1_reg_base;

void imgsys_main_init(struct mtk_imgsys_dev *imgsys_dev)
{
	imgsys_main_reg_base = of_iomap(imgsys_dev->dev->of_node, REG_MAP_E_TOP);
	if (!imgsys_main_reg_base) {
		dev_info(imgsys_dev->dev, "%s Unable to ioremap imgsys_top registers\n",
			 __func__);
		dev_info(imgsys_dev->dev, "%s of_iomap fail, devnode(%s).\n",
			 __func__, imgsys_dev->dev->of_node->name);
		return;
	}

	wpe_dip1_reg_base = of_iomap(imgsys_dev->dev->of_node, REG_MAP_E_WPE1_DIP1);
	if (!wpe_dip1_reg_base) {
		dev_info(imgsys_dev->dev, "%s Unable to ioremap wpe_dip1 registers\n",
			 __func__);
		dev_info(imgsys_dev->dev, "%s of_iomap fail, devnode(%s).\n",
			 __func__, imgsys_dev->dev->of_node->name);
		return;
	}

	wpe_dip2_reg_base = of_iomap(imgsys_dev->dev->of_node, REG_MAP_E_WPE2_DIP1);
	if (!wpe_dip2_reg_base) {
		dev_info(imgsys_dev->dev, "%s Unable to ioremap wpe_dip2 registers\n",
			 __func__);
		dev_info(imgsys_dev->dev, "%s of_iomap fail, devnode(%s).\n",
			 __func__, imgsys_dev->dev->of_node->name);
		return;
	}

	wpe_dip3_reg_base = of_iomap(imgsys_dev->dev->of_node, REG_MAP_E_WPE3_DIP1);
	if (!wpe_dip3_reg_base) {
		dev_info(imgsys_dev->dev, "%s Unable to ioremap wpe_dip3 registers\n",
			 __func__);
		dev_info(imgsys_dev->dev, "%s of_iomap fail, devnode(%s).\n",
			 __func__, imgsys_dev->dev->of_node->name);
		return;
	}

	dip_reg_base = of_iomap(imgsys_dev->dev->of_node, REG_MAP_E_DIP_TOP);
	if (!dip_reg_base) {
		dev_info(imgsys_dev->dev, "%s Unable to ioremap dip_top registers\n",
			 __func__);
		dev_info(imgsys_dev->dev, "%s of_iomap fail, devnode(%s).\n",
			 __func__, imgsys_dev->dev->of_node->name);
		return;
	}

	dip1_reg_base = of_iomap(imgsys_dev->dev->of_node, REG_MAP_E_DIP_TOP_NR);
	if (!dip1_reg_base) {
		dev_info(imgsys_dev->dev, "%s Unable to ioremap dip_top_nr registers\n",
			 __func__);
		dev_info(imgsys_dev->dev, "%s of_iomap fail, devnode(%s).\n",
			 __func__, imgsys_dev->dev->of_node->name);
		return;
	}

	debugfs_dir = debugfs_create_dir(DEBUGFS_DIR, NULL);
	if (!debugfs_dir) {
		dev_err(imgsys_dev->dev, "%s Failed to create debugfs dir\n", __func__);
		return;
	}

	debugfs_file = debugfs_create_file(DEBUGFS_FILE, FILE_PERMISSIONS,
					   debugfs_dir, NULL, &debugfs_fops);
	if (!debugfs_file) {
		dev_err(imgsys_dev->dev, "%s Failed to create debugfs file\n", __func__);
		return;
	}

	ndd_frames = kmalloc(sizeof(*ndd_frames), GFP_KERNEL);
	if (!ndd_frames)
		return;
	INIT_LIST_HEAD(&ndd_frames->ndd_swfrm_list);
	mutex_init(&ndd_frames->lock);

	ndd_reqs = kmalloc(sizeof(*ndd_reqs), GFP_KERNEL);
	if (!ndd_reqs)
		return;
	INIT_LIST_HEAD(&ndd_reqs->ndd_req_list);
	mutex_init(&ndd_reqs->lock);
}

void imgsys_main_set_init(struct mtk_imgsys_dev *imgsys_dev)
{
	void __iomem *wpe_reg_base = NULL;
	void __iomem *wpe_ctrl = NULL;
	unsigned int hw_idx = 0;
	int i, num;

	num = imgsys_dev->num_larbs;
	for (i = 0; i < num; i++)
		mtk_smi_larb_clamp(imgsys_dev->larbs[i], 1);

	iowrite32(0xFFFFFFFF, dip_reg_base + SW_RST);
	iowrite32(0xFFFFFFFF, dip1_reg_base + SW_RST);

	for (hw_idx = 0; hw_idx < WPE_HW_SET; hw_idx++) {
		if (hw_idx == 0)
			wpe_reg_base = wpe_dip1_reg_base;
		else if (hw_idx == 1)
			wpe_reg_base = wpe_dip2_reg_base;
		else
			wpe_reg_base = wpe_dip3_reg_base;

		/* Wpe Macro HW Reset */
		wpe_ctrl = wpe_reg_base + SW_RST;
		iowrite32(0xFFFFFFFF, wpe_ctrl);
		/* Clear HW Reset */
		iowrite32(0x0, wpe_ctrl);
	}

	iowrite32(0x00CF00FF, imgsys_main_reg_base + SW_RST);
	iowrite32(0x0, imgsys_main_reg_base + SW_RST);

	iowrite32(0x0, dip_reg_base + SW_RST);
	iowrite32(0x0, dip1_reg_base + SW_RST);

	for (hw_idx = 0; hw_idx < WPE_HW_SET; hw_idx++) {
		if (hw_idx == 0)
			wpe_reg_base = wpe_dip1_reg_base;
		else if (hw_idx == 1)
			wpe_reg_base = wpe_dip2_reg_base;
		else
			wpe_reg_base = wpe_dip3_reg_base;

		/* Wpe Macro HW Reset */
		wpe_ctrl = wpe_reg_base + SW_RST;
		iowrite32(0xFFFFFFFF, wpe_ctrl);
		/* Clear HW Reset */
		iowrite32(0x0, wpe_ctrl);
	}

	iowrite32(0x00CF00FF, imgsys_main_reg_base + SW_RST);
	iowrite32(0x0, imgsys_main_reg_base + SW_RST);

	for (i = 0; i < num; i++)
		mtk_smi_larb_clamp(imgsys_dev->larbs[i], 0);

}

void imgsys_main_uninit(struct mtk_imgsys_dev *imgsys_dev)
{
	struct ndd_request_t *req, *tmp;

	if (imgsys_main_reg_base) {
		iounmap(imgsys_main_reg_base);
		imgsys_main_reg_base = NULL;
	}

	if (wpe_dip1_reg_base) {
		iounmap(wpe_dip1_reg_base);
		wpe_dip1_reg_base = NULL;
	}

	if (wpe_dip2_reg_base) {
		iounmap(wpe_dip2_reg_base);
		wpe_dip2_reg_base = NULL;
	}

	if (wpe_dip3_reg_base) {
		iounmap(wpe_dip3_reg_base);
		wpe_dip3_reg_base = NULL;
	}

	if (dip_reg_base) {
		iounmap(dip_reg_base);
		dip_reg_base = NULL;
	}

	if (dip1_reg_base) {
		iounmap(dip1_reg_base);
		dip1_reg_base = NULL;
	}

	debugfs_remove(debugfs_file);
	debugfs_remove(debugfs_dir);

	mutex_lock(&ndd_reqs->lock);
	list_for_each_entry_safe(req, tmp, &ndd_reqs->ndd_req_list, list) {
		list_del(&req->list);
		kfree(req);
	}
	mutex_unlock(&ndd_reqs->lock);
	kfree(ndd_reqs);

	mutex_lock(&ndd_frames->lock);
	list_for_each_entry_safe(req, tmp, &ndd_frames->ndd_swfrm_list, list) {
		list_del(&req->list);
		kfree(req);
	}
	mutex_unlock(&ndd_frames->lock);
	kfree(ndd_frames);

}

void imgsys_ndd_swfrm_list_add(struct mtk_imgsys_dev *imgsys_dev,
			       struct swfrm_info *gwfrm_info)
{
	struct ndd_swfrm_info_t *new_ndd_swfrm;

	new_ndd_swfrm = kzalloc(sizeof(*new_ndd_swfrm), GFP_KERNEL);
	if (!new_ndd_swfrm)
		return;

	new_ndd_swfrm->imgsys_dev = imgsys_dev;
	new_ndd_swfrm->gwfrm_info = gwfrm_info;
	atomic_set(&new_ndd_swfrm->gce_cb_work_idx, MTK_IMGSYS_GCE_CB_MAX_WORK_ITEMS);

	gwfrm_info->ndd_swfrm_info = (void *)new_ndd_swfrm;

	mutex_lock(&ndd_frames->lock);
	list_add_tail(&new_ndd_swfrm->list, &ndd_frames->ndd_swfrm_list);
	mutex_unlock(&ndd_frames->lock);
}
EXPORT_SYMBOL_GPL(imgsys_ndd_swfrm_list_add);

void imgsys_ndd_dump_routine(struct mtk_imgsys_dev *imgsys_dev,
			     struct imgsys_ndd_frm_dump_info *frm_dump_info)
{
	int i = 0;
	int mid = 0;
	unsigned int hw_num = 0x1;
	unsigned int module_copy_ofst = 0;
	const struct module_ops *imgsys_modules = imgsys_dev->modules;

	dev_dbg(imgsys_dev->dev,
		"%s: hw comb set: 0x%x\n", __func__, frm_dump_info->hw_comb);

	for (i = 0; hw_num < IMGSYS_ENG_MAX_NUM; i++, hw_num = (0x1 << i)) {
		switch (hw_num) {
		case IMGSYS_ENG_WPE_EIS:
		case IMGSYS_ENG_WPE_TNR:
		case IMGSYS_ENG_WPE_LITE:
			module_copy_ofst = (NDD_FP_SIZE + WPE_NDD_SIZE);
			mid = IMGSYS_MOD_WPE;
			break;
		case IMGSYS_ENG_TRAW:
		case IMGSYS_ENG_LTR:
		case IMGSYS_ENG_XTR:
			module_copy_ofst = (NDD_FP_SIZE + TRAW_NDD_SIZE);
			mid = IMGSYS_MOD_TRAW;
			break;
		case IMGSYS_ENG_DIP:
			module_copy_ofst = (NDD_FP_SIZE + DIP_NDD_SIZE);
			mid = IMGSYS_MOD_DIP;
			break;
		case IMGSYS_ENG_PQDIP_A:
		case IMGSYS_ENG_PQDIP_B:
			module_copy_ofst = (NDD_FP_SIZE + PQDIP_NDD_SIZE);
			mid = IMGSYS_MOD_PQDIP;
			break;
		case IMGSYS_ENG_ME:
			module_copy_ofst = (NDD_FP_SIZE + ME_NDD_SIZE);
			mid = IMGSYS_MOD_ME;
			break;
		default:
			dev_err(imgsys_dev->dev, "%s get wrong hw id %d\n", __func__, hw_num);
			break;
		}

		if (frm_dump_info->hw_comb & hw_num) {
			frm_dump_info->eng_e = i;
			if (frm_dump_info->eng_e <= IMGSYS_NDD_ENG_ME)
				imgsys_modules[mid].ndddump(imgsys_dev, frm_dump_info);
		} else {
			if (frm_dump_info->user_buffer)
				frm_dump_info->user_buffer += module_copy_ofst;
			else
				frm_dump_info->user_buffer = NULL;
		}

		if ((frm_dump_info->hw_comb >> i) == 0)
			return;
	}
}
EXPORT_SYMBOL_GPL(imgsys_ndd_dump_routine);
