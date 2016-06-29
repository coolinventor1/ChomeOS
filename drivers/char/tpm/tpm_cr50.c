/*
 * tpm_cr50.c - Cr50 specific extensions to tpm core.
 *
 * Copyright (C) 2016 The Chromium OS Authors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include "tpm_cr50.h"

#define TPM_CR50_FW_VER(l)		(0x0F90 | ((l) << 12))
#define TPM_CR50_MAX_FW_VER_LEN		64

void tpm_cr50_print_fw_version(struct device *dev, struct tpm_tis_data *priv)
{
	char fw_ver[TPM_CR50_MAX_FW_VER_LEN+1];
	char *ptr = fw_ver;
	int i, len = 0;

	if (!tpm_is_cr50(priv))
		return;

	/* Write anything to TPM_CR50_FW_VER to start from beg of string */
	tpm_tis_write8(priv, TPM_CR50_FW_VER(priv->locality), 0);

	/* Read the string, 4 bytes at a time, until we get '\0' */
	do {
		tpm_tis_read_bytes(priv,
			TPM_CR50_FW_VER(priv->locality), 4, ptr);
		for (i = 0; i < 4 && *ptr; i++, ptr++, len++)
			;
	} while (i == 4 && len < TPM_CR50_MAX_FW_VER_LEN);
	*ptr = 0;

	dev_info(dev, "Cr50 firmware version: %s\n", fw_ver);
}

