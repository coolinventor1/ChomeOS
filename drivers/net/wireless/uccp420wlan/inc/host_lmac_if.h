/*HEADER**********************************************************************
******************************************************************************
***
*** Copyright (c) 2011, 2012, 2013, Imagination Technologies Ltd.
*** All rights reserved
***
*** This program is free software; you can redistribute it and/or
*** modify it under the terms of the GNU General Public License
*** as published by the Free Software Foundation; either version 2
*** of the License, or (at your option) any later version.
***
*** This program is distributed in the hope that it will be useful,
*** but WITHOUT ANY WARRANTY; without even the implied warranty of
*** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
*** GNU General Public License for more details.
***
*** You should have received a copy of the GNU General Public License
*** along with this program; if not, write to the Free Software
*** Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301,
*** USA.
***
*** File Name  : host_lmac_if.h
***
*** File Description:
*** This file describes HOST/LMAC logical interface
***
******************************************************************************
*END**************************************************************************/

#ifndef _UCCP420WLAN_HOST_LMAC_IF_H_
#define _UCCP420WLAN_HOST_LMAC_IF_H_

#include "hal.h"

#define WLAN_ADDR_LEN                 6
#define TKIP_MIC_LEN                  8
#define MICHAEL_LEN                   16
#define MAX_KEY_LEN                   16

#define WEP40_KEYLEN                  5
#define WEP104_KEYLEN                 13
#define MAX_WEP_KEY_LEN               13

#define WLAN_20MHZ_OPERATION	      0
#define WLAN_40MHZ_OPERATION	      1
#define WLAN_80MHZ_OPERATION	      2
#define WLAN_SEC_UPPER		      0
#define WLAN_SEC_LOWER		      1

enum UMAC_QUEUE_NUM {
	WLAN_AC_BK = 0,
	WLAN_AC_BE,
	WLAN_AC_VI,
	WLAN_AC_VO,
	WLAN_AC_BCN,
	WLAN_AC_MAX_CNT
};

enum LMAC_ERROR_STATUS
{
   PEER_KEY_DB_FULL = 0,
   VIF_DB_FULL
};

#define MAX_TX_CMDS  32
#define MAX_GRAM_PAYLOAD_LEN 52
struct lmac_hal_data {
	unsigned char hal_data[HAL_PRIV_DATA_SIZE];
} __packed;

struct umac_lmac_msg_hdr {
	struct lmac_hal_data hal_data;
	unsigned int  descriptor_id; /* LSB 2 bytes as pool id, MSB 2 bytes queue num, pool ID of 0xFFFF indicates no payload*/
	unsigned int  payload_length;
	unsigned int  id;
	unsigned int  length;
    unsigned int  more_cmd_data;
} __packed;

/* Commands */
enum UMAC_CMD {
	CMD_RESET,
	CMD_VIF_CTRL,
	CMD_VIF_CFG,
	CMD_GLOBAL_CFG,
	CMD_TX_POWER,
	CMD_MCST_FILTER_CFG,
	CMD_MCST_FILTER_CTRL,
	CMD_RCV_BCN_MODE,
	CMD_TXQ_PARAMS,
	CMD_PS_CFG,
	CMD_PS_ECON_CFG,
	CMD_CHANNEL,
	CMD_PEER_KEY_CFG,
	CMD_IF_KEY_CFG,
	CMD_TX,
	CMD_MIB_STATS,
	CMD_PHY_STATS,
	CMD_BA_SESSION_INFO,
#ifdef DFS_SUPPORT
	CMD_DETECT_RADAR,
	CMD_ENABLE_TX,
	CMD_DISCARD_PKTS,
	CMD_MEASURE,
#endif
	CMD_ADD_STA,
	CMD_LAST
};
/* UMAC commands */

struct umac_cmd_reset {
	struct umac_lmac_msg_hdr hdr;
	/*
	 * 0 - LMAC ENABLE
	 * 1 - LMAC DISABLE
	 */
#define LMAC_ENABLE     0
#define LMAC_DISABLE    1
	unsigned int reset_type;
	unsigned char num_spatial_streams;	
    unsigned char        rf_params[175];	
} __packed;

struct umac_cmd_vif_ctrl {
	struct umac_lmac_msg_hdr hdr;
	/*
	 * if_ctrl -
	 * 0 - add interface address
	 * 1 - remove interface address
	 */
#define IF_ADD   1
#define IF_REM   2
	unsigned int        if_ctrl;

	/*
	 * Interface mode -
	 * 0 - STA in infrastucture mode
	 * 1 - STA in AD-HOC mode
	 * 2 - AP
	 */
#define IF_MODE_STA_BSS  0
#define IF_MODE_STA_IBSS 1
#define IF_MODE_AP       2
#define IF_MODE_INVALID  3
	unsigned int        if_mode;
   /*
    * if_index -
    * index assigned to this interface
    */
	unsigned int        if_index;
   /*
    * mac_addr -
    * interface address to add or delete
    */
    unsigned char       mac_addr[WLAN_ADDR_LEN];
} __packed;

struct umac_cmd_vif_cfg {
	struct umac_lmac_msg_hdr hdr;
   /* Bitmap indicating whether value is changed or not */
  #define BASICRATES_CHANGED (1<<0)
  #define SHORTSLOT_CHANGED (1<<1)
  #define POWERSAVE_CHANGED (1<<2)
  #define UAPSDTYPE_CHANGED (1<<3)
  #define ATIMWINDOW_CHANGED (1<<4)
  #define AID_CHANGED (1<<5)
  #define CAPABILITY_CHANGED (1<<6)
  #define SHORTRETRY_CHANGED (1<<7)
  #define LONGRETRY_CHANGED (1<<8)
  #define BSSID_CHANGED (1<<9)
  #define RCV_BCN_MODE_CHANGED (1<<10)
  #define BCN_INT_CHANGED (1<<11)
  #define DTIM_PERIOD_CHANGED (1<<12)
  #define SMPS_CHANGED (1<<13)

	unsigned int         changed_bitmap;
   /*
    * bitmap of supported basic rates
    */
	unsigned int        basic_rate_set;

   /*
    * slot type -
    * 0 - long slot
    * 1 - short slot
    */
	unsigned int        use_short_slot;

   /*
    * power save mode -
    *
    * bit0 - BK
    * bit1 - BE
    * bit2 - VI
    * bit3 - VO
    * all other bits are reserved
    *
    * 0 - indicates legacy mode powersave, 1 - indicates UAPSD for the
    * corresponding AC.
    *
    * all bits are 0 - legacy mode
    * some bits are 1's and some are 0's - mixed mode
    *  all bits are 1 - APSD
    */
	unsigned int        powersave_mode;

   /*
    * UAPSD type
    * if value is 0, AC is delivery enabled access category. otherwise it is
    * trigger enabled
    *
    * bit0 - BK
    * bit1 - BE
    * bit2 - VI
    * bit3 - VO
    * all other bits are reserved
    */
	unsigned int        uapsd_type;

   /*
    * ATIM window
    */
	unsigned int         atim_window;

	unsigned int         aid;

	unsigned int         capability;

	unsigned int         short_retry;

	unsigned int         long_retry ;

	unsigned int 	     bcn_mode;
	unsigned char        dtim_period;

	unsigned int         beacon_interval;

    /* index of the intended interface */
    unsigned int         if_index;
    unsigned char        vif_addr[WLAN_ADDR_LEN];

	/* bssid of interface */
    unsigned char        bssid[WLAN_ADDR_LEN];

	/*
	 * SMPS Info
	 *
	 * bit0 - 0 - Disabled, 1 - Enabled
	 * bit1 - 0 - Static,   1 - Dynamic
	 * 
	 */
#define SMPS_ENABLED         BIT(0)	
#define SMPS_MODE            BIT(1)     
	unsigned char        smps_info;
} __packed;

struct umac_cmd_global_cfg {
	struct umac_lmac_msg_hdr hdr;
   /*
    * Both the values in mSecs
    */
	unsigned int         rx_msdu_lifetime;
	unsigned int         tx_msdu_lifetime;

	int                  ed_sensitivity;

   /*
    * dynamic_ed_enable -
    * 0 - disable dynamic ed
    * 1 - enable dynamic ed
    */
#define DYN_ED_DISABLE        0
#define DYN_ED_ENABLE         1
	unsigned int         dynamic_ed_enable;


} __packed;

struct umac_cmd_txpower {
	struct umac_lmac_msg_hdr  hdr;
	unsigned int        txpower; /* In dbm */
} __packed;

struct umac_cmd_mcst_filter_cfg {
	struct umac_lmac_msg_hdr hdr;
	/*
	 * mcst_ctrl -
	 * 0 -- ADD multicast address
	 * 1 -- Remove multicast address
	 */
#define MCAST_ADDR_ADD        0
#define MCAST_ADDR_REM        1
	unsigned int        mcst_ctrl;

   /*
    * addr to add or delete..
    */
    unsigned char       addr[WLAN_ADDR_LEN];

} __packed;

struct umac_cmd_mcst_filter_ctrl {
	struct umac_lmac_msg_hdr hdr;

	/*
	 * ctrl -
	 * 0 - disable multicast filtering in LMAC
	 * 1 - enable multicast filtering in LMAC
	 */
#define MCAST_FILTER_DISABLE  0
#define MCAST_FILTER_ENABLE   1
	unsigned int        ctrl;
} __packed;

struct umac_cmd_rcv_bcn_mode {
	struct umac_lmac_msg_hdr hdr;
    /*
     * 0 - all beacons
     * 1 - network only
     * 2 - no beacons
     */
#define RCV_ALL_BCNS          0
#define RCV_ALL_NETWORK_ONLY  1
#define RCV_NO_BCNS           2
	unsigned int        mode;
} __packed;

struct umac_cmd_txq_params {
	struct umac_lmac_msg_hdr  hdr;
	/*
	 * @UMAC_QUEUE_NUM_T will be used to fill this variable
	 */
	unsigned int         queue_num;

    /*
     * AIFSN value
     * user has to compute the AIFS from this value using
     * AIFS = aifs*slot_time+SIFS
     */
	unsigned int         aifsn;
    /*
     * in units of uSec
     */
	unsigned int         txop;
    /*
     * CWmin value in number of slots
     */
	unsigned int         cwmin;
    /*
     * CWmax value in number of slots
     */
	unsigned int         cwmax;
    /*
     * uapsd enable/disable: its a bool
     */

	unsigned int         uapsd;
    /*
     * interface index..
     */
	unsigned int         if_index;

    /*
     * interface address
     */
    unsigned char        vif_addr[WLAN_ADDR_LEN];

} __packed;

struct umac_cmd_ps_cfg {
	struct umac_lmac_msg_hdr hdr;

    /*
     * state -
     * 0 - power save off
     * 1 - power save on
     */
#define PWRSAVE_STATE_AWAKE   1
#define PWRSAVE_STATE_DOZE    0
	unsigned int        powersave_state;

    /*
     * interface index..
     */
	unsigned int        if_index;
    /*
     * interface address
     */
    unsigned char        vif_addr[WLAN_ADDR_LEN];

} __packed;

#ifdef CONFIG_PM
enum UMAC_PS_ECON_WAKE_TRIG {
	TRIG_PKT_RCV,
	TRIG_DISCONNECT
};

struct umac_event_ps_econ_wake {
	struct umac_lmac_msg_hdr hdr;
	enum  UMAC_PS_ECON_WAKE_TRIG trigger; 
} __packed;

struct umac_event_ps_econ_cfg_complete {
	struct umac_lmac_msg_hdr hdr;
	unsigned char status; /* SUCCESS/FAILURE */
} __packed;
#endif

struct umac_cmd_channel {
	struct umac_lmac_msg_hdr hdr;
	/* channel bw 
	 * 0 - 20
	 * 1 - 40
	 * 2 - 80
	 * 3 - 160
	 */  
	unsigned int 	    channel_bw;
	unsigned int	    primary_ch_number;
	/* center frequecny of total band, if toal band is contiguous.
	 * First band center frequency For non contiguous bands,
	 */
	unsigned int        channel_number1;
	/* center frequecny of secondary  band. 
	 * This is valid in 80+80 band set to zero for other cases 
	 */
	unsigned int        channel_number2;
	/* 0 - 2.4ghz
	 * 1 - 5ghz 
	 */
	unsigned int        freq_band;
} __packed;

struct umac_cmd_peer_key_cfg {
	struct umac_lmac_msg_hdr hdr;

    /*
     * 0 - add key
     * 1 - del key
     */
#define KEY_CTRL_ADD    0
#define KEY_CTRL_DEL    1
	unsigned int        op;

    /*
     * key_type -
     * 0 - unicast
     * 1 - broadcast
     */
#define KEY_TYPE_UCAST    0
#define KEY_TYPE_BCAST    1
	unsigned int        key_type;
    /*
     * cipher_type -
     * 0 - wep40
     * 1 - wep104
     * 2 - tkip
     * 3 - ccmp
     * 4 - wapi
     */
#define CIPHER_TYPE_WEP40    0
#define CIPHER_TYPE_WEP104   1
#define CIPHER_TYPE_TKIP     2
#define CIPHER_TYPE_CCMP     3
#define CIPHER_TYPE_WAPI     4
	unsigned int        cipher_type;
	unsigned int        key_id;

    /*
     * if_index -
     * interface index..
     */
	unsigned int        if_index;

    unsigned char       vif_addr[WLAN_ADDR_LEN];

    unsigned char       peer_mac[WLAN_ADDR_LEN];

	unsigned char       key[MAX_KEY_LEN];

    unsigned char       tx_mic[MICHAEL_LEN];

    unsigned char       rx_mic[MICHAEL_LEN];

} __packed;

struct umac_cmd_if_key_cfg {
	struct umac_lmac_msg_hdr hdr;

    /*
     * 0 - add key
     * 1 - del key
     */
#define KEY_CTRL_ADD    0
#define KEY_CTRL_DEL    1
	unsigned int        add_or_del_key;

	unsigned int        cipher_type;

    /*
     * 0..3
     */
	unsigned int        key_id;

    /*
     * if_index -
     * interface index..
     */
	unsigned int        if_index;

    unsigned char       vif_addr[WLAN_ADDR_LEN];

     union {
        struct {
            unsigned int     key_len;
            unsigned char    wep_key[MAX_WEP_KEY_LEN];
        } wep_key;
        struct {
            unsigned char    key[MAX_KEY_LEN];
            unsigned char    mic_key[MICHAEL_LEN];
        } rsn_grp_key;
     } key;

} __packed ;

struct umac_cmd_tx {
    struct umac_lmac_msg_hdr hdr;
   /*
     * if_index -
     * interface index..
     */
    unsigned char     if_index;
    /*
     * @UMAC_QUEUE_NUM_T will be used to fill this variable
     */
	unsigned char     queue_num;

    /*
     * id of this TX buffer in global TX buffer pool
     */
	unsigned char     buff_pool_id;

    /*
     * Length of the intermediate fragment if it is a fragmented frame or
     * length of the frame in case of single MSDU
     */
	unsigned int     pkt_length;

    /*
     * more_frms -
     * it indicates that one or more high priority frames are buffered at UMAC
     */
    unsigned char     more_frms;

    /*
       * tx power..
       */
    unsigned char     tx_power;

    unsigned char    vif_addr[WLAN_ADDR_LEN];

    unsigned char     num_rates;
    /*
     * Control frame to transmit..
     * 0 - none
     * 1 - RTS-CTS protection
     * 2 - CTS-to-Self protection
     */
#define USE_PROTECTION_NONE        0
#define USE_PROTECTION_RTS         1
#define USE_PROTECTION_CTS2SELF    2
	unsigned char     rate_protection_type[4];
    /*
     * use_short_preamble -
     * 0 - use short preamble for this frame transmission
     * 1 - don't use short preamble
     */


#define USE_SHORT_PREAMBLE    0
#define DONT_USE_SHORT_PREAMBLE         1
	unsigned char     rate_preamble_type[4];
	unsigned char     rate_retries[4];

	/*
	 * This is used only by FMAC when it wants to encrypt the AUTH
	 * frame in the case of shared key authentication
	 * SoftMAC should set this field to 0
	 */
	unsigned char     force_encrypt;

#ifdef DFS_SUPPORT
	/* If this field is set for any packet,
	 * need to be transmited even though TX has been disabled 
	 */ 
	unsigned int	force_tx; 
#endif
	/* rates in which the frame can be transmitted*/
	/*
	 * All the bit rate fields to be "OR-ED" accordingly to mark whether
	 * it is a MCS index or a rate.
	 * MSB byte value = "1" means the rate is a MCS index
	 * MSB byte value = "0" means the rate is a rate value
	 */
#define MARK_RATE_AS_MCS_INDEX   0x80
#define MARK_RATE_AS_RATE        0x00

	/* rate = Units of 500 Kbps or mcs index = 0 to 7*/
	unsigned char	rate[4];

	/*
	 * To enable any bit field the rate_flag[index] value
	 * is "OR-ED" with the corresponding flag values
	 * To mark both SGI and GreenField enabled for rate index 3
	 * use "rate_flag[3] |= (ENABLE_GREEN_FIELD);"
	 *     "rate_flag[3] |= (ENABLE_SGI);"
	 */

#define ENABLE_GREEN_FIELD	0x01
#define ENABLE_CHNL_WIDTH_40MHZ	0x02
#define ENABLE_SGI		0x04
#define ENABLE_11N_FORMAT       0x08
#define ENABLE_VHT_FORMAT       0x10
#define ENABLE_CHNL_WIDTH_80MHZ 0x20
	unsigned char	rate_flags[4];

#define AMPDU_AGGR_ENABLED	0x00000001
#define AMPDU_AGGR_DISABLED	0x00000000
	unsigned char	aggregate_mpdu;

	unsigned char	ampdu_sub_frame_space;

	/* stbc 0 = disabled 
	 *	1- enabled  set to zero for non ht and non vht modes
	 */
	unsigned char   stbc_enabled;

	/* 0- bcc 
	 * 1- ldpc encoder
	 */
	unsigned char   bcc_or_ldpc;
	
	/* number of spatial streams  valid only for vht frames */
	unsigned char   num_spatial_streams[4];

	/* Default antenna selection. This is valid only in 1x1 operation */
	unsigned char   antenna_sel;

	unsigned int	pkt_gram_payload_length;

/* gram payload will have mac header bytes for the frames initiated by host 
 * entire payload bytes for the frames initiated by lmac or fmac */
unsigned char   gram_payload[];

} __packed;

struct lmac_sta_info
{
	struct umac_lmac_msg_hdr hdr;

#define ADD 0
#define REM 1
	unsigned int  op;

#define IEEE802_11B     0
#define IEEE802_11G     1
#define IEEE802_11N     2
#define IEEE802_11A     3
#define IEEE802_11AC    4
	unsigned char  dot11_mode;
	unsigned char  bandwidth;
	unsigned char  mac_addr[6];
#define HT_MCS_MASK_LEN   10
	unsigned char rx_mask[HT_MCS_MASK_LEN];
#define MAX_SUPP_RATES   32
	unsigned char supp_rates[MAX_SUPP_RATES];
	unsigned char rate_idx;
	unsigned char num_streams;
	unsigned char stbc;
	unsigned char ldpc;
	unsigned char preamble;
	unsigned char aggregation;
	unsigned char tid;
	unsigned char guard_intvl;
	unsigned char protection;
}__packed ;


#ifdef DFS_SUPPORT

/* Command to start/stop Radar detection operation */ 
struct umac_cmd_detect_radar {
	struct umac_lmac_msg_hdr hdr;
	/*
 	 * 1 - Radar detection operation to be started
 	 * 0 - Radar detection operation to be stopped
 	 */
#define RADAR_DETECT_OPERATION_START 1
#define RADAR_DETECT_OPERATION_STOP  0
	unsigned int radar_detect_op;
} __packed;	

/* Command to enable TX, which would have been disabled previously.*/
struct umac_cmd_tx_enable {
	struct umac_lmac_msg_hdr hdr;
} __packed;

/* Command to all packets in TX queue */
struct umac_cmd_discard_pkts {
	struct umac_lmac_msg_hdr hdr;
} __packed;

/* Command to do measurement on a channel
 * start_time : when to start the measurement.
 * msr_dur :	How long measurement to be carried out.
 */ 
struct umac_cmd_msrmnt_start {
	struct umac_lmac_msg_hdr hdr;
	unsigned char start_time[8];
	unsigned short msr_dur;
} __packed;

#endif 


struct umac_cmd_ht_ba {
	struct umac_lmac_msg_hdr hdr;
#define BLOCK_ACK_SESSION_STOP  0
#define BLOCK_ACK_SESSION_START 1
	unsigned int   op;
	unsigned short tid;
	unsigned short ssn;
	unsigned short policy;
	/* vif address */
	unsigned char  vif_addr[WLAN_ADDR_LEN];
	/* peer address */
	unsigned char  peer_addr[WLAN_ADDR_LEN];
} __packed;


struct umac_cmd_mib_stats {
	struct umac_lmac_msg_hdr hdr;
} __packed;

struct umac_cmd_phy_stats {
	struct umac_lmac_msg_hdr hdr;
} __packed;

/* Events */

enum UMAC_EVENT {
	EVENT_FIRST = 0x000,
	EVENT_NOA,
	EVENT_IBSS_MERGE,
	EVENT_TX_DONE,
	EVENT_RX,
	EVENT_PF_DROPPED,
	EVENT_RESET_COMPLETE,
	EVENT_MIB_STAT,
	EVENT_PHY_STAT,
	EVENT_LMAC_ERROR,
	EVENT_COMMAND_PROC_DONE, 
	EVENT_CH_PROG_DONE,
	EVENT_PS_ECON_CFG_DONE,
	EVENT_PS_ECON_WAKE,
	EVENT_MAC_STATS,
#ifdef DFS_SUPPORT
	EVENT_RADAR_DETECTED,
	EVENT_MSRMNT_COMPLETE,
#endif	
	EVENT_LAST
};


/* Event structures */

struct umac_event_lmac_error {
	struct umac_lmac_msg_hdr hdr;
    /*
     * LMAC will send the unexpected errors in this event..
     */
	unsigned int        error;
} __packed;

struct umac_event_noa {
	struct umac_lmac_msg_hdr hdr;
	unsigned int if_index;
	unsigned char vif_addr[WLAN_ADDR_LEN];

	/*
	 * 1 indicates NoA feature is active
	 * 0 indicates NoA feature is not active
	 */
	unsigned int noa_active;
#define ABSENCE_START 0 /* Indicates AP is absent */
#define ABSENCE_STOP  1 /* Indicates AP is present */
	unsigned int ap_present;
} __packed;

struct umac_event_reset_complete {
	struct umac_lmac_msg_hdr hdr;
	char                version[6];
} __packed;

struct umac_event_command_complete {
	struct umac_lmac_msg_hdr hdr;	
} __packed;

struct umac_event_ch_prog_complete {
	struct umac_lmac_msg_hdr hdr;	
} __packed;

struct umac_event_tx_done {
	struct umac_lmac_msg_hdr hdr;
	unsigned char        pdout_voltage;
   /*
    * frame_status -
    * 0 - success
    * 1 - discarded due to retry limit exceeded
    * 2 - discarded due to msdu lifetime expiry
    * 3 - discarded due to encryption key not available
    */
#define UMAC_EVENT_TX_DONE_SUCCESS            (0)
#define UMAC_EVENT_TX_DONE_ERROR_RETRY_LIMIT  (1)
#define UMAC_EVENT_TX_DONE_MSDU_LIFETIME      (2)
#define UMAC_EVENT_TX_DONE_KEY_NOT_FOUND      (3)
#define UMAC_EVENT_TX_DONE_DISCARD            (4)
	unsigned char        frm_status;

	unsigned char        retries_num;
	/* rate = Units of 500 Kbps or mcs index = 0 to 7*/
	unsigned char	    rate;
	unsigned char	    queue;
	unsigned char	    tx_done_event_cnt;
	unsigned char       buff_pool_id[64];
} __packed;

struct umac_event_mib_stats {
	struct umac_lmac_msg_hdr hdr;
	unsigned int	ed_cnt;
	unsigned int	mpdu_cnt;                  
	unsigned int	ofdm_crc32_pass_cnt;       
	unsigned int	ofdm_crc32_fail_cnt;       
	unsigned int	dsss_crc32_pass_cnt;       
	unsigned int	dsss_crc32_fail_cnt;       
	unsigned int	mac_id_pass_cnt;           
	unsigned int	mac_id_fail_cnt;           
	unsigned int	ofdm_corr_pass_cnt;        
	unsigned int	ofdm_corr_fail_cnt;        
	unsigned int	dsss_corr_pass_cnt;        
	unsigned int	dsss_corr_fail_cnt;        
	unsigned int	ofdm_s2l_fail_cnt;         
	unsigned int	lsig_fail_cnt;             
	unsigned int	htsig_fail_cnt;            
	unsigned int	vhtsiga_fail_cnt;          
	unsigned int	vhtsigb_fail_cnt;          
	unsigned int	nonht_ofdm_cnt;            
	unsigned int	nonht_dsss_cnt;            
	unsigned int	mm_cnt;                    
	unsigned int	gf_cnt;                    
	unsigned int	vht_cnt;                   
	unsigned int	aggregation_cnt;           
	unsigned int	non_aggregation_cnt;       
	unsigned int	ndp_cnt;                   
	unsigned int	ofdm_ldpc_cnt;             
	unsigned int	ofdm_bcc_cnt;              
	unsigned int	midpacket_cnt;             
	unsigned int	dsss_sfd_fail_cnt;         
	unsigned int	dsss_hdr_fail_cnt;         
	unsigned int	dsss_short_preamble_cnt;   
	unsigned int	dsss_long_preamble_cnt;    
	unsigned int	sifs_event_cnt;            
	unsigned int	cts_cnt;                 
	unsigned int	ack_cnt;                 
	unsigned int	sifs_no_resp_cnt;          
	unsigned int	unsupported_cnt;           
	unsigned int	l1_corr_fail_cnt;
	unsigned int	phy_stats_reserved22;
	unsigned int	phy_stats_reserved23;
	unsigned int	phy_stats_reserved24;
	unsigned int	phy_stats_reserved25;
	unsigned int	phy_stats_reserved26;
	unsigned int	phy_stats_reserved27;
	unsigned int	phy_stats_reserved28;
	unsigned int	phy_stats_reserved29;
	unsigned int	phy_stats_reserved30;	
} __packed; 

struct umac_event_mac_stats {
	struct umac_lmac_msg_hdr hdr;
		/* TX related */
    unsigned int tx_cmd_cnt; // Num of TX commands received from host
    unsigned int tx_done_cnt; // Num of Tx done events sent to host
    unsigned int tx_edca_trigger_cnt;// Num of times EDCA engine was triggered
    unsigned int tx_edca_isr_cnt; // Num of times EDCA ISR was generated
    unsigned int tx_start_cnt; //* Num of TX starts to MCP
    unsigned int tx_abort_cnt; // Num of TX aborts detected
    unsigned int tx_abort_isr_cnt;// Num of TX aborts received from MCP
    unsigned int tx_underrun_cnt; // Num of under-runs
    unsigned int tx_rts_cnt; // Num of RTS frames Tx’d
    unsigned int tx_ampdu_cnt; // Num of AMPDU’s tx’d –incremented by 1 for each A-MPDU (consisting of one or more MPDUs)
    unsigned int tx_mpdu_cnt; // Num of MPDU’s tx’d – incremented by 1 for MPDU (1 for each A-MPDU subframe)    
 /* RX related */
    unsigned int rx_isr_cnt ;// Num of RX ISRs
    unsigned int rx_ack_cts_to_cnt; // Num of timeouts ACK
    unsigned int rx_cts_cnt; // Num of CTS frames received
    unsigned int rx_ack_resp_cnt; // Num of Ack frames received
    unsigned int rx_ba_resp_cnt; // Num of BA frames received
    unsigned int rx_fail_in_ba_bitmap_cnt; // Num of BA frames indicating at least one failure in the BA bitmap
    unsigned int rx_circular_buffer_free_cnt; // Num of entries returned to RX circular buffers
    unsigned int rx_mic_fail_cnt; // Num of MIC failures
/* HAL related */
    unsigned int hal_cmd_cnt ;// Num of commands received by HAL from the host
    unsigned int hal_event_cnt;// Num of events sent by HAL to the host
    unsigned int hal_ext_ptr_null_cnt;      // Num of packets dropped due to lack of Ext Ram buffers from host

} __packed; 


struct umac_event_phy_stats {
	struct umac_lmac_msg_hdr hdr;
	unsigned int   phy_stats[64];
} __packed;

#ifdef DFS_SUPPORT

/* Event to be generated on radar detection */
struct umac_event_radar_detected {
	struct umac_lmac_msg_hdr hdr;
	int freq;
} __packed ;

/* Event generated on measurement completion with measurement status */
struct umac_event_msrmnt_complete {
	struct umac_lmac_msg_hdr hdr;
   	/*
 	 * MSR MNT STAUTS -
 	 * For bit representation Refer 7.3.2.22.1 of Std 802.11h-2003
 	 */
#define UMAC_EVENT_MSRMNT_STATUS_BSS   			(0x01)
#define UMAC_EVENT_MSRMNT_STATUS_OFDM_PREAMBLE  	(0x02)
#define UMAC_EVENT_MSRMNT_STATUS_UNIDENTIFIED_SIGNAL 	(0x04)
#define UMAC_EVENT_MSRMNT_STATUS_RADAR_SIGNAL    	(0x08)
#define UMAC_EVENT_MSRMNT_STATUS_NO_MSRMNT	    	(0x10)
#define UMAC_EVENT_MSRMNT_STATUS_LATE	  	  	(0x20)
#define UMAC_EVENT_MSRMNT_STATUS_INCAPABLE	    	(0x40)
#define UMAC_EVENT_MSRMNT_STATUS_REFUSE		    	(0x80)
	unsigned int        msrmnt_status;
} __packed ;
#endif

struct wlan_rx_pkt
{
	struct umac_lmac_msg_hdr hdr;
        /*  MPDU/MSDU payload in bytes */
        unsigned int pkt_length;
        /* bit[8] = 0  - legacy data rate
         *        = 1  - MCS index
         */
        unsigned char  rate_or_mcs;
        /* RSSI in dbm */
        unsigned char  rssi;
        /* packet status
         * 1 - mic failed
         * 0 - mic succes reserved for non encryped packet
         */
#define RX_MIC_SUCCESS 0 /* No MIC error in frame */
#define RX_MIC_FAILURE 1 /* MIC error in frame */
        unsigned char  rx_pkt_status;

	/* #define ENABLE_GREEN_FIELD       0x01
	 * #define ENABLE_CHNL_WIDTH_40MHZ  0x02
	 * #define ENABLE_SGI		    0x04
	 * #define ENABLE_11N_FORMAT        0x08
	 * #define ENABLE_VHT_FORMAT        0x10
	 * #define ENABLE_CHNL_WIDTH_80MHZ  0x20 
	 */
	unsigned char  rate_flags;
        unsigned char  nss;
	unsigned char  num_sts; 
        unsigned char  timestamp[8];
	unsigned char  stbc_enabled;
	unsigned char  ldpc_enabled;
	unsigned char  link_margin;
	unsigned char  channel;
	unsigned char  reserved[2];		
        /*payload bytes */
        unsigned char  payload[0];
} __packed;

#endif /* _UCCP420WLAN_HOST_LMAC_IF_H_ */

/* EOF */
