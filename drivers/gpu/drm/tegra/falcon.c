/*
 * Copyright (c) 2014-2015, NVIDIA Corporation.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "drm.h"
#include "falcon.h"
#include "hw_falcon.h"

#define FALCON_IDLE_TIMEOUT_DEFAULT_US		10000
#define FALCON_IDLE_CHECK_PERIOD_US		10

/**
 * This is an arbitrary magic number that is implanted in the header of the
 * firmware binary. Used as a sanity check vs bad firmware binary or endianness
 * issues.
 */
#define FALCON_FW_MAGIC			0x10de

/* Used in the firmware binary to indicate that there is no FCE. */
#define FALCON_FW_FCE_ABSENT		0xa5a5a5a5

/**
 * _wait_for - magic (register) wait macro
 *
 * Does the right thing for modeset paths when run under kdgb or similar atomic
 * contexts. Note that it's important that we check the condition again after
 * having timed out, since the timeout could be due to preemption or similar and
 * we've never had a chance to check the condition before the timeout.
 */
#define _wait_for(COND, MS, W) ({ \
	unsigned long timeout__ = jiffies + msecs_to_jiffies(MS) + 1;	\
	int ret__ = 0;							\
	while (!(COND)) {						\
		if (time_after(jiffies, timeout__)) {			\
			if (!(COND))					\
				ret__ = -ETIMEDOUT;			\
			break;						\
		}							\
		if (W && drm_can_sleep())  {				\
			msleep(W);					\
		} else {						\
			cpu_relax();					\
		}							\
	}								\
	ret__;								\
})

#define wait_for(COND, MS) _wait_for(COND, MS, 1)
#define wait_for_atomic(COND, MS) _wait_for(COND, MS, 0)
#define wait_for_atomic_us(COND, US) _wait_for((COND), \
					       DIV_ROUND_UP((US), 1000), 0)

static int falcon_wait_idle(struct falcon *falcon)
{
	return wait_for_atomic_us(
		!falcon_readl(falcon, falcon_idlestate_r()),
		FALCON_IDLE_TIMEOUT_DEFAULT_US);
}

int falcon_dma_wait_idle(struct falcon *falcon)
{
	return wait_for_atomic_us(
		(falcon_dmatrfcmd_idle_true_v() ==
		 falcon_dmatrfcmd_idle_v(falcon_readl(falcon,
						      falcon_dmatrfcmd_r()))),
		FALCON_IDLE_TIMEOUT_DEFAULT_US);
}

static int falcon_wait_mem_scrubbing(struct falcon *falcon)
{

	return wait_for_atomic_us(
		!(falcon_readl(falcon, falcon_dmactl_r()) &
		  (falcon_dmactl_dmem_scrubbing_m() |
		   falcon_dmactl_imem_scrubbing_m())),
		FALCON_IDLE_TIMEOUT_DEFAULT_US);
}

/* Copies data pointed to by pa into falcon data or instruction memory. */
static int falcon_copy_chunk(struct falcon *falcon,
			     phys_addr_t base,
			     unsigned int offset,
			     enum falcon_memory target)
{
	u32 cmd = falcon_dmatrfcmd_size_256b_f();
	u32 base_offset =  falcon_dmatrffboffs_offs_f(base);
	u32 i_offset = falcon_dmatrfmoffs_offs_f(offset);

	if (target == FALCON_MEMORY_IMEM)
		cmd |= falcon_dmatrfcmd_imem_true_f();

	falcon_writel(falcon, i_offset, falcon_dmatrfmoffs_r());
	falcon_writel(falcon, base_offset, falcon_dmatrffboffs_r());
	falcon_writel(falcon, cmd, falcon_dmatrfcmd_r());

	return falcon_dma_wait_idle(falcon);
}

static int falcon_setup_ucode_image(struct falcon *falcon,
				    const struct firmware *ucode_fw)
{
	/* image data is little endian. */
	u32 *ucode_vaddr = falcon->ucode_vaddr;
	struct falcon_ucode_v1 ucode;
	size_t i;

	/* copy the whole thing taking into account endianness */
	for (i = 0; i < ucode_fw->size / sizeof(u32); i++)
		ucode_vaddr[i] = le32_to_cpu(((u32 *)ucode_fw->data)[i]);

	ucode.bin_header = (struct falcon_ucode_bin_header_v1 *)ucode_vaddr;
	/* endian problems would show up right here */
	if (ucode.bin_header->bin_magic != FALCON_FW_MAGIC) {
		dev_err(falcon->dev, "failed to get firmware magic");
		return -EINVAL;
	}
	if (ucode.bin_header->bin_ver != 1) {
		dev_err(falcon->dev, "unsupported firmware version");
		return -ENOENT;
	}
	/* shouldn't be bigger than what firmware thinks */
	if (ucode.bin_header->bin_size > ucode_fw->size) {
		dev_err(falcon->dev, "ucode image size inconsistency");
		return -EINVAL;
	}

	ucode.os_header = (struct falcon_ucode_os_header_v1 *)
		(((void *)ucode_vaddr) +
		 ucode.bin_header->os_bin_header_offset);

	if (ucode.bin_header->fce_bin_header_offset != FALCON_FW_FCE_ABSENT) {
		ucode.fce_header = (struct falcon_ucode_fce_header_v1 *)
			(((void *)ucode_vaddr) +
			 ucode.bin_header->fce_bin_header_offset);
		falcon->fce.size = ucode.fce_header->fce_ucode_size;
		falcon->fce.data_offset =
			ucode.bin_header->fce_bin_data_offset;
	}

	falcon->os.size = ucode.bin_header->os_bin_size;
	falcon->os.bin_data_offset = ucode.bin_header->os_bin_data_offset;
	falcon->os.code_offset = ucode.os_header->os_code_offset;
	falcon->os.code_size   = ucode.os_header->os_code_size;
	falcon->os.data_offset = ucode.os_header->os_data_offset;
	falcon->os.data_size   = ucode.os_header->os_data_size;

	return 0;
}

static int falcon_read_ucode(struct falcon *falcon, char *ucode_name)
{
	const struct firmware *ucode_fw;
	int err;

	falcon->ucode_paddr = 0;
	falcon->ucode_vaddr = NULL;

	err = request_firmware(&ucode_fw, ucode_name, falcon->dev);
	if (err) {
		dev_err(falcon->dev, "failed to get firmware\n");
		return err;
	}

	falcon->ucode_size = ucode_fw->size;

	falcon->ucode_vaddr = falcon->ops.alloc(falcon, ucode_fw->size,
						&falcon->ucode_paddr);

	if (!falcon->ucode_vaddr) {
		dev_err(falcon->dev, "dma memory mapping failed");
		err = -ENOMEM;
		goto clean_up;
	}

	err = falcon_setup_ucode_image(falcon, ucode_fw);
	if (err) {
		dev_err(falcon->dev, "failed to parse firmware image\n");
		goto clean_up;
	}

	falcon->ucode_valid = true;

	release_firmware(ucode_fw);

	return 0;

clean_up:
	if (falcon->ucode_vaddr) {
		falcon->ops.free(falcon, falcon->ucode_size,
				 falcon->ucode_paddr, falcon->ucode_vaddr);
		falcon->ucode_vaddr = NULL;
		falcon->ucode_paddr = 0;
	}

	release_firmware(ucode_fw);

	return err;
}

static int falcon_validate_reg(struct falcon *falcon, u32 offset, int count)
{
	struct resource *r;

	if (count < 0)
		return -EINVAL;

	r = platform_get_resource(to_platform_device(falcon->dev),
				  IORESOURCE_MEM, 0);
	if (!r) {
		dev_err(falcon->dev, "failed to get memory resource\n");
		return -ENODEV;
	}

	if (offset + 4 * count > resource_size(r))
		return -EPERM;

	return 0;
}

u32 falcon_readl(struct falcon *falcon, u32 offset)
{
	return readl(falcon->regs + offset);
}

void falcon_writel(struct falcon *falcon, u32 value, u32 offset)
{
	writel(value, falcon->regs + offset);
}

int falcon_read_module_regs(struct falcon *falcon, u32 offset, int count,
			    u32 *values)
{
	int err;

	/* verify offset */
	err = falcon_validate_reg(falcon, offset, count);
	if (err)
		return err;

	while (count--) {
		*(values++) = falcon_readl(falcon, offset);
		offset += 4;
	}
	rmb();

	return 0;
}

int falcon_write_module_regs(struct falcon *falcon, u32 offset, int count,
			     const u32 *values)
{
	int err;

	/* verify offset */
	err = falcon_validate_reg(falcon, offset, count);
	if (err)
		return err;

	while (count--) {
		falcon_writel(falcon, *(values++), offset);
		offset += 4;
	}
	wmb();

	return 0;
}

int falcon_init(struct falcon *falcon)
{
	return 0;
}

void falcon_exit(struct falcon *falcon)
{
	if (falcon->ucode_vaddr) {
		falcon->ops.free(falcon, falcon->ucode_size,
				 falcon->ucode_paddr, falcon->ucode_vaddr);
		falcon->ucode_vaddr = NULL;
		falcon->ucode_paddr = 0;
	}
}

int falcon_boot(struct falcon *falcon, char *ucode_name)
{
	u32 offset;
	int err = 0;

	if (falcon->booted)
		return 0;

	if (!falcon->ucode_valid) {
		err = falcon_read_ucode(falcon, ucode_name);
		if (err)
			return err;
	}

	err = falcon_wait_mem_scrubbing(falcon);
	if (err)
		return err;

	falcon_writel(falcon, 0, falcon_dmactl_r());

	falcon_writel(falcon, (falcon->ucode_paddr +
			       falcon->os.bin_data_offset) >> 8,
		      falcon_dmatrfbase_r());

	for (offset = 0; offset < falcon->os.data_size; offset += 256)
		falcon_copy_chunk(falcon,
				  falcon->os.data_offset + offset, offset,
				  FALCON_MEMORY_DATA);

	for (offset = 0; offset < falcon->os.code_size; offset += 256)
		falcon_copy_chunk(falcon,
				  falcon->os.code_offset + offset, offset,
				  FALCON_MEMORY_IMEM);

	/* setup falcon interrupts and enable interface */
	falcon_writel(falcon, falcon_irqmset_ext_f(0xff)  |
			      falcon_irqmset_swgen1_set_f() |
			      falcon_irqmset_swgen0_set_f() |
			      falcon_irqmset_exterr_set_f() |
			      falcon_irqmset_halt_set_f() |
			      falcon_irqmset_wdtmr_set_f(),
		      falcon_irqmset_r());
	falcon_writel(falcon, falcon_irqdest_host_ext_f(0xff) |
			      falcon_irqdest_host_swgen1_host_f() |
			      falcon_irqdest_host_swgen0_host_f() |
			      falcon_irqdest_host_exterr_host_f() |
			      falcon_irqdest_host_halt_host_f(),
		      falcon_irqdest_r());

	falcon_writel(falcon, falcon_itfen_mthden_enable_f() |
			      falcon_itfen_ctxen_enable_f(),
		      falcon_itfen_r());

	/* boot falcon */
	falcon_writel(falcon, falcon_bootvec_vec_f(0), falcon_bootvec_r());
	falcon_writel(falcon, falcon_cpuctl_startcpu_true_f(),
		      falcon_cpuctl_r());

	err = falcon_wait_idle(falcon);
	if (err) {
		dev_err(falcon->dev, "boot failed due to timeout");
		return err;
	}

	falcon->booted = true;

	dev_info(falcon->dev, "booted");

	return 0;
}

int falcon_power_on(struct falcon *falcon)
{
	return 0;
}

int falcon_power_off(struct falcon *falcon)
{
	falcon->booted = false;

	return 0;
}

