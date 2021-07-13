/*
 * Copyright (C) 2016 MediaTek Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See http://www.gnu.org/licenses/gpl-2.0.html for more details.
 */

#include <linux/module.h>
#include <linux/of_fdt.h>
#include <linux/of.h>
#include <linux/slab.h>
#include <linux/of_address.h>
#include <linux/fs.h>
#include <linux/seq_file.h>
#include <linux/proc_fs.h>


//#include <mt-plat/mtk_secure_api.h>
//#include <mt-plat/mtk_wd_api.h>
//#include <mt-plat/sync_write.h>
//#include <mt-plat/mtk_platform_debug.h>
#include "dfd.h"
#include "dfd_platform.h"


#ifdef CONFIG_MTK_DBGTOP
extern int mtk_dbgtop_dfd_timeout(int value_abnormal, int value_normal);
#endif

static struct dfd_drv *drv;
const struct plt_cfg_dfd cfg_dfd;


#if 0
#define mt_secure_call(_fun_id, _arg0, _arg1, _arg2, _arg3) \
        mt_secure_call_all(_fun_id, _arg0, _arg1, _arg2, _arg3, 0, 0, 0)

size_t mt_secure_call_all(size_t function_id,
        size_t arg0, size_t arg1, size_t arg2,
        size_t arg3, size_t *r1, size_t *r2, size_t *r3)
{
        LOCAL_REG_SET_DECLARE;

#ifdef CONFIG_ARM64
        __asm__ volatile ("smc #0x0\n" : "+r"(reg0),
                "+r"(reg1), "+r"(reg2), "+r"(reg3), "+r"(reg4));
#else
        __asm__ volatile (__SMC(0) : "+r"(reg0),
                "+r"(reg1), "+r"(reg2), "+r"(reg3), "+r"(reg4));
#endif
        ret = reg0;
        if (r1 != NULL)
                *r1 = reg1;
        if (r2 != NULL)
                *r2 = reg2;
        if (r3 != NULL)
                *r3 = reg3;
        return ret;
}
#endif



/* return -1 for error indication */
int dfd_setup(void)
{
	int ret = 0;
	//int dfd_doe;
	//struct wd_api *wd_api = NULL;

	if (drv && (drv->enabled == 1) && (drv->base_addr > 0)) {
		/* check support or not first */
		if (check_dfd_support() == 0)
			return -1;
#if 0

		/* get watchdog api */
		ret = get_wd_api(&wd_api);
		if (ret < 0)
			return ret;

#ifdef CONFIG_MTK_DBGTOP
		mtk_dbgtop_dfd_timeout(drv->rg_dfd_timeout, 0);
#else
		wd_api->wd_dfd_count_en(1);
		wd_api->wd_dfd_thermal1_dis(1);
		wd_api->wd_dfd_thermal2_dis(0);
		wd_api->wd_dfd_timeout(drv->rg_dfd_timeout);
#endif
#endif
		ret = arm_smccc_smc(MTK_SIP_KERNEL_DFD,
			DFD_SMC_MAGIC_SETUP,
			(u64) drv->base_addr, drv->chain_length, 0);
		//ret = mt_secure_call(MTK_SIP_KERNEL_DFD,
		//	DFD_SMC_MAGIC_SETUP,
		//	(u64) drv->base_addr, drv->chain_length, 0);

		if (ret < 0)
			return ret;

		//if (set_sram_flag_dfd_valid() < 0)
		//	return -1;

		return ret;
	} else
		return -1;
}

#if 0
static int __init fdt_get_chosen(unsigned long node, const char *uname,
		int depth, void *data)
{
	if (depth != 1 || (strcmp(uname, "chosen") != 0
				&& strcmp(uname, "chosen@0") != 0))
		return 0;

	*(unsigned long *)data = node;
	return 1;
}
#endif

int dfd_get(void **data)
{
	unsigned int i;
	unsigned long paddr;
	void *vaddr;
	//DEF_PLAT_SRAM_FLAG* plat = NULL;
	int len = 0;

	if (data == NULL)
		return 0;

	*data = NULL;

	//if (dfd_internal_dump_check_triggered_or_not()) {
	if(1) {
		paddr = drv->base_addr;
		/* check pa */
		if (paddr == 0) {
			pr_err("[dfd] pa is invalid -> skip\npa = 0x%llx\n",
			        paddr);
			return 0;
		}
		vaddr = ioremap(paddr, cfg_dfd.buffer_length);
		if (vaddr) {
			/* insert chip id */
			for (i = 0; i <= 7; ++i)
				*(char *)(*data + cfg_dfd.chip_id_offset + i) = cfg_dfd.chip_id[i];
			len = cfg_dfd.buffer_length;
			
			pr_info("[dfd] pa = 0x%lx, va = 0x%p, length = 0x%lx\n",
					paddr, vaddr, cfg_dfd.buffer_length);

	
			*data = vaddr;
		} else {
			pr_err("[dfd] ioremap fail\n");
		}

	}

	return len;
}

static int dfd_data_show(struct seq_file *m, void *v)
{
	char *buf = NULL;
	int len = 0;

	/* Save dfd buffer */
	len = dfd_get((void **)&buf);

	if (buf != NULL) {
		if (len > 0) {
			seq_write(m, buf, len);
		}	
	}
	return 0;
}

static int dfd_dump_file_open(struct inode *inode, struct file *file)
{
        return single_open(file, dfd_data_show, inode->i_private);
}

static const struct file_operations dfd_dump_file_ops = {
        .owner = THIS_MODULE,
        .open = dfd_dump_file_open,
        .read = seq_read,
        .llseek = seq_lseek,
        .release = single_release,
};



static int __init dfd_init(void)
{
	struct device_node *dev_node, *infra_node;
	//unsigned long node;
	//const void *prop;
	unsigned int val;
	struct proc_dir_entry *entry;

pr_err("dfd_init 1\n");
	drv = kzalloc(sizeof(struct dfd_drv), GFP_KERNEL);
	if (!drv) {
		pr_err("dfd_init kzalloc fail\n");
		return -ENOMEM;
	}

	/* get dfd settings */
	dev_node = of_find_compatible_node(NULL, NULL, "mediatek,dfd");
	if (dev_node) {
		if (of_property_read_u32(dev_node, "mediatek,enabled", &val))
			drv->enabled = 0;
		else
			drv->enabled = val;

		if (of_property_read_u32(dev_node,
					"mediatek,chain_length", &val))
			drv->chain_length = 0;
		else
			drv->chain_length = val;

		if (of_property_read_u32(dev_node,
					"mediatek,rg_dfd_timeout", &val))
			drv->rg_dfd_timeout = 0;
		else
			drv->rg_dfd_timeout = val;
		
		if (of_property_read_u32(dev_node,
					"dfd,base_addr_msb", &val))
			drv->base_addr_msb = 0;
		else
			drv->base_addr_msb = val;

		if (of_property_read_u32(dev_node,
				"dfd,base_addr", &val))
			return -ENODEV;
		else
			drv->base_addr = val;

		pr_err("dfd_init 2:  dfd, base_addr_msb: 0x%x ,base_addr: 0x%x \n",drv->base_addr_msb,  drv->base_addr);
	} else
		return -ENODEV;


	if (drv->enabled == 0)
		return 0;

pr_err("dfd_init 3\n");
	//of_scan_flat_dt(fdt_get_chosen, &node);
	//if (node) {
	//	prop = of_get_flat_dt_prop(node, "dfd,base_addr_msb", NULL);
	//	drv->base_addr_msb = (prop) ? of_read_number(prop, 1) : 0;
	//} else {
	//	drv->base_addr_msb = 0;
	//}


	infra_node = of_find_compatible_node(NULL, NULL,
			"mediatek,infracfg_ao");
	if (infra_node) {
		void __iomem *infra = of_iomap(infra_node, 0);

		if (infra && drv->base_addr_msb) {
			infra += dfd_infra_base();
			writel(readl(infra)
				| (drv->base_addr_msb >> dfd_ap_addr_offset()),
				infra);
		}
	}

	/* get base address if enabled */
	//of_scan_flat_dt(fdt_get_chosen, &node);
	//if (node) {
	//	prop = of_get_flat_dt_prop(node, "dfd,base_addr", NULL);
	//	drv->base_addr = (prop) ? (u64) of_read_number(prop, 2) : 0;
	//} else
	//	return -ENODEV;


	pr_err("dfd_init 4\n");		
	entry = proc_create("dfd_dump", 0444, NULL, &dfd_dump_file_ops);
	if (!entry) {
		pr_err("dfd_dump: failed to create proc entry\n");
	}

	dfd_setup();

	return 0;
}

late_initcall(dfd_init);
