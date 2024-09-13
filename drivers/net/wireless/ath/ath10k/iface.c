// sdio.c
#include <linux/module.h>
#include <linux/firmware.h>
#include <linux/of.h>
#include <linux/property.h>
#include <linux/dmi.h>
#include <linux/ctype.h>
#include <linux/pm_qos.h>
#include <asm/byteorder.h>
#include "core.h"
#include "iface.h"
#include "sdio.h"

void ath10k_check_workqueue(struct ath10k *ar) {
    struct ath10k_sdio *ar_sdio = ath10k_sdio_priv(ar);

    pr_err("%s, %d, check sdio work queue", __func__, __LINE__);
    if (ar_sdio) {
        pr_err("%s, %d, ar_sdio memory access OK, address %pK", __func__, __LINE__, ar_sdio);
        if (ar_sdio->workqueue)
            pr_err("%s, %d, ar_sdio->workqueue memory access OK, address %pK", __func__, __LINE__, ar_sdio->workqueue);
        else
            pr_err("%s, %d, ar_sdio->workqueue is NULL , address %pK!!!", __func__, __LINE__, ar_sdio->workqueue);
    } else {
        pr_err("%s, %d, ar_sdio is NULL !!!", __func__, __LINE__);
    }
}
EXPORT_SYMBOL(ath10k_check_workqueue);

