#ifdef CONFIG_ATH10K_PCI

#include "pci_common.h"
#include "debug.h"
#include "pci.h"
#include <linux/pci.h>
#include <linux/io.h>

bool ath10k_pci_is_awake_imp(struct ath10k *ar) {
	struct ath10k_pci *ar_pci = ath10k_pci_priv(ar);
	unsigned long flags;
	u32 val;
	u8 ret;

	spin_lock_irqsave(&ar_pci->ps_lock, flags);
	val = ioread32(ar_pci->mem + PCIE_LOCAL_BASE_ADDRESS + RTC_STATE_ADDRESS);

	if (RTC_STATE_V_GET(val) != RTC_STATE_V_ON)
		ret = false;
	else if (RTC_STATE_V_GET(val) == RTC_STATE_V_ON)
		ret = true;

	spin_unlock_irqrestore(&ar_pci->ps_lock, flags);

	return ret;
}
EXPORT_SYMBOL(ath10k_pci_is_awake_imp);

int ath10k_pci_check_errors(struct ath10k *ar) {
	struct ath10k_pci *ar_pci = ath10k_pci_priv(ar);
	u32 aer_base;
	u32 uncorrectable_err;

	aer_base = pci_find_ext_capability(ar_pci->pdev, PCI_EXT_CAP_ID_ERR);
	if (!aer_base) {
		ath10k_warn(ar, "AER capability not found\n");
		return -ENODEV;
	}

	rmb();
	pci_read_config_dword(ar_pci->pdev, aer_base + PCI_ERR_UNCOR_STATUS,
			      &uncorrectable_err);

	/* Some PCIes may set all bits to 1, some PCIes may use error status code.
	 * The excepted value is 0, which means no PCIe error. */
	if (uncorrectable_err == 0) {
		ath10k_err(ar, "uncorrectable_err is 0, no uncorrectable error\n");
	} else {
		ath10k_warn(ar, "Uncorrectable errors detected: 0x%x\n", uncorrectable_err);
		if (uncorrectable_err & PCI_ERR_UNC_COMP_TIME) {
			ath10k_warn(ar, "Completion Timeout error detected\n");
		}
		if (uncorrectable_err & PCI_ERR_UNC_COMP_ABORT) {
			ath10k_warn(ar, "Completion Abort error detected\n");
		}
		if (uncorrectable_err & PCI_ERR_UNC_UND) {
			ath10k_warn(ar, "Undefined error detected\n");
		}
		if (uncorrectable_err & PCI_ERR_UNC_INTN) {
			ath10k_warn(ar, "Internal error error detected\n");
		}
		return -ENODEV;
	}

	return 0;
}
EXPORT_SYMBOL(ath10k_pci_check_errors);

#endif
