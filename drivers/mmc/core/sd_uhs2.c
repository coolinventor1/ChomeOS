// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2021 Linaro Ltd
 *
 * Author: Ulf Hansson <ulf.hansson@linaro.org>
 * Author: Jason Lai <jason.lai@genesyslogic.com.tw>
 *
 * Support for SD UHS-II cards
 */
#include <linux/err.h>

#include <linux/mmc/host.h>
#include <linux/mmc/card.h>
#include <linux/mmc/sd_uhs2.h>

#include "core.h"
#include "bus.h"
#include "sd.h"
#include "mmc_ops.h"
#include "sd_uhs2.h"

static const unsigned int sd_uhs2_freqs[] = { 52000000, 26000000 };

static int sd_uhs2_set_ios(struct mmc_host *host)
{
	struct mmc_ios *ios = &host->ios;
	int err = 0;

	pr_debug("%s: clock %uHz powermode %u Vdd %u timing %u\n",
		 mmc_hostname(host), ios->clock, ios->power_mode, ios->vdd,
		 ios->timing);

	host->ops->set_ios(host, ios);

	return err;
}

static int sd_uhs2_power_up(struct mmc_host *host)
{
	host->ios.vdd = fls(host->ocr_avail) - 1;
	host->ios.clock = host->f_init;
	host->ios.timing = MMC_TIMING_SD_UHS2;
	host->ios.power_mode = MMC_POWER_UP;

	return sd_uhs2_set_ios(host);
}

static void sd_uhs2_power_off(struct mmc_host *host)
{
	host->ios.vdd = 0;
	host->ios.clock = 0;
	host->ios.timing = MMC_TIMING_LEGACY;
	host->ios.power_mode = MMC_POWER_OFF;

	sd_uhs2_set_ios(host);
}

/**
 * sd_uhs2_cmd_assemble() - build up UHS-II command packet which is embeded in
 *                          mmc_command structure
 * @cmd:	MMC command to executed
 * @uhs2_cmd:	UHS2 command corresponded to MMC command
 * @header:	Header field of UHS-II command cxpacket
 * @arg:	Argument field of UHS-II command packet
 * @payload:	Payload field of UHS-II command packet
 * @plen:	Payload length
 * @resp:	Response buffer is allocated by caller and it is used to keep
 *              the response of CM-TRAN command. For SD-TRAN command, uhs2_resp
 *              should be null and SD-TRAN command response should be stored in
 *              resp of mmc_command.
 * @resp_len:	Response buffer length
 *
 * The uhs2_command structure contains message packets which are transmited/
 * received on UHS-II bus. This function fills in the contents of uhs2_command
 * structure and embededs UHS2 command into mmc_command structure, which is used
 * in legacy SD operation functions.
 *
 */
static void sd_uhs2_cmd_assemble(struct mmc_command *cmd,
			      struct uhs2_command *uhs2_cmd,
			      u16 header, u16 arg,
			      u32 *payload, u8 plen, u8 *resp, u8 resp_len)
{
	uhs2_cmd->header = header;
	uhs2_cmd->arg = arg;
	uhs2_cmd->payload = payload;
	uhs2_cmd->payload_len = plen * sizeof(u32);
	uhs2_cmd->packet_len = uhs2_cmd->payload_len + 4;

	cmd->uhs2_cmd = uhs2_cmd;
	cmd->uhs2_resp = resp;
	cmd->uhs2_resp_len = resp_len;
}

/*
 * Run the phy initialization sequence, which mainly relies on the UHS-II host
 * to check that we reach the expected electrical state, between the host and
 * the card.
 */
static int sd_uhs2_phy_init(struct mmc_host *host)
{
	int err = 0;

	err = host->ops->uhs2_host_operation(host, UHS2_DETECT_INIT)
	if (err) {
		pr_err("%s: failed to initial phy for UHS-II!\n",
		       mmc_hostname(host));
	}

	return err;
}

/*
 * Do the early initialization of the card, by sending the device init broadcast
 * command and wait for the process to be completed.
 */
static int sd_uhs2_dev_init(struct mmc_host *host)
{
	struct mmc_command cmd = {0};
	struct uhs2_command uhs2_cmd = {};
	u32 cnt;
	u32 dap, gap, resp_gap;
	u16 header = 0, arg = 0;
	u32 payload[1];
	u8 plen = 1;
	u8 gd = 0, cf = 1;
	u8 resp[6] = {0};
	u8 resp_len = 6;
	int err;

	dap = host->uhs2_caps.dap;
	gap = host->uhs2_caps.gap;

	header = UHS2_NATIVE_PACKET | UHS2_PACKET_TYPE_CCMD;
	arg = ((UHS2_DEV_CMD_DEVICE_INIT & 0xFF) << 8) |
	       UHS2_NATIVE_CMD_WRITE |
	       UHS2_NATIVE_CMD_PLEN_4B |
	       (UHS2_DEV_CMD_DEVICE_INIT >> 8);

	/*
	 * Refer to UHS-II Addendum Version 1.02 section 6.3.1.
	 * Max. time from DEVICE_INIT CCMD EOP reception on Device
	 * Rx to its SOP transmission on Device Tx(Tfwd_init_cmd) is
	 * 1 second.
	 */
	cmd.busy_timeout = 1000;

	/*
	 * Refer to UHS-II Addendum Version 1.02 section 6.2.6.3.
	 * When the number of the DEVICE_INIT commands is reach to
	 * 30 tiems, Host shall stop issuing DEVICE_INIT command
	 * and regard it as an error.
	 */
	for (cnt = 0; cnt < 30; cnt++) {
		payload[0] = ((dap & 0xF) << 12) |
			      (cf << 11)         |
			      ((gd & 0xF) << 4)  |
			      (gap & 0xF);

		sd_uhs2_cmd_assemble(&cmd, &uhs2_cmd, header, arg,
				  payload, plen, resp, resp_len);

		err = mmc_wait_for_cmd(host, &cmd, 0);

		if (err) {
			pr_err("%s: %s: UHS2 CMD send fail, err= 0x%x!\n",
			       mmc_hostname(host), __func__, err);
			return -EIO;
		}

		if (resp[3] != (UHS2_DEV_CMD_DEVICE_INIT & 0xFF)) {
			pr_err("%s: DEVICE_INIT response is wrong!\n",
			       mmc_hostname(host));
			return -EIO;
		}

		if (resp[5] & 0x8) {
			host->group_desc = gd;
			break;
		}
		resp_gap = resp[4] & 0x0F;
		if (gap == resp_gap)
			gd++;
	}
	if (cnt == 30) {
		pr_err("%s: DEVICE_INIT fail, already 30 times!\n",
		       mmc_hostname(host));
		return -EIO;
	}

	return 0;
}

/*
 * Run the enumeration process by sending the enumerate command to the card.
 * Note that, we currently support only the point to point connection, which
 * means only one card can be attached per host/slot.
 */
static int sd_uhs2_enum(struct mmc_host *host, u32 *node_id)
{
	struct mmc_command cmd = {0};
	struct uhs2_command uhs2_cmd = {};
	u16 header = 0, arg = 0;
	u32 payload[1];
	u8 plen = 1;
	u8 id_f = 0xF, id_l = 0x0;
	u8 resp[8] = {0};
	u8 resp_len = 8;
	int err;

	header = UHS2_NATIVE_PACKET | UHS2_PACKET_TYPE_CCMD;
	arg = ((UHS2_DEV_CMD_ENUMERATE & 0xFF) << 8) |
	       UHS2_NATIVE_CMD_WRITE |
	       UHS2_NATIVE_CMD_PLEN_4B |
	       (UHS2_DEV_CMD_ENUMERATE >> 8);

	payload[0] = (id_f << 4) | id_l;

	sd_uhs2_cmd_assemble(&cmd, &uhs2_cmd, header, arg, payload, plen,
			  resp, resp_len);

	err = mmc_wait_for_cmd(host, &cmd, 0);
	if (err) {
		pr_err("%s: %s: UHS2 CMD send fail, err= 0x%x!\n",
		       mmc_hostname(host), __func__, err);
		return -EIO;
	}

	if (resp[3] != (UHS2_DEV_CMD_ENUMERATE & 0xFF)) {
		pr_err("%s: ENUMERATE response is wrong!\n",
		       mmc_hostname(host));
		return -EIO;
	}

	id_f = (resp[4] >> 4) & 0xF;
	id_l = resp[4] & 0xF;
	*node_id = id_f;

	return 0;
}

/*
 * Read the UHS-II configuration registers (CFG_REG) from card and store these
 * configurations to card->uhs2_config.
 */
static int sd_uhs2_config_read(struct mmc_host *host, struct mmc_card *card)
{
	struct mmc_command cmd = {0};
	struct uhs2_command uhs2_cmd = {};
	u16 header = 0, arg = 0;
	u32 cap;
	int err;

	header = UHS2_NATIVE_PACKET |
		 UHS2_PACKET_TYPE_CCMD |
		 card->uhs2_config.node_id;
	arg = ((UHS2_DEV_CONFIG_GEN_CAPS & 0xFF) << 8) |
	       UHS2_NATIVE_CMD_READ |
	       UHS2_NATIVE_CMD_PLEN_4B |
	       (UHS2_DEV_CONFIG_GEN_CAPS >> 8);

	/* There is no payload because per spec, there should be
	 * no payload field for read CCMD.
	 * Plen is set in arg. Per spec, plen for read CCMD
	 * represents the len of read data which is assigned in payload
	 * of following RES (p136).
	 */
	sd_uhs2_cmd_assemble(&cmd, &uhs2_cmd, header, arg, NULL, 0, NULL, 0);

	err = mmc_wait_for_cmd(host, &cmd, 0);
	if (err) {
		pr_err("%s: %s: UHS2 CMD send fail, err= 0x%x!\n",
		       mmc_hostname(host), __func__, err);
		return err;
	}

	cap = cmd.resp[0];
	card->uhs2_config.n_lanes =
				(cap >> UHS2_DEV_CONFIG_N_LANES_POS) &
				UHS2_DEV_CONFIG_N_LANES_MASK;
	card->uhs2_config.dadr_len =
				(cap >> UHS2_DEV_CONFIG_DADR_POS) &
				UHS2_DEV_CONFIG_DADR_MASK;
	card->uhs2_config.app_type =
				(cap >> UHS2_DEV_CONFIG_APP_POS) &
				UHS2_DEV_CONFIG_APP_MASK;

	arg = ((UHS2_DEV_CONFIG_PHY_CAPS & 0xFF) << 8) |
	       UHS2_NATIVE_CMD_READ |
	       UHS2_NATIVE_CMD_PLEN_8B |
	      (UHS2_DEV_CONFIG_PHY_CAPS >> 8);

	sd_uhs2_cmd_assemble(&cmd, &uhs2_cmd, header, arg, NULL, 0, NULL, 0);

	err = mmc_wait_for_cmd(host, &cmd, 0);
	if (err) {
		pr_err("%s: %s: UHS2 CMD send fail, err= 0x%x!\n",
		       mmc_hostname(host), __func__, err);
		return -EIO;
	}

	cap = cmd.resp[0];
	card->uhs2_config.phy_minor_rev =
				cap & UHS2_DEV_CONFIG_PHY_MINOR_MASK;
	card->uhs2_config.phy_major_rev =
				(cap >> UHS2_DEV_CONFIG_PHY_MAJOR_POS) &
				 UHS2_DEV_CONFIG_PHY_MAJOR_MASK;
	card->uhs2_config.can_hibernate =
				(cap >> UHS2_DEV_CONFIG_CAN_HIBER_POS) &
				 UHS2_DEV_CONFIG_CAN_HIBER_MASK;

	cap = cmd.resp[1];
	card->uhs2_config.n_lss_sync =
				cap & UHS2_DEV_CONFIG_N_LSS_SYN_MASK;
	card->uhs2_config.n_lss_dir =
				(cap >> UHS2_DEV_CONFIG_N_LSS_DIR_POS) &
				UHS2_DEV_CONFIG_N_LSS_DIR_MASK;
	if (card->uhs2_config.n_lss_sync == 0)
		card->uhs2_config.n_lss_sync = 16 << 2;
	else
		card->uhs2_config.n_lss_sync <<= 2;

	if (card->uhs2_config.n_lss_dir == 0)
		card->uhs2_config.n_lss_dir = 16 << 3;
	else
		card->uhs2_config.n_lss_dir <<= 3;

	arg = ((UHS2_DEV_CONFIG_LINK_TRAN_CAPS & 0xFF) << 8) |
		UHS2_NATIVE_CMD_READ |
		UHS2_NATIVE_CMD_PLEN_8B |
		(UHS2_DEV_CONFIG_LINK_TRAN_CAPS >> 8);

	sd_uhs2_cmd_assemble(&cmd, &uhs2_cmd, header, arg, NULL, 0, NULL, 0);

	err = mmc_wait_for_cmd(host, &cmd, 0);
	if (err) {
		pr_err("%s: %s: UHS2 CMD send fail, err= 0x%x!\n",
		       mmc_hostname(host), __func__, err);
		return -EIO;
	}

	cap = cmd.resp[0];
	card->uhs2_config.link_minor_rev =
				cap & UHS2_DEV_CONFIG_LT_MINOR_MASK;
	card->uhs2_config.link_major_rev =
				(cap >> UHS2_DEV_CONFIG_LT_MAJOR_POS) &
				UHS2_DEV_CONFIG_LT_MAJOR_MASK;
	card->uhs2_config.n_fcu =
				(cap >> UHS2_DEV_CONFIG_N_FCU_POS) &
				UHS2_DEV_CONFIG_N_FCU_MASK;
	card->uhs2_config.dev_type =
				(cap >>UHS2_DEV_CONFIG_DEV_TYPE_POS) &
				UHS2_DEV_CONFIG_DEV_TYPE_MASK;
	card->uhs2_config.maxblk_len =
				(cap >>UHS2_DEV_CONFIG_MAX_BLK_LEN_POS) &
				UHS2_DEV_CONFIG_MAX_BLK_LEN_MASK;

	cap = cmd.resp[1];
	card->uhs2_config.n_data_gap =
				cap & UHS2_DEV_CONFIG_N_DATA_GAP_MASK;
	if (card->uhs2_config.n_fcu == 0)
		card->uhs2_config.n_fcu = 256;

	return 0;
}

/*
 * Based on the card's and host's UHS-II capabilities, let's update the
 * configuration of the card and the host. This may also include to move to a
 * greater speed range/mode. Depending on the updated configuration, we may need
 * to do a soft reset of the card via sending it a GO_DORMANT_STATE command.
 *
 * In the final step, let's check if the card signals "config completion", which
 * indicates that the card has moved from config state into active state.
 */
static int sd_uhs2_config_write(struct mmc_host *host, struct mmc_card *card)
{
	struct mmc_command cmd = {0};
	struct uhs2_command uhs2_cmd = {};
	u16 header = 0, arg = 0;
	u32 payload[2];
	u8 nMinDataGap;
	u8 plen;
	u8 try;
	int err;
	u8 resp[5] = {0};
	u8 resp_len = 5;

	header = UHS2_NATIVE_PACKET |
		 UHS2_PACKET_TYPE_CCMD | card->uhs2_config.node_id;
	arg = ((UHS2_DEV_CONFIG_GEN_SET & 0xFF) << 8) |
	       UHS2_NATIVE_CMD_WRITE |
	       UHS2_NATIVE_CMD_PLEN_8B |
	       (UHS2_DEV_CONFIG_GEN_SET >> 8);

	if (card->uhs2_config.n_lanes == UHS2_DEV_CONFIG_2L_HD_FD &&
	    host->uhs2_caps.n_lanes == UHS2_DEV_CONFIG_2L_HD_FD) {
		/* Support HD */
		host->uhs2_caps.flags |= MMC_UHS2_2L_HD;
		nMinDataGap = 1;
	} else {
		/* Only support 2L-FD so far */
		host->uhs2_caps.flags &= ~MMC_UHS2_2L_HD;
		nMinDataGap = 3;
	}

	/*
	 * Most UHS-II cards only support FD and 2L-HD mode. Other lane numbers
	 * defined in UHS-II addendem Ver1.01 are optional.
	 */
	host->uhs2_caps.n_lanes_set = UHS2_DEV_CONFIG_GEN_SET_2L_FD_HD;
	card->uhs2_config.n_lanes_set = UHS2_DEV_CONFIG_GEN_SET_2L_FD_HD;

	plen = 2;
	payload[0] = card->uhs2_config.n_lanes_set <<
		     UHS2_DEV_CONFIG_N_LANES_POS;
	payload[1] = 0;
	payload[0] = cpu_to_be32(payload[0]);
	payload[1] = cpu_to_be32(payload[1]);

	/*
	 * There is no payload because per spec, there should be
	 * no payload field for read CCMD.
	 * Plen is set in arg. Per spec, plen for read CCMD
	 * represents the len of read data which is assigned in payload
	 * of following RES (p136).
	 */
	sd_uhs2_cmd_assemble(&cmd, &uhs2_cmd, header, arg, payload, plen,
			  NULL, 0);

	err = mmc_wait_for_cmd(host, &cmd, 0);
	if (err) {
		pr_err("%s: %s: UHS2 CMD send fail, err= 0x%x!\n",
		       mmc_hostname(host), __func__, err);
		return -EIO;
	}

	arg = ((UHS2_DEV_CONFIG_PHY_SET & 0xFF) << 8) |
	       UHS2_NATIVE_CMD_WRITE |
	       UHS2_NATIVE_CMD_PLEN_8B |
	       (UHS2_DEV_CONFIG_PHY_SET >> 8);

	for (try = 0; try < 2; try++) {
		plen = 2;

		if (host->uhs2_caps.speed_range ==
			UHS2_DEV_CONFIG_PHY_SET_SPEED_B) {
			host->uhs2_caps.flags |= MMC_UHS2_SPEED_B;
			card->uhs2_config.speed_range_set =
					UHS2_DEV_CONFIG_PHY_SET_SPEED_B;
		} else {
			card->uhs2_config.speed_range_set =
					UHS2_DEV_CONFIG_PHY_SET_SPEED_A;
			host->uhs2_caps.flags &= ~MMC_UHS2_SPEED_B;
		}

		payload[0] = card->uhs2_config.speed_range_set <<
					UHS2_DEV_CONFIG_PHY_SET_SPEED_POS;

		card->uhs2_config.n_lss_sync_set =
			(min(card->uhs2_config.n_lss_sync,
			     host->uhs2_caps.n_lss_sync) >> 2) &
			UHS2_DEV_CONFIG_N_LSS_SYN_MASK;
		host->uhs2_caps.n_lss_sync_set =
			card->uhs2_config.n_lss_sync_set;

		if (try == 0) {
			host->uhs2_caps.n_lss_dir_set =
				(card->uhs2_config.n_lss_dir >> 3) &
				UHS2_DEV_CONFIG_N_LSS_DIR_MASK;
			card->uhs2_config.n_lss_dir_set =
				((host->uhs2_caps.n_lss_dir >> 3) + 1) &
				UHS2_DEV_CONFIG_N_LSS_DIR_MASK;
		} else {
			card->uhs2_config.n_lss_dir_set =
				(max(card->uhs2_config.n_lss_dir,
				     host->uhs2_caps.n_lss_dir) >> 3) &
				UHS2_DEV_CONFIG_N_LSS_DIR_MASK;
			host->uhs2_caps.n_lss_dir_set =
				card->uhs2_config.n_lss_dir_set;
		}

		payload[1] = (card->uhs2_config.n_lss_dir_set <<
					UHS2_DEV_CONFIG_N_LSS_DIR_POS) |
			     card->uhs2_config.n_lss_sync_set;
		payload[0] = cpu_to_be32(payload[0]);
		payload[1] = cpu_to_be32(payload[1]);

		resp_len = 4;
		memset(resp, 0, sizeof(resp));

		sd_uhs2_cmd_assemble(&cmd, &uhs2_cmd, header, arg,
				  payload, plen, resp, resp_len);

		err = mmc_wait_for_cmd(host, &cmd, 0);
		if (err) {
			pr_err("%s: %s: UHS2 CMD send fail, err= 0x%x!\n",
			       mmc_hostname(host), __func__, err);
			return -EIO;
		}

		if (!(resp[2] & 0x80))
			break;
	}

	arg = ((UHS2_DEV_CONFIG_LINK_TRAN_SET & 0xFF) << 8) |
		UHS2_NATIVE_CMD_WRITE |
		UHS2_NATIVE_CMD_PLEN_8B |
		(UHS2_DEV_CONFIG_LINK_TRAN_SET >> 8);

	plen = 2;

	if (card->uhs2_config.app_type == UHS2_DEV_CONFIG_APP_SD_MEM)
		card->uhs2_config.maxblk_len_set =
			UHS2_DEV_CONFIG_LT_SET_MAX_BLK_LEN;
	else
		card->uhs2_config.maxblk_len_set =
			min(card->uhs2_config.maxblk_len,
			    host->uhs2_caps.maxblk_len);
	host->uhs2_caps.maxblk_len_set =
			card->uhs2_config.maxblk_len_set;

	card->uhs2_config.n_fcu_set =
			min(card->uhs2_config.n_fcu,
			    host->uhs2_caps.n_fcu);
	host->uhs2_caps.n_fcu_set = card->uhs2_config.n_fcu_set;

	card->uhs2_config.n_data_gap_set =
			max(nMinDataGap, card->uhs2_config.n_data_gap);
	host->uhs2_caps.n_data_gap_set =
			card->uhs2_config.n_data_gap_set;

	host->uhs2_caps.max_retry_set = 3;
	card->uhs2_config.max_retry_set = host->uhs2_caps.max_retry_set;

	payload[0] = (card->uhs2_config.maxblk_len_set <<
					UHS2_DEV_CONFIG_MAX_BLK_LEN_POS) |
		     (card->uhs2_config.max_retry_set <<
					UHS2_DEV_CONFIG_LT_SET_MAX_RETRY_POS) |
		     (card->uhs2_config.n_fcu_set <<
					UHS2_DEV_CONFIG_N_FCU_POS);
	payload[1] = card->uhs2_config.n_data_gap_set;
	payload[0] = cpu_to_be32(payload[0]);
	payload[1] = cpu_to_be32(payload[1]);

	sd_uhs2_cmd_assemble(&cmd, &uhs2_cmd, header, arg, payload, plen,
			  NULL, 0);

	err = mmc_wait_for_cmd(host, &cmd, 0);
	if (err) {
		pr_err("%s: %s: UHS2 CMD send fail, err= 0x%x!\n",
			mmc_hostname(host), __func__, err);
		return -EIO;
	}

	arg = ((UHS2_DEV_CONFIG_GEN_SET & 0xFF) << 8) |
	       UHS2_NATIVE_CMD_WRITE |
	       UHS2_NATIVE_CMD_PLEN_8B |
	       (UHS2_DEV_CONFIG_GEN_SET >> 8);

	plen = 2;
	payload[0] = 0;
	payload[1] = UHS2_DEV_CONFIG_GEN_SET_CFG_COMPLETE;
	payload[0] = cpu_to_be32(payload[0]);
	payload[1] = cpu_to_be32(payload[1]);

	resp_len = 5;
	memset(resp, 0, sizeof(resp));
	sd_uhs2_cmd_assemble(&cmd, &uhs2_cmd, header, arg, payload, plen,
			  resp, resp_len);

	err = mmc_wait_for_cmd(host, &cmd, 0);
	if (err) {
		pr_err("%s: %s: UHS2 CMD send fail, err= 0x%x!\n",
		       mmc_hostname(host), __func__, err);
		return -EIO;
	}

	/* Set host Config Setting registers */
	if (!host->ops->uhs2_host_operation(host, UHS2_SET_CONFIG)) {
		pr_err("%s: %s: UHS2 SET_CONFIG fail!\n",
			mmc_hostname(host), __func__);
		return -EIO;
	}

	return 0;
}

static int sd_uhs2_go_dormant(struct mmc_host *host, bool hibernate, u32 node_id)
{
	struct mmc_command cmd = {0};
	struct uhs2_command uhs2_cmd = {};
	u16 header = 0, arg = 0;
	u32 payload[1];
	u8 plen = 1;
	int err;

	/* Disable Normal INT */
	if (!host->ops->uhs2_host_operation(host, UHS2_DISABLE_INT)) {
		pr_err("%s: %s: UHS2 DISABLE_INT fail!\n",
		       mmc_hostname(host), __func__);
		return -EIO;
	}

	header = UHS2_NATIVE_PACKET | UHS2_PACKET_TYPE_CCMD | node_id;

	arg = ((UHS2_DEV_CMD_GO_DORMANT_STATE & 0xFF) << 8) |
		UHS2_NATIVE_CMD_WRITE |
		UHS2_NATIVE_CMD_PLEN_4B |
		(UHS2_DEV_CMD_GO_DORMANT_STATE >> 8);

	if (hibernate)
		payload[0] = UHS2_DEV_CMD_DORMANT_HIBER;

	sd_uhs2_cmd_assemble(&cmd, &uhs2_cmd, header, arg, payload, plen,
			  NULL, 0);

	err = mmc_wait_for_cmd(host, &cmd, 0);
	if (err) {
		pr_err("%s: %s: UHS2 CMD send fail, err= 0x%x!\n",
		       mmc_hostname(host), __func__, err);
		return -EIO;
	}

	/* Check Dormant State in Present */
	if (!host->ops->uhs2_host_operation(host, UHS2_CHECK_DORMANT)) {
		pr_err("%s: %s: UHS2 GO_DORMANT_STATE fail!\n",
		       mmc_hostname(host), __func__);
		return -EIO;
	}

	host->ops->uhs2_host_operation(host, UHS2_DISABLE_CLK);

	return 0;
}

static int sd_uhs2_change_speed(struct mmc_host *host, u32 node_id)
{
	struct mmc_command cmd = {0};
	struct uhs2_command uhs2_cmd = {};
	u16 header = 0, arg = 0;
	int err;
	int timeout = 100;

	/* Change Speed Range at controller side. */
	if (!host->ops->uhs2_host_operation(host, UHS2_SET_SPEED_B)) {
		pr_err("%s: %s: UHS2 SET_SPEED fail!\n",
		       mmc_hostname(host), __func__);
		return -EIO;
	}

	err = sd_uhs2_go_dormant(host, false, node_id);
	if (err) {
		pr_err("%s: %s: UHS2 GO_DORMANT_STATE fail, err= 0x%x!\n",
		       mmc_hostname(host), __func__, err);
		return -EIO;
	}

	/* restore sd clock */
	mmc_delay(5);
	host->ops->uhs2_host_operation(host, UHS2_ENABLE_CLK);

	/* Enable Normal INT */
	if (!host->ops->uhs2_host_operation(host, UHS2_ENABLE_INT)) {
		pr_err("%s: %s: UHS2 ENABLE_INT fail!\n",
		       mmc_hostname(host), __func__);
		return -EIO;
	}
	
	/*
	 * According to UHS-II Addendum Version 1.01, chapter 6.2.3, wait card
	 * switch to Active State
	 */
	header = UHS2_NATIVE_PACKET | UHS2_PACKET_TYPE_CCMD | node_id;
	arg = ((UHS2_DEV_CONFIG_GEN_SET & 0xFF) << 8) |
		UHS2_NATIVE_CMD_READ |
		UHS2_NATIVE_CMD_PLEN_8B |
		(UHS2_DEV_CONFIG_GEN_SET >> 8);
	do {
		sd_uhs2_cmd_assemble(&cmd, &uhs2_cmd,
				  header, arg,
				  NULL, 0,
				  NULL, 0);
		err = mmc_wait_for_cmd(host, &cmd, 0);
		if (err) {
			pr_err("%s: %s: UHS2 CMD send fail, err= 0x%x!\n",
			       mmc_hostname(host), __func__, err);
			return -EIO;
		}

		if (cmd.resp[1] & UHS2_DEV_CONFIG_GEN_SET_CFG_COMPLETE)
			break;

		timeout--;
		if (timeout == 0) {
			pr_err("%s: %s: Not switch to Active in 100 ms\n",
			       mmc_hostname(host->mmc), __func__);
			return -EIO;
		}

		mmc_delay(1);
	} while (1);

	return 0;
}

/*
 * Initialize the UHS-II card through the SD-TRAN transport layer. This enables
 * commands/requests to be backwards compatible through the legacy SD protocol.
 * UHS-II cards has a specific power limit specified for VDD1/VDD2, that should
 * be set through a legacy CMD6. Note that, the power limit that becomes set,
 * survives a soft reset through the GO_DORMANT_STATE command.
 */
static int sd_uhs2_legacy_init(struct mmc_host *host, struct mmc_card *card)
{
	int err;
	u32 cid[4];
	u32 ocr;
	u32 rocr = 0;
	int ro;

	WARN_ON(!host->claimed);

	/* Send CMD0 to reset SD card */
	mmc_go_idle(host);

	/* Send CMD8 to communicate SD interface operation condition */
	err = mmc_send_if_cond(host, host->ocr_avail);
	if (err) {
		pr_err("%s: %s: SEND_IF_COND fail!\n",
		       mmc_hostname(host), __func__);
		return err;
	}

	/*
	 * Probe SD card working voltage.
	 */
	err = mmc_send_app_op_cond(host, 0, &ocr);
	if (err) {
		pr_err("%s: %s: SD_SEND_OP_COND fail!\n",
		       mmc_hostname(host), __func__);
		return err;
	}
	card->ocr = ocr;

	/*
	 * Some SD cards claims an out of spec VDD voltage range. Let's treat
	 * these bits as being in-valid and especially also bit7.
	 */
	ocr &= ~0x7FFF;
	rocr = mmc_select_voltage(host, ocr);

	/*
	 * Some cards have zero value of rocr in UHS-II mode. Assign host's
	 * ocr value to rocr.
	 */
	if (!rocr) {
		if (host->ocr_avail) {
			rocr = host->ocr_avail;
		} else {
			pr_err("%s: %s: there is no valid OCR.\n",
			       mmc_hostname(host), __func__);
			return -EINVAL;
		}
	}

	/* Wait SD power on ready */
	ocr = rocr;
	err = mmc_send_app_op_cond(host, ocr, &rocr);
	if (err) {
		pr_err("%s: %s: SD_SEND_OP_COND fail!\n", mmc_hostname(host),
		       __func__);
		return err;
	}

	err = mmc_send_cid(host, cid);
	if (err) {
		pr_err("%s: %s: SD_SEND_CID fail!\n", mmc_hostname(host),
		       __func__);
		return err;
	}
	memcpy(card->raw_cid, cid, sizeof(card->raw_cid));

	/*
	 * Call the optional HC's init_card function to handle quirks.
	 */
	if (host->ops->init_card)
		host->ops->init_card(host, card);

	/*
	 * For native busses:  get card RCA and quit open drain mode.
	 */
	err = mmc_send_relative_addr(host, &card->rca);
	if (err) {
		pr_err("%s: %s: SD_SEND_RCA fail!\n", mmc_hostname(host),
		       __func__);
		return err;
	}

	err = mmc_sd_get_csd(card);
	if (err) {
		pr_err("%s: %s: SD_SEND_CSD fail!\n", mmc_hostname(host),
		       __func__);
		return err;
	}

	/*
	 * Select card, as all following commands rely on that.
	 */
	err = mmc_select_card(card);
	if (err) {
		pr_err("%s: %s: SD_SEL_DSEL fail!\n", mmc_hostname(host),
		       __func__);
		return err;
	}

	/*
	 * Check if read-only switch is active.
	 */
	ro = mmc_sd_get_ro(host);
	if (ro < 0) {
		pr_warn("%s: host does not support reading read-only switch,
			assuming write-enable\n", mmc_hostname(host));
	} else if (ro > 0) {
		mmc_card_set_readonly(card);
	}

	return 0;
}

static void sd_uhs2_remove(struct mmc_host *host)
{
	mmc_remove_card(host->card);
	host->card = NULL;
}

/*
 * Allocate the data structure for the mmc_card and run the UHS-II specific
 * initialization sequence.
 */
static int sd_uhs2_init_card(struct mmc_host *host)
{
	struct mmc_card *card;
	u32 node_id;
	int err;

	err = sd_uhs2_dev_init(host);
	if (err) {
		pr_err("%s: UHS2 DEVICE_INIT fail!\n", mmc_hostname(host));
		return err;
	}

	err = sd_uhs2_enum(host, &node_id);
	if (err) {
		pr_err("%s: UHS2 ENUMERATE fail!\n", mmc_hostname(host));
		return err;
	}

	card = mmc_alloc_card(host, &sd_type);
	if (IS_ERR(card))
		return PTR_ERR(card);
	host->card = card;

	card->uhs2_config.node_id = node_id;
	card->type = MMC_TYPE_SD;

	err = sd_uhs2_config_read(host, card);
	if (err)
		goto err;

	/* Change to Speed Range B if it is supported */
	if (host->uhs2_caps.flags & MMC_UHS2_SPEED_B) {
		err = sd_uhs2_change_speed(host, node_id);
		if (err) {
			pr_err("%s: %s: UHS2 sd_uhs2_change_speed() fail!\n",
				mmc_hostname(host), __func__);
			return err;
		}
	}

	err = sd_uhs2_config_write(host, card);
	if (err)
		goto err;

	err = sd_uhs2_legacy_init(host, card);
	if (err)
		goto err;

	return 0;

err:
	sd_uhs2_remove(host);
	return err;
}

static int sd_uhs2_alive(struct mmc_host *host)
{
	return mmc_send_status(host->card, NULL);
}

static void sd_uhs2_detect(struct mmc_host *host)
{
	int err;

	mmc_get_card(host->card, NULL);
	err = _mmc_detect_card_removed(host);
	mmc_put_card(host->card, NULL);

	if (err) {
		sd_uhs2_remove(host);

		mmc_claim_host(host);
		mmc_detach_bus(host);
		sd_uhs2_power_off(host);
		mmc_release_host(host);
	}
}

static int sd_uhs2_suspend(struct mmc_host *host)
{
	return 0;
}

static int sd_uhs2_resume(struct mmc_host *host)
{
	return 0;
}

static int sd_uhs2_runtime_suspend(struct mmc_host *host)
{
	return 0;
}

static int sd_uhs2_runtime_resume(struct mmc_host *host)
{
	return 0;
}

static int sd_uhs2_shutdown(struct mmc_host *host)
{
	return 0;
}

static int sd_uhs2_hw_reset(struct mmc_host *host)
{
	return 0;
}

/*
 * sd_uhs2_prepare_cmd - prepare for SD command packet
 * @host:	MMC host
 * @mrq:	MMC request
 *
 * Initialize and fill in a header and a payload of SD command packet.
 * The caller should allocate uhs2_command in host->cmd->uhs2_cmd in
 * advance.
 *
 * Return:	0 on success, non-zero error on failure
 */
int sd_uhs2_prepare_cmd(struct mmc_host *host, struct mmc_request *mrq)
{
	struct mmc_command *cmd;
	struct uhs2_command *uhs2_cmd;
	u16 header = 0, arg = 0;
	u32 *payload;
	u8 plen = 0;

	cmd = mrq->cmd;
	header = host->card->uhs2_config.node_id;
	if ((cmd->flags & MMC_CMD_MASK) == MMC_CMD_ADTC)
		header |= UHS2_PACKET_TYPE_DCMD;
	else
		header |= UHS2_PACKET_TYPE_CCMD;

	arg = cmd->opcode << UHS2_SD_CMD_INDEX_POS;
	if (host->uhs2_caps.flags & MMC_UHS2_APP_CMD) {
		arg |= UHS2_SD_CMD_APP;
		host->uhs2_caps.flags &= ~MMC_UHS2_APP_CMD;
	}

	uhs2_cmd = cmd->uhs2_cmd;
	payload = uhs2_cmd->payload;
	plen = 2; /* at the maximum */

	if ((cmd->flags & MMC_CMD_MASK) == MMC_CMD_ADTC &&
	    !cmd->uhs2_tmode0_flag) {
		if (host->uhs2_caps.flags & MMC_UHS2_2L_HD)
			arg |= UHS2_DCMD_2L_HD_MODE;

		arg |= UHS2_DCMD_LM_TLEN_EXIST;

		if (cmd->data->blocks == 1 &&
		    cmd->data->blksz != 512 &&
		    cmd->opcode != MMC_READ_SINGLE_BLOCK &&
		    cmd->opcode != MMC_WRITE_BLOCK) {
			arg |= UHS2_DCMD_TLUM_BYTE_MODE;
			payload[1] = cpu_to_be32(cmd->data->blksz);
		} else {
			payload[1] = cpu_to_be32(cmd->data->blocks);
		}

		if (cmd->opcode == SD_IO_RW_EXTENDED) {
			arg &= ~(UHS2_DCMD_LM_TLEN_EXIST |
				UHS2_DCMD_TLUM_BYTE_MODE |
				UHS2_NATIVE_DCMD_DAM_IO);
			payload[1] = 0;
			plen = 1;
		}
	} else {
		plen = 1;
	}

	payload[0] = cpu_to_be32(cmd->arg);

	sd_uhs2_cmd_assemble(cmd, uhs2_cmd, header, arg, payload, plen, NULL, 0);

	return 0;
}
EXPORT_SYMBOL_GPL(sd_uhs2_prepare_cmd);

static const struct mmc_bus_ops sd_uhs2_ops = {
	.remove = sd_uhs2_remove,
	.alive = sd_uhs2_alive,
	.detect = sd_uhs2_detect,
	.suspend = sd_uhs2_suspend,
	.resume = sd_uhs2_resume,
	.runtime_suspend = sd_uhs2_runtime_suspend,
	.runtime_resume = sd_uhs2_runtime_resume,
	.shutdown = sd_uhs2_shutdown,
	.hw_reset = sd_uhs2_hw_reset,
};

static int sd_uhs2_attach(struct mmc_host *host)
{
	int err;

	err = sd_uhs2_power_up(host);
	if (err)
		goto err;

	err = sd_uhs2_phy_init(host);
	if (err)
		goto err;

	err = sd_uhs2_init_card(host);
	if (err)
		goto err;

	mmc_attach_bus(host, &sd_uhs2_ops);

	mmc_release_host(host);

	err = mmc_add_card(host->card);
	if (err)
		goto remove_card;

	mmc_claim_host(host);

	host->ops->uhs2_host_operation(host, UHS2_POST_ATTACH_SD);

	return 0;

remove_card:
	sd_uhs2_remove(host->card);
	mmc_claim_host(host);

err:
	mmc_detach_bus(host);
	sd_uhs2_power_off(host);
	if (host->uhs2_caps.flags & MMC_UHS2_INITIALIZED)
		host->uhs2_caps.flags &= ~MMC_UHS2_INITIALIZED;
	host->uhs2_caps.flags &= ~MMC_UHS2_SUPPORT;
	return err;
}

/**
 * mmc_attach_sd_uhs2 - select UHS2 interface
 * @host: MMC host
 *
 * Try to select UHS2 interface and initialize the bus for a given
 * frequency, @freq.
 *
 * Return:	0 on success, non-zero error on failure
 */
int mmc_attach_sd_uhs2(struct mmc_host *host)
{
	int i, err = 0;

	if (!(host->caps2 & MMC_CAP2_SD_UHS2))
		return -EOPNOTSUPP;

	/* Turn off the legacy SD interface before trying with UHS-II. */
	mmc_power_off(host);

	host->uhs2_caps.flags |= MMC_UHS2_SUPPORT;

	/*
	 * Start UHS-II initialization at 52MHz and possibly make a retry at
	 * 26MHz according to the spec. It's required that the host driver
	 * validates ios->clock, to set a rate within the correct range.
	 */
	for (i = 0; i < ARRAY_SIZE(sd_uhs2_freqs); i++) {
		host->f_init = sd_uhs2_freqs[i];
		pr_info("%s: %s: trying to init UHS-II card at %u Hz\n",
			 mmc_hostname(host), __func__, host->f_init);

		err = sd_uhs2_attach(host);
		if (!err)
			break;
	}

	return err;
}
