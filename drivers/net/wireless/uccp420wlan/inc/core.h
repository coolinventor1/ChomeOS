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
*** File Name  : core.h
***
*** File Description:
*** This file contains the declarations of structures that will
*** be used by core, tx and rx code
***
******************************************************************************
*END**************************************************************************/

#ifndef _UCCP420WLAN_CORE_H_
#define _UCCP420WLAN_CORE_H_

#include <linux/version.h>
#include <linux/spinlock.h>
#include <linux/skbuff.h>
#include <linux/timer.h>
#include <linux/delay.h>
#include <linux/wireless.h>
#include <linux/sched.h>
#include <linux/jiffies.h>
#include <net/mac80211/ieee80211_i.h>
#include <net/mac80211.h>
#include <linux/dma-mapping.h>
#include <asm/atomic.h>
#include <linux/if_ether.h>
#ifndef CONFIG_FULLMAC_SUPPORT
#include "lmac_if.h"
#else
#include "umac_if.h"
#endif


#ifdef CONFIG_DEBUG_SCANTEST
	#define UMAC_SCAN_DEBUG(fmt, args...) printk(KERN_DEBUG fmt, ##args)
#else
	#define UMAC_SCAN_DEBUG(...) do { } while (0)
#endif
enum noa_triggers {
	FROM_TX = 0,
	FROM_TX_DONE,
	FROM_EVENT_NOA
};

extern unsigned int system_rev;
#ifndef LOOPBACK
#ifdef CONFIG_PERF_PROFILING
extern unsigned long irq_timestamp[20];
extern unsigned int irq_ts_index;
extern spinlock_t timing_lock;
#endif
#endif
#define MAX_OUTSTANDING_CTRL_REQ       2
#define RESET_TIMEOUT  5000 /* JANA changed from 1000 to 5000 */   /* Specify delay in milli-seconds*/
#define RESET_TIMEOUT_TICKS   msecs_to_jiffies(RESET_TIMEOUT)
#ifdef CONFIG_PM
#define PS_ECON_CFG_TIMEOUT 1000
#define PS_ECON_CFG_TIMEOUT_TICKS   msecs_to_jiffies(PS_ECON_CFG_TIMEOUT)
#endif
#define TX_COMPLETE_TIMEOUT  5000 /* JANA chnaged from 1000 to 5000 */ /* Specify delay in milli-seconds*/
#define TX_COMPLETE_TIMEOUT_TICKS   msecs_to_jiffies(TX_COMPLETE_TIMEOUT)

#define   MAX_MCAST_FILTERS             10
#define   MAX_VIFS			2
#define   DEFAULT_TX_ANT_SELECT         3 /*bitmap of antennas for tx, 3=> both first and second antenna to be used*/
#define   DEFAULT_TX_POWER              15
#define   DEFAULT_MAC_ADDRESS           "001122334455"
#define   SUPPORTED_FILTERS             (FIF_ALLMULTI | FIF_BCN_PRBRESP_PROMISC)
#define   TX_DESC_BUCKET_BOUNDARY       32
#define   MAX_TX_BUFS		        12 /* Must be alteast 6, one for each AC + two for BCN queue + spares*/
#define   MAX_RX_BUFS_2K		64
#define   MAX_RX_BUFS_12K		16
#define   MAX_DATA_SIZE 		(0)/*Defined in HAL (or) can be configured from proc*/
#define	  MAX_TX_QUEUE_LEN		64

#define   MAX_TX_STREAMS		2 /*Maximum number of Tx streams supported*/
#define   MAX_RX_STREAMS		2 /*Maximum number of RX streams supported*/

enum uccp420_hw_scan_status {
	HW_SCAN_STATUS_NONE,
	HW_SCAN_STATUS_PROGRESS
};

struct wifi_params {
	int            ed_sensitivity;
	int            num_vifs;
	int	       tx_fixed_rate;
	int	       tx_fixed_mcs_indx;
	int	       mgd_mode_tx_fixed_rate;
	int	       mgd_mode_tx_fixed_mcs_indx;
	unsigned char  rate_protection_type;
	unsigned char  num_spatial_streams;
	unsigned char  uccp_num_spatial_streams;
	unsigned char  auto_sensitivity;
	/*RF Params: Input to the RF for operation*/
	unsigned char  rf_params[175];
	/*Calibration Params: Input for different calibrations in RF*/
	unsigned char  calib_params[128];
	unsigned char  production_test;
	unsigned int   dot11a_support;
	unsigned int   dot11g_support;
	unsigned int   chnl_bw;
	unsigned int   prod_mode_chnl_bw_40_mhz;
	unsigned int   sec_ch_offset_40_plus;
	unsigned int   sec_ch_offset_40_minus;
	unsigned int   prod_mode_rate_flag;
	unsigned int   prod_mode_rate_preamble_type;
	unsigned int   prod_mode_stbc_enabled;
	unsigned int   prod_mode_bcc_or_ldpc;
	unsigned int   max_tx_streams;
	unsigned int   max_rx_streams;
	unsigned int   max_data_size;
	unsigned int   max_tx_cmds;
#ifdef CONFIG_VHT_SUPPORT
	unsigned int   prod_mode_chnl_bw_80_mhz;
	unsigned int   sec_40_ch_offset_80_plus;
	unsigned int   sec_40_ch_offset_80_minus;
#endif
#ifdef CONFIG_PERF_PROFILING
	unsigned int   driver_tput;
#endif
#ifdef CONFIG_FULLMAC_SUPPORT	
	unsigned char  bg_scan_channel_list[50];
	unsigned int   bg_scan_enable;
	unsigned int   bg_scan_intval;
	unsigned int   bg_scan_chan_dur;
	unsigned int   bg_scan_serv_chan_dur;
	unsigned int   bg_scan_num_channels;
	unsigned int   nw_selection;
	unsigned int   hw_scan_status;
	unsigned int   scan_type;
#ifdef CONFIG_FRAG_TEST 
	unsigned int   extra_scan_ies;
#endif
#endif

};

struct cmd_send_recv_cnt {
	int		tx_cmd_send_count;
	int		tx_done_recv_count;
	int		total_cmd_send_count;
	unsigned char	outstanding_ctrl_req;
	unsigned long	control_path_flags;	
	spinlock_t	control_path_lock;
	struct sk_buff_head  outstanding_cmd; 
};
extern struct cmd_send_recv_cnt cmd_info;

struct wifi_stats {
        unsigned int    ht_tx_mcs0_packet_count;
        unsigned int    ht_tx_mcs1_packet_count;
        unsigned int    ht_tx_mcs2_packet_count;
        unsigned int    ht_tx_mcs3_packet_count;
        unsigned int    ht_tx_mcs4_packet_count;
        unsigned int    ht_tx_mcs5_packet_count;
        unsigned int    ht_tx_mcs6_packet_count;
        unsigned int    ht_tx_mcs7_packet_count;
        unsigned int    ht_tx_mcs8_packet_count;
        unsigned int    ht_tx_mcs9_packet_count;
        unsigned int    ht_tx_mcs10_packet_count;
        unsigned int    ht_tx_mcs11_packet_count;
        unsigned int    ht_tx_mcs12_packet_count;
        unsigned int    ht_tx_mcs13_packet_count;
        unsigned int    ht_tx_mcs14_packet_count;
        unsigned int    ht_tx_mcs15_packet_count;
#ifdef CONFIG_VHT_SUPPORT
        unsigned int    vht_tx_mcs0_packet_count;
        unsigned int    vht_tx_mcs1_packet_count;
        unsigned int    vht_tx_mcs2_packet_count;
        unsigned int    vht_tx_mcs3_packet_count;
        unsigned int    vht_tx_mcs4_packet_count;
        unsigned int    vht_tx_mcs5_packet_count;
        unsigned int    vht_tx_mcs6_packet_count;
        unsigned int    vht_tx_mcs7_packet_count;
        unsigned int    vht_tx_mcs8_packet_count;
        unsigned int    vht_tx_mcs9_packet_count;
#endif
#ifdef CONFIG_PERF_PROFILING_IPERF
	unsigned int    tx_cmds_from_stack;
#endif
	unsigned int 	tz5000_system_rev;
	unsigned int	gen_cmd_send_count;
	unsigned int	tx_cmd_send_count_single;
	unsigned int	tx_cmd_send_count_multi;
	unsigned int	tx_done_recv_count;
	unsigned int	rx_packet_mgmt_count;
	unsigned int	rx_packet_data_count;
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
	unsigned int    pdout_val;
	unsigned char   uccp420_lmac_version[8];

	/*MAC Stats*/
	/* TX related */
	unsigned int tx_cmd_cnt; // Num of TX commands received from host
	unsigned int tx_done_cnt; // Num of Tx done events sent to host
	unsigned int tx_edca_trigger_cnt;// Num of times EDCA engine was triggered
	unsigned int tx_edca_isr_cnt; // Num of times EDCA ISR was generated
	unsigned int tx_start_cnt; //* Num of TX starts to MCP
	unsigned int tx_abort_cnt; // Num of TX aborts detected
	unsigned int tx_abort_isr_cnt;// Num of TX aborts received from MCP
	unsigned int tx_underrun_cnt; // Num of under-runs
	unsigned int tx_rts_cnt; // Num of RTS frames Txd
	unsigned int tx_ampdu_cnt; // Num of AMPDUs txd incremented by 1 for each A-MPDU (consisting of one or more MPDUs)
	unsigned int tx_mpdu_cnt; // Num of MPDUs txd  incremented by 1 for MPDU (1 for each A-MPDU subframe)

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

};

struct tx_config {
	/*
	 * used to protect the TX pool
	 */
	spinlock_t      lock;

#ifdef CONFIG_PERF_PROFILING_IPERF
	 struct timer_list           persec_timer;
#endif
	/*
	*used to store tx tokens(buff pool ids)
	*/
	unsigned long   tx_buff_pool_bmp[MAX_TX_BUFS/TX_DESC_BUCKET_BOUNDARY]; 


	unsigned int    next_spare_token_ac;

	/*
	 *  used to store the address of pending skbs per ac
	 */
	struct sk_buff_head  pending_pkt[WLAN_AC_MAX_CNT];

	/*
	 * Used to store the address of tx'ed skb and len of 802.11 hdr
	 * it will be used in tx complete.
	 */
	struct sk_buff_head tx_pkt[MAX_TX_BUFS];
	unsigned int    tx_pkt_hdr_len[MAX_TX_BUFS];

	unsigned int queue_stopped_bmp;
};

enum DEVICE_STATE {
	STOPPED = 0,
	STARTED
};

enum tid_aggr_state {
	TID_STATE_INVALID = 0,
	TID_STATE_AGGR_START,
	TID_STATE_AGGR_STOP,
	TID_STATE_AGGR_OPERATIONAL
};

#define TID_INITIATOR_STA 0x0000
#define TID_INITIATOR_AP  0x0010

struct sta_tid_info {
	unsigned short ssn;
	enum tid_aggr_state tid_state;
};

#ifdef CONFIG_PM
struct econ_ps_cfg_status {
	unsigned char completed;
	unsigned char result;
	int wake_trig;
 };
#endif 

struct mac80211_dev {
	struct proc_dir_entry *umac_proc_dir_entry;
	struct device       *dev;
	struct mac_address  if_mac_addresses[MAX_VIFS];
	unsigned int        active_vifs;
	struct mutex        mutex;
	int                 state;
	int                 txpower;
	unsigned char       mc_filters[MAX_MCAST_FILTERS][6];
	int                 mc_filter_count;

	struct tx_config     tx;
        /* Regulatory stuff */
        char                alpha2[2]; /* alpha2 country code */
#ifdef CONFIG_PM
	struct econ_ps_cfg_status econ_ps_cfg_stats;
#endif
	struct wifi_params  *params;
	struct wifi_stats   *stats;
	char                name[20];
	char                reset_complete;
	int                 power_save; /* Will be set only when a single VIF in STA mode is active */
	struct ieee80211_vif *vifs[MAX_VIFS];
	struct ieee80211_hw *hw;
	struct sta_tid_info  tid_info[32];
	spinlock_t           bcast_lock; /* Used to ensure more_frames bit is set properly when transmitting bcast frames in AP in IBSS modes */
	unsigned char       tx_antenna;
	unsigned char	    tx_last_beacon;
#ifdef BB_LOOPBACK
	struct sk_buff     *tx_test_pkt;
#endif
};


struct edca_params {
	unsigned short    txop; /* units of 32us */
	unsigned short    cwmin;/* units of 2^n-1 */
	unsigned short    cwmax;/* units of 2^n-1 */
	unsigned char     aifs;
	unsigned char     uapsd;
};

struct umac_vif {
	struct timer_list           bcn_timer;
#ifdef CONFIG_PERF_PROFILING
	struct timer_list           driver_tput_timer;
#endif
	struct uvif_config {
		unsigned int             atim_window;
		unsigned int             aid;
		unsigned int             bcn_lost_cnt;
		struct edca_params       edca_params[WLAN_AC_MAX_CNT];
	} config;

	unsigned int                noa_active;
	struct sk_buff_head         noa_que;
	unsigned int                noa_tx_allowed;

	int			vif_index;
	struct ieee80211_vif        *vif;
	struct mac80211_dev         *dev;
	unsigned char		bssid[ETH_ALEN];
       /*Global Sequence no for non-qos and mgmt frames/vif*/
       __u16 seq_no;
};
extern int uccp420wlan_prog_nw_selection(unsigned int nw_select_enabled, unsigned char *mac_addr);
extern int  uccp420wlan_core_init(struct mac80211_dev *dev);
extern void uccp420wlan_core_deinit(struct mac80211_dev *dev);
extern void uccp420wlan_vif_add(struct umac_vif  *uvif);
extern void uccp420wlan_vif_remove(struct umac_vif *uvif);
extern void uccp420wlan_vif_set_edca_params(unsigned short queue, struct umac_vif *uvif, const struct  ieee80211_tx_queue_params *params, unsigned int vif_active);
extern void uccp420wlan_vif_bss_info_changed(struct umac_vif *uvif, struct ieee80211_bss_conf *bss_conf, unsigned int changed);
extern int  uccp420wlan_tx_frame(struct sk_buff *skb,  struct ieee80211_sta *sta, struct mac80211_dev *dev, bool bcast);
extern void uccp420wlan_tx_init(struct mac80211_dev *dev);
extern void uccp420wlan_tx_deinit(struct mac80211_dev *dev);


static inline int vif_addr_to_index(unsigned char *addr, struct mac80211_dev *dev)
{
	int i;
	for (i = 0; i < MAX_VIFS; i++)
#if 0 /* JANA */
		if (!compare_ether_addr(addr, dev->if_mac_addresses[i].addr))
			break;
#endif
	if ((i < MAX_VIFS) && (dev->active_vifs & (1 << i)))
		return i;
	else
		return -1;
}
static inline int ieee80211_is_unicast_robust_mgmt_frame(struct sk_buff *skb)
{
         struct ieee80211_hdr *hdr = (struct ieee80211_hdr *) skb->data;

         if (skb->len < 24 || is_multicast_ether_addr(hdr->addr1))
                 return 0;

         return ieee80211_is_robust_mgmt_frame(hdr);
}
#endif /* _UCCP420WLAN_CORE_H_ */

/* EOF */
