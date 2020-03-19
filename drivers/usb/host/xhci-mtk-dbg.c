/*
 * MediaTek xHCI Host Controller Driver
 *
 * Copyright (c) 2015 MediaTek Inc.
 * Author:
 *  Chunfeng Yun <chunfeng.yun@mediatek.com>
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/debugfs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include "xhci.h"
#include "xhci-mtk.h"
#include "coreboot.h"


#define REGTAG "[REGISTER] "
#define u3p_puts(fmt)   seq_puts(m, REGTAG fmt)
#define u3p_reg(fmt, arg...)   seq_printf(m, REGTAG fmt, ##arg)
#define u3p_dump(mo, ty, me, v) seq_printf(m, REGTAG "%s.%s[0x%08lX]: 0x%08X\n", mo, #me, offsetof(ty, me), readl(&v->me))

#define REG_SPM_POWERON_CONFIG_EN          (void *)(mtk_spm + 0x000)
#define REG_SPM_SSPM_PWR_CON               (void *)(mtk_spm + 0x390)

struct xhci_usbxx_set {
	unsigned int offset;
	const char *name;
	unsigned int width;
	const char *comment;
};

#define XHCI_INIT_VALUE 0x0

/*
 * Module name: ssusb_sifslv_ippc Base address: (+11280700h)
 * Address	Name	Width		Register Function
 */
static struct xhci_usbxx_set ssusb_sifslv_ippc[] = {
	{ 0x0000, "SSUSB_IP_PW_CTRL0",	32, "SSUSB IP Power and Clock Control Register 0" },
	{ 0x0004, "SSUSB_IP_PW_CTRL1",	32, "SSUSB IP Power and Clock Control Register 1" },
	{ 0x0008, "SSUSB_IP_PW_CTRL2",	32, "SSUSB IP Power and Clock Control Register 2" },
	{ 0x000c, "SSUSB_IP_PW_CTRL3",	32, "SSUSB IP Power and Clock Control Register 3" },
	{ 0x0010, "SSUSB_IP_PW_STS1",	32, "SSUSB IP Power and Clock Status Register 1" },
	{ 0x0014, "SSUSB_IP_PW_STS2",	32, "SSUSB IP Power and Clock Status Register 2" },
	{ 0x0018, "SSUSB_OTG_STS",	32, "SSUSB OTG STATUS" },
	{ 0x001c, "SSUSB_OTG_STS_CLR",	32, "SSUSB OTG STATUS CLEAR" },
	{ 0x0020, "SSUSB_IP_MAC_CAP",	32, "SSUSB IP MAC Capability Register" },
	{ 0x0024, "SSUSB_IP_XHCI_CAP",	32, "SSUSB IP xHCI Capability Register" },
	{ 0x0028, "SSUSB_IP_DEV_CAP",	32, "SSUSB IP Device Capability Register" },
	{ 0x002c, "SSUSB_OTG_INT_EN",	32, "SSUSB OTG INTERRUPT Enable" },
	{ 0x0030, "SSUSB_U3_CTRL_0P",	32, "SSUSB IP U3 Port 0 Control Register" },
	{ 0x0038, "SSUSB_U3_CTRL_1P",	32, "SSUSB IP U3 Port 1 Control Register" },
	{ 0x0040, "SSUSB_U3_CTRL_2P",	32, "SSUSB IP U3 Port 2 Control Register" },
	{ 0x0048, "SSUSB_U3_CTRL_3P",	32, "SSUSB IP U3 Port 3 Control Register" },
	{ 0x0050, "SSUSB_U2_CTRL_0P",	32, "SSUSB IP U2 Port 0 Control Register" },
	{ 0x0058, "SSUSB_U2_CTRL_1P",	32, "SSUSB IP U2 Port 1 Control Register" },
	{ 0x0060, "SSUSB_U2_CTRL_2P",	32, "SSUSB IP U2 Port 2 Control Register" },
	{ 0x0068, "SSUSB_U2_CTRL_3P",	32, "SSUSB IP U2 Port 3 Control Register" },
	{ 0x0070, "SSUSB_U2_CTRL_4P",	32, "SSUSB IP U2 Port 4 Control Register" },
	{ 0x0078, "SSUSB_U2_CTRL_5P",	32, "SSUSB IP U2 Port 5 Control Register" },
	{ 0x007c, "SSUSB_U2_PHY_PLL",	32, "SSUSB U2 PHY PLL Control Register" },
	{ 0x0080, "SSUSB_DMA_CTRL",	32, "SSUSB DMA Control Register" },
	{ 0x0084, "SSUSB_MAC_CK_CTRL",	32, "SSUSB MAC Clock Control Register" },
	{ 0x0088, "SSUSB_CSR_CK_CTRL",	32, "" },
	{ 0x008c, "SSUSB_REF_CK_CTRL",	32, "SSUSB Reference Clock Control Register" },
	{ 0x0090, "SSUSB_XHCI_CK_CTRL",	32, "SSUSB XHCI Clock Control Register" },
	{ 0x0094, "SSUSB_XHCI_RST_CTRL", 32, "SSUSB XHCI Reset Control Register" },
	{ 0x0098, "SSUSB_DEV_RST_CTRL",	32, "SSUSB Device Reset Control Register" },
	{ 0x009c, "SSUSB_SYS_CK_CTRL",	32, "SSUSB System Clock Control Register" },
	{ 0x00a0, "SSUSB_HW_ID",	32, "SSUSB HW ID" },
	{ 0x00a4, "SSUSB_HW_SUB_ID",	32, "SSUSB HW SUB ID" },
	{ 0x00b0, "SSUSB_PRB_CTRL0",	32, "Probe Control Register 0" },
	{ 0x00b4, "SSUSB_PRB_CTRL1",	32, "Probe Control Register 1" },
	{ 0x00b8, "SSUSB_PRB_CTRL2",	32, "Probe Control Register 2" },
	{ 0x00bc, "SSUSB_PRB_CTRL3",	32, "Probe Control Register 3" },
	{ 0x00c0, "SSUSB_PRB_CTRL4",	32, "Probe Control Register 4" },
	{ 0x00c4, "SSUSB_PRB_CTRL5",	32, "Probe Control Register 5" },
	{ 0x00c8, "SSUSB_IP_SPARE0",	32, "SSUSB IP Spare Register0" },
	{ 0x00cc, "SSUSB_IP_SPARE1",	32, "SSUSB IP Spare Register1" },
	{ 0x00f8, "SSUSB_IP_SLV_TMOUT",		 32, "SSUSB IP SLAVE TIMEOUT" },
	{ 0x00fc, "SSUSB_IP_RSV",		 32, "SSUSB IP SSUSB_IP_RSV TIMEOUT" },
	{ 0, NULL, 0, NULL }
};


/*
 * Module name: ssusb2_xhci_exclude_port_csr Base address: (+11270000h)
 * Address		Name	Width		Register Function
 */
static struct xhci_usbxx_set ssusb_xhci_exclude_port_csr[] = {
	{ 0x0000, "CAPLENGTH",	32, "Capability Register Length" },
	{ 0x0004, "HCSPARAMS1",	32, "Structural Parameters 1" },
	{ 0x0008, "HCSPARAMS2",	32, "Structural Parameters 2" },
	{ 0x000c, "HCSPARAMS3",	32, "Structural Parameters 3" },
	{ 0x0010, "HCCPARAMS",	32, "Capability Parameters" },
	{ 0x0014, "DBSOFF",	32, "Doorbell Offset" },
	{ 0x0018, "RTSOFF",	32, "Runtime Register Space Offset" },
	{ 0x0020, "USBCMD",	32, "USB Command" },
	{ 0x0024, "USBSTS",	32, "USB Status" },
	{ 0x0028, "PAGESIZE",	32, "Page Size" },
	{ 0x0034, "DNCTRL",	32, "Device Notification Control" },
	{ 0x0038, "CRCR1",	32, "Command Ring Control 1" },
	{ 0x003c, "CRCR2",	32, "Command Ring Control 2" },
	{ 0x0050, "DCBAAP_LO",	32, "Device Context Base Address Array Pointer Lo" },
	{ 0x0054, "DCBAAP_HI",	32, "Device Context Base Address Array Pointer High" },
	{ 0x0058, "CONFIG",	32, "Configure" },
	{ 0x0500, "SUPP_PTCL_REG1", 32, "xHCI Supported Protocol Capability 1 Register" },
	{ 0x0504, "SUPP_PTCL_REG2", 32, "xHCI Supported Protocol Capability 2 Register" },
	{ 0x0508, "SUPP_PTCL_REG3", 32, "xHCI Supported Protocol Capability 3 Register" },
	{ 0x0510, "SUPP_PTCL_REG4", 32, "xHCI Supported Protocol Capability 4 Register" },
	{ 0x0514, "SUPP_PTCL_REG5", 32, "xHCI Supported Protocol Capability 5 Register" },
	{ 0x0518, "SUPP_PTCL_REG6", 32, "xHCI Supported Protocol Capability 6 Register" },
	{ 0x0534, "SUPP_PTCL_REG?", 32, "xHCI Supported Protocol Capability ? Register" },
	{ 0x0600, "MFINDEX",	32, "Microframe Index" },
	{ 0x0620, "IMAN",	32, "Interrupter Management" },
	{ 0x0624, "IMOD",	32, "Interrupter Moderation" },
	{ 0x0628, "ERSTSZ",	32, "Event Ring Segment Table Size" },
	{ 0x0630, "ERSTBA_LO",	32, "Event Ring Segment Table Base Address Lo" },
	{ 0x0634, "ERSTBA_HI",	32, "Event Ring Segment Table Base Address Hi" },
	{ 0x0638, "ERDP_LO",	32, "Event Ring Segment Table Base Address Lo" },
	{ 0x063c, "ERDP_HI",	32, "Event Ring Segment Table Base Address Hi" },
	{ 0x0800, "HOST_CMD_DB", 32, "Host Controller Doorbell Registers" },
	{ 0x0804, "DEVICE1_DB",	32, "Device 1 Doorbell Registers" },
	{ 0x0808, "DEVICE2_DB",	32, "Device 2 Doorbell Registers" },
	{ 0x080c, "DEVICE3_DB",	32, "Device 3 Doorbell Registers" },
	{ 0x0810, "DEVICE4_DB",	32, "Device 4 Doorbell Registers" },
	{ 0x0814, "DEVICE5_DB",	32, "Device 5 Doorbell Registers" },
	{ 0x0818, "DEVICE6_DB",	32, "Device 6 Doorbell Registers" },
	{ 0x081c, "DEVICE7_DB",	32, "Device 7 Doorbell Registers" },
	{ 0x0820, "DEVICE8_DB",	32, "Device 8 Doorbell Registers" },
	{ 0x0824, "DEVICE9_DB",	32, "Device 9 Doorbell Registers" },
	{ 0x0828, "DEVICE10_DB", 32, "Device 10 Doorbell Registers" },
	{ 0x082c, "DEVICE11_DB", 32, "Device 11 Doorbell Registers" },
	{ 0x0830, "DEVICE12_DB", 32, "Device 12 Doorbell Registers" },
	{ 0x0834, "DEVICE13_DB", 32, "Device 13 Doorbell Registers" },
	{ 0x0838, "DEVICE14_DB", 32, "Device 14 Doorbell Registers" },
	{ 0x083c, "DEVICE15_DB", 32, "Device 15 Doorbell Registers" },
	{ 0x0900, "HSRAM_DBGCTL", 32, "Host SRAM Debug Control Register" },
	{ 0x0904, "HSRAM_DBGMODE", 32, "Host SRAM Debug Mode Register" },
	{ 0x0908, "HSRAM_DBGSEL", 32, "Host SRAM Debug Select Register" },
	{ 0x090c, "HSRAM_DBGADR", 32, "Host SRAM Debug Address Register" },
	{ 0x0910, "HSRAM_DBGDR", 32, "Host SRAM Debug Data Register" },
	{ 0x0920, "HSRAM_DELSEL_0", 32, "Host SRAM  Delay Select 0" },
	{ 0x0924, "HSRAM_DELSEL_1", 32, "Host SRAM  Delay Select 1" },
	{ 0x0930, "LS_EOF",	32, "Low Speed EOF Start Offset" },
	{ 0x0934, "FS_EOF",	32, "Full Speed EOF Start Offset" },
	{ 0x0938, "SYNC_HS_EOF", 32, "Synchronous High Speed EOF Start Offset" },
	{ 0x093c, "SS_EOF",	32, "Super Speed EOF Start Offset" },
	{ 0x0940, "SOF_OFFSET",	32, "SOF Offset" },
	{ 0x0944, "HFCNTR_CFG",	32, "Host Frame Counter Configuration" },
	{ 0x0948, "XACT3_CFG",	32, "Super Speed Transaction Configuration" },
	{ 0x094c, "XACT2_CFG",	32, "USB2 Transaction Configuration" },
	{ 0x0950, "HDMA_CFG",	32, "Host DMA Configuration" },
	{ 0x0954, "ASYNC_HS_EOF", 32, "Asynchronous High Speed EOF Start Offset" },
	{ 0x0958, "AXI_WR_DMA_CFG", 32, "AXI WR DMA configuration register." },
	{ 0x095c, "AXI_RD_DMA_CFG", 32, "AXI RD DMA configuration register." },
	{ 0x0960, "HSCH_CFG1",	32, "Host Scheduler Configuration Register 1" },
	{ 0x0964, "CMD_CFG",	32, "Command Configuration" },
	{ 0x0968, "EP_CFG",	32, "Endpoint Status Configuration" },
	{ 0x096c, "EVT_CFG",	32, "Event Configuration" },
	{ 0x0970, "TRBQ_CFG",	32, "TRBQ Configuration" },
	{ 0x0974, "U3PORT_CFG",	32, "USB3 Port Configuration" },
	{ 0x0978, "U2PORT_CFG",	32, "USB2 Port Configuration" },
	{ 0x097c, "HSCH_CFG2",	32, "Host Scheduler Configuration Register 2" },
	{ 0x0980, "SW_ERDY",	32, "Software ERDY" },
	{ 0x09a0, "SLOT_EP_STS0", 32, "Slot and EP Resource Status0" },
	{ 0x09a4, "SLOT_EP_STS1", 32, "Slot and EP Resource Status1" },
	{ 0x09a8, "SLOT_EP_STS2", 32, "Slot and EP Resource Status2" },
	{ 0x09b0, "RST_CTRL0",	32, "Host reset control Register 2" },
	{ 0x09b4, "RST_CTRL1",	32, "Host reset control Register 3" },
	{ 0x09f0, "SPARE0",	32, "Spare Register 0" },
	{ 0x09f4, "SPARE1",	32, "Spare Register 1" },
	{ 0, NULL, 0, NULL }
};
/*
 * Module name: ssusb2_xhci_u2_port_csr Base address: (+11270420h)
 * Address		Name	Width		Register Function
 */
static struct xhci_usbxx_set ssusb2_xhci_u3_port_csr[] = {
	{ 0x0420, "USB3_PORT_SC",	32, "USB2_PORT Port Status and Control" },
	{ 0x0424, "USB3_PORT_PMSC",	32, "USB2_PORT PM Status and Control" },
	{ 0x0428, "USB3_PORT_LI",	32, "USB2_PORT Link Info" },
	{ 0, NULL, 0, NULL }
};

/*
 * Module name: ssusb2_xhci_u2_port_csr_1p Base address: (+11270430h)
 * Address	Name	Width		Register Function
 */
static struct xhci_usbxx_set ssusb2_xhci_u2_port_csr[] = {
	{ 0x0430, "USB2_PORT_SC",	32, "USB2_PORT Port Status and Control" },
	{ 0x0434, "USB2_PORT_PMSC",	32, "USB2_PORT PM Status and Control" },
	{ 0x0438, "USB2_PORT_LI",	32, "USB2_PORT Link Info" },
	{ 0x043c, "USB2_PORT_HLPMC", 32, "USB2_PORT Hardware LPM Control Register" },
	{ 0, NULL, 0, NULL }
};

static struct xhci_usbxx_set ssusb_monitor_bus[] = {
	{ 0x10000230, "0x10000230",	32, "" },
	{ 0x100055c0, "0x100055c0",	32, "" },
	{ 0x100055d0, "0x100055d0",	32, "" },
	{ 0x100055f0, "0x100055f0", 32, "" },
	{ 0x10005600, "0x10005600", 32, "" },
	{ 0x10005610, "0x10005610", 32, "" },
	{ 0x10005620, "0x10005620", 32, "" },
	{ 0x10005630, "0x10005630", 32, "" },
	{ 0x10005640, "0x10005640", 32, "" },
	{ 0x112807b0, "0x112807b0", 32, "" },
	{ 0x112807b4, "0x112807b4", 32, "" },
	{ 0x112807b8, "0x112807b8", 32, "" },
	{ 0x112807bc, "0x112807bc", 32, "" },
	{ 0x112807c0, "0x112807c0", 32, "" },
	{ 0, NULL, 0, NULL }
};

static inline unsigned int uffs(unsigned int x)
{
	unsigned int r = 1;

	if (!x)
		return 0;
	if (!(x & 0xffff)) {
		x >>= 16;
		r += 16;
	}
	if (!(x & 0xff)) {
		x >>= 8;
		r += 8;
	}
	if (!(x & 0xf)) {
		x >>= 4;
		r += 4;
	}
	if (!(x & 3)) {
		x >>= 2;
		 r += 2;
	}
	if (!(x & 1)) {
		x >>= 1;
		r += 1;
	}

	return r;
}

#define IO_SET_FIELD(reg, field, val) \
		do { \
			unsigned int tv = readl(reg); \
			tv &= ~(field); \
			tv |= ((val) << (uffs((unsigned int)field) - 1)); \
			writel(tv, reg); \
		} while (0)

#define IO_GET_FIELD(reg, field, val) \
		do { \
			unsigned int tv = readl(reg); \
			val = ((tv & (field)) >> (uffs((unsigned int)field) - 1)); \
		} while (0)

static void register_set_field(void __iomem *address, unsigned int start_bit,
						unsigned int len, unsigned int value)
{
	unsigned long field;

	if (start_bit > 31 || start_bit < 0 || len > 31 || len <= 0
							|| (start_bit + len > 31))
		pr_err("[xhci debug][Register RMW] Invalid Register field range or length\n");
	else {
		field = ((1 << len) - 1) << start_bit;
		value &= (1 << len) - 1;
		pr_err("[xhci debug][Register RMW]Original:0x%px (0x%x)\n", address, readl(address));
		IO_SET_FIELD(address, field, value);
		pr_err("[xhci debug][Register RMW]Modified:0x%px (0x%x)\n", address, readl(address));
	}
}

static void register_get_field(void __iomem *address, unsigned int start_bit,
						unsigned int len, unsigned int value)
{
	unsigned long field;

	if (start_bit > 31 || start_bit < 0 || len > 31 || len <= 0
							|| (start_bit + len > 31))
		pr_err("[xhci debug][Register RMW]Invalid reg field range or length\n");
	else {
		field = ((1 << len) - 1) << start_bit;
		IO_GET_FIELD(address, field, value);
		pr_err("[xhci debug][Register RMW]Reg:0x%px start_bit(%d)len(%d)(0x%x)\n",
								address, start_bit, len, value);
	}
}

/* Add verbose debugging later, just print everything for now */
static void __xhci_dbg_regs(struct seq_file *s)
{
	u32 temp;
	struct xhci_hcd *xhci = s->private;

	seq_printf(s, "xHCI capability registers at %px:\n",
			xhci->cap_regs);
	temp = readl(&xhci->cap_regs->hc_capbase);
	seq_printf(s, "@%px = 0x%x (CAPLENGTH AND HCIVERSION)\n",
			&xhci->cap_regs->hc_capbase, temp);
	seq_printf(s, "  CAPLENGTH: 0x%x\n",
			(unsigned int) HC_LENGTH(temp));
#if 0
	seq_printf(s, "   HCIVERSION: 0x%x\n",
			(unsigned int) HC_VERSION(temp));
#endif

	seq_printf(s, "xHCI operational registers at %px:\n", xhci->op_regs);

	temp = readl(&xhci->cap_regs->run_regs_off);
	seq_printf(s, "@%px = 0x%x RTSOFF\n",
			&xhci->cap_regs->run_regs_off,
			(unsigned int) temp & RTSOFF_MASK);
	seq_printf(s, "xHCI runtime registers at %px:\n", xhci->run_regs);

	temp = readl(&xhci->cap_regs->db_off);
	seq_printf(s, "@%px = 0x%x DBOFF\n", &xhci->cap_regs->db_off, temp);
	seq_printf(s, "Doorbell array at %px:\n", xhci->dba);
}

static void __xhci_print_cap_regs(struct seq_file *s)
{
	u32 temp;
	u32 hci_version;
	struct xhci_hcd *xhci = s->private;

	seq_printf(s, "xHCI capability registers at %px:\n", xhci->cap_regs);

	temp = readl(&xhci->cap_regs->hc_capbase);
	hci_version = HC_VERSION(temp);
	seq_printf(s, "CAPLENGTH AND HCIVERSION 0x%x:\n",
			(unsigned int) temp);
	seq_printf(s, "CAPLENGTH: 0x%x\n",
			(unsigned int) HC_LENGTH(temp));
	seq_printf(s, "HCIVERSION: 0x%x\n", hci_version);

	temp = readl(&xhci->cap_regs->hcs_params1);
	seq_printf(s, "HCSPARAMS 1: 0x%x\n",
			(unsigned int) temp);
	seq_printf(s, "  Max device slots: %u\n",
			(unsigned int) HCS_MAX_SLOTS(temp));
	seq_printf(s, "  Max interrupters: %u\n",
			(unsigned int) HCS_MAX_INTRS(temp));
	seq_printf(s, "  Max ports: %u\n",
			(unsigned int) HCS_MAX_PORTS(temp));

	temp = readl(&xhci->cap_regs->hcs_params2);
	seq_printf(s, "HCSPARAMS 2: 0x%x\n",
			(unsigned int) temp);
	seq_printf(s, "  Isoc scheduling threshold: %u\n",
			(unsigned int) HCS_IST(temp));
	seq_printf(s, "  Maximum allowed segments in event ring: %u\n",
			(unsigned int) HCS_ERST_MAX(temp));

	temp = readl(&xhci->cap_regs->hcs_params3);
	seq_printf(s, "HCSPARAMS 3 0x%x:\n",
			(unsigned int) temp);
	seq_printf(s, "  Worst case U1 device exit latency: %u\n",
			(unsigned int) HCS_U1_LATENCY(temp));
	seq_printf(s, "  Worst case U2 device exit latency: %u\n",
			(unsigned int) HCS_U2_LATENCY(temp));

	temp = readl(&xhci->cap_regs->hcc_params);
	seq_printf(s, "HCC PARAMS 0x%x:\n", (unsigned int) temp);
	seq_printf(s, "  HC generates %s bit addresses\n",
			HCC_64BIT_ADDR(temp) ? "64" : "32");
	seq_printf(s, "  HC %s Contiguous Frame ID Capability\n",
			HCC_CFC(temp) ? "has" : "hasn't");
	seq_printf(s, "  HC %s generate Stopped - Short Package event\n",
			HCC_SPC(temp) ? "can" : "can't");
	/* FIXME */
	seq_printf(s, "  FIXME: more HCCPARAMS debugging\n");

	temp = readl(&xhci->cap_regs->run_regs_off);
	seq_printf(s, "RTSOFF 0x%x:\n", temp & RTSOFF_MASK);

	/* xhci 1.1 controllers have the HCCPARAMS2 register */
	if (hci_version > 0x100) {
		temp = readl(&xhci->cap_regs->hcc_params2);
		seq_printf(s, "HCC PARAMS2 0x%x:\n", (unsigned int) temp);
		seq_printf(s, "  HC %s Force save context capability",
			 HCC2_FSC(temp) ? "supports" : "doesn't support");
		seq_printf(s, "  HC %s Large ESIT Payload Capability",
			 HCC2_LEC(temp) ? "supports" : "doesn't support");
		seq_printf(s, "  HC %s Extended TBC capability",
			 HCC2_ETC(temp) ? "supports" : "doesn't support");
	}
}

static void __xhci_print_command_reg(struct seq_file *s)
{
	u32 temp;
	struct xhci_hcd *xhci = s->private;

	temp = readl(&xhci->op_regs->command);
	seq_printf(s, "USBCMD 0x%x:\n", temp);
	seq_printf(s, "  HC is %s\n",
			(temp & CMD_RUN) ? "running" : "being stopped");
	seq_printf(s, "  HC has %sfinished hard reset\n",
			(temp & CMD_RESET) ? "not " : "");
	seq_printf(s, "  Event Interrupts %s\n",
			(temp & CMD_EIE) ? "enabled " : "disabled");
	seq_printf(s, "  Host System Error Interrupts %s\n",
			(temp & CMD_HSEIE) ? "enabled " : "disabled");
	seq_printf(s, "  HC has %sfinished light reset\n",
			(temp & CMD_LRESET) ? "not " : "");
}

static void __xhci_print_status(struct seq_file *s)
{
	u32 temp;
	struct xhci_hcd *xhci = s->private;

	temp = readl(&xhci->op_regs->status);
	seq_printf(s, "USBSTS 0x%x:\n", temp);
	seq_printf(s, "  Event ring is %sempty\n",
			(temp & STS_EINT) ? "not " : "");
	seq_printf(s, "  %sHost System Error\n",
			(temp & STS_FATAL) ? "WARNING: " : "No ");
	seq_printf(s, "  HC is %s\n",
			(temp & STS_HALT) ? "halted" : "running");
}

static void __xhci_print_op_regs(struct seq_file *s)
{
	struct xhci_hcd *xhci = s->private;
	seq_printf(s, "xHCI operational registers at %px:\n", xhci->op_regs);
	__xhci_print_command_reg(s);
	__xhci_print_status(s);
}

static void __xhci_print_ports(struct seq_file *s)
{
	__le32 __iomem *addr;
	int i, j;
	int ports;
	char *names[NUM_PORT_REGS] = {
		"status  ",
		"power   ",
		"link    ",
		"reserved",
	};
	struct xhci_hcd *xhci = s->private;

	ports = HCS_MAX_PORTS(xhci->hcs_params1);
	addr = &xhci->op_regs->port_status_base;
	for (i = 0; i < ports; i++) {
		for (j = 0; j < NUM_PORT_REGS; ++j) {
			seq_printf(s, "[0x%px] port %s reg = 0x%x\n",
					addr, names[j],
					(unsigned int) readl(addr));
			addr++;
		}
	}
}

static void __xhci_print_ir_set(struct seq_file *s, int set_num)
{
	struct xhci_hcd *xhci = s->private;
	struct xhci_intr_reg __iomem *ir_set = &xhci->run_regs->ir_set[set_num];
	void __iomem *addr;
	u32 temp;
	u64 temp_64;

	addr = &ir_set->irq_pending;
	temp = readl(addr);
	if (temp == XHCI_INIT_VALUE)
		return;

	seq_printf(s, "  %px: ir_set[%i]\n", ir_set, set_num);

	seq_printf(s, "  %px: ir_set.pending      = 0x%x\n", addr,
			(unsigned int)temp);

	addr = &ir_set->irq_control;
	temp = readl(addr);
	seq_printf(s, "  %px: ir_set.control      = 0x%x\n", addr,
			(unsigned int)temp);

	addr = &ir_set->erst_size;
	temp = readl(addr);
	seq_printf(s, "  %px: ir_set.erst_size    = 0x%x\n", addr,
			(unsigned int)temp);

	addr = &ir_set->rsvd;
	temp = readl(addr);
	if (temp != XHCI_INIT_VALUE)
		seq_printf(s, "  WARN: %px: ir_set.rsvd = 0x%x\n",
				addr, (unsigned int)temp);

	addr = &ir_set->erst_base;
	temp_64 = xhci_read_64(xhci, addr);
	seq_printf(s, "  %px: ir_set.erst_base    = @%08llx\n",
			addr, temp_64);

	addr = &ir_set->erst_dequeue;
	temp_64 = xhci_read_64(xhci, addr);
	seq_printf(s, "  %px: ir_set.erst_dequeue = @%08llx\n",
			addr, temp_64);
}

static void __xhci_print_run_regs(struct seq_file *s)
{
	u32 temp;
	int i;
	struct xhci_hcd *xhci = s->private;

	seq_printf(s, "xHCI runtime registers at %px:\n", xhci->run_regs);
	temp = readl(&xhci->run_regs->microframe_index);
	seq_printf(s, "  %px: Microframe index = 0x%x\n",
			&xhci->run_regs->microframe_index,
			(unsigned int) temp);
	for (i = 0; i < 7; ++i) {
		temp = readl(&xhci->run_regs->rsvd[i]);
		if (temp != XHCI_INIT_VALUE)
			seq_printf(s, "  WARN: %px: Rsvd[%i] = 0x%x\n",
					&xhci->run_regs->rsvd[i],
					i, (unsigned int) temp);
	}
}

static void __xhci_dbg_cmd_ptrs(struct seq_file *s)
{
	u64 val;
	struct xhci_hcd *xhci = s->private;

	val = xhci_read_64(xhci, &xhci->op_regs->cmd_ring);
	seq_printf(s, "xHC command ring deq ptr low bits + flags = @%08x\n",
			lower_32_bits(val));
	seq_printf(s, "xHC command ring deq ptr high bits        = @%08x\n",
			upper_32_bits(val));
}

static int mtk_xhci_dump_show(struct seq_file *s, void *unused)
{
	struct xhci_hcd *xhci = s->private;
	struct usb_hcd *hcd = xhci_to_hcd(xhci);
	struct xhci_hcd_mtk *mtk = hcd_to_mtk(hcd);
	void __iomem *iobase = xhci->main_hcd->regs;
	void __iomem *ibase = mtk->ippc_regs;

	__xhci_dbg_regs(s);
	__xhci_print_cap_regs(s);
	__xhci_print_op_regs(s);
	__xhci_print_ports(s);

	__xhci_print_run_regs(s);  
	__xhci_print_ir_set(s, 0);

	__xhci_dbg_cmd_ptrs(s);

	seq_printf(s, "\nMTK xHCI:(version:0x%X) (ippc_base: 0x%px, mac_base: 0x%px)\n",
				HC_VERSION(readl(&xhci->cap_regs->hc_capbase)), ibase, iobase);

	/* packed release number */
	seq_printf(s, "xhci->sbrn : 0x%02X\n",          xhci->sbrn);
	seq_printf(s, "xhci->hci_version: 0x%04X\n",    xhci->hci_version);
	seq_printf(s, "xhci->max_slots: 0x%02X\n",      xhci->max_slots);
	seq_printf(s, "xhci->max_interrupters: 0x%02X\n", xhci->max_interrupters);
	seq_printf(s, "xhci->max_ports: 0x%02X\n",      xhci->max_ports);
	seq_printf(s, "xhci->isoc_threshold: 0x%02X\n", xhci->isoc_threshold);
	seq_printf(s, "xhci->event_ring_max: 0x%08X\n", xhci->event_ring_max);
	/* 4KB min, 128MB max */
	seq_printf(s, "xhci->page_size: %i\n",          xhci->page_size);
	/* Valid values are 12 to 20, inclusive */
	seq_printf(s, "xhci->page_shift: %i\n",         xhci->page_shift);
	/* msi-x vectors */
	seq_printf(s, "xhci->msix_count: %i\n",         xhci->msix_count);
	seq_printf(s, "\nxhci->cmd_ring_state: 0x%08X\n", xhci->cmd_ring_state);
	seq_puts  (s, "CMD_RING_STATE_RUNNING (1 << 0)\n");
	seq_puts  (s, "CMD_RING_STATE_ABORTED (1 << 1)\n");
	seq_puts  (s, "CMD_RING_STATE_STOPPED (1 << 2)\n");
	seq_printf(s, "\nxhci->cmd_ring_reserved_trbs: 0x%08X\n", xhci->cmd_ring_reserved_trbs);
	//struct xhci_command	*current_cmd;
	//struct xhci_ring	*event_ring;
	//struct xhci_erst	erst;

	/* Host controller watchdog timer structures */
	seq_printf(s, "xhci->xhc_state: 0x%08X\n",       xhci->xhc_state);

	seq_printf(s, "\nxhci->command: 0x%08X\n",         xhci->command);
	/* Host controller is dying - not responding to commands. "I'm not dead yet!"
	 *
	 * xHC interrupts have been disabled and a watchdog timer will (or has already)
	 * halt the xHCI host, and complete all URBs with an -ESHUTDOWN code.  Any code
	 * that sees this status (other than the timer that set it) should stop touching
	 * hardware immediately.  Interrupt handlers should return immediately when
	 * they see this status (any time they drop and re-acquire xhci->lock).
	 * xhci_urb_dequeue() should call usb_hcd_check_unlink_urb() and return without
	 * putting the TD on the canceled list, etc.
	 *
	 * There are no reports of xHCI host controllers that display this issue.
	 */
	seq_puts  (s, "XHCI_STATE_DYING	(1 << 0)\n");
	seq_puts  (s, "XHCI_STATE_HALTED	(1 << 1)\n");
	seq_puts  (s, "XHCI_STATE_REMOVING	(1 << 2)\n");
	/* Statistics */
	seq_printf(s, "xhci->quirks: 0x%08X\n",            xhci->quirks);
	seq_puts  (s, "XHCI_LINK_TRB_QUIRK	(1 << 0)\n");
	seq_puts  (s, "XHCI_RESET_EP_QUIRK	(1 << 1)\n");
	seq_puts  (s, "XHCI_NEC_HOST		(1 << 2)\n");
	seq_puts  (s, "XHCI_AMD_PLL_FIX	(1 << 3)\n");
	seq_puts  (s, "XHCI_SPURIOUS_SUCCESS	(1 << 4)\n");
	/*
	 * Certain Intel host controllers have a limit to the number of endpoint
	 * contexts they can handle.  Ideally, they would signal that they can't handle
	 * anymore endpoint contexts by returning a Resource Error for the Configure
	 * Endpoint command, but they don't.  Instead they expect software to keep track
	 * of the number of active endpoints for them, across configure endpoint
	 * commands, reset device commands, disable slot commands, and address device
	 * commands.
	 */
	seq_puts  (s, "XHCI_EP_LIMIT_QUIRK	(1 << 5)\n");
	seq_puts  (s, "XHCI_BROKEN_MSI		(1 << 6)\n");
	seq_puts  (s, "XHCI_RESET_ON_RESUME	(1 << 7)\n");
	seq_puts  (s, "XHCI_SW_BW_CHECKING	(1 << 8)\n");
	seq_puts  (s, "XHCI_AMD_0x96_HOST	(1 << 9)\n");
	seq_puts  (s, "XHCI_TRUST_TX_LENGTH	(1 << 10)\n");
	seq_puts  (s, "XHCI_LPM_SUPPORT	(1 << 11)\n");
	seq_puts  (s, "XHCI_INTEL_HOST		(1 << 12)\n");
	seq_puts  (s, "XHCI_SPURIOUS_REBOOT	(1 << 13)\n");
	seq_puts  (s, "XHCI_COMP_MODE_QUIRK	(1 << 14)\n");
	seq_puts  (s, "XHCI_AVOID_BEI		(1 << 15)\n");
	seq_puts  (s, "XHCI_PLAT		(1 << 16)\n");
	seq_puts  (s, "XHCI_SLOW_SUSPEND	(1 << 17)\n");
	seq_puts  (s, "XHCI_SPURIOUS_WAKEUP	(1 << 18)\n");
	/* For controllers with a broken beyond repair streams implementation */
	seq_puts  (s, "XHCI_BROKEN_STREAMS	(1 << 19)\n");
	seq_puts  (s, "XHCI_PME_STUCK_QUIRK	(1 << 20)\n");
	seq_puts  (s, "XHCI_MTK_HOST		(1 << 21)\n");
	seq_puts  (s, "XHCI_MISSING_CAS	(1 << 24)\n");
	seq_printf(s, "\nxhci->num_active_eps: 0x%08X\n", xhci->num_active_eps);
	seq_printf(s, "xhci->limit_active_eps: 0x%08X\n", xhci->limit_active_eps);
	/* There are two roothubs to keep track of bus suspend info for */

	/* support xHCI 0.96 spec USB2 software LPM */
	/* support xHCI 1.0 spec USB2 hardware LPM */
	seq_printf(s, "xhci->hw_lpm_support:1: 0x%08X\n", xhci->hw_lpm_support);
	seq_printf(s, "xhci->num_ext_caps: 0x%08X\n",     xhci->num_ext_caps);
	seq_printf(s, "xhci->port_status_u0: 0x%08X\n",   xhci->port_status_u0);
	seq_printf(s, "xhci->test_mode: 0x%02X\n",        xhci->test_mode);

	return 0;
}


static int mtk_xhci_dump(struct inode *inode, struct file *file)
{
	return single_open(file, mtk_xhci_dump_show, inode->i_private);
}

static const struct file_operations mtk_xhci_dump_fops = {
	.open	= mtk_xhci_dump,
	.read	= seq_read,
	.llseek	= seq_lseek,
	.release	= single_release,
};

static int mtk_xhci_regdump_show(struct seq_file *s, void *unused)
{
	int i;
	int port         = 0;
	int num_u2_ports = 0;
	int num_u3_ports = 0;
	unsigned int tmp= 0;
	struct xhci_usbxx_set *usbxxreg;
	struct xhci_hcd *xhci = s->private;
	struct usb_hcd *hcd = xhci_to_hcd(xhci);
	struct xhci_hcd_mtk *mtk = hcd_to_mtk(hcd);
	void __iomem *iobase = xhci->main_hcd->regs;
	void __iomem *ibase = mtk->ippc_regs;

	num_u3_ports = 1;
	num_u2_ports = 1;
	seq_printf(s, "\nMTK xHCI:(version:0x%X) (ippc_base: 0x%px, mac_base: 0x%px)\n",
				HC_VERSION(readl(&xhci->cap_regs->hc_capbase)), ibase, iobase);

	if (PTR_ERR(ibase)) {
		seq_puts(s, "ssusb_sifslv_ippc Register Dump range [0x0700 ~ 0x0800)\n");
		tmp = readl(ibase + 0x0024);
		num_u3_ports   = tmp & 0x000000FF;
		num_u2_ports   = tmp & 0x0000FF00;
		num_u2_ports >>= 8;
		seq_printf(s, "\nThere are %u USB3.0 ports and %u USB2.0 ports\n", num_u3_ports, num_u2_ports);
		for (i = 0; i < ARRAY_SIZE(ssusb_sifslv_ippc); i++) {
			usbxxreg = &ssusb_sifslv_ippc[i];
			switch (usbxxreg->width) {
			case 8:
				seq_printf(s, "%-15s(0x%px): %02x\n", usbxxreg->name, ibase + usbxxreg->offset,
									readb(ibase + usbxxreg->offset));
				break;
			case 16:
				seq_printf(s, "%-15s(0x%px): %04x\n", usbxxreg->name, ibase + usbxxreg->offset,
									readw(ibase + usbxxreg->offset));
				break;
			case 32:
				seq_printf(s, "%-15s(0x%px): %08x\n", usbxxreg->name, ibase + usbxxreg->offset,
									readl(ibase + usbxxreg->offset));
				break;
			}
		}
	}

	if (PTR_ERR(iobase)) {
		seq_puts(s, "\nssusb2_xhci_exclude_port_csr Register Dump range [0x11200420 ~ 0x1120042F)\n");
		for (i = 0; i < ARRAY_SIZE(ssusb_xhci_exclude_port_csr); i++) {
			usbxxreg = &ssusb_xhci_exclude_port_csr[i];
			switch (usbxxreg->width) {
			case 8:
				seq_printf(s, "%-15s(0x%px): 0x%02X\n", usbxxreg->name, iobase + usbxxreg->offset,
									readb(iobase + usbxxreg->offset));
				break;
			case 16:
				seq_printf(s, "%-15s(0x%px): 0x%04X\n", usbxxreg->name, iobase + usbxxreg->offset,
									readw(iobase + usbxxreg->offset));
				break;
			case 32:
				seq_printf(s, "%-15s(0x%px): 0x%08X\n", usbxxreg->name, iobase + usbxxreg->offset,
									readl(iobase + usbxxreg->offset));
				break;
			}
		}

		tmp = 0x11200420;
		seq_printf(s, "\nssusb_xhci_u3_port_csr port%i Register Dump range [0x%08X ~ 0x%08X)\n", port, tmp, tmp + 0x10);
		for (i = 0; i < ARRAY_SIZE(ssusb2_xhci_u3_port_csr); i++) {
			usbxxreg = &ssusb2_xhci_u3_port_csr[i];
			switch (usbxxreg->width) {
			case 8:
				seq_printf(s, "%-15s(0x%px): 0x%02X\n", usbxxreg->name, iobase + usbxxreg->offset,
										readb(iobase + usbxxreg->offset));
			break;
			case 16:
				seq_printf(s, "%-15s(0x%px): 0x%04X\n", usbxxreg->name, iobase + usbxxreg->offset,
										readw(iobase + usbxxreg->offset));
			break;
			case 32:
				seq_printf(s, "%-15s(0x%px): 0x%08X\n", usbxxreg->name, iobase + usbxxreg->offset,
										readl(iobase + usbxxreg->offset));
			break;
			}
		}


		port = 0;
		while (port < num_u2_ports) {
			tmp = 0x11270430 + port * 0x10;
			seq_printf(s, "\nssusb_xhci_u2_port_cs port%i Register Dump range [0x%08X ~ 0x%08X)\n", port, tmp, tmp + 0x10);
			for (i = 0; i < ARRAY_SIZE(ssusb2_xhci_u2_port_csr); i++) {
				usbxxreg = &ssusb2_xhci_u2_port_csr[i];
				switch (usbxxreg->width) {
				case 8:
					seq_printf(s, "%-15s(0x%px): 0x%02X\n", usbxxreg->name, iobase + usbxxreg->offset,
										readb(iobase + usbxxreg->offset));
					break;
				case 16:
					seq_printf(s, "%-15s(0x%px): 0x%04X\n", usbxxreg->name, iobase + usbxxreg->offset,
										readw(iobase + usbxxreg->offset));
					break;
				case 32:
					seq_printf(s, "%-15s(0x%px): 0x%08X\n", usbxxreg->name, iobase + usbxxreg->offset,
										readl(iobase + usbxxreg->offset));
					break;
				}
			}
			port ++;
		}
	}

	return 0;
}


static int mtk_xhci_regdump(struct inode *inode, struct file *file)
{
	return single_open(file, mtk_xhci_regdump_show, inode->i_private);
}

static const struct file_operations mtk_xhci_regdump_fops = {
	.open	= mtk_xhci_regdump,
	.read	= seq_read,
	.llseek	= seq_lseek,
	.release	= single_release,
};

static int mtk_xhci_debug_proc_show(struct seq_file *m, void *v)
{
	seq_puts(m, "\n===mtk_xhci_debug help===\n");
	seq_puts(m, "\n   LOG control:        echo 0 [debug_zone] > debug\n");

	seq_puts(m, "\n   REGISTER control usage:\n");
	seq_puts(m, "       write register:   echo 1 0 [io_addr] [value] > debug\n");
	seq_puts(m, "       read  register:   echo 1 1 [io_addr] > debug\n");
	seq_puts(m, "       write mask:       echo 1 2 [io_addr] [start_bit] [len] [value] > debug\n");
	seq_puts(m, "       read  mask:       echo 1 3 [io_addr] [start_bit] [len] > debug\n");
	seq_puts(m, "       dump all regiters echo 1 4 > debug\n");
	seq_puts(m, "=========================================\n\n");

	return 0;
}

static ssize_t mtk_xhci_debug_proc_write(struct file *file, const char *buf, size_t count, loff_t *data)
{
	int ret;
	int cmd, p1, p3, p4, p5;
	unsigned int reg_value;
	int sscanf_num;
	struct seq_file	*s = file->private_data;
	struct xhci_hcd *xhci = s->private;
	struct usb_hcd *hcd = xhci_to_hcd(xhci);
	struct xhci_hcd_mtk *mtk = hcd_to_mtk(hcd);
	void __iomem *iomem = NULL;

	unsigned int long long p2;

	p1 = p2 = p3 = p4 = p5 = -1;

	if (count == 0)
		return -1;

	if (count > 255)
		count = 255;

	ret = copy_from_user(mtk->cmd_buf, buf, count);
	if (ret < 0)
		return -1;

	mtk->cmd_buf[count] = '\0';
	pr_err("[xhci debug]debug received:%s\n", mtk->cmd_buf);

	sscanf_num = sscanf(mtk->cmd_buf, "%x %x %llx %x %x %x", &cmd, &p1, &p2, &p3, &p4, &p5);
	if (sscanf_num < 1)
		return count;

	if (cmd == 0)
		pr_err("[xhci debug] zone <0x%.8x> yet\n", p1);
	else if (cmd == 1) {
		iomem += p2;
		if (p1 == 0) {
			reg_value = p3;
			pr_err("[xhci debug][Register Write]Original:0x%px (0x%08X)\n",
								iomem, readl(iomem));

			writel(reg_value, iomem);

			pr_err("[xhci debug][Register Write]Writed:0x%px (0x%08X)\n",
								iomem, readl(iomem));
		} else if (p1 == 1)
			pr_err("[xhci debug][Register Read]Register:0x%px (0x%08X)\n",
								iomem, readl(iomem));
		else if (p1 == 2)
			register_set_field(iomem, p3, p4, p5);
		else if (p1 == 3)
			register_get_field(iomem, p3, p4, p5);
		else
			pr_err("[xhci debug] todo\n");
	}

	return count;
}

static int mtk_xhci_debug_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, mtk_xhci_debug_proc_show, inode->i_private);
}

static const struct file_operations mtk_xhci_debug_proc_fops = {
	.open   = mtk_xhci_debug_proc_open,
	.write  = mtk_xhci_debug_proc_write,
	.read   = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

static int mtk_mapio_debug_proc_show(struct seq_file *m, void *v)
{
	int i;
	struct xhci_usbxx_set *usbxxreg;
	void __iomem *iomem = NULL;

	seq_puts(m, "\n===mtk_mapio_debug help===\n");
	seq_puts(m, "\n   LOG control:        echo 0 [debug_zone] > mapio\n");

	seq_puts(m, "\n   REGISTER control usage:\n");
	seq_puts(m, "       write register:   echo 1 0 [io_addr] [value] > mapio\n");
	seq_puts(m, "       read  register:   echo 1 1 [io_addr] > mapio\n");
	seq_puts(m, "       write mask:       echo 1 2 [io_addr] [start_bit] [len] [value] > mapio\n");
	seq_puts(m, "       read  mask:       echo 1 3 [io_addr] [start_bit] [len] > mapio\n");
	seq_puts(m, "       dump all regiters echo 1 4 > mapio\n");
	seq_puts(m, "=========================================\n\n");


	seq_puts(m, "ssusb monitor bus Register Dump\n");
	for (i = 0; i < ARRAY_SIZE(ssusb_monitor_bus); i++) {
		usbxxreg = &ssusb_monitor_bus[i];
		iomem = ioremap_nocache(usbxxreg->offset, 4);
		if (PTR_ERR(iomem)) {
			switch (usbxxreg->width) {
			case 8:
				seq_printf(m, "%-15s(0x%08X): %02x\n", usbxxreg->name, usbxxreg->offset,
									readb(iomem));
				break;
			case 16:
				seq_printf(m, "%-15s(0x%08X): %04x\n", usbxxreg->name, usbxxreg->offset,
									readw(iomem));
				break;
			case 32:
				seq_printf(m, "%-15s(0x%08X): %08x\n", usbxxreg->name, usbxxreg->offset,
									readl(iomem));
				break;
			}
		}
		iounmap(iomem);
	}

	return 0;
}

static ssize_t mtk_mapio_debug_proc_write(struct file *file, const char *buf, size_t count, loff_t *data)
{
	int ret;
	int cmd, p1, p3, p4, p5;
	unsigned int reg_value, value;
	int sscanf_num;
	struct seq_file	*s = file->private_data;
	struct xhci_hcd *xhci = s->private;
	struct usb_hcd *hcd = xhci_to_hcd(xhci);
	struct xhci_hcd_mtk *mtk = hcd_to_mtk(hcd);
	void __iomem *iomem = NULL;

	unsigned int long long p2;

	p1 = p2 = p3 = p4 = p5 = -1;

	if (count == 0)
		return -1;

	if (count > 255)
		count = 255;

	ret = copy_from_user(mtk->cmd_buf, buf, count);
	if (ret < 0)
		return -1;

	mtk->cmd_buf[count] = '\0';
	pr_err("[mapio debug]debug received:%s\n", mtk->cmd_buf);

	sscanf_num = sscanf(mtk->cmd_buf, "%x %x %llx %x %x %x", &cmd, &p1, &p2, &p3, &p4, &p5);
	if (sscanf_num < 1)
		return count;

	if (cmd == 0)
		pr_err("[mapio debug] zone <0x%.8x> is not exist yet\n", p1);
	else if (cmd == 1) {
		iomem = ioremap_nocache(p2, 4);
		if (iomem != NULL) {
			if (p1 == 0) {
				reg_value = p3;
				value = readl(iomem);

				writel(reg_value, iomem);

				pr_err("[mapio][0x%px]: (0x%08X) => (0x%08X)\n",
									iomem, value, readl(iomem));
			} else if (p1 == 1)
				pr_err("[mapio][0x%px]: (0x%08X)\n",
									iomem, readl(iomem));
			else if (p1 == 2)
				register_set_field(iomem, p3, p4, p5);
			else if (p1 == 3)
				register_get_field(iomem, p3, p4, p5);
			else
				pr_err("[mapio debug] todo\n");
		}else
			pr_err("[mapio debug] todo\n");

      iounmap(iomem);
	}

	return count;
}

static int mtk_mapio_debug_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, mtk_mapio_debug_proc_show, inode->i_private);
}

static const struct file_operations mtk_mapio_debug_proc_fops = {
	.open   = mtk_mapio_debug_proc_open,
	.write  = mtk_mapio_debug_proc_write,
	.read   = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

void mtk_phy_regs_dump(struct seq_file *m, u32 port)
{
        struct phy_v2_regs *v2 = (void *)SSUSB_SIF_BASE + port*0x1000;

        u3p_reg("Phy[%u]: ssusb_sifslv_misc Base address: (+0x%px)\n", port, v2);
	    v2 = ioremap_nocache(SSUSB_SIF_BASE, sizeof(*v2));

        u3p_puts("Module name: ssusb_sifslv_misc Base address: (+0x0000)\n");
        u3p_dump("misc", struct phy_v2_regs, misc_reg0, v2);    /* USB20 SIFSLV Miscellaneous Control Register 0 */
        u3p_dump("misc", struct phy_v2_regs, misc_reg1, v2);    /* USB20 SIFSLV Miscellaneous Control Register 1 */
        u3p_dump("misc", struct phy_v2_regs, misc_reg2, v2);    /* USB20 SIFSLV Miscellaneous Control Register 2 */
        u3p_dump("misc", struct phy_v2_regs, misc_reg3, v2);    /* USB20 SIFSLV Miscellaneous Control Register 3 */
        u3p_dump("misc", struct phy_v2_regs, misc_reg4, v2);    /* USB20 SIFSLV Miscellaneous Control Register 4 */
        //u32 reserved000[3], v2);
        u3p_dump("misc", struct phy_v2_regs, misc_rgs0, v2);    /* USB20 SIFSLV Miscellaneous Status Register 0 */
        u3p_dump("misc", struct phy_v2_regs, misc_rgs1, v2);    /* USB20 SIFSLV Miscellaneous Status Register 1 */
        //u32 reserved001[54], v2);

        //u32 reserved100[64], v2);

        u3p_puts("Module name: ssusb_sifslv_fmreg Base address: (+0x0200)\n");
        u3p_dump("fmreg", struct phy_v2_regs, fmcr0, v2);               /* Frequency Meter Control 0 Register */
        u3p_dump("fmreg", struct phy_v2_regs, fmcr1, v2);               /* Frequency Meter Control 1 Register */
        u3p_dump("fmreg", struct phy_v2_regs, fmcr2, v2);               /* Frequency Meter Control 2 Register */
        u3p_dump("fmreg", struct phy_v2_regs, fmmonr0, v2);     /* Frequency Meter Monitor 0 Register */
        u3p_dump("fmreg", struct phy_v2_regs, fmmonr1, v2);     /* Frequency Meter Monitor 1 Register */
        //u32  reserved200[59];

        u3p_puts("Module name: ssusb_sifslv_u2phy_com_T7FF Base address: (+0x0300)\n");
        u3p_dump("u2phy_com", struct phy_v2_regs, usbphyacr0, v2); /* */
        u3p_dump("u2phy_com", struct phy_v2_regs, usbphyacr1, v2); /* */
        u3p_dump("u2phy_com", struct phy_v2_regs, usbphyacr2, v2); /* */
        //u32 reserved300;
        u3p_dump("u2phy_com", struct phy_v2_regs, usbphyacr4, v2); /* */
        u3p_dump("u2phy_com", struct phy_v2_regs, usbphyacr5, v2); /* */
        u3p_dump("u2phy_com", struct phy_v2_regs, usbphyacr6, v2); /* */
        u3p_dump("u2phy_com", struct phy_v2_regs, u2phyacr3, v2);       /* USB20 PHYA Control 3 Register */
        u3p_dump("u2phy_com", struct phy_v2_regs, u2phyacr4, v2);       /* USB20 PHYA Control 4 Register */
        u3p_dump("u2phy_com", struct phy_v2_regs, u2phyamon0, v2); /* USB20 PHYA Monitor 0 Register */
        //u32 reserved301[14];
        u3p_dump("u2phy_com", struct phy_v2_regs, u2phydcr0, v2);       /* USB20 PHYD Control 0 Register */
        u3p_dump("u2phy_com", struct phy_v2_regs, u2phydcr1, v2);       /* USB20 PHYD Control 1 Register */
        u3p_dump("u2phy_com", struct phy_v2_regs, u2phydtm0, v2);       /* USB20 PHYD Control UTMI 0 Register */
        u3p_dump("u2phy_com", struct phy_v2_regs, u2phydtm1, v2);       /* USB20 PHYD Control UTMI 1 Register */
        u3p_dump("u2phy_com", struct phy_v2_regs, u2phydmon0, v2); /* USB20 PHYD Monitor 0 Register */
        u3p_dump("u2phy_com", struct phy_v2_regs, u2phydmon1, v2); /* USB20 PHYD Monitor 1 Register */
        u3p_dump("u2phy_com", struct phy_v2_regs, u2phydmon2, v2); /* USB20 PHYD Monitor 2 Register */
        u3p_dump("u2phy_com", struct phy_v2_regs, u2phydmon3, v2); /* USB20 PHYD Monitor 3 Register */
        u3p_dump("u2phy_com", struct phy_v2_regs, u2phybc12c, v2); /* USB20 PHYD BC12 Control Register */
        u3p_dump("u2phy_com", struct phy_v2_regs, u2phybc12c1, v2);/* USB20 PHYD BC12 Control Register 1 */
        u3p_dump("u2phy_com", struct phy_v2_regs, u2phydfun, v2);       /* USB20 PHYD Function Register */
        //u32 reserved302[28];
        u3p_dump("u2phy_com", struct phy_v2_regs, regfcom, v2); /* USB Common Register */

        //u32 reserved400[64];
        //u32 reserved500[64];
        //u32 reserved600[64];

        u3p_puts("Module name: ssusb_sifslv_spllc Base address: (+0x0700)\n");
        u3p_dump("spllc", struct phy_v2_regs, syspll_0, v2);    /* SSUSB SYSPLL Control 0 Register */
        u3p_dump("spllc", struct phy_v2_regs, syspll_1, v2);    /* SSUSB SYSPLL Control 1 Register */
        u3p_dump("spllc", struct phy_v2_regs, syspll_2, v2);    /* SSUSB SYSPLL Control 2 Register */
        u3p_dump("spllc", struct phy_v2_regs, syspll_sdm, v2); /* SSUSB SYSPLL Control 3 Registers for SDM */
        u3p_dump("spllc", struct phy_v2_regs, xtalctl_1, v2);   /* SSUSB XTALCTL Control 1 Register */
        u3p_dump("spllc", struct phy_v2_regs, xtalctl_2, v2);   /* SSUSB XTALCTL Control 2 Register */
        u3p_dump("spllc", struct phy_v2_regs, xtalctl3, v2);    /* SSUSB XTALCTL Control 2 Register */
        u3p_dump("spllc", struct phy_v2_regs, syspll_fbdiv, v2); /* PCIe Device syspll_fbdiv */
        u3p_dump("spllc", struct phy_v2_regs, syspll_prediv, v2);/* SYSPLL Device Setting */
        //u32 reserved700[55];

        u3p_puts("module name: ssusb_sifslv_chip Base address:(+0x0800)\n");
        u3p_dump("chip", struct phy_v2_regs, gpio_ctla, v2);    /* A60802 Chip PAD Control Register */
        u3p_dump("chip", struct phy_v2_regs, gpio_ctlb, v2);    /* A60802 Chip PAD Control Register */
        u3p_dump("chip", struct phy_v2_regs, gpio_ctlc, v2);    /* A60802 Chip PAD Control Register */
        u3p_dump("chip", struct phy_v2_regs, gpio_ctld, v2);    /* A60802 Chip Reserved */
        u3p_dump("chip", struct phy_v2_regs, gpio_ctle, v2);    /* A60802 Chip Reserved */
        //u32 reserved800[59];

        u3p_puts("module name: ssusb_sifslv_u3phyd_t7ff_sphy Base address: (+0x0900)\n");
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mix0, v2);  /* SSUSB PHYD Mix 0 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mix1, v2);  /* SSUSB PHYD Mix 1 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_lfps0, v2); /* SSUSB PHYD LFPS 0 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_lfps1, v2); /* SSUSB PHYD LFPS 1 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_impcal0, v2);/* SSUSB PHYD Impedance Calibration 0 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_impcal1, v2);/* SSUSB PHYD Impedance Calibration 1 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_txpll0, v2);/* SSUSB PHYD Tx PLL 0 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_txpll1, v2);/* SSUSB PHYD Tx PLL 1 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_txpll2, v2);/* SSUSB PHYD Tx PLL 2 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_fl0, v2);   /* SSUSB PHYD Frequency Lock Detection 0 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mix2, v2);  /* SSUSB PHYD Mix 2 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_rx0, v2);   /* SSUSB PHYD Rx Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_t2rlb, v2); /* SSUSB PHYD T2R Loopback Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_cppat, v2); /* SSUSB PHYD CP Pattern Gen Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mix3, v2);  /* SSUSB PHYD Mix 3 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_ebufctl, v2);/* SSUSB PHYD EBUF Control Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_pipe0, v2); /* SSUSB PHYD Pipe Control 0 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_pipe1, v2); /* SSUSB PHYD Pipe Control 1 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mix4, v2);  /* SSUSB PHYD Mix 4 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_ckgen0, v2);/* SSUSB PHYD CKGEN Control 0 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mix5, v2);  /* SSUSB PHYD Mix 5 Register */
        //u32 phyd_reserveD; /* SSUSB PHYD Reserved Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_cdr0, v2);  /* SSUSB PHYD CDR Control 0 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_cdr1, v2);  /* SSUSB PHYD CDR Control 1 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_pll_0, v2); /* SSUSB PHYD PLL Control 0 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_pll_1, v2); /* SSUSB PHYD PLL Control 1 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_bcn_det_1, v2);  /* SSUSB PHYD BCN DET 1 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_bcn_det_2, v2);  /* SSUSB PHYD BCN DET 2 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, eq0, v2);                /* SSUSB PHYA EQ 0 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, eq1, v2);                /* SSUSB PHYA EQ 1 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, eq2, v2);                /* SSUSB PHYA EQ 2 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, eq3, v2);                /* SSUSB PHYA EQ 3 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, eq_eye0, v2);    /* SSUSB PHYA Eye 0 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, eq_eye1, v2);    /* SSUSB PHYA Eye 1 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, eq_eye2, v2);    /* SSUSB PHYA Eye 2 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, eq_dfe0, v2);    /* */
        u3p_dump("u3phyd", struct phy_v2_regs, eq_dfe1, v2);    /* */
        u3p_dump("u3phyd", struct phy_v2_regs, eq_dfe2, v2);    /* */
        u3p_dump("u3phyd", struct phy_v2_regs, eq_dfe3, v2);    /* */
        u3p_dump("u3phyd", struct phy_v2_regs, eq_dfe4, v2);    /* */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mon0, v2);  /* SSUSB PHYD Monitor 0 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mon1, v2);  /* SSUSB PHYD Monitor 1 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mon2, v2);  /* SSUSB PHYD Monitor 2 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mon3, v2);  /* SSUSB PHYD Monitor 3 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mon4, v2);  /* SSUSB PHYD Monitor 4 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mon5, v2);  /* SSUSB PHYD Monitor 5 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mon6, v2);  /* SSUSB PHYD Monitor 6 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mon7, v2);  /* SSUSB PHYD Monitor 7 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phya_rx_mon0, v2); /* SSUSB PHYA Rx Monitor 0 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phya_rx_mon1, v2); /* SSUSB PHYA Rx Monitor 1 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phya_rx_mon2, v2); /* SSUSB PHYA Rx Monitor 2 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phya_rx_mon3, v2); /* SSUSB PHYA Rx Monitor 3 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phya_rx_mon4, v2); /* SSUSB PHYA Rx Monitor 4 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phya_rx_mon5, v2); /* SSUSB PHYA Rx Monitor 5 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_cppat2, v2); /* SSUSB PHYD CP Pattern Gen Register 2 */
        u3p_dump("u3phyd", struct phy_v2_regs, eq_eye3, v2);    /* SSUSB PHYA Eye 3 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, kband_out, v2);  /* KBAND_OUT */
        u3p_dump("u3phyd", struct phy_v2_regs, kband_out1, v2); /* KBAND_OUT1 */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mix6, v2);  /* SSUSB PHYD Mix 6 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_cdr2, v2);  /* SSUSB PHYD CDR Control 2 Register */
        u3p_dump("u3phyd", struct phy_v2_regs, phyd_mix7, v2);  /* SSUSB PHYD Mix 7 Register */
        //u32 reserved900[3];

        u3p_puts("Module name: ssusb_sifslv_u3phyd_bank2_t7ff_sphy Base address: (+0x0A00)\n");
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_top1, v2); /* Bank 2 SSUSB PHYD TOP1 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_top2, v2); /* Bank 2 SSUSB PHYD TOP2 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_top3, v2); /* Bank 2 SSUSB PHYD TOP3 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_top4, v2); /* Bank 2 SSUSB PHYD TOP4 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_top5, v2); /* Bank 2 SSUSB PHYD TOP5 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_top6, v2); /* Bank 2 SSUSB PHYD TOP6 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_top7, v2); /* Bank 2 SSUSB PHYD TOP7 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_p_sigdet1, v2); /* Bank 2 SSUSB PHYD_P_SIGDET1 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_p_sigdet2, v2); /* */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_p_sigdet_cal1, v2); /* Bank 2 SSUSB PHYD_P_SIGDET_CAL1 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_rxdet1, v2); /* Bank 2 SSUSB PHYD_RXDET1 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_rxdet2, v2); /* Bank 2 SSUSB PHYD_RXDET2 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_misc0, v2);/* B2_PHYD_MISC0 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_misc2, v2);/* B2_PHYD_MISC2 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_misc3, v2);/* B2_PHYD_MISC3 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_l1ss, v2); /* B2_PHYD_L1SS */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_rosc_0, v2);      /* B2_ROSC_0 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_rosc_1, v2);      /* B2_ROSC_1 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_rosc_2, v2);      /* B2_ROSC_2 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_rosc_3, v2);      /* B2_ROSC_3 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_rosc_4, v2);      /* B2_ROSC_4 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_rosc_5, v2);      /* B2_ROSC_5 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_rosc_6, v2);      /* B2_ROSC_6 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_rosc_7, v2);      /* B2_ROSC_7 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_rosc_8, v2);      /* B2_ROSC_8 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_rosc_9, v2);      /* B2_ROSC_9 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_rosc_a, v2);      /* B2_ROSC_A */
        // u32 reserveda00;
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_2step_sigdet, v2); /* B2_2step_sigdet */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_2step_sigdet_1, v2); /* B2_2step_sigdet_1 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_top8, v2); /* Bank 2 SSUSB PHYD TOP8 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_top9, v2); /* Bank 2 SSUSB PHYD TOP9 */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, b2_phyd_top10, v2);/* Bank 2 SSUSB PHYD TOP10 */
        //u32 reserveda01[23];
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, phyd_version, v2); /* PHYD_VERSION */
        u3p_dump("u3phyd_bank2", struct phy_v2_regs, phyd_model, v2);   /* PHYD_MODEL */
        //u32 reserveda02[6];

        u3p_puts("Module name: ssusb_sifslv_u3phya_t7ff_sphy Base address: (+0x0B00)\n");
        u3p_dump("u3phya", struct phy_v2_regs, phya_reg0, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_reg1, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_reg2, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_reg3, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_reg4, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_reg5, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_reg6, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_reg7, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_reg8, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_reg9, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_rega, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_regb, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_regc, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_regd, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_rege, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_regf, v2);   /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_reg10, v2);  /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_reg11, v2);  /* */
        u3p_dump("u3phya", struct phy_v2_regs, phya_reg12, v2);  /* */
        //u32 reservedb00[45];

        u3p_puts("Module name: ssusb_sifslv_u3phya_da_t7ff_sphy Base address: (+0x0C00)\n");
        u3p_dump("u3phya_da", struct phy_v2_regs, reg0, v2);              /* DA_SSUSB_CDR_REFCK_SEL */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg4, v2);              /* DA_PCIE_MODE */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg8, v2);              /* DA_SSUSB_PLL_KBAND_PREDIV */
        u3p_dump("u3phya_da", struct phy_v2_regs, regc, v2);              /* DA_SSUSB_PLL_IC */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg10, v2);             /* DA_SSUSB_PLL_IR */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg14, v2);             /* DA_SSUSB_PLL_BP */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg18, v2);             /* DA_SSUSB_PLL_FBKSEL */
        //u32 reservedc00;
        u3p_dump("u3phya_da", struct phy_v2_regs, reg20, v2);             /* DA_SSUSB_PLL_PREDIV */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg24, v2);             /* DA_SSUSB_PLL_FBKDIV */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg28, v2);             /* */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg2c, v2);             /* */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg30, v2);             /* */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg34, v2);             /* */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg38, v2);             /* DA_SSUSB_PLL_SSC_DELTA1 */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg3c, v2);             /* */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg40, v2);             /* */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg44, v2);             /* */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg48, v2);             /* */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg4c, v2);             /* DA_SSUSB_PLL_REFCKDIV */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg50, v2);             /* DA_SSUSB_CDR_BPA */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg54, v2);             /* DA_SSUSB_CDR_BPB */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg58, v2);             /* DA_SSUSB_CDR_BR */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg5c, v2);             /* DA_SSUSB_CDR_FBDIV */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg60, v2);             /* */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg64, v2);             /* DA_SSUSB_EQ_RSTEP2 */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg68, v2);             /* DA_SSUSB_PLL_BC */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg6c, v2);             /* DA_SSUSB_PLL_BR */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg70, v2);             /* DA_SSUSB_PLL_BP2 */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg74, v2);             /* */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg78, v2);             /* DA_SSUSB_PLL_PFD_OFFSET_EN */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg7c, v2);             /* DA_SGDT_LPF */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg80, v2);             /* */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg84, v2);             /* */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg88, v2);             /* DA_SSUSB_CDR_IIR_GAIN */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg8c, v2);             /* */
        u3p_dump("u3phya_da", struct phy_v2_regs, reg90, v2);             /* */
	iounmap(v2);
}

static int coreboot_regdump_show(struct seq_file *m, void *unused)
{
	 struct mtk_topckgen_regs *mtk_topckgen;	
	 struct mt8192_infracfg_regs *mt8192_infracfg;
     void *mtk_spm;
     struct ssusb_ippc_regs *ippc_regs;

        u3p_reg("Module name: topckgen Base address: (+0x%08X)\n", CKSYS_BASE);
        mtk_topckgen = ioremap_nocache(CKSYS_BASE, sizeof(*mtk_topckgen));

        u3p_dump("topckgen", struct mtk_topckgen_regs, clk_cfg_update1, mtk_topckgen);
        u3p_dump("topckgen", struct mtk_topckgen_regs, clk_cfg_update, mtk_topckgen);
        u3p_dump("topckgen", struct mtk_topckgen_regs, clk_misc_cfg_1, mtk_topckgen);

        iounmap(mtk_topckgen);

        u3p_reg("Module name: infracfg_ao Base address: (+0x%08X)\n", INFRACFG_AO_BASE);
        mt8192_infracfg = ioremap_nocache(INFRACFG_AO_BASE, sizeof(*mt8192_infracfg));

	    u3p_dump("infracfg", struct mt8192_infracfg_regs, module_sw_cg_2_sta, mt8192_infracfg);

        iounmap(mt8192_infracfg);

        u3p_reg("Module name: spm Base address: (+0x%08X)\n", SPM_BASE);
        mtk_spm = ioremap_nocache(SPM_BASE, 0x400);
        u3p_reg("spm.poweron_config_en[0x00000000]: 0x%08X\n",
                readl(REG_SPM_POWERON_CONFIG_EN));
        u3p_reg("spm.poweron_config_en[0x00000390]: 0x%08X\n",
                readl(REG_SPM_SSPM_PWR_CON));

        iounmap(mtk_spm);

        u3p_reg("Module name: ssusb_sifslv_ippc Base address: (+0x%08X)\n", SSUSB_IPPC_BASE);
        ippc_regs = ioremap_nocache(SSUSB_IPPC_BASE, sizeof(*ippc_regs));
        u3p_reg("Module name: ssusb_sifslv_ippc Base address: (+0x0000)\n");
        u3p_dump("ippc", struct ssusb_ippc_regs, ip_pw_ctr0, ippc_regs);
        u3p_dump("ippc", struct ssusb_ippc_regs, ip_pw_ctr1, ippc_regs);
        u3p_dump("ippc", struct ssusb_ippc_regs, ip_pw_ctr2, ippc_regs);
        u3p_dump("ippc", struct ssusb_ippc_regs, ip_pw_ctr3, ippc_regs);
        u3p_dump("ippc", struct ssusb_ippc_regs, ip_pw_sts1, ippc_regs);
        u3p_dump("ippc", struct ssusb_ippc_regs, ip_pw_sts2, ippc_regs);
        //      u32 reserved0[3];
        u3p_dump("ippc", struct ssusb_ippc_regs, ip_xhci_cap, ippc_regs);
        //      u32 reserved1[2];
        u3p_dump("ippc", struct ssusb_ippc_regs, u3_ctrl_p[0], ippc_regs);
        u3p_dump("ippc", struct ssusb_ippc_regs, u3_ctrl_p[1], ippc_regs);
        u3p_dump("ippc", struct ssusb_ippc_regs, u3_ctrl_p[2], ippc_regs);
        u3p_dump("ippc", struct ssusb_ippc_regs, u3_ctrl_p[3], ippc_regs);

        u3p_dump("ippc", struct ssusb_ippc_regs, u2_ctrl_p[0], ippc_regs);
        u3p_dump("ippc", struct ssusb_ippc_regs, u2_ctrl_p[1], ippc_regs);
        u3p_dump("ippc", struct ssusb_ippc_regs, u2_ctrl_p[2], ippc_regs);
        u3p_dump("ippc", struct ssusb_ippc_regs, u2_ctrl_p[3], ippc_regs);
        u3p_dump("ippc", struct ssusb_ippc_regs, u2_ctrl_p[4], ippc_regs);
        //u3p_dump("ippc", struct ssusb_ippc_regs, u2_ctrl_p[5], ippc_regs);
        iounmap(ippc_regs);

		mtk_phy_regs_dump(m, 0);
		mtk_phy_regs_dump(m, 1);

	return 0;
}


static int coreboot_regdump(struct inode *inode, struct file *file)
{
	return single_open(file, coreboot_regdump_show, inode->i_private);
}

static const struct file_operations coreboot_regdump_fops = {
	.open	= coreboot_regdump,
	.read	= seq_read,
	.llseek	= seq_lseek,
	.release	= single_release,
};

int mtk_xhci_init_debugfs(struct xhci_hcd *xhci)
{
	int	ret;
	struct dentry *file;
	struct dentry *root;
	struct usb_hcd *hcd = xhci_to_hcd(xhci);
	struct xhci_hcd_mtk *mtk = hcd_to_mtk(hcd);

	root = debugfs_create_dir(dev_driver_string(xhci_to_hcd(xhci)->self.controller), NULL);
	if (!root) {
		ret = -ENOMEM;
		goto err0;
	}

	file = debugfs_create_file("xhci", S_IRUGO, root, xhci, &mtk_xhci_dump_fops);
	if (!file) {
		ret = -ENOMEM;
		goto err1;
	}


	file = debugfs_create_file("regdump", S_IRUGO, root, xhci, &mtk_xhci_regdump_fops);
	if (!file) {
		ret = -ENOMEM;
		goto err1;
	}

	file = debugfs_create_file("debug", S_IRUGO | S_IWUSR, root, xhci, &mtk_xhci_debug_proc_fops);
	if (!file) {
		ret = -ENOMEM;
		goto err1;
	}

	file = debugfs_create_file("mapio", S_IRUGO | S_IWUSR, root, xhci, &mtk_mapio_debug_proc_fops);
	if (!file) {
		ret = -ENOMEM;
		goto err1;
	}

	file = debugfs_create_file("coreboot", S_IRUGO | S_IWUSR, root, xhci, &coreboot_regdump_fops);
	if (!file) {
		ret = -ENOMEM;
		goto err1;
	}

	mtk->debugfs_root = root;

	return 0;

err1:
	debugfs_remove_recursive(root);

err0:
	 return ret;
}

void mtk_xhci_exit_debugfs(struct xhci_hcd *xhci)
{
	struct usb_hcd *hcd = xhci_to_hcd(xhci);
	struct xhci_hcd_mtk *mtk = hcd_to_mtk(hcd);

	debugfs_remove_recursive(mtk->debugfs_root);
/* currently these functions are not used yet */ 
}
