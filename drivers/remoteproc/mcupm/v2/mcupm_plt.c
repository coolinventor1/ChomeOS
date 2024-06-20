// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#include <linux/uaccess.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/of.h>

#include "mcupm_plt.h"
#include "mcupm_driver.h"
#include "mcupm_ipi_id.h"

/* import from mcupm_driver */
extern int mcupm_plt_ackdata;
//extern int mcupm_mcdi_ackdata;

#if MCUPM_PLT_SERV_SUPPORT
struct plt_ctrl_s {
	unsigned int magic;
	unsigned int size;
	unsigned int mem_sz;
};
#endif


#if MCUPM_PLT_SERV_SUPPORT
static ssize_t mcupm_alive_show(struct device *kobj,
				 struct device_attribute *attr, char *buf)
{

	struct mcupm_ipi_data_s ipi_data;
	int ret = 0;

	ipi_data.cmd = 0xDEAD;
	mcupm_plt_ackdata = 0;

	ret = mtk_ipi_send_compl(&mcupm_ipidev, CH_S_PLATFORM, IPI_SEND_WAIT,
		&ipi_data,
		sizeof(struct mcupm_ipi_data_s) / MCUPM_MBOX_SLOT_SIZE,
		2000);

	return snprintf(buf, PAGE_SIZE, "%s RES_MEM(%d) SKIP_LOG(%d) MBOX%d ret=%d XXX\n",
			mcupm_plt_ackdata ? "Alive" : "Dead", has_reserved_memory, skip_logger, CH_S_PLATFORM, ret);
}
DEVICE_ATTR_RO(mcupm_alive);

static ssize_t mcdi_dynamic_finegrain_show(struct device *kobj,
				 struct device_attribute *attr, char *buf)
{

	struct mcupm_ipi_data_s mcdi_ipi_data;
	int ret = 0;

	mcdi_ipi_data.cmd = 0xA1;
	mcupm_plt_ackdata = 0;

	ret = mtk_ipi_send_compl(&mcupm_ipidev, CH_S_PLATFORM, IPI_SEND_WAIT,
		&mcdi_ipi_data,
		sizeof(struct mcupm_ipi_data_s) / MCUPM_MBOX_SLOT_SIZE,
		2000);

	if (ret < 0)
		dev_err(kobj, "[MCUPM]mtk_ipi_send_compl ret %d\n", ret);

	return snprintf(buf, PAGE_SIZE, "%s / MBOX%d.\n",
			mcupm_plt_ackdata ? "Finegrain status: disable" : "Finegrain status: enable", CH_S_FG);
}

static ssize_t mcdi_dynamic_finegrain_store(struct device *kobj,
	struct device_attribute *attr, const char *buf, size_t n)
{

	struct mcupm_ipi_data_s mcdi_ipi_data;
	int ret = 0;

	mcdi_ipi_data.cmd = 0xB1;

	ret = kstrtou32(buf, 0, &mcdi_ipi_data.u.logger.enable);
	if (ret != 0) {
		free_page((unsigned long)buf);
		return -EINVAL;
	}

	ret = mtk_ipi_send_compl(&mcupm_ipidev, CH_S_PLATFORM, IPI_SEND_WAIT,
		&mcdi_ipi_data,
		sizeof(struct mcupm_ipi_data_s) / MCUPM_MBOX_SLOT_SIZE,
		2000);

	return n;
}

DEVICE_ATTR_RW(mcdi_dynamic_finegrain);


int mcupm_plt_module_init(struct device *dev)
{
	phys_addr_t phys_addr, virt_addr, mem_sz;
	struct mcupm_ipi_data_s ipi_data;
	struct plt_ctrl_s *plt_ctl;
	int ret = 0;
	unsigned int last_ofs;
	unsigned int *mark;
	unsigned char *b;

	if (has_reserved_memory) {
		phys_addr = mcupm_reserve_mem_get_phys(MCUPM_MEM_ID);
		if (phys_addr == 0) {
			dev_err(dev, "MCUPM: Can't get logger phys mem\n");
			return -ENOMEM;
		}

		virt_addr = (phys_addr_t)mcupm_reserve_mem_get_virt(MCUPM_MEM_ID);
		if (virt_addr == 0) {
			dev_err(dev, "MCUPM: Can't get logger virt mem\n");
			return -ENOMEM;
		}

		mem_sz = mcupm_reserve_mem_get_size(MCUPM_MEM_ID);
		if (mem_sz == 0) {
			dev_err(dev, "MCUPM: Can't get logger mem size\n");
			return -ENOMEM;
		}

		b = (unsigned char *) (uintptr_t)virt_addr;
		for (last_ofs = 0; last_ofs < sizeof(*plt_ctl); last_ofs++)
			b[last_ofs] = 0x0;

		mark = (unsigned int *) (uintptr_t)virt_addr;
		*mark = MCUPM_PLT_INIT;
		mark = (unsigned int *) ((unsigned char *) (uintptr_t)
					virt_addr + mem_sz - 4);
		*mark = MCUPM_PLT_INIT;

		plt_ctl = (struct plt_ctrl_s *) (uintptr_t)virt_addr;
		plt_ctl->magic = MCUPM_PLT_INIT;

		plt_ctl->size = sizeof(*plt_ctl);

		plt_ctl->mem_sz = mem_sz;

		last_ofs = plt_ctl->size;


		dev_info(dev, "MCUPM: %s(): after plt, ofs=0x%x plt_ctl size=0x%lx\n", __func__,
			last_ofs, sizeof(*plt_ctl));


		ipi_data.cmd = MCUPM_PLT_INIT;
		ipi_data.u.ctrl.phys = phys_addr;
		ipi_data.u.ctrl.size = mem_sz;
		mcupm_plt_ackdata = 0;

		ret = mtk_ipi_send_compl(&mcupm_ipidev, CH_S_PLATFORM, IPI_SEND_POLLING,
			&ipi_data,
			sizeof(struct mcupm_ipi_data_s) / MCUPM_MBOX_SLOT_SIZE,
			2000);

		if (ret) {
			dev_err(dev, "MCUPM: plt IPI fail ret=%d, ackdata=%d\n",
				ret, mcupm_plt_ackdata);
			return -EINVAL;
		}

		if (mcupm_plt_ackdata < 0) {
			dev_err(dev, "MCUPM: plt IPI init fail, ackdata=%d\n",
					mcupm_plt_ackdata);
			return -EINVAL;
		}

		dev_info(dev, "MCUPM: plt IPI success ret=%d, ackdata=%d\n",
			ret, mcupm_plt_ackdata);

	} else {
		struct mcupm_ipi_data_s ipi_data;
		int ret = 0;

		ipi_data.cmd = 0xDEAD;
		mcupm_plt_ackdata = 0;
		ret = mtk_ipi_send_compl(&mcupm_ipidev, CH_S_PLATFORM, IPI_SEND_WAIT,
			&ipi_data,
			sizeof(struct mcupm_ipi_data_s) / MCUPM_MBOX_SLOT_SIZE,
			2000);
		dev_info(dev, "MCUPM: %s RES_MEM(%d) SKIP_LOG(%d) ret(%d)\n",
			mcupm_plt_ackdata ? "Alive" : "Dead",
			has_reserved_memory, skip_logger, ret);
	}
	return 0;
}
void mcupm_plt_module_exit(struct device *dev)
{
	//Todo release resource
	dev_info(dev, "[MCUPM] mcupm plt module exit.\n");
}
#endif
