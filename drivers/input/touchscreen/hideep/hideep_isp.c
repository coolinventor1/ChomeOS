/*******************************************************************************
 * Copyright (C) 2014 HiDeep, Inc.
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
 *******************************************************************************/

#include "hideep.h"
#include "hideep_isp.h"

static struct pgm_packet packet_w;
static struct pgm_packet packet_r;

#define PIO_SIG	0x00400000

#define SW_RESET_IN_PGM(CLK)		\
{	\
	hideep_pgm_w_reg(ts, SYSCON_WDT_CNT, CLK);	\
	hideep_pgm_w_reg(ts, SYSCON_WDT_CON, 0x03);	\
	hideep_pgm_w_reg(ts, SYSCON_WDT_CON, 0x01);	\
}
	
#define SET_FLASH_PIO(CE)					hideep_pgm_w_reg(ts, FLASH_CON, 0x01 | ((CE) << 1))
#define SET_PIO_SIG(X, Y)						hideep_pgm_w_reg(ts, FLASH_BASE + PIO_SIG + (X), Y)
#define SET_FLASH_HWCONTROL()	hideep_pgm_w_reg(ts, FLASH_CON, 0x00000000)

#define NVM_DEFAULT_PAGE		0
#define NVM_SFR_WPAGE			1
#define NVM_SFR_RPAGE			2

#define _PROT_MODE  				0x03400000

#define NVM_W_SFR(x, y)	\
{	\
	SET_FLASH_PIO(1); \
	SET_PIO_SIG(x, y);	\
	SET_FLASH_PIO(0);	\
}

#define __UPDATE_FUNC_ENTRY				ts_log_update("+");
#define __UPDATE_FUNC_EXIT					ts_log_update("-");
#define __UPDATE_FUNC_EXIT_WERR	ts_log_update("!-");
#define __HANDLE_EXCEPT						if (ret < 0) goto err;

static void get_dwz_from_binary(unsigned char *pres, struct dwz_info_t *dwz_info)
{
	__UPDATE_FUNC_ENTRY

	memcpy(dwz_info, pres + HIDEEP_DWZ_INFO_OFS, sizeof(struct dwz_info_t));

	__UPDATE_FUNC_EXIT
}

static void hideep_sw_reset(struct hideep_t *ts, unsigned int food)
{
	__UPDATE_FUNC_ENTRY

	SW_RESET_IN_PGM(food);

	__UPDATE_FUNC_EXIT
}

static int hideep_enter_pgm(struct hideep_t *ts)
{
	int ret = 0;
	int retry_count = 10;
	int retry = 0;
	unsigned int status;		
	unsigned int pattern = 0xDF9DAF39;

	__UPDATE_FUNC_ENTRY

	while (retry < retry_count) {
		i2c_master_send(ts->client, (unsigned char*)&pattern, 4);
		mdelay(1);

		/* flush invalid Tx load register */
		hideep_pgm_w_reg(ts, ESI_TX_INVALID, 0x01);

		hideep_pgm_r_reg(ts, SYSCON_PGM_ID, &status);

		if (status == htonl(pattern)) {
			ts_log_update("found magic code");
			break;
		} else {
			retry++;
			ts_log_err("enter_pgm : error(%08x):", status);
		}
	}

	if (retry < retry_count) {	
		hideep_pgm_w_reg(ts, SYSCON_WDT_CON, 0x00);
		hideep_pgm_w_reg(ts, SYSCON_SPC_CON, 0x00);		// remap
		hideep_pgm_w_reg(ts, SYSCON_CLK_ENA, 0xFF);		// Clock Enable for YRAM/DEMOD/ACU/MSP/CM0
		hideep_pgm_w_reg(ts, SYSCON_CLK_CON, 0x01);		// Select MOSC
		hideep_pgm_w_reg(ts, SYSCON_PWR_CON, 0x01);
		hideep_pgm_w_reg(ts, FLASH_TIM, 0x03);
		hideep_pgm_w_reg(ts, FLASH_CACHE_CFG, 0x00);	// cache disable
		hideep_pgm_w_reg(ts, FLASH_CACHE_CFG, 0x02);	// cache flush..

		mdelay(1);
	} else {
		ret = -1;
		__HANDLE_EXCEPT
	}

	__UPDATE_FUNC_EXIT
	return ret;
err:
	__UPDATE_FUNC_EXIT_WERR
	return ret;
}

static int hideep_load_dwz(struct hideep_t *ts)
{
	int ret = 0;
	struct pgm_packet packet_r;

	__UPDATE_FUNC_ENTRY

	ret = hideep_enter_pgm(ts);
	
	__HANDLE_EXCEPT

	mdelay(50);

	ret = hideep_pgm_r_mem(ts, HIDEEP_DWZ_INFO_OFS, &packet_r, sizeof(struct dwz_info_t));

	__HANDLE_EXCEPT
    
	memcpy((unsigned char*)ts->dwz_info, packet_r.payload, sizeof(struct dwz_info_t));
	hideep_sw_reset(ts, 10);

	ts_log_update("firmware release version     : %04x", ts->dwz_info->release_ver);

	mdelay(50);

	__UPDATE_FUNC_EXIT
	return ret;
err:
	__UPDATE_FUNC_EXIT_WERR
	return ret;
}

static int hideep_nvm_unlock(struct hideep_t *ts)
{
	int ret = 0;
	unsigned int unmask_code = 0;

	__UPDATE_FUNC_ENTRY
	ret = hideep_pgm_w_reg(ts, FLASH_CFG, NVM_SFR_RPAGE);
	__HANDLE_EXCEPT

	ret = hideep_pgm_r_reg(ts, 0x0000000C, &unmask_code);
	__HANDLE_EXCEPT

	ret = hideep_pgm_w_reg(ts, FLASH_CFG, NVM_DEFAULT_PAGE);
	__HANDLE_EXCEPT

	 /* make it unprotected code */
	unmask_code &= (~_PROT_MODE);

	/* compare unmask code */
	if (unmask_code != NVM_MASK) {
		ts_log_update("read mask code different 0x%x", unmask_code);
	}

	ret = hideep_pgm_w_reg(ts, FLASH_CFG, NVM_SFR_WPAGE);
	SET_FLASH_PIO(0);
	
	NVM_W_SFR(NVM_MASK_OFS, NVM_MASK);
	SET_FLASH_HWCONTROL();
	ret = hideep_pgm_w_reg(ts, FLASH_CFG, NVM_DEFAULT_PAGE);
	__HANDLE_EXCEPT
	
	__UPDATE_FUNC_EXIT
	return ret;

err:
	__UPDATE_FUNC_EXIT_WERR
	return ret;
}

static int hideep_program_page(struct hideep_t *ts, unsigned int addr, struct pgm_packet *packet_w)
{
	int ret = 0;
	unsigned int pio_cmd = WRONLY;
	unsigned int pio_cmd_page_erase = PERASE;
	unsigned int status;
	int time_out = 0;
	int inf_en = 0;
	unsigned int end_flag = 124;
#ifndef PGM_BURST_WR
    unsigned int i;
#endif
	__UPDATE_FUNC_ENTRY

	hideep_pgm_r_reg(ts, FLASH_STA, &status);
	ret = (status == 0) ? -1:0;
	__HANDLE_EXCEPT

	addr = addr & ~(NVM_PAGE_SIZE - 1);

	if (addr > INF_SECTION) {
		/* added INF flag set in pio_cmd */
		addr -= INF_SECTION;
		pio_cmd |= INF;
		pio_cmd_page_erase |= INF;
		inf_en = 1;
	}

	SET_FLASH_PIO(0);
	SET_FLASH_PIO(1);

	/* first erase */
	SET_PIO_SIG(pio_cmd_page_erase  + addr, 0xFFFFFFFF);

	SET_FLASH_PIO(0);
	time_out = 0;
	while(1) {
		mdelay(1);
		hideep_pgm_r_reg(ts, FLASH_STA, &status);
		if( (status) != 0)
			break;
		if(time_out++ > 100)
			break;
	}
	SET_FLASH_PIO(1);
	/* first erase end*/

	SET_PIO_SIG(pio_cmd + addr, htonl(packet_w->payload[0]));
	
#ifdef PGM_BURST_WR
	hideep_pgm_w_mem(ts, (FLASH_BASE + 0x400000) + pio_cmd, packet_w, NVM_PAGE_SIZE);
#else
	for (i = 0; i < NVM_PAGE_SIZE / 4; i++) {
		SET_PIO_SIG(pio_cmd + (i<<2), packet_w->payload[i]);
	}
#endif
	if (inf_en == 0) {
		SET_PIO_SIG(end_flag, htonl(packet_w->payload[31]));
	} else {
		SET_PIO_SIG(end_flag | INF, htonl(packet_w->payload[31]));
	}

	SET_FLASH_PIO(0);

	mdelay(1);
	
	while (1) {
		hideep_pgm_r_reg(ts, FLASH_STA, &status);
		if ((status) != 0)
			break;
	}
	/* write routine end */

	SET_FLASH_HWCONTROL();

	__UPDATE_FUNC_EXIT
    return ret;
err:
	__UPDATE_FUNC_EXIT_WERR
	return ret;
}

static int hideep_program_nvm(struct hideep_t *ts, const unsigned char *ucode, int len, int offset, unsigned char *old_fw)
{
	int i;
	int ret = 0;
	int len_r;
	int len_w;
	int addr = 0;
	unsigned int pages;

	__UPDATE_FUNC_ENTRY

	ret = hideep_enter_pgm(ts);

	__HANDLE_EXCEPT

	hideep_nvm_unlock(ts);
    
	pages = (len + NVM_PAGE_SIZE - 1) / NVM_PAGE_SIZE;
	addr = offset;
	len_r = len;
	len_w = len_r;

	ts_log_update("pages : %d", pages);
	for (i = 0; i < pages; i++) {
		if (len_r >= NVM_PAGE_SIZE)
			len_w = NVM_PAGE_SIZE;

		/* compare */
		if (old_fw != NULL)
			ret = memcmp(&ucode[addr], &old_fw[addr], len_w) ;

		if (ret != 0 || old_fw == NULL) {
			/* write page */
			memcpy(packet_w.payload, &(ucode[addr]), len_w);

		    ret = hideep_program_page(ts, addr, &packet_w);
		    mdelay(1);
			if (ret < 0) {
				ts_log_err("hideep_program_nvm : error(%08x):", addr);
			}
		}

		addr += NVM_PAGE_SIZE;
		len_r -= NVM_PAGE_SIZE;
		len_w = len_r;
	}

	__UPDATE_FUNC_EXIT
    return ret;
err:
	__UPDATE_FUNC_EXIT_WERR
	return ret;
}

static int hideep_verify_nvm(struct hideep_t *ts, const unsigned char *ucode, int len, int offset)
{
	int i, j;
	int ret = 0;
	unsigned char page_chk = 0;
	unsigned int addr = offset;
	unsigned int pages = (len + NVM_PAGE_SIZE - 1) / NVM_PAGE_SIZE;
	int len_r = len;
	int len_v = len_r;

	__UPDATE_FUNC_ENTRY

	for(i = 0; i < pages; i++) {
		if(len_r >= NVM_PAGE_SIZE)
			len_v = NVM_PAGE_SIZE;

#ifdef PGM_BURST_WR
		hideep_pgm_r_mem(ts, 0x00000000 + addr, &packet_r, NVM_PAGE_SIZE);
#else
		for (j = 0; j < (NVM_PAGE_SIZE >> 2); j++) {
			hideep_pgm_r_reg(ts, addr + (j << 2), &(packet_r.payload[j]));
		}
#endif
		page_chk = memcmp(&(ucode[addr]), packet_r.payload, len_v);
		
		if (page_chk != 0) {
			u8 *read = (u8*)packet_r.payload;

			for(j = 0; j < NVM_PAGE_SIZE; j++)
				ts_log_err("%02x : %02x", ucode[addr+j], read[j]);

			ts_log_err("verify : error(addr : %d)", addr);

			ret = -1;
		}
		
		addr += NVM_PAGE_SIZE;
		len_r -= NVM_PAGE_SIZE;
		len_v = len_r;
	}

	__UPDATE_FUNC_EXIT
    return ret;
}

static void hideep_read_nvm(struct hideep_t *ts, unsigned char *data, int len, int offset)
{
	int ret = 0;
	int pages, i;
	int len_r, len_v;
	int addr = offset;
#ifndef PGM_BURST_WR
	int j;
#endif

	__UPDATE_FUNC_ENTRY

	pages = (len + NVM_PAGE_SIZE - 1) / NVM_PAGE_SIZE;
	len_r = len;
	len_v = len_r;

	ts->hideep_api->reset_ic(ts);

	ret = hideep_enter_pgm(ts);

	__HANDLE_EXCEPT

	hideep_nvm_unlock(ts);

	for (i = 0; i < pages; i++) {
		if (len_r >= NVM_PAGE_SIZE)
			len_v = NVM_PAGE_SIZE;

#ifdef PGM_BURST_WR
		hideep_pgm_r_mem(ts, 0x00000000 + addr, &packet_r, NVM_PAGE_SIZE);
#else
		for (j = 0; j < NVM_PAGE_SIZE / 4; j++) {
			hideep_pgm_r_reg(ts, addr + (j << 2), &(packet_r.payload[j]));
		}
#endif
		memcpy(&(data[i * NVM_PAGE_SIZE]), &packet_r.payload[0], len_v);
		
		addr += NVM_PAGE_SIZE;
		len_r -= NVM_PAGE_SIZE;
		len_v = len_r;
	}

	hideep_sw_reset(ts, 1000);

	__UPDATE_FUNC_EXIT
    return;
err:
	__UPDATE_FUNC_EXIT_WERR
	return;
}

static int hideep_fw_verify_run(struct hideep_t *ts, unsigned char *fw, size_t len, int offset)
{
	int ret = 0;
	int retry = 3;

	__UPDATE_FUNC_ENTRY

	while (retry--) {
		ret = hideep_verify_nvm(ts, fw, len, offset);
		if (ret == 0) {
			ts_log_update("update success");
			break;
		}
		ts_log_err(" download fw failed(%d)", retry);
	}

	ret = (retry == 0) ? -1:0;
	__HANDLE_EXCEPT

	__UPDATE_FUNC_EXIT
    return ret;
err:
	__UPDATE_FUNC_EXIT_WERR
	return ret;
}

static int hideep_wr_firmware(struct hideep_t *ts, unsigned char *code, int len, int offset, bool mode)
{
	int ret = 0;
	int firm_len;
	unsigned char *ic_fw;
	unsigned char *dwz_info;

	__UPDATE_FUNC_ENTRY

	ic_fw = kmalloc(FIRMWARE_SIZE, GFP_KERNEL);
	dwz_info = kmalloc(sizeof(struct dwz_info_t) + 64, GFP_KERNEL);

	ts_log_update("");
	memset(dwz_info, 0x0, sizeof(struct dwz_info_t) + 64);

	firm_len = len;
	ts_log_update("fw len : %d, define size : %d", firm_len, FIRMWARE_SIZE);

	if (firm_len > FIRMWARE_SIZE) {
		firm_len = FIRMWARE_SIZE;
	}

	ts_log_update("enter");
	/* memory dump of target IC */
	hideep_read_nvm(ts, ic_fw, firm_len, offset);
	ts_log_update("");
	/* comparing & programming each page, if the memory of specified page is exactly same, no need to update. */
	ret = hideep_program_nvm(ts, code, firm_len, offset, ic_fw);
	__HANDLE_EXCEPT

#ifdef PGM_VERIFY
	hideep_fw_verify_run(ts, code, firm_len, offset);
	if (ret < 0) {
		if (mode == true) {
			/* clear dwz version, it will be store once again after update success */
			ts->dwz_info->release_ver = 0;
			memcpy(&dwz_info[64], ts->dwz_info, sizeof(struct dwz_info_t));
			ret = hideep_program_nvm(ts, dwz_info, HIDEEP_DWZ_LEN, 0x280, NULL);
		}
		
		__HANDLE_EXCEPT
	}
#endif
	get_dwz_from_binary(code, ts->dwz_info);

	hideep_sw_reset(ts, 1000);

	kfree(ic_fw);
	kfree(dwz_info);
    
	__UPDATE_FUNC_EXIT
    return ret;
err:
	kfree(ic_fw);
	kfree(dwz_info);
	__UPDATE_FUNC_EXIT_WERR
	return ret;
}
#if 0
static int hideep_is_update_necessary(struct dwz_info_t *dwz_info, unsigned char *pres)
{
	int ver_cmp = 0;	
	struct dwz_info_t bin_dwz_info;
	
	__UPDATE_FUNC_ENTRY

	get_dwz_from_binary(pres, &bin_dwz_info);

	ts_log_update("binary release version : %04x", bin_dwz_info.release_ver);

	/* old version check & first firmware update check */
	if (dwz_info->release_ver < bin_dwz_info.release_ver || dwz_info->release_ver == 0xffff)
		ver_cmp = 1;

	ts_log_update("ver_cmp = %d", ver_cmp);
	
	__UPDATE_FUNC_EXIT
	return ver_cmp;
}
#endif

static int hideep_update_all_firmware(struct hideep_t *ts, const char *fn)
{
	int ret = 0;
	const struct firmware *fw_entry;
	unsigned char *fw_buf;
	unsigned int fw_length;

	__UPDATE_FUNC_ENTRY

	ts_log_update("enter");
	/* added get fw name */
	/* test name hideep_ts_0103.bin */
	ret = request_firmware(&fw_entry, fn, &ts->client->dev);
	
	if (ret != 0) {
		ts_log_err("request_firmware : fail(%d)", ret);
		goto err;
	}

	fw_buf = (unsigned char *)fw_entry->data;
	fw_length = (unsigned int)fw_entry->size;
#if 0
	if (!ts->manually_update) {
		ret = hideep_is_update_necessary(ts->dwz_info, fw_buf);
		if (ret == 0) {
			ts_log_update("no need update");
			release_firmware(fw_entry);
			return 0;
		}
	}
#endif

	/* chip specific code for flash fuse */
	mutex_lock(&ts->dev_mutex);

	ret = hideep_wr_firmware(ts, fw_buf, fw_length, 0, true);

	ts->dev_state = state_normal;

	mutex_unlock(&ts->dev_mutex);

	release_firmware(fw_entry);
	
	__HANDLE_EXCEPT

	__UPDATE_FUNC_EXIT
    return ret;
err:
	__UPDATE_FUNC_EXIT_WERR
	return ret;
}

static int hideep_update_part_firmware(struct hideep_t *ts, unsigned char *code, int len, int offset, bool mode)
{
	int ret = 0;
	mutex_lock(&ts->dev_mutex);
	//mutex_lock(&ts->i2c_mutex);

	ret = hideep_wr_firmware(ts, code, len, offset, false);

	ts->dev_state = state_normal;

	//mutex_unlock(&ts->i2c_mutex);
	mutex_unlock(&ts->dev_mutex);

	__HANDLE_EXCEPT

	__UPDATE_FUNC_EXIT
    return ret;
err:
	__UPDATE_FUNC_EXIT_WERR
	return ret;
}

void hideep_isp_init(struct hideep_t *ts) 
{
	ts->hideep_api->update_all = hideep_update_all_firmware;
	ts->hideep_api->update_part = hideep_update_part_firmware;
	ts->hideep_api->get_dwz_info = hideep_load_dwz;
	ts->hideep_api->sp_func = hideep_read_nvm;
}
