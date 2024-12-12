#ifndef PCI_COMMON_H
#define PCI_COMMON_H

#ifdef CONFIG_ATH10K_PCI
#include "core.h"

bool ath10k_pci_is_awake_imp(struct ath10k *ar);
int ath10k_pci_check_errors(struct ath10k *ar);
#endif

#endif // PCI_COMMON_H
