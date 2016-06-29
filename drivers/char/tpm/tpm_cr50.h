/*
 * tpm_cr50.h - Cr50 specific extensions to tpm core.
 *
 * Copyright (C) 2016 The Chromium OS Authors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifndef __TPM_CR50_H__
#define __TPM_CR50_H__

#include "tpm_tis_core.h"

#define TPM_CR50_VID		0x1AE0
#define TPM_CR50_DID		0x0028
#define TPM_CR50_DID_VID	((TPM_CR50_DID << 16) | TPM_CR50_VID)

static inline bool tpm_is_cr50(struct tpm_tis_data *priv)
{
	return (priv->manufacturer_id == TPM_CR50_VID);
}

void tpm_cr50_print_fw_version(struct device *dev, struct tpm_tis_data *priv);

#endif
