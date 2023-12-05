// SPDX-License-Identifier: GPL-2.0 OR BSD-3-Clause
/*
 * Copyright (C) 2020 - 2022 Intel Corporation
 */

#include "mvm.h"
#include "fw/api/commands.h"
#include "fw/api/phy-ctxt.h"

/*
 * DDR needs frequency in units of 16.666MHz, so provide FW with the
 * frequency values in the adjusted format.
 */
static const struct iwl_rfi_lut_entry iwl_rfi_table[IWL_RFI_LUT_SIZE] = {
	/* frequency 2667MHz */
	{cpu_to_le16(160), {50, 58, 60, 62, 64, 52, 54, 56},
	      {PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5,
	       PHY_BAND_5, PHY_BAND_5, PHY_BAND_5,}},

	/* frequency 2933MHz */
	{cpu_to_le16(176), {149, 151, 153, 157, 159, 161, 165, 163, 167, 169,
			    171, 173, 175},
	      {PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5,
	       PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5,
	       PHY_BAND_5, PHY_BAND_5, PHY_BAND_5,}},

	/* frequency 3200MHz */
	{cpu_to_le16(192), {79, 81, 83, 85, 87, 89, 91, 93},
	      {PHY_BAND_6, PHY_BAND_6, PHY_BAND_6, PHY_BAND_6, PHY_BAND_6,
	       PHY_BAND_6, PHY_BAND_6, PHY_BAND_6,}},

	/* frequency 3733MHz */
	{cpu_to_le16(223), {114, 116, 118, 120, 122, 106, 110, 124, 126},
	      {PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5,
	       PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5,}},

	/* frequency 4000MHz */
	{cpu_to_le16(240), {114, 151, 155, 157, 159, 161, 165},
	      {PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5,
	       PHY_BAND_5, PHY_BAND_5,}},

	/* frequency 4267MHz */
	{cpu_to_le16(256), {79, 83, 85, 87, 89, 91, 93,},
	       {PHY_BAND_6, PHY_BAND_6, PHY_BAND_6, PHY_BAND_6, PHY_BAND_6,
		PHY_BAND_6, PHY_BAND_6,}},

	/* frequency 4400MHz */
	{cpu_to_le16(264), {111, 119, 123, 125, 129, 131, 133, 135, 143,},
	      {PHY_BAND_6, PHY_BAND_6, PHY_BAND_6, PHY_BAND_6, PHY_BAND_6,
	       PHY_BAND_6, PHY_BAND_6, PHY_BAND_6, PHY_BAND_6,}},

	/* frequency 5200MHz */
	{cpu_to_le16(312), {36, 38, 40, 42, 44, 46, 50,},
	       {PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5,
		PHY_BAND_5, PHY_BAND_5,}},

	/* frequency 5600MHz */
	{cpu_to_le16(336), {106, 110, 112, 114, 116, 118, 120, 122},
	       {PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5, PHY_BAND_5,
		PHY_BAND_5, PHY_BAND_5, PHY_BAND_5,}},

	/* frequency 6000MHz */
	{cpu_to_le16(360), {3, 5, 7, 9, 11, 13, 15,},
	       {PHY_BAND_6, PHY_BAND_6, PHY_BAND_6, PHY_BAND_6, PHY_BAND_6,
		PHY_BAND_6, PHY_BAND_6,}},

	/* frequency 6400MHz */
	{cpu_to_le16(384), {79, 83, 85, 87, 89, 91, 93,},
	       {PHY_BAND_6, PHY_BAND_6, PHY_BAND_6, PHY_BAND_6, PHY_BAND_6,
		PHY_BAND_6, PHY_BAND_6,}},
};

<<<<<<< HEAD   (c1431a FROMLIST: media: cros-ec-cec: Add Constitution to the match )
bool iwl_rfi_supported(struct iwl_mvm *mvm)
=======
static inline bool iwl_rfi_enabled_by_mac_type(struct iwl_mvm *mvm,
					       bool so_rfi_mode)
{
	u32 mac_type = CSR_HW_REV_TYPE(mvm->trans->hw_rev);
	bool enable_rfi = false;

	if ((mac_type != IWL_CFG_ANY && mac_type >= IWL_CFG_MAC_TYPE_MA) ||
	    (mac_type == IWL_CFG_MAC_TYPE_SO && so_rfi_mode))
		enable_rfi = true;

	return enable_rfi;
}

bool iwl_rfi_ddr_supported(struct iwl_mvm *mvm, bool so_rfi_mode)
>>>>>>> CHANGE (4699bf CHROMIUM: iwl7000: Merge "core83-61" driver updates)
{
<<<<<<< HEAD   (c1431a FROMLIST: media: cros-ec-cec: Add Constitution to the match )
	/* The feature depends on a platform bugfix, so for now
	 * it's always disabled.
	 * When the platform support detection is implemented we should
	 * check FW TLV and platform support instead.
	 */
	return false;
=======
	u8 dsm_rfi_ddr = iwl_mvm_eval_dsm_rfi_ddr(mvm);
	bool rfi_enable_mac_type = iwl_rfi_enabled_by_mac_type(mvm,
							       so_rfi_mode);
	bool ddr_capa = fw_has_capa(&mvm->fw->ucode_capa,
				    IWL_UCODE_TLV_CAPA_RFI_DDR_SUPPORT);

	IWL_DEBUG_FW(mvm,
		     "FW has RFI DDR capability:%s DDR enabled in BIOS:%s\n",
		     ddr_capa ? "yes" : "no",
		     dsm_rfi_ddr == DSM_VALUE_RFI_DDR_ENABLE ? "yes" : "no");
	IWL_DEBUG_FW(mvm,
		     "HW is integrated:%s rfi_enabled:%s fw_rfi_state:%d\n",
		     mvm->trans->trans_cfg->integrated ? "yes" : "no",
		     rfi_enable_mac_type ? "yes" : "no", mvm->fw_rfi_state);

	return ddr_capa && dsm_rfi_ddr == DSM_VALUE_RFI_DDR_ENABLE &&
		rfi_enable_mac_type && mvm->trans->trans_cfg->integrated &&
		mvm->fw_rfi_state == IWL_RFI_PMC_SUPPORTED;
>>>>>>> CHANGE (4699bf CHROMIUM: iwl7000: Merge "core83-61" driver updates)
}

<<<<<<< HEAD   (c1431a FROMLIST: media: cros-ec-cec: Add Constitution to the match )
int iwl_rfi_send_config_cmd(struct iwl_mvm *mvm, struct iwl_rfi_lut_entry *rfi_table)
=======
bool iwl_rfi_dlvr_supported(struct iwl_mvm *mvm, bool so_rfi_mode)
{
	u8 dsm_rfi_dlvr = iwl_mvm_eval_dsm_rfi_dlvr(mvm);
	bool rfi_enable_mac_type = iwl_rfi_enabled_by_mac_type(mvm,
							       so_rfi_mode);
	bool dlvr_capa = fw_has_capa(&mvm->fw->ucode_capa,
				     IWL_UCODE_TLV_CAPA_RFI_DLVR_SUPPORT);

	IWL_DEBUG_FW(mvm,
		     "FW has RFI DLVR capability:%s DLVR enabled in BIOS:%s\n",
		     dlvr_capa ? "yes" : "no",
		     dsm_rfi_dlvr == DSM_VALUE_RFI_DLVR_ENABLE ? "yes" : "no");

	IWL_DEBUG_FW(mvm,
		     "HW is integrated:%s rfi_enabled:%s fw_rfi_state:%d\n",
		     mvm->trans->trans_cfg->integrated ? "yes" : "no",
		     rfi_enable_mac_type ? "yes" : "no", mvm->fw_rfi_state);

	return dlvr_capa && dsm_rfi_dlvr == DSM_VALUE_RFI_DLVR_ENABLE &&
		rfi_enable_mac_type && mvm->trans->trans_cfg->integrated &&
		mvm->fw_rfi_state == IWL_RFI_PMC_SUPPORTED;
}

int iwl_rfi_send_config_cmd(struct iwl_mvm *mvm,
			    struct iwl_rfi_lut_entry *rfi_ddr_table,
			    bool is_set_master_cmd, bool force_send_table)
>>>>>>> CHANGE (4699bf CHROMIUM: iwl7000: Merge "core83-61" driver updates)
{
<<<<<<< HEAD   (c1431a FROMLIST: media: cros-ec-cec: Add Constitution to the match )
	int ret;
	struct iwl_rfi_config_cmd cmd;
=======
	struct iwl_rfi_config_cmd *cmd = NULL;
	bool rfi_ddr_support;
	bool rfi_dlvr_support;
	bool old_force_rfi = mvm->force_enable_rfi;
	bool so_rfi_mode;
	int ret = 0;
>>>>>>> CHANGE (4699bf CHROMIUM: iwl7000: Merge "core83-61" driver updates)
	struct iwl_host_cmd hcmd = {
		.id = WIDE_ID(SYSTEM_GROUP, RFI_CONFIG_CMD),
		.dataflags[0] = IWL_HCMD_DFL_DUP,
		.data[0] = &cmd,
		.len[0] = sizeof(cmd),
	};
<<<<<<< HEAD   (c1431a FROMLIST: media: cros-ec-cec: Add Constitution to the match )
=======
	u8 cmd_ver = iwl_fw_lookup_cmd_ver(mvm->fw,
					   WIDE_ID(SYSTEM_GROUP,
						   RFI_CONFIG_CMD), 0);
>>>>>>> CHANGE (4699bf CHROMIUM: iwl7000: Merge "core83-61" driver updates)

	if (!iwl_rfi_supported(mvm))
		return -EOPNOTSUPP;

<<<<<<< HEAD   (c1431a FROMLIST: media: cros-ec-cec: Add Constitution to the match )
=======
	/* for SO, rfi support is enabled only when vendor
	 * command explicitly asked us to manage RFI.
	 * vendor command can change SO enablement mode
	 */
	if (is_set_master_cmd) {
		mvm->force_enable_rfi = mvm->rfi_wlan_master;
		so_rfi_mode = old_force_rfi ? true : mvm->force_enable_rfi;
	} else {
		so_rfi_mode = mvm->force_enable_rfi;
	}

	rfi_ddr_support = iwl_rfi_ddr_supported(mvm, so_rfi_mode);
	rfi_dlvr_support = iwl_rfi_dlvr_supported(mvm, so_rfi_mode);

	if (!rfi_ddr_support && !rfi_dlvr_support)
		return -EOPNOTSUPP;

	cmd = kzalloc(sizeof(*cmd), GFP_KERNEL);
	if (!cmd)
		return -ENOMEM;
	hcmd.data[0] = cmd;

>>>>>>> CHANGE (4699bf CHROMIUM: iwl7000: Merge "core83-61" driver updates)
	lockdep_assert_held(&mvm->mutex);

<<<<<<< HEAD   (c1431a FROMLIST: media: cros-ec-cec: Add Constitution to the match )
	/* in case no table is passed, use the default one */
	if (!rfi_table) {
		memcpy(cmd.table, iwl_rfi_table, sizeof(cmd.table));
	} else {
		memcpy(cmd.table, rfi_table, sizeof(cmd.table));
		/* notify FW the table is not the default one */
		cmd.oem = 1;
=======
	IWL_DEBUG_FW(mvm, "wlan is %s rfi master\n",
		     mvm->rfi_wlan_master ? "" : "Not");

	/* Drop stored rfi_config_cmd buffer when there is change in master */
	if (is_set_master_cmd) {
		kfree(mvm->iwl_prev_rfi_config_cmd);
		mvm->iwl_prev_rfi_config_cmd = NULL;
	}

	/* Zero iwl_rfi_config_cmd is legal for FW API and since it has
	 * rfi_memory_support equal to 0, it will disable all RFIm operation
	 * in the FW.
	 * Not having rfi_ddr_table when wlan driver is not the master means
	 * user-space requested to stop RFIm.
	 */
	if (!rfi_ddr_table && !mvm->rfi_wlan_master) {
		if (force_send_table || !mvm->iwl_prev_rfi_config_cmd ||
		    memcmp(mvm->iwl_prev_rfi_config_cmd, cmd, sizeof(*cmd))) {
			IWL_DEBUG_FW(mvm, "Sending zero DDR superset table\n");
			goto send_empty_cmd;
		} else {
			IWL_DEBUG_FW(mvm, "Skip RFI_CONFIG_CMD sending\n");
			goto out;
		}
	}

	if (rfi_ddr_support) {
		cmd->rfi_memory_support = cpu_to_le32(RFI_DDR_SUPPORTED_MSK);

		/* don't send RFI_CONFIG_CMD to FW when DDR table passed by
		 * caller and previously sent table is same.
		 */
		if (!force_send_table && rfi_ddr_table &&
		    mvm->iwl_prev_rfi_config_cmd &&
		    !memcmp(rfi_ddr_table, mvm->iwl_prev_rfi_config_cmd->table,
			    sizeof(mvm->iwl_prev_rfi_config_cmd->table))) {
			IWL_DEBUG_FW(mvm, "Skip RFI_CONFIG_CMD sending\n");
			goto out;
		/* send RFI_CONFIG_CMD to FW with OEM ddr table */
		} else if (rfi_ddr_table) {
			IWL_DEBUG_FW(mvm, "Sending oem DDR superset table\n");
			memcpy(cmd->table, rfi_ddr_table, sizeof(cmd->table));
			/* notify FW the table is not the default one */
			cmd->oem = 1;
		/* send previous RFI_CONFIG_CMD once again as FW lost RFI DDR
		 * table in reset
		 */
		} else if (mvm->iwl_prev_rfi_config_cmd && force_send_table) {
			IWL_DEBUG_FW(mvm,
				     "Sending buffered %s DDR superset table\n",
				     mvm->iwl_prev_rfi_config_cmd->oem ?
					"oem" : "default");
			memcpy(cmd->table, mvm->iwl_prev_rfi_config_cmd->table,
			       sizeof(cmd->table));
			cmd->oem = mvm->iwl_prev_rfi_config_cmd->oem;
		/* don't send previous RFI_CONFIG_CMD as FW has same table */
		} else if (mvm->iwl_prev_rfi_config_cmd) {
			IWL_DEBUG_FW(mvm, "Skip RFI_CONFIG_CMD sending\n");
			goto out;
		/* send default ddr table for the first time */
		} else {
			IWL_DEBUG_FW(mvm,
				     "Sending default DDR superset table\n");
			memcpy(cmd->table, iwl_rfi_ddr_table,
			       sizeof(cmd->table));
		}
>>>>>>> CHANGE (4699bf CHROMIUM: iwl7000: Merge "core83-61" driver updates)
	}

<<<<<<< HEAD   (c1431a FROMLIST: media: cros-ec-cec: Add Constitution to the match )
=======
	if (rfi_dlvr_support)
		cmd->rfi_memory_support |= cpu_to_le32(RFI_DLVR_SUPPORTED_MSK);

send_empty_cmd:
>>>>>>> CHANGE (4699bf CHROMIUM: iwl7000: Merge "core83-61" driver updates)
	ret = iwl_mvm_send_cmd(mvm, &hcmd);
	kfree(mvm->iwl_prev_rfi_config_cmd);
	if (ret) {
		mvm->iwl_prev_rfi_config_cmd = NULL;
		IWL_ERR(mvm, "Failed to send RFI config cmd %d\n", ret);
	} else {
		mvm->iwl_prev_rfi_config_cmd = cmd;
		cmd = NULL;
	}

<<<<<<< HEAD   (c1431a FROMLIST: media: cros-ec-cec: Add Constitution to the match )
=======
out:
	kfree(cmd);
>>>>>>> CHANGE (4699bf CHROMIUM: iwl7000: Merge "core83-61" driver updates)
	return ret;
}

struct iwl_rfi_freq_table_resp_cmd *iwl_rfi_get_freq_table(struct iwl_mvm *mvm)
{
	struct iwl_rfi_freq_table_resp_cmd *resp;
	int resp_size = sizeof(*resp);
	int ret;
	struct iwl_host_cmd cmd = {
		.id = WIDE_ID(SYSTEM_GROUP, RFI_GET_FREQ_TABLE_CMD),
		.flags = CMD_WANT_SKB,
	};

<<<<<<< HEAD   (c1431a FROMLIST: media: cros-ec-cec: Add Constitution to the match )
	if (!iwl_rfi_supported(mvm))
=======
	if (!iwl_rfi_ddr_supported(mvm, mvm->force_enable_rfi))
>>>>>>> CHANGE (4699bf CHROMIUM: iwl7000: Merge "core83-61" driver updates)
		return ERR_PTR(-EOPNOTSUPP);

	mutex_lock(&mvm->mutex);
	ret = iwl_mvm_send_cmd(mvm, &cmd);
	mutex_unlock(&mvm->mutex);
	if (ret)
		return ERR_PTR(ret);

	if (WARN_ON_ONCE(iwl_rx_packet_payload_len(cmd.resp_pkt) != resp_size))
		return ERR_PTR(-EIO);

	resp = kmemdup(cmd.resp_pkt->data, resp_size, GFP_KERNEL);
	if (!resp)
		return ERR_PTR(-ENOMEM);

	iwl_free_resp(&cmd);
	return resp;
}

void iwl_rfi_deactivate_notif_handler(struct iwl_mvm *mvm,
				      struct iwl_rx_cmd_buffer *rxb)
{
	struct iwl_rx_packet *pkt = rxb_addr(rxb);
	struct iwl_rfi_deactivate_notif *notif = (void *)pkt->data;

	IWL_INFO(mvm, "RFIm is deactivated, reason = %d\n", notif->reason);
}
