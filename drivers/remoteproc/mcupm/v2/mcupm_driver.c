// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#include <linux/delay.h>
#include <linux/io.h>
#include <linux/kthread.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>

#include "mcupm_driver.h"
#include "mcupm_plt.h"
#include "mcupm_ipi_id.h"
#include "mcupm_ipi_table.h"
#include "mcupm_timesync.h"

#if IS_ENABLED(CONFIG_OF_RESERVED_MEM)
#include <linux/of_reserved_mem.h>
#define MCUPM_MEM_RESERVED_KEY "mediatek,reserve-memory-mcupm_share"
bool has_reserved_memory;
bool skip_logger;
#if IS_ENABLED(CONFIG_MTK_EMI_LEGACY)
#include <soc/mediatek/emi.h>

#define MUCPM_MPU_REGION_ID	19
#define MUCPM_MPU_DOMAIN_ID	14
static unsigned long long mcupm_start;
static unsigned long long mcupm_end;
#endif
#endif

/* Todo implement mcupm driver pdata*/
struct platform_device *mcupm_pdev;
spinlock_t mcupm_mbox_lock[MCUPM_MBOX_TOTAL];

int mcupm_plt_ackdata;

static int mtk_ipi_init(struct platform_device *pdev)
{
	int ret;
	u32 val, i;
	struct device *dev = &pdev->dev;
	char name[32];
	bool legacy_mbox_dt;
	unsigned int mbox_total_number;

	struct mtk_mbox_device *mbox_dev = &mcupm_mboxdev;

	if (!of_property_read_u32(dev->of_node, "mediatek,mbox-extend", &val)) {
		mbox_total_number = val;
		legacy_mbox_dt = false;
	} else {
		mbox_total_number = 8;
		legacy_mbox_dt = true;
	}

	if (mbox_total_number > MCUPM_MBOX_TOTAL) {
		dev_err(dev, "[MCUPM] mbox number out-range %d\n", mbox_total_number);
		return -EINVAL;
	}

	mbox_dev->count = mbox_total_number;
	mbox_dev->recv_count = mbox_total_number;
	mbox_dev->send_count = mbox_total_number;
	ret = mtk_mbox_probe(pdev, mbox_dev, 0);
	if (ret) {
		dev_err(dev, "[MCUPM] mbox(0) probe fail on mbox-0, ret %d\n", ret);
		return -EINVAL;
	}

	for (i = 1; i < mbox_total_number; i++) {
		struct resource *res;
		resource_size_t offset, res_size;
		void __iomem *base = NULL;
		struct mtk_mbox_info *minfo_table = mbox_dev->info_table;

		if (legacy_mbox_dt == false) {
			res = platform_get_resource_byname(pdev,
					IORESOURCE_MEM, "mbox0_base");
			if (!res) {
				dev_err(dev, "[MCUPM] could not get resource for mbox0_base\n");
				return -ENODEV;
			}

			res_size = resource_size(res);
			offset = res->start + (i * res_size);
			base = devm_ioremap(dev, offset, res_size);
		} else { /* legacy mbox */
			snprintf(name, sizeof(name), "mbox%d_base", i);
			res = platform_get_resource_byname(pdev,
					IORESOURCE_MEM, name);
			if (!res) {
				dev_err(dev, "[MCUPM] could not get resource for %s\n", name);
				return -ENODEV;
			}

			base = devm_ioremap_resource(dev, res);
		}
		if (IS_ERR((void const *) base)) {
			ret = PTR_ERR(base);
			dev_err(dev, "mbox-%d can't remap(%llu) size=%llu ret=%d\n", i,
				offset,
				res_size,
				ret);
			return ret;
		}
		ret = mtk_smem_init(pdev, mbox_dev, i,
							base,
							minfo_table->set_irq_reg,
							minfo_table->clr_irq_reg,
							minfo_table->send_status_reg,
							minfo_table->recv_status_reg);
		if (ret) {
			dev_err(dev, "[MCUPM] mbox smem init fail on mbox-%d, ret %d\n",
				i, ret);
			return -EINVAL;
		}
	}

	dev_dbg(dev, "[MCUPM] ipi register\n");
	ret = mtk_ipi_device_register(&mcupm_ipidev, pdev, mbox_dev,
				      mbox_total_number);
	if (ret) {
		dev_err(dev, "[MCUPM] ipi_dev_register fail, ret %d\n", ret);
		return -EINVAL;
	}

	/* Initialize mcupm ipi driver. Move to struct mtk_mcupm */
	ret = mtk_ipi_register(&mcupm_ipidev, CH_S_PLATFORM, NULL, NULL,
			       (void *) &mcupm_plt_ackdata);
	if (ret) {
		dev_err(dev, "[MCUPM] ipi_register fail on ipi %d, ret %d\n", CH_S_PLATFORM, ret);
		return -EINVAL;
	}

	/* Initialize spin_lock for MCUPM HELPER for internal use. */
	for (i = 0; i < mbox_total_number; i++)
		spin_lock_init(&mcupm_mbox_lock[i]);

	return 0;
}
/* MCUPM RESERVED MEM */
static phys_addr_t mcupm_mem_base_phys;
static phys_addr_t mcupm_mem_base_virt;
static phys_addr_t mcupm_mem_size;

#if IS_ENABLED(CONFIG_OF_RESERVED_MEM)
static struct mcupm_reserve_mblock mcupm_reserve_mblock[NUMS_MCUPM_MEM_ID] = {
	{
		.num = MCUPM_MEM_ID,
		.size = 0x100 + MCUPM_PLT_LOGGER_BUF_LEN,
		/* logger header + 1M log buffer */
	},
#if !defined(CONFIG_MTK_GMO_RAM_OPTIMIZE) && !defined(CONFIG_MTK_MET_MEM_ALLOC)
	{
		.num = MCUPM_MET_ID,
		.size = MCUPM_MET_LOGGER_BUF_LEN,
	},
#endif
	{
		.num = MCUPM_EEMSN_MEM_ID,
		.size = MCUPM_PLT_EEMSN_BUF_LEN,
	},
	{
		.num = MCUPM_BRISKET_ID,
		.size = MCUPM_BRISKET_BUF_LEN,
	},
};

phys_addr_t mcupm_reserve_mem_get_phys(unsigned int id)
{
	if (id >= NUMS_MCUPM_MEM_ID) {
		dev_err(&mcupm_pdev->dev, "[MCUPM] no reserve memory for 0x%x", id);
		return 0;
	} else
		return mcupm_reserve_mblock[id].start_phys;
}

phys_addr_t mcupm_reserve_mem_get_virt(unsigned int id)
{
	if (id >= NUMS_MCUPM_MEM_ID) {
		dev_err(&mcupm_pdev->dev, "[MCUPM] no reserve memory for 0x%x", id);
		return 0;
	} else
		return (phys_addr_t)mcupm_reserve_mblock[id].start_virt;
}

phys_addr_t mcupm_reserve_mem_get_size(unsigned int id)
{
	if (id >= NUMS_MCUPM_MEM_ID) {
		dev_err(&mcupm_pdev->dev, "[MCUPM] no reserve memory for 0x%x", id);
		return 0;
	} else
		return mcupm_reserve_mblock[id].size;
}

#if defined(MODULE)
static int mcupm_assign_memory_block(void)
{
	int ret = 0;
	unsigned int id;
	phys_addr_t accumlate_memory_size = 0;

	//Todo consider remove global variable
	WARN_ON(!(mcupm_mem_base_phys && mcupm_mem_size));

	for (id = 0; id < NUMS_MCUPM_MEM_ID; id++) {
		mcupm_reserve_mblock[id].start_phys = mcupm_mem_base_phys +
			accumlate_memory_size;
		accumlate_memory_size += mcupm_reserve_mblock[id].size;

		dev_dbg(&mcupm_pdev->dev, "[MCUPM][reserve_mem:%d]: ", id);
		dev_dbg(&mcupm_pdev->dev, "phys:0x%llx - 0x%llx (0x%llx)\n",
			 mcupm_reserve_mblock[id].start_phys,
			 mcupm_reserve_mblock[id].start_phys +
			 mcupm_reserve_mblock[id].size,
			 mcupm_reserve_mblock[id].size);
	}

	accumlate_memory_size = 0;
	for (id = 0; id < NUMS_MCUPM_MEM_ID; id++) {
		mcupm_reserve_mblock[id].start_virt = mcupm_mem_base_virt +
			accumlate_memory_size;
		accumlate_memory_size += mcupm_reserve_mblock[id].size;
	}

	return ret;
}
static int mcupm_map_memory_region(void)
{
	struct device_node *rmem_node;
	struct reserved_mem *rmem;
	unsigned int id;

	/* Get reserved memory */
	rmem_node = of_find_compatible_node(NULL, NULL, MCUPM_MEM_RESERVED_KEY);
	if (!rmem_node) {
		dev_err(&mcupm_pdev->dev, "[MCUPM] no node for reserved memory\n");
		has_reserved_memory = false;
		skip_logger = true;
		for (id = 0; id < NUMS_MCUPM_MEM_ID; id++) {
			mcupm_reserve_mblock[id].start_phys = 0x0;
			mcupm_reserve_mblock[id].start_virt = 0x0;
		}
		return 0;
	}

	has_reserved_memory = true;

	rmem = of_reserved_mem_lookup(rmem_node);
	if (!rmem) {
		dev_err(&mcupm_pdev->dev, "[MCUPM] cannot lookup reserved memory\n");
		return -EINVAL;
	}

	mcupm_mem_base_phys = (phys_addr_t) rmem->base;
	mcupm_mem_size = (phys_addr_t) rmem->size;

	WARN_ON(!(mcupm_mem_base_phys && mcupm_mem_size));

    /* Mapping the MCUPM's SRAM address /
     * DMEM (Data Extended Memory) memory address /
     * Working buffer memory address to
     * kernel virtual address.
     */
	mcupm_mem_base_virt = (phys_addr_t) ioremap_wc(mcupm_mem_base_phys, mcupm_mem_size);

	if (!mcupm_mem_base_virt)
		return -ENOMEM;

	dev_info(&mcupm_pdev->dev, "[MCUPM]reserve mem: virt:0x%llx - 0x%llx (0x%llx)\n",
		 (unsigned long long)mcupm_mem_base_virt,
		 (unsigned long long)mcupm_mem_base_virt +
		 (unsigned long long)mcupm_mem_size,
		 (unsigned long long)mcupm_mem_size);

	if (mcupm_assign_memory_block()) {
		dev_err(&mcupm_pdev->dev, "[MCUPM] assign phys, virt address and size Failed\n");
		return -ENOMEM;
	}

	return 0;
}
#else
static int __init mcupm_reserve_mem_of_init(struct reserved_mem *rmem)
{
	unsigned int id;
	phys_addr_t accumlate_memory_size = 0;

	mcupm_mem_base_phys = (phys_addr_t) rmem->base;
	mcupm_mem_size = (phys_addr_t) rmem->size;

	WARN_ON(!(mcupm_mem_base_phys && mcupm_mem_size));

	dev_dbg(&mcupm_pdev->dev, "[MCUPM] phys:0x%llx - 0x%llx (0x%llx)\n",
		 (unsigned long long)rmem->base,
		 (unsigned long long)rmem->base +
		 (unsigned long long)rmem->size,
		 (unsigned long long)rmem->size);

	for (id = 0; id < NUMS_MCUPM_MEM_ID; id++) {
		mcupm_reserve_mblock[id].start_phys = mcupm_mem_base_phys +
			accumlate_memory_size;
		accumlate_memory_size += mcupm_reserve_mblock[id].size;

		dev_dbg(&mcupm_pdev->dev, "[MCUPM][reserve_mem:%d]: ", id);
		dev_dbg(&mcupm_pdev->dev, "phys:0x%llx - 0x%llx (0x%llx)\n",
			 mcupm_reserve_mblock[id].start_phys,
			 mcupm_reserve_mblock[id].start_phys +
			 mcupm_reserve_mblock[id].size,
			 mcupm_reserve_mblock[id].size);
	}

    //Todo: combine mcupm_reserve_mblock start_phys, start_virt
    //    and size in same loop
	accumlate_memory_size = 0;
	for (id = 0; id < NUMS_MCUPM_MEM_ID; id++) {
		mcupm_reserve_mblock[id].start_virt = mcupm_mem_base_virt +
			accumlate_memory_size;
		accumlate_memory_size += mcupm_reserve_mblock[id].size;
	}

	WARN_ON(accumlate_memory_size > mcupm_mem_size);
	return 0;
}
RESERVEDMEM_OF_DECLARE(mcupm_reservedmem, MCUPM_MEM_RESERVED_KEY,
	mcupm_reserve_mem_of_init);

static int mcupm_reserve_memory_init(void)
{
	unsigned int id;
	phys_addr_t accumlate_memory_size;

	if (NUMS_MCUPM_MEM_ID == 0)
		return 0;

	if (mcupm_mem_base_phys == 0)
		return -ENOMEM;

	accumlate_memory_size = 0;
	mcupm_mem_base_virt = (phys_addr_t) ioremap_wc(mcupm_mem_base_phys, mcupm_mem_size);

	if (!mcupm_mem_base_virt)
		return -ENOMEM;

	dev_dbg(&mcupm_pdev->dev, "[MCUPM]reserve mem: virt:0x%llx - 0x%llx (0x%llx)\n",
		 (unsigned long long)mcupm_mem_base_virt,
		 (unsigned long long)mcupm_mem_base_virt +
		 (unsigned long long)mcupm_mem_size,
		 (unsigned long long)mcupm_mem_size);

	for (id = 0; id < NUMS_MCUPM_MEM_ID; id++) {
		mcupm_reserve_mblock[id].start_virt = mcupm_mem_base_virt +
			accumlate_memory_size;
		accumlate_memory_size += mcupm_reserve_mblock[id].size;
	}

	WARN_ON(accumlate_memory_size > mcupm_mem_size);
	return 0;
}

#endif
#endif

/* MCUPM HELPER. User is apmcu_sspm_mailbox_read/write*/
int mcupm_plat_read(unsigned int mbox, unsigned int slot, void *buf,
			unsigned int len)
{
	if (WARN_ON(len > (mcupm_mboxdev.pin_send_table[mbox]).msg_size)) {
		dev_err(&mcupm_pdev->dev, "mbox:%u warning\n", mbox);
		return -EINVAL;
	}

	return mtk_mbox_read(&mcupm_mboxdev, mbox, slot,
				buf, len * MBOX_SLOT_SIZE);
}

int mcupm_mbox_write(unsigned int mbox, unsigned int slot, void *buf,
			unsigned int len)
{
	unsigned long flags;
	unsigned int status;
	int ret;

	if (WARN_ON(len > (mcupm_mboxdev.pin_send_table[mbox]).msg_size) ||
		WARN_ON(!buf)) {
		dev_err(&mcupm_pdev->dev, "mbox:%u warning\n", mbox);
		return -EINVAL;
	}

	spin_lock_irqsave(&mcupm_mbox_lock[mbox], flags);
	status = mtk_mbox_check_send_irq(&mcupm_mboxdev, mbox,
				(mcupm_mboxdev.pin_send_table[mbox]).pin_index);
	if (status != 0) {
		spin_unlock_irqrestore(&mcupm_mbox_lock[mbox], flags);
		return MBOX_PIN_BUSY;
	}
	spin_unlock_irqrestore(&mcupm_mbox_lock[mbox], flags);

	ret = mtk_mbox_write(&mcupm_mboxdev, mbox, slot
				, buf, len * MBOX_SLOT_SIZE);
	if (ret != MBOX_DONE)
		return ret;
	/* Ensure that all writes to SRAM are committed */
	mb();

	return 0;
}

void *get_mcupm_ipidev(void)
{
	return &mcupm_ipidev;
}

#if IS_ENABLED(CONFIG_MTK_EMI_LEGACY)
static void mcupm_set_emi_mpu(phys_addr_t base, phys_addr_t size)
{
	mcupm_start = base;
	mcupm_end = base + size - 1;
}

static void mcupm_lock_emi_mpu(void)
{
	if (mcupm_mem_size > 0)
		mcupm_set_emi_mpu(mcupm_mem_base_phys, mcupm_mem_size);
}

static int post_mcupm_set_emi_mpu(void)
{
	struct emimpu_region_t rg_info;

	mtk_emimpu_init_region(&rg_info, MUCPM_MPU_REGION_ID);

	mtk_emimpu_set_addr(&rg_info, mcupm_start, mcupm_end);

	mtk_emimpu_set_apc(&rg_info, 0, MTK_EMIMPU_NO_PROTECTION);

	mtk_emimpu_set_apc(&rg_info, MUCPM_MPU_DOMAIN_ID,
						MTK_EMIMPU_NO_PROTECTION);

	mtk_emimpu_set_protection(&rg_info);

	mtk_emimpu_free_region(&rg_info);

	return 0;
}
#endif

static int mcupm_device_probe(struct platform_device *pdev)
{
	int ret;
	struct device *dev = &pdev->dev;

	mcupm_pdev = pdev;


	if (of_property_read_bool(dev->of_node, "skip-logger"))
		skip_logger = true;
	else
		skip_logger = false;

#if IS_ENABLED(CONFIG_OF_RESERVED_MEM)
#if defined(MODULE)
	if (mcupm_map_memory_region()) {
		dev_err(dev, "[MCUPM] Reserved Memory Failed\n");
		return -ENOMEM;
	}
#else
	if (mcupm_reserve_memory_init()) {
		dev_err(dev, "[MCUPM] Reserved Memory Failed\n");
		return -ENOMEM;
	}
#endif
#if IS_ENABLED(CONFIG_MTK_EMI_LEGACY)
	if (has_reserved_memory) {
		mcupm_lock_emi_mpu();
		post_mcupm_set_emi_mpu();
	}
#endif
#endif

	ret = mtk_ipi_init(pdev);
	if (ret) {
		dev_err(dev, "[MCUPM] ipi interface init fail, ret %d\n", ret);
		return ret;
	}

	dev_info(dev, "MCUPM is ready to service IPI\n");

	ret = mcupm_plt_module_init(dev);
	if (ret) {
		dev_err(dev, "[MCUPM] plt module init fail, ret %d\n", ret);
		return ret;
	}

	ret = mcupm_timesync_init(dev);
	if (ret) {
		dev_err(dev, "MCUPM timesync init fail\n");
		return ret;
	}
	return 0;
}
static int mcupm_device_remove(struct platform_device *pdev)
{
	//Todo implement remove ipi interface and memory
	mcupm_plt_module_exit(&pdev->dev);
	return 0;
}

#if IS_ENABLED(CONFIG_PM)
static int mt6779_mcupm_suspend(struct device *dev)
{
	mcupm_timesync_suspend();
	return 0;
}

static int mt6779_mcupm_resume(struct device *dev)
{
	mcupm_timesync_resume();
	return 0;
}

static const struct dev_pm_ops mt6779_mcupm_dev_pm_ops = {
	.suspend = mt6779_mcupm_suspend,
	.resume  = mt6779_mcupm_resume,
};
#endif

static const struct of_device_id mcupm_of_match[] = {
	{ .compatible = "mediatek,mt8196-mcupm", },
	{},
};
// Add this marco to insmod mcupm.ko
MODULE_DEVICE_TABLE(of, mcupm_of_match);

static const struct platform_device_id mcupm_id_table[] = {
	{ "mcupm", 0},
	{ },
};

static struct platform_driver mtk_mcupm_driver = {
	.shutdown = NULL,
	.suspend = NULL,
	.resume = NULL,
	.probe = mcupm_device_probe,
	.remove = mcupm_device_remove,
	.driver = {
		.name = "mcupm",
		.owner = THIS_MODULE,
		.of_match_table = mcupm_of_match,
#if IS_ENABLED(CONFIG_PM)
		.pm = &mt6779_mcupm_dev_pm_ops,
#endif

	},
	.id_table = mcupm_id_table,
};

MODULE_DESCRIPTION("MEDIATEK Module MCUPM driver");
MODULE_LICENSE("GPL");

module_platform_driver(mtk_mcupm_driver);
