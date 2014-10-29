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
*** File Name  : hal_hostport.h
***
*** File Description:
*** This file contains the definitions specific to HOSPORT comms
***
******************************************************************************
*END**************************************************************************/

#ifndef _UCCP420WLAN_HAL_PCIE_H_
#define _UCCP420WLAN_HAL_PCIE_H_

/* Include files */
#define _PACKED_          __attribute__((__packed__))

#if defined(__cplusplus)
extern "C"
{
#endif /* __cplusplus */

/* ************************  HAL START *************************** */
/* Include files */

#define MAX_RX_BUF_PTR_PER_CMD (16)
#define MAX_DATA_SIZE_12K    12*1024
#define MAX_DATA_SIZE_2K     2*1024

#ifdef CONFIG_UCCP_DMA_ZONE
struct buf_info {
	dma_addr_t dma_buf;
	unsigned int dma_buf_len;
	unsigned int dma_buf_priv;   /* Is the DMA buffer in our private area */
	struct sk_buff * skb;
} _PACKED_;
#endif

struct hal_tx_data {
	unsigned int data_len:24;
	unsigned long address:24;
	unsigned long offset:24;
} _PACKED_;

struct hal_priv {
	/* UCCP Host RAM mappings*/
	void __iomem  *base_addr_uccp_host_ram;
	void __iomem  *tx_base_addr_uccp_host_ram;
	void __iomem  *rx_base_addr_uccp_host_ram;

	/* UCCP and GRAM mappings */
	unsigned long         uccp_mem_addr;
	unsigned long         gram_mem_addr;
	unsigned long         tcf_reg_base_addr;
	unsigned long         shm_offset;
	/*
	 *  TX
	 */
	struct sk_buff_head             txq;
	struct tasklet_struct           tx_tasklet;
	struct tasklet_struct           int_tasklet;
	unsigned short                  cmd_cnt;
#ifdef CONFIG_UCCP_DMA_ZONE
	struct buf_info                 *tx_buf_info;
#endif
	struct hal_tx_data		*hal_tx_data;

	/*
	 * RX
	 */
	struct sk_buff_head    rxq;
	struct tasklet_struct  rx_tasklet;
	unsigned short         event_cnt;
	msg_handler            rcv_handler;
#ifdef CONFIG_UCCP_DMA_ZONE
	struct buf_info        *rx_buf_info;
#endif

	/* Buffers info from IF layer*/
	unsigned int 			tx_bufs;
	unsigned int 			rx_bufs_2k;
	unsigned int 			rx_bufs_12k;
	unsigned int 			max_data_size;
	
	/* Temp storage to refill first and process next*/
	struct sk_buff_head    refillq;

	/* physical address mapping for address */
	unsigned long           wifi_t0_addr;
	unsigned long           wifi_t1_addr;

	/* data of the specified portion of the WIFI_T1_WLN_CGN_OFFSET address */
	unsigned long           cgn_offset_value;
	
	spinlock_t              uccp_off_lock;
};

struct hal_hdr {
	/*! 0xffffffff - hal command or hal event
	 *  0x0 - lmac command or lmac event 
	 */
	unsigned int id ;
	/*! Data pointer of commands with payload 
	 *  this field is valid only if descriptor id
	 *  of command header is set to some value
	 *  other.  
	 */
	unsigned int data_ptr; 
} _PACKED_;

struct hal_rx_pkt_info {
	/*rx descriptor*/
	unsigned int rx_pkt_desc;
	unsigned int rx_pkt_ptr;
} _PACKED_;

struct hal_rx_command {
	unsigned int rx_pkt_cnt;
	struct hal_rx_pkt_info rx_pkt[MAX_RX_BUF_PTR_PER_CMD];	
} _PACKED_;

struct cmd_hal {
	struct hal_hdr		      hdr;	
	struct hal_rx_command	      rx_pkt_data;
} _PACKED_;

struct event_hal {
    	struct hal_hdr		      hdr;
	unsigned int     	      rx_pkt_cnt;
	unsigned int		      rx_pkt_desc[16];	
} _PACKED_;


int _uccp420wlan_80211if_init(void);
void _uccp420wlan_80211if_exit(void);

/*Porting information:
 *
 * HAL_HOST_UCCP_BASE: This is physical address as in the host memory map corresponding to the UCCP register region starting from  0x02000400
 * HAL_HOST_GRAM_BASE: This is physical address as in the host memory map corresponding to the UCCP GRAM region starting from 0xB7000000
 * HAL_UCCP_IRQ_LINE: This is the interrupt number assigned to UCCP host port interrupt.
 * HAL_HOST_UCCP_RAM_START: This is the physical address of the start of Host RAM which is reserved for UCCP
 * HAL_HOST_ZONE_DMA_START: This is the physical address of the start of 64MB 
 *                          ZONE_DMA area which is currently assigned a dummy
 *                          value of 0xABABABAB. TSB needs to provide the actual
 *                          value for this.
 *
 * These are the only values which need to be modified as per host memory map and interrupt configuration.
 * The values for HAL_SHARED_MEM_OFFSET , HAL_WLAN_GRAM_LEN ,  HAL_COMMAND_OFFSET, and  HAL_EVENT_OFFSET
 * can be changed by IMG in future software releases.
 */
/*
#define HAL_HOST_WIFI_T0_BASE         0xF6000000
#define HAL_HOST_WIFI_T1_BASE         0xF2030000
#define HAL_HOST_WIFI_T1_LEN          0x00001000

#define HAL_HOST_UCCP_BASE             0x02000400
#define HAL_HOST_GRAM_BASE             HAL_HOST_WIFI_T0_BASE
#define HAL_HOST_UCCP_LEN              0x0000007c
#define HAL_HOST_GRAM_LEN   	       0x00066CC0
#define HAL_UCCP_GRAM_BASE	       		0xB7000000
#define HAL_HOST_UCCP_BASE_PCIE_OFFSET	0x00e00000			
#define HAL_HOST_GRAM_BASE_PCIE_OFFSET	0x00800000
#define HAL_UCCP_GRAM_BASE_PCIE_OFFSET	0x00c00000
*/

#define HAL_UCCP_GRAM_BASE	      0xB7000000
#define HAL_HOST_WIFI_T0_LEN          0x01000000

/* Register HOST_TO_UCCP_CORE_CMD */
#define HOST_TO_UCCP_CORE_CMD        0x0030
#define HOST_TO_UCCP_CORE_CMD_ADDR      ((hpriv->uccp_mem_addr) + HOST_TO_UCCP_CORE_CMD)
#define UCCP_CORE_HOST_INT_SHIFT            31

/* Register UCCP_CORE_TO_HOST_CMD */
#define UCCP_CORE_TO_HOST_CMD 0x0034
#define UCCP_CORE_TO_HOST_CMD_ADDR      ((hpriv->uccp_mem_addr) + UCCP_CORE_TO_HOST_CMD)

/* Register HOST_TO_UCCP_CORE_ACK */
#define HOST_TO_UCCP_CORE_ACK 0x0038
#define HOST_TO_UCCP_CORE_ACK_ADDR      ((hpriv->uccp_mem_addr) + HOST_TO_UCCP_CORE_ACK)
#define UCCP_CORE_INT_CLR_SHIFT         31

/* Register UCCP_CORE_TO_HOST_ACK */
#define UCCP_CORE_TO_HOST_ACK 0x003C
#define UCCP_CORE_TO_HOST_ACK_ADDR      ((hpriv->uccp_mem_addr) + UCCP_CORE_TO_HOST_ACK)

/* Register UCCP_CORE_INT_ENABLE */
#define UCCP_CORE_INT_ENABLE         0x0044
#define UCCP_CORE_INT_ENABLE_ADDR       ((hpriv->uccp_mem_addr) + UCCP_CORE_INT_ENABLE)
#define UCCP_CORE_INT_EN_SHIFT          31

#define UCCP_CORE_INT_ENAB               0x0000
#define UCCP_CORE_INT_ENAB_ADDR             ((hpriv->uccp_mem_addr) + UCCP_CORE_INT_ENAB)
#define UCCP_CORE_INT_IRQ_ENAB_SHIFT    15

/* TCF Local registers for Interrupt Enable */

#define TCF_INT_STATUS               0x00c8
#define TCF_INT_STATUS_ADDR          ((hpriv->tcf_reg_base_addr) + TCF_INT_STATUS)
#define TCF_INT_MASTER_STATUS_SHIFT    13

#define TCF_INT_ENABLE               0x00d8
#define TCF_INT_ENABLE_ADDR          ((hpriv->tcf_reg_base_addr) + TCF_INT_ENABLE)
#define TCF_INT_MASTER_ENABLE_SHIFT    	31
#define TCF_INT_ENABLE_SHIFT    	13

#define TCF_INT_CLEAR               0x00e0
#define TCF_INT_CLEAR_ADDR          ((hpriv->tcf_reg_base_addr) + TCF_INT_CLEAR)
#define TCF_INT_MASTER_CLEAR_SHIFT    	31
#define TCF_INT_CLEAR_SHIFT    		13

#define TCF_TEST_CTRL			0x98
#define TCF_TEST_CTRL_ADDR	        ((hpriv->tcf_reg_base_addr) + TCF_TEST_CTRL)
#define TCF_TEST_CTRL_ADDRESS_FORCE	0
#define TCF_TEST_CTRL_PCI_TEST_MODE	6
#define TCF_TEST_CTRL_HOST_ONLY_MODE	7
#define TCF_TEST_CTRL_HOST_PHY_MODE	8


/******************************************************************************************************/
#define HAL_SHARED_MEM_OFFSET           0x45ffc
#define HAL_SHARED_MEM_MAX_MSG_SIZE		60
#define HAL_WLAN_GRAM_START		((hpriv->wifi_t0_addr) + (hpriv->shm_offset))
#define HAL_WLAN_GRAM_LEN		0x1eac0

/* Command, Event and Buff mappping offsets */
#define HAL_COMMAND_OFFSET                    (0)
#define HAL_EVENT_OFFSET                      (HAL_COMMAND_OFFSET + HAL_SHARED_MEM_MAX_MSG_SIZE)
#define HAL_TX_DATA_OFFSET		      (HAL_EVENT_OFFSET   + HAL_SHARED_MEM_MAX_MSG_SIZE)


#define HAL_GRAM_CMD_START                 ((hpriv->gram_mem_addr) + HAL_COMMAND_OFFSET)
#define HAL_GRAM_EVENT_START               ((hpriv->gram_mem_addr) + HAL_EVENT_OFFSET)
#define HAL_GRAM_TX_DATA_START		   ((hpriv->gram_mem_addr) + HAL_TX_DATA_OFFSET)


#define HAL_GRAM_CMD_LEN                   (HAL_GRAM_CMD_START + 8)
#define HAL_GRAM_TX_DATA_LEN		   (HAL_GRAM_TX_DATA_START + 0)
#define HAL_GRAM_TX_DATA_OFFSET		   (HAL_GRAM_TX_DATA_START + 3)
#define HAL_GRAM_TX_DATA_ADDR		   (HAL_GRAM_TX_DATA_START + 6)

#define NUM_TX_DESC                     12
#define NUM_FRAMES_IN_TX_DESC           32
#define NUM_BYTES_PER_FRAME             9
#define TX_DESC_HAL_SIZE                (NUM_FRAMES_IN_TX_DESC * NUM_BYTES_PER_FRAME)

/*Physical address of Start of Host RAM reserved for UCCP */

#ifdef CONFIG_PALLADIUM
#define HAL_HOST_UCCP_RAM_START        0x5c000000
#else /* CONFIG_PALLADIUM */
#define HAL_HOST_UCCP_RAM_START        0x03C00000 //DDR_PHYS_WLN_BASE /* target */
#endif /* CONFIG_PALLADIUM */

#ifdef BB_LOOPBACK
#define HAL_HOST_UCCP_RAM_LEN		20 * 1024 * 1024		/* for loopback test */
#else /* BB_LOOPBACK */
#define HAL_HOST_UCCP_RAM_LEN		4 * 1024 * 1024
#endif /* BB_LOOPBACK */

/* offset to SysBus Register from wifi_T0 via */
#define HAL_HOST_UCCP_OFFSET          0x00000400
#define HAL_HOST_UCCP_OFFSET_ADDR     ((hpriv->wifi_t0_addr) + HAL_HOST_UCCP_OFFSET)

/* wifi_T1 offsets for accessing wifi_T0 */
#define WIFI_T1_WLN_CGN_OFFSET         0x820
#define WIFI_T1_WLN_CGN_OFFSET_ADDR    ((hpriv->wifi_t1_addr) + WIFI_T1_WLN_CGN_OFFSET)

/* Each valid offset is set to wifi_T1 */
#if 0
#define WLN_CGN_HOST_TO_SYSBUS_PARAM   (HAL_HOST_UCCP_BASE      & 0xFF000000)
#define WLN_CGN_HOST_TO_GRAM_PARAM     (HAL_UCCP_GRAM_BASE      & 0xFF000000)
#endif

/* Shift the amount of movement of each the offset */
#define WLN_CGN_HOST_SYS_ADDR_SHIFT    (24)  /* 32bit - valid offset 8bit  - start pos 0bit	*/

#ifdef CONFIG_UCCP_DMA_ZONE
#define HAL_HOST_ZONE_DMA_START		0x40000000
#define HAL_HOST_ZONE_DMA_LEN		64 * 1024 * 1024
#endif

/* Interrupt number assigned to UCCP host port interrupt */
#define HAL_IRQ_LINE                      IRQ_WLN

/* *********************** HAL STOP **************************** */

#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* _UCCP420WLAN_HAL_HOSTPORT_H_ */

/* EOF */
