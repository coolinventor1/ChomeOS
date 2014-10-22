/*********************************************************************
******************************************************************************
***
*** Copyright (c) 2011, 2012, 2013, Imagination Technologies Ltd.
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
*** File Name  : hal_pcie.c
***
*** File Description:
*** This file contains the source functions of HAL IF for hostport+shared
*** memmory based communications
******************************************************************************
*END**************************************************************************/
#include <linux/nl80211.h>
#include <linux/pci.h>
#include <linux/io.h>
#include <linux/bitrev.h>
#include <linux/pci-aspm.h>
#include <linux/slab.h>
#include <linux/version.h>
#include <linux/poll.h>

#if (LINUX_VERSION_CODE > KERNEL_VERSION(3,4,0))
#include <linux/module.h>
#endif

#include <linux/types.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/ptrace.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/timer.h>
#include <linux/netdevice.h>
#include <linux/if_ether.h>
#include <linux/if_arp.h>
#include <linux/etherdevice.h>
#include <linux/proc_fs.h>
#include <linux/vermagic.h>
#include <linux/ctype.h>
#include <linux/errno.h>
#include <linux/in.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/time.h>
#include <linux/kmod.h>
#include <linux/slab.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <asm/param.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/idr.h>
#include <linux/string.h>
#include <linux/kobject.h>
#include <linux/sched.h>
#include <asm/io.h>
#include <asm/unaligned.h>
#include <linux/sort.h>
#include "core.h"
#include "hal.h"
#include "hal_pcie.h"

#ifdef CONFIG_UCCP_DMA_ZONE
#include "wln_pw_if.h"
#endif


//#define IMG_PCIE_USE_POLLING

/* Supported Vendor ID (IMG) */

#define DEFAULT_IMGPCI_VENDOR_ID		0x1010
#define DEFAULT_IMGPCI_DEVICE_ID		PCI_ANY_ID

#define IMG_MAX_PAGE_COUNT (unsigned long)(PAGE_SIZE / sizeof(struct page *))

#ifndef IMG_TRUE
#define IMG_TRUE  1
#define IMG_FALSE 0
#endif

#define DEBUG 1
#define MODULENAME "imgpcie"
#define DRV_NAME "imgpcie"

#define COMMAND_START_MAGIC 0xDEAD


#ifdef CONFIG_UCCP_DMA_ZONE
static int is_mem_dma(void * virt_addr, int len);
static int init_rx_buf(int pkt_desc, unsigned int max_data_size, dma_addr_t *dma_buf);
#endif

static struct hal_priv  *hpriv;
static const char *hal_name = "UCCP420_WIFI_HAL";

static unsigned long shm_offset = HAL_SHARED_MEM_OFFSET;

static unsigned char pcie_int_line;
//static unsigned int pcie_config_word;
static unsigned long hal_pcie_base_addr;


module_param(shm_offset, ulong, S_IRUSR|S_IWUSR);
module_param(hal_pcie_base_addr, ulong, S_IRUSR|S_IWUSR);

struct timer_list int_poll_timer;

#ifndef CONFIG_UCCP_DMA_ZONE
/* compliant ioremap */
static unsigned long uccp_host_ram_offset;
#define VIRT_TO_PHYS(addr) (virt_to_phys(addr) - uccp_host_ram_offset)
#endif /* CONFIG_UCCP_DMA_ZONE */

struct timer_list stats_timer;
unsigned int alloc_skb_failures = 0;
unsigned int alloc_skb_dma_region = 0;
unsigned int alloc_skb_priv_region = 0;
unsigned int alloc_skb_priv_runtime = 0;
#ifdef CONFIG_PERF_PROFILING
/*The timing markers*/
unsigned long irq_timestamp[20] = {0};
unsigned long rcv_hdlr_time[20] = {0};
unsigned long rx_pkts_halint_event[20] ={0};
unsigned long halint_event_handling_time[20] = {0};

/*Indexs for current sample*/
unsigned int halint_handling_index = 0;
unsigned int rx_pkt_index = 0;
unsigned int rcv_hdlr_index = 0;
unsigned int irq_ts_index = 0;
spinlock_t  timing_lock;
#endif

#ifdef CONFIG_HAL_DEBUG
#define _HAL_DEBUG(fmt, args...) printk(KERN_DEBUG fmt, ##args)
/* for send and receive count. */
static unsigned long tx_cnt = 0;
static unsigned long rx_cnt = 0;
#else /* CONFIG_HAL_DEBUG */
#define _HAL_DEBUG(...) do { } while (0)
#endif /* CONFIG_HAL_DEBUG */

//Range check
#define CHECK_EVENT_ADDR_UCCP(x) ((x) >= 0xB7000000 && (x) <= 0xB7FFFFFF)
#define CHECK_EVENT_STATUS_ADDR_UCCP(x) ((x) >= 0xB7000000 && (x) <= 0xB7FFFFFF)
#define CHECK_EVENT_ADDR(x) ((x >= (unsigned int)hpriv->wifi_t0_addr) && (x <= (unsigned int)(hpriv->wifi_t0_addr + HAL_HOST_WIFI_T0_LEN)))
#define CHECK_EVENT_STATUS_ADDR(x) ((x >= (unsigned int)hpriv->wifi_t0_addr) && (x <= (unsigned int)(hpriv->wifi_t0_addr + HAL_HOST_WIFI_T0_LEN)))
#define CHECK_EVENT_LEN(x) (x < 0x5000)
#define CHECK_RX_PKT_CNT(x) ((x) >= 1 && (x) <= 16)
//#define CHECK_SRC_PTR(x, y) ((x) >= (y) && (x) <= (y) + HAL_HOST_UCCP_RAM_LEN)
#define CHECK_PKT_DESC(x) ((x) >= 0 && (x) < 80)//MAX_RX_BUFS

static void
set_host_sys_addr_offset(unsigned long offset)
{
	volatile unsigned long val;

	/* set the offset of HOST_SYS_ADDR_OFFSET */
	val = hpriv->cgn_offset_value | (offset >> WLN_CGN_HOST_SYS_ADDR_SHIFT);

	/* Offset switched */
	writel(val, (void __iomem *)(WIFI_T1_WLN_CGN_OFFSET_ADDR));
}


int reset_hal_params(void)
{
        hpriv->cmd_cnt = COMMAND_START_MAGIC;
        hpriv->event_cnt = 0;
        return 0;
}

static int hal_ready(struct hal_priv *priv)

{
	unsigned int value = 0;
	unsigned long	flags;

	/* Check the ACK register bit */
	spin_lock_irqsave(&priv->uccp_off_lock, flags);
	value =  readl((void __iomem *)(HOST_TO_UCCP_CORE_CMD_ADDR));
	printk(KERN_DEBUG "hal_ready: HOST_TO_UCCP_CORE_CMD_ADDR 0x%x and Value is: 0x%x \n", (unsigned int)HOST_TO_UCCP_CORE_CMD_ADDR , (unsigned int)value);
	spin_unlock_irqrestore(&priv->uccp_off_lock, flags);
	if (value & BIT(UCCP_CORE_HOST_INT_SHIFT))
	{
	printk(KERN_DEBUG "hal_ready: return 0\n");
		return 0;
	}
	else
	{
	printk(KERN_DEBUG "hal_ready: return 1\n");
		return 1;
	}
}
static void tx_tasklet_fn(unsigned long data)
{
	struct hal_priv  *priv = (struct hal_priv *)data;
	struct sk_buff  *skb;
	unsigned int  value = 0;
	unsigned long start_addr;
	struct timeval  tv_start, tv_now;
	long usec_diff=0;
	unsigned long	flags;
	while ((skb = skb_dequeue(&priv->txq))) {
#ifdef CONFIG_HAL_DEBUG
		tx_cnt++;
//		printk(KERN_DEBUG "%s: tx_cnt=%ld cmd_cnt=0x%X event_cnt=0x%X\n", hal_name, tx_cnt, priv->cmd_cnt, priv->event_cnt);
	//	printk(KERN_DEBUG "%s: xmit dump\n", hal_name);
//		print_hex_dump(KERN_DEBUG, " ", DUMP_PREFIX_NONE, 16, 1, skb->data, skb->len, 1);
#endif

		/* getting current time */
		do_gettimeofday(&tv_start);
		while (!hal_ready(priv)) {
			/* acquisition of the elapsed time */
			do_gettimeofday(&tv_now);
			
	printk(KERN_DEBUG "tx_tasklet_fn: getting Current time\n");
			if ((tv_now.tv_sec - tv_start.tv_sec) == 0) {
				usec_diff = tv_now.tv_usec - tv_start.tv_usec;
			} else {
				/* exceeding the second */
				usec_diff = tv_now.tv_usec + (((1000 * 1000) - tv_start.tv_usec) + 1);
			}
			/* checking the 1st Milestone & time-out(1000000usec) */
			if (usec_diff > 1000 * 1000) { 
	printk(KERN_DEBUG "tx_tasklet_fn: usec_diff > 5000 * 1000\n");
				break;
			}

		}
#if 1
	printk(KERN_DEBUG "tx_tasklet_fn: calling second hal_ready\n");
		if (!hal_ready(priv)) {
			printk(KERN_ERR "%s: Interface not ready for 1000 * 1000 us, dropping command.\n", hal_name);
			printk(KERN_DEBUG "%s: Interface not ready for 1000 * 1000 us, dropping command.\n", hal_name);
			dev_kfree_skb_any(skb);
			skb = NULL;
		}
		if (!skb)
			continue;
		
		if (usec_diff > 1000) {
			printk(KERN_ERR "%s: Interface ready took %ld us (more than 1000 us).\n", hal_name, usec_diff);
			printk(KERN_DEBUG "%s: Interface ready took %ld us (more than 1000 us).\n", hal_name, usec_diff);
		}

		spin_lock_irqsave(&priv->uccp_off_lock, flags);
	
		/* write the command buffer in g RAM */
		start_addr = readl((void __iomem *)HAL_GRAM_CMD_START);
#ifdef CONFIG_HAL_DEBUG
		printk(KERN_DEBUG "%s: command address = 0x%08x\n", hal_name, (unsigned int)start_addr);
#endif
		start_addr -= HAL_UCCP_GRAM_BASE;
		start_addr += ((priv->gram_mem_addr)-(priv->shm_offset));

		if ((start_addr < priv->gram_mem_addr) || (start_addr > (priv->gram_mem_addr + HAL_WLAN_GRAM_LEN))) {
			printk(KERN_ERR "%s: Invalid command address 0x%08x	in gram, dropping command.\n", hal_name, (unsigned int)start_addr);
			dev_kfree_skb_any(skb);
			skb = NULL;
			
			spin_unlock_irqrestore(&priv->uccp_off_lock, flags);
			
			continue;
		}
		memcpy((unsigned char *)start_addr, skb->data, skb->len);
		writel(skb->len, (void __iomem *)HAL_GRAM_CMD_LEN);

		spin_unlock_irqrestore(&priv->uccp_off_lock, flags);
		/* JANA Adding this code for debug */
	value =  readl((void __iomem *)(HOST_TO_UCCP_CORE_CMD_ADDR));
	printk(KERN_DEBUG "tx_tasklet_fn: HOST_TO_UCCP_CORE_CMD_ADDR 0x%x and Value is: 0x%x \n", (unsigned int)HOST_TO_UCCP_CORE_CMD_ADDR , (unsigned int)value);
  /* JANA added above is only for dbeug */
 	
		value = (unsigned int) (priv->cmd_cnt);
		value |= 0x7fff0000;
		spin_lock_irqsave(&priv->uccp_off_lock, flags);
		writel(value, (void __iomem *)(HOST_TO_UCCP_CORE_CMD_ADDR));
		spin_unlock_irqrestore(&priv->uccp_off_lock, flags);
		priv->cmd_cnt++;
		dev_kfree_skb_any(skb);
#endif
	}
}

static void hostport_send(struct hal_priv  *priv,
			struct sk_buff   *skb)
{
	skb_queue_tail(&priv->txq, skb);
	tasklet_schedule(&priv->tx_tasklet);
}

static void  hal_send(void      *nwb,
			unsigned char  rcv_mod_id,
			unsigned char  send_mod_id,
			void * dataptr)
{
		struct sk_buff *cmd = (struct sk_buff *)nwb, *skb, *tmp;
	struct sk_buff_head * skb_list;
	struct hal_hdr *hdr;
	unsigned long start_addr, dcp_start_addr;
	unsigned int pkt = 0, desc_id;
	unsigned long flags;
	if (dataptr) {
		hdr = (struct hal_hdr*)cmd->data;
		skb_list = (struct sk_buff_head *) dataptr;
		/* struct of CMD's are hal_data + desc_id + payload_len*/ 
		desc_id = (*(unsigned int *)(cmd->data + HAL_PRIV_DATA_SIZE)) & 0x0000FFFF;
		
		skb_queue_walk_safe(skb_list, skb, tmp)
		{
#ifdef CONFIG_UCCP_DMA_ZONE
			hpriv->hal_tx_data[(desc_id * NUM_FRAMES_IN_TX_DESC) + pkt].data_len = hpriv->tx_buf_info[(desc_id * NUM_FRAMES_IN_TX_DESC) + pkt].dma_buf_len;
			hpriv->hal_tx_data[(desc_id * NUM_FRAMES_IN_TX_DESC) + pkt].address  = hpriv->tx_buf_info[(desc_id * NUM_FRAMES_IN_TX_DESC) + pkt].dma_buf >> 2;
			hpriv->hal_tx_data[(desc_id * NUM_FRAMES_IN_TX_DESC) + pkt].offset   = hpriv->tx_buf_info[(desc_id * NUM_FRAMES_IN_TX_DESC) + pkt].dma_buf & 0x00000003;
#else
			unsigned int payload_len = *(unsigned int *)(cmd->data + HAL_PRIV_DATA_SIZE + 4);
			void __iomem *tx_address = hpriv->tx_base_addr_uccp_host_ram + (((desc_id * NUM_FRAMES_IN_TX_DESC) + pkt) * MAX_DATA_SIZE_2K);

	#ifdef CONFIG_HAL_DEBUG
			printk(KERN_DEBUG "%s: buff dump : len=%d\n", hal_name, payload_len);
			print_hex_dump(KERN_DEBUG, " ", DUMP_PREFIX_NONE, 16, 1, cmd->data, payload_len, 1);
	#endif /* CONFIG_HAL_DEBUG */

			/* copy SKB to the UCCP Area */
			memcpy(tx_address, skb->data, skb->len); 
			hpriv->hal_tx_data[(desc_id * NUM_FRAMES_IN_TX_DESC) + pkt].data_len = skb->len;
			hpriv->hal_tx_data[(desc_id * NUM_FRAMES_IN_TX_DESC) + pkt].offset   = VIRT_TO_PHYS(tx_address) & 0x00000003;
			hpriv->hal_tx_data[(desc_id * NUM_FRAMES_IN_TX_DESC) + pkt].address  = VIRT_TO_PHYS(tx_address) & 0x07FFFFFC;
			_HAL_DEBUG("%s: 0x%08X = VIRT_TO_PHYS(0x%08X))\n", hal_name, (unsigned int)VIRT_TO_PHYS(tx_address), (unsigned int)tx_address);
#endif		
			pkt++;
		}
		/* WRITE TO GRAM: HAL TX DATA Portion*/
		spin_lock_irqsave(&hpriv->uccp_off_lock, flags);
		
		/* write the command buffer in g RAM */
		start_addr = readl((void __iomem *)HAL_GRAM_CMD_START);
#ifdef CONFIG_HAL_DEBUG
		printk(KERN_DEBUG "%s: CMD_TX address = 0x%08x\n", hal_name, (unsigned int)start_addr);
#endif
		start_addr -= HAL_UCCP_GRAM_BASE;
		start_addr += ((hpriv->gram_mem_addr)-(hpriv->shm_offset));

		if ((start_addr < hpriv->gram_mem_addr) || (start_addr > (hpriv->gram_mem_addr + HAL_WLAN_GRAM_LEN))) {
			printk(KERN_ERR "%s: HAL_TX_DATA: Invalid command address 0x%08x in gram, dropping command.\n", hal_name, (unsigned int)start_addr);
			dev_kfree_skb_any(cmd);
			cmd = NULL;
			
			spin_unlock_irqrestore(&hpriv->uccp_off_lock, flags);
			return;	
		}
		dcp_start_addr = HAL_GRAM_TX_DATA_START + (desc_id * TX_DESC_HAL_SIZE);
		memcpy((void *)dcp_start_addr, &hpriv->hal_tx_data[desc_id * NUM_FRAMES_IN_TX_DESC] , TX_DESC_HAL_SIZE);
		spin_unlock_irqrestore(&hpriv->uccp_off_lock, flags);
	} 
	hostport_send(hpriv, nwb);

}

static void rx_tasklet_fn(unsigned long data)
{
		struct hal_priv *priv = (struct hal_priv *)data;
	struct sk_buff  *skb;
	unsigned char *buf;
	unsigned long temp;
	unsigned char *nbuff;
	struct event_hal *evnt;
	struct cmd_hal cmd_rx;
        struct sk_buff *nbuf, *rx_skb, *rfl_skb;
        unsigned char *cmd_data;
	unsigned int payload_length, length, data_length;
	void __iomem *src_ptr;
	int count = 0;
	unsigned int pkt_desc = 0, max_data_size = MAX_DATA_SIZE_2K;
	dma_addr_t dma_buf = 0;
	unsigned long  flags;
	unsigned int event_addr, event_status_addr, event_len;

#ifdef CONFIG_PERF_PROFILING
	struct timeval  tv_start, tv_now, full_tv_start, full_tv_now;
	long usec_diff = 0, full_usec_diff = 0;
#endif
#ifdef CONFIG_UCCP_DMA_ZONE
	struct buf_info *rx_buf_info = NULL;
	
	int result = -1;
#endif
        //long test = 0x62;
		printk(KERN_DEBUG "%s: rx_tasklet_fn\n",hal_name);

	while ((skb = skb_dequeue(&priv->rxq))) {
	
		event_addr = (unsigned int)*((unsigned int *)(skb->cb));
		event_status_addr =  (unsigned int)*((unsigned int *)(skb->cb + 8));
		event_len = (unsigned int)*(unsigned int *)(skb->cb + 4); 
		if( !(CHECK_EVENT_ADDR(event_addr)) || 
		    !(CHECK_EVENT_STATUS_ADDR(event_status_addr)) || 
		    !(CHECK_EVENT_LEN(event_len)) ){ //Range check
		    	printk(KERN_ERR "%s: error!!! wifi_t0_addr = 0x%08x\n", __func__, (unsigned int)hpriv->wifi_t0_addr);
			printk(KERN_ERR "%s: error!!! event_addr = 0x%08x\n", __func__, (unsigned int)(*((unsigned long *)(skb->cb))));
			printk(KERN_ERR "%s: error!!! event_len =%d\n", __func__, (int)(*(unsigned long *)(skb->cb + 4)));
			printk(KERN_ERR "%s: error!!! event_status_addr = 0x%08x\n", __func__, (unsigned int)(*((unsigned long *)(skb->cb + 8))));
			dev_kfree_skb_any(skb);
			continue;
		}
		if( skb->len > *(unsigned long *)(skb->cb + 4) ){//Range check
			printk(KERN_ERR "%s: error!!! skb->len=%d, event_len =%d\n", __func__, skb->len, (int)(*(unsigned long *)(skb->cb + 4)));
			dev_kfree_skb_any(skb);
			continue;
		}
		
		spin_lock_irqsave(&priv->uccp_off_lock, flags);
		temp = *((unsigned long *)(skb->cb));
		buf = skb_put(skb, *(unsigned int *)(skb->cb + 4));
		memcpy(buf, (unsigned char *)temp, skb->len);
		/* Mark the buffer free */
		temp = *((unsigned int *)(skb->cb + 8));
#ifdef CONFIG_HAL_DEBUG
		printk(KERN_DEBUG "%s: Freeing event buffer at 0x%08x\n", hal_name, (unsigned int)temp);
#endif
		*((unsigned long *)temp) = 0;
		
		spin_unlock_irqrestore(&priv->uccp_off_lock, flags);
		
#ifdef CONFIG_HAL_DEBUG
		rx_cnt++;
		printk(KERN_DEBUG "%s: rx_cnt=%ld cmd_cnt=0x%X event_cnt=0x%X\n", hal_name, rx_cnt, priv->cmd_cnt, priv->event_cnt);
		printk(KERN_DEBUG "%s: recv dump\n", hal_name);
		print_hex_dump(KERN_DEBUG, " ", DUMP_PREFIX_NONE, 16, 1, skb->data, skb->len, 1);
#endif
		nbuff = skb->data;
		evnt = (struct event_hal*)nbuff;
                /* Message from HAL after the DMA completion, 
                 * Fetch the buffer addrs from UCCP HOST RAM
		 * Copy them to the skb
                 * Pass them up
		 * Refresh the RX descriptor in firmware
                 */
		if (evnt->hdr.id == 0xffffffff){/*HAL_INTERNAL CMD*/
			memset(&cmd_rx, 0, sizeof(struct cmd_hal));
			if( !CHECK_RX_PKT_CNT(evnt->rx_pkt_cnt) ){//Range check
				printk(KERN_ERR "%s: error!!! rx_pkt_cnt=%d\n", __func__, evnt->rx_pkt_cnt);
				dev_kfree_skb_any(skb);
				continue;
            		}
#ifdef CONFIG_PERF_PROFILING
			do_gettimeofday(&full_tv_start);
			/*HAL Profile Stat: Rx Packets per HAL internal Event*/
			rx_pkts_halint_event[rx_pkt_index] = evnt->rx_pkt_cnt;
			rx_pkt_index = (rx_pkt_index + 1)%20;
#endif			
			for (count = 0; count < evnt->rx_pkt_cnt; count++) {
				pkt_desc = evnt->rx_pkt_desc[count];
				if( !CHECK_PKT_DESC(pkt_desc) ){//Range check
					printk(KERN_ERR "%s: error!!! pkt_desc=%d\n", __func__, pkt_desc);
					/* Drop all the remaining buffers: As per Design
					 * They will not be reclaimed by FW.
					 */
					break;
			        }
				if (pkt_desc >= MAX_RX_BUFS_2K) 
					max_data_size = MAX_DATA_SIZE_12K;
#ifdef CONFIG_UCCP_DMA_ZONE
				if (hpriv->rx_buf_info == NULL)
					break;

				rx_buf_info = hpriv->rx_buf_info + pkt_desc;

				if (rx_buf_info == NULL)
					break;

				dma_unmap_single(NULL,
						 rx_buf_info->dma_buf,
						 rx_buf_info->dma_buf_len,
						 DMA_FROM_DEVICE);

				src_ptr = (void __iomem *)phys_to_virt(rx_buf_info->dma_buf);
#else

				src_ptr = hpriv->rx_base_addr_uccp_host_ram + 
					  (pkt_desc * max_data_size);

				dma_buf = VIRT_TO_PHYS(src_ptr);
#endif

#ifdef CONFIG_HAL_DEBUG
				printk(KERN_DEBUG "%s: dma_buf = 0x%08X\n", hal_name, (unsigned int)dma_buf);
				printk(KERN_DEBUG "%s: src_ptr dump : size=200\n", hal_name);
				print_hex_dump(KERN_DEBUG, " ", DUMP_PREFIX_NONE, 16, 1, src_ptr, 200, 1);
#endif

				/*offset in UMAC_LMAC_MSG_HDR, points to payload_length*/
				payload_length = *(((unsigned int *) src_ptr) + 3); /* 802.11hdr + payload Len*/
				length = *(((unsigned int *)src_ptr) + 5); /* Control Info Len*/
				data_length = payload_length + length; /* Complete Data len to be copied */

				_HAL_DEBUG("%s: payload_length=%d(0x%x) length=%d(0x%x) data_length=%d(0x%x)\n"
					, hal_name, payload_length, payload_length, length, length, data_length, data_length);

				if (data_length > max_data_size ) {
						printk(KERN_ERR "Max length exceeded, dumping the event.\n");
						print_hex_dump(KERN_ERR, " ", DUMP_PREFIX_NONE, 16, 1, (struct sk_buff *)nbuff, ((struct sk_buff *)nbuff)->len, 1);
						/* Do not send the packet UP, just refill the buffer 
						 * and give it to HW, for non-DMA case give the same buffer.
						 */
						#ifdef CONFIG_UCCP_DMA_ZONE
						/* Replenish the consumed SKB */
						result = init_rx_buf(pkt_desc, max_data_size, &dma_buf);

						if(result) {
								printk(KERN_ERR "%s Failed to "
									   "initialize RX buf %d\n",
									   hal_name, pkt_desc);
								/*TODO: deinit*/
								return;
						}
						#endif
						cmd_rx.rx_pkt_data.rx_pkt_cnt++;
						cmd_rx.rx_pkt_data.rx_pkt[count].rx_pkt_desc = evnt->rx_pkt_desc[count];
						cmd_rx.rx_pkt_data.rx_pkt[count].rx_pkt_ptr  = dma_buf;
						continue;
				}
				
#ifdef CONFIG_UCCP_DMA_ZONE
				if(rx_buf_info->dma_buf_priv) {
					if (rx_buf_info->skb) {
						rx_skb = rx_buf_info->skb;

						memcpy(skb_put(rx_skb, 
							       data_length), 
						       src_ptr, 
						       data_length);
					} 
					else {
						alloc_skb_priv_runtime++;
						rx_skb = alloc_skb(data_length, 
								   GFP_KERNEL);
						
						if (rx_skb) {
							memcpy(skb_put(rx_skb, 
								       data_length), 
							       src_ptr, 
							       data_length);
						} else {
							alloc_skb_failures++;
						}
					}
				}
				else {
					rx_skb = rx_buf_info->skb;

					skb_put(rx_skb, data_length);
				}

				if(rx_skb)
					skb_queue_tail(&hpriv->refillq, rx_skb);

				/* Replenish the consumed SKB */
				result = init_rx_buf(pkt_desc, max_data_size, &dma_buf);

				if(result) {
					printk(KERN_ERR "%s Failed to "
					       "initialize RX buf %d\n", 
					       hal_name, pkt_desc);
					/*TODO: deinit*/
					return;
				}	
#else
				rx_skb = alloc_skb(data_length, GFP_ATOMIC);
				/*If allocation fails, drop the packet, continue*/
				if (rx_skb) {
					memcpy(skb_put(rx_skb, data_length), src_ptr,data_length);
					skb_queue_tail(&hpriv->refillq, rx_skb);
				} else {
					alloc_skb_failures++;
				}
#endif
	        	        cmd_rx.rx_pkt_data.rx_pkt_cnt++;
		                cmd_rx.rx_pkt_data.rx_pkt[count].rx_pkt_desc = evnt->rx_pkt_desc[count];
                	     	cmd_rx.rx_pkt_data.rx_pkt[count].rx_pkt_ptr  = dma_buf;
				
			}
			if (cmd_rx.rx_pkt_data.rx_pkt_cnt != 0) {
				cmd_rx.hdr.id = 0xffffffff;
				/* inform HAL about the newly allocated buffers*/
				nbuf = alloc_skb(sizeof(struct cmd_hal), GFP_ATOMIC);
				if(!nbuf) {
					printk(KERN_ERR "%s out of memory\n", hal_name);
					/*TODO: deinit*/
					return;
				}
				cmd_data = skb_put(nbuf, sizeof(struct cmd_hal));
				memcpy(cmd_data, (unsigned char*)&cmd_rx, sizeof(struct cmd_hal));			
				hostport_send(hpriv, nbuf);
			}

#ifdef CONFIG_PERF_PROFILING
			do_gettimeofday(&full_tv_now);

			if ((full_tv_now.tv_sec - full_tv_start.tv_sec) == 0) {
					full_usec_diff = full_tv_now.tv_usec - full_tv_start.tv_usec;
			} else {
					/* exceeding the second */
					full_usec_diff = full_tv_now.tv_usec + (((1000 * 1000) - full_tv_start.tv_usec) + 1);
			}
			spin_lock_irqsave(&timing_lock, flags);
			halint_event_handling_time[halint_handling_index] = full_usec_diff;
			halint_handling_index= (halint_handling_index+ 1)%20;
			spin_unlock_irqrestore(&timing_lock,flags);
			/*Start the Timer for RCV Handler Profiling*/
			do_gettimeofday(&tv_start);
#endif
			/*As we refilled the buffers, now pass them UP*/
			while ((rfl_skb = skb_dequeue(&hpriv->refillq)))
				priv->rcv_handler(rfl_skb, LMAC_MOD_ID);
#ifdef CONFIG_PERF_PROFILING
			do_gettimeofday(&tv_now);

			if ((tv_now.tv_sec - tv_start.tv_sec) == 0) {
					usec_diff = tv_now.tv_usec - tv_start.tv_usec;
			} else {
					/* exceeding the second */
					usec_diff = tv_now.tv_usec + (((1000 * 1000) - tv_start.tv_usec) + 1);
			}
			spin_lock_irqsave(&timing_lock, flags);
			rcv_hdlr_time[rcv_hdlr_index] = usec_diff;
			rcv_hdlr_index = (rcv_hdlr_index + 1)%20;
			spin_unlock_irqrestore(&timing_lock, flags);
#endif
			/*Internal CMD, Free it*/
			dev_kfree_skb_any(skb);
		} else	{	/* MSG from LMAC, non-data*/
			priv->rcv_handler(skb, LMAC_MOD_ID);
                }
	}
	return;
}


static void hal_register_callback(msg_handler        handler,
				unsigned char      mod_id)
{
	hpriv->rcv_handler = handler;
}


#ifdef IMG_PCIE_USE_POLLING
static int __init tst_init(void);
static void int_tasklet_fn(unsigned long data)
{
	unsigned int         value;
	//unsigned long        event_addr, event_status_addr, event_len;
	unsigned char        spurious;
	//struct sk_buff       *skb;
	//unsigned long        flags;
	//int isError=0;

	spurious = 0;
		printk(KERN_DEBUG "%s: interrupt tasklet handler\n",hal_name);
//		printk(KERN_INFO "interrupt tasklet handler\n");
#if 1
		value = readl((void __iomem *)(UCCP_CORE_TO_HOST_CMD_ADDR));
		if(!(value & 0x80000000))
		{
			printk(KERN_DEBUG "%s: No Interrupt from MCCP\n",hal_name);
#ifdef IMG_PCIE_USE_POLLING
			int_poll_timer.expires = jiffies + 3 * HZ;
			add_timer(&int_poll_timer);
#endif
		  	return ;
		}
	value = 0;
	value =  readl((void __iomem *)(TCF_INT_STATUS_ADDR ));
	printk(KERN_DEBUG "int_tasklet_handler tcf_int-status value: 0x%08x\n", value);
		printk(KERN_DEBUG "%s: >>>>>>>>>>>>>>>>>>>>>>  Interrupt rcvd from MCCP\n",hal_name);
		value = 0x80000000;
		writel(*((unsigned long *)&(value)), (void __iomem *)(HOST_TO_UCCP_CORE_ACK_ADDR ));
#ifdef IMG_PCIE_USE_POLLING
		add_timer(&int_poll_timer);
#endif
#endif
   return;
}
#endif

#ifdef IMG_PCIE_USE_POLLING
static irqreturn_t hal_irq_handler(unsigned long data);
static int __init tst_init(void)
{
	int delay = 3;

	printk(KERN_INFO "Timer Init called");
#if 1
	init_timer_on_stack(&int_poll_timer);

	int_poll_timer.expires = jiffies + delay * HZ;
        int_poll_timer.data = 0;
       // int_poll_timer.function = int_tasklet_fn;
        int_poll_timer.function = hal_irq_handler;

	add_timer(&int_poll_timer);
#endif
	return 0;

}
#endif

#ifdef IMG_PCIE_USE_POLLING
static irqreturn_t hal_irq_handler(unsigned long data)
#else
static irqreturn_t hal_irq_handler(int irq, void  *p)
#endif
{

	unsigned int         value;
	/*JANA changed from unsigned long tounsigned int - need to comeup with clear fix */
	unsigned int        event_addr, event_status_addr, event_len;
	unsigned char        spurious;
	struct sk_buff       *skb;
#ifdef IMG_PCIE_USE_POLLING
	struct hal_priv      *priv = (struct hal_priv *)hpriv;
#else
	struct hal_priv      *priv = (struct hal_priv *)p;
#endif
	unsigned long        flags;
#ifdef CONFIG_PERF_PROFILING
	long usec_diff;
	struct timeval  tv_start, tv_now;
#endif
	int isError=0;
	spurious = 0;

	printk(KERN_DEBUG "%s: hal_irq_handler START \n",hal_name);

	spin_lock_irqsave(&priv->uccp_off_lock, flags);
	value = readl((void __iomem *)(UCCP_CORE_TO_HOST_CMD_ADDR)); 
	spin_unlock_irqrestore(&priv->uccp_off_lock, flags);
	if(!(value & 0x80000000))
	{
		printk(KERN_DEBUG "%s: No Interrupt from MCCP\n",hal_name);
#ifdef IMG_PCIE_USE_POLLING
		int_poll_timer.expires = jiffies + 3 * HZ;
		add_timer(&int_poll_timer);
#endif
	  	return IRQ_NONE;
	}
	value = (value & 0x7fffffff);
	printk(KERN_DEBUG "%s: Event_Count %d\n",hal_name, priv->event_cnt);

	if (value == (0x7fff0000 | priv->event_cnt)) {
#ifdef CONFIG_PERF_PROFILING
		do_gettimeofday(&tv_start);
#endif
		spin_lock_irqsave(&priv->uccp_off_lock, flags);
		
		event_addr = (unsigned int)readl((void __iomem *)HAL_GRAM_EVENT_START);
		event_status_addr = (unsigned int)readl((void __iomem *)(HAL_GRAM_EVENT_START + 4));
		event_len = (unsigned int)readl((void __iomem *)(HAL_GRAM_EVENT_START + 8));
		if( !(CHECK_EVENT_ADDR_UCCP(event_addr)) || 
		    !(CHECK_EVENT_STATUS_ADDR_UCCP(event_status_addr)) || 
		    !CHECK_EVENT_LEN(event_len) ){ //Range check
			printk(KERN_ERR "%s: error!!! event_addr = 0x%08x\n", __func__, (unsigned int)event_addr);
			printk(KERN_ERR "%s: error!!! event_len =%d\n", __func__, (int)event_len);
			printk(KERN_ERR "%s: error!!! event_status_addr = 0x%08x\n", __func__, (unsigned int)event_status_addr);
			skb = NULL;
			isError = 1;
		}

#ifdef CONFIG_HAL_DEBUG
		printk(KERN_DEBUG "%s: event address = 0x%08x\n", hal_name, (unsigned int)event_addr);
		printk(KERN_DEBUG "%s: event status address = 0x%08x\n", hal_name, (unsigned int)event_status_addr);
		printk(KERN_DEBUG "%s: event len = %d\n", hal_name, (int)event_len);
#endif
		
		spin_unlock_irqrestore(&priv->uccp_off_lock, flags);

		event_addr -= HAL_UCCP_GRAM_BASE;
		event_status_addr -= HAL_UCCP_GRAM_BASE;
		event_addr += ((priv->gram_mem_addr) - (priv->shm_offset));
		event_status_addr += ((priv->gram_mem_addr) - (priv->shm_offset));
#ifdef CONFIG_HAL_DEBUG
		printk(KERN_DEBUG "%s: event address = 0x%08x\n", hal_name, (unsigned int)event_addr);
		printk(KERN_DEBUG "%s: event status address = 0x%08x\n", hal_name, (unsigned int)event_status_addr);
		printk(KERN_DEBUG "%s: event len = %d\n", hal_name, (int)event_len);
#endif
		if(!isError){
		skb = dev_alloc_skb(event_len);
		}
		if (!skb) {
			printk(KERN_ERR "%s: out of memory\n", hal_name);
			*((unsigned long *)event_status_addr) = 0;
		} else {
			/* JANA changed unsigned long to unsigned int */
			*(unsigned int *)(skb->cb) = (unsigned int)event_addr;		/* address of event payload */
			*(unsigned int *)(skb->cb + 4) = (unsigned int)event_len;		/* length of event payload */
			*(unsigned int *)(skb->cb + 8) = (unsigned int)event_status_addr;	/* address to mark free */
			skb_queue_tail(&priv->rxq, skb);
			tasklet_schedule(&priv->rx_tasklet);
		}
		priv->event_cnt++;
	} else {
			spurious = 1;
	}

	if (!spurious) {
		/* Clear the uccp interrupt */
		value = 0;
		value |= BIT(UCCP_CORE_INT_CLR_SHIFT);
		spin_lock_irqsave(&priv->uccp_off_lock, flags);
		writel(*((unsigned long   *)&(value)), (void __iomem *)(HOST_TO_UCCP_CORE_ACK_ADDR));
		spin_unlock_irqrestore(&priv->uccp_off_lock, flags);
	} else {
		printk(KERN_ERR "%s: Spurious interrupt received\n", hal_name);

	}
#ifdef CONFIG_PERF_PROFILING
	do_gettimeofday(&tv_now);

	if ((tv_now.tv_sec - tv_start.tv_sec) == 0) {
			usec_diff = tv_now.tv_usec - tv_start.tv_usec;
	} else {
			/* exceeding the second */
			usec_diff = tv_now.tv_usec + (((1000 * 1000) - tv_start.tv_usec) + 1);
	}
	spin_lock_irqsave(&timing_lock, flags);
	irq_timestamp[irq_ts_index] = usec_diff;
	irq_ts_index = (irq_ts_index + 1)%20;
	spin_unlock_irqrestore(&timing_lock, flags);
#endif
	/* JANA - PCIE Interrupt Status clear on TCF */
	value = 0;
	value =  readl((void __iomem *)(TCF_INT_STATUS_ADDR ));
	printk(KERN_DEBUG "irq_handler tcf_int-status value: 0x%x\n", value);

	value = 0;
	value = BIT(TCF_INT_CLEAR_SHIFT);
	writel(*((unsigned long *)&(value)), (void __iomem *)(TCF_INT_CLEAR_ADDR ));
	/* JANA Added these two lines to make it Polling mode */

#ifdef IMG_PCIE_USE_POLLING
	int_poll_timer.expires = jiffies + 3 * HZ; /* JANA */
	add_timer(&int_poll_timer); /* JANA */
#endif

	printk(KERN_DEBUG "%s: hal_irq_handler END \n",hal_name);
	return IRQ_HANDLED;
}

static void hal_enable_int(void  *p)
{
	unsigned int   value = 0;
	unsigned long  flags;

	spin_lock_irqsave(&hpriv->uccp_off_lock, flags);
	
	/* Set external pin irq enable for host_irq and uccp_irq */
	value = readl((void __iomem *)UCCP_CORE_INT_ENAB_ADDR);
	value |= BIT(UCCP_CORE_INT_IRQ_ENAB_SHIFT);
	writel(*((unsigned long   *)&(value)), (void __iomem *)(UCCP_CORE_INT_ENAB_ADDR));

	/* JANA NOTE: bellow code to read and display */
	value = 0;
	value =  readl((void __iomem *)(UCCP_CORE_INT_ENAB_ADDR));
	printk(KERN_DEBUG "hal_enable_int: UCCP_CORE_INT_ENAB_ADDR 0x%x and Value is: 0x%x \n", (unsigned int)UCCP_CORE_INT_ENAB_ADDR , (unsigned int)value);
	/* JANA NOTE - END */
	/* Enable raising uccp_int when UCCP_INT = 1 */
	value = 0;
	value = BIT(UCCP_CORE_INT_EN_SHIFT);
	writel(*((unsigned long *)&(value)), (void __iomem *)(UCCP_CORE_INT_ENABLE_ADDR));

	/* JANA NOTE: bellow code to read and display to confirm */
	value = 0;
	value =  readl((void __iomem *)(UCCP_CORE_INT_ENABLE_ADDR));
	printk(KERN_DEBUG "hal_enable_int: UCCP_CORE_INT_ENABLE_ADDR0x%x and Value is: 0x%x \n", (unsigned int)UCCP_CORE_INT_ENABLE_ADDR, (unsigned int)value);
	/* JANA NOTE - END */


	spin_unlock_irqrestore(&hpriv->uccp_off_lock, flags);

	return;
}


static void hal_disable_int(void  *p)
{
	unsigned int   value = 0;
	unsigned long  flags;

	spin_lock_irqsave(&hpriv->uccp_off_lock, flags);
#if 1 
	/* Reset external pin irq enable for host_irq and uccp_irq */
	value = readl((void __iomem *)UCCP_CORE_INT_ENAB_ADDR);
	value &= ~(BIT(UCCP_CORE_INT_IRQ_ENAB_SHIFT));
	writel(*((unsigned long   *)&(value)), (void __iomem *)(UCCP_CORE_INT_ENAB_ADDR));

	/* Disable raising uccp_int when UCCP_INT = 1 */
	value = 0;
	value &= ~(BIT(UCCP_CORE_INT_EN_SHIFT));
	writel(*((unsigned long *)&(value)), (void __iomem *)(UCCP_CORE_INT_ENABLE_ADDR));

#if 0
	/* Enable PCIE Interrupts  by enabling TCF interrupt control registers*/
	value = 0;
	value |= BIT(TCF_INT_CLEAR_SHIFT);
	writel(*((unsigned long *)&(value)), (void __iomem *)(TCF_INT_CLEAR_ADDR));
#endif
#endif
	spin_unlock_irqrestore(&hpriv->uccp_off_lock, flags);

	return;
}

#ifdef CONFIG_PERF_PROFILING
static int ulong_cmp( const void * a, const void *b) {
	return *(unsigned long*)a -*(unsigned long*)b; 
}
static int avg_array(unsigned long *arr, unsigned int max_index ) {
	unsigned int index;
	unsigned int avg = 0;

	if (!max_index) {
		return 0;
	}
	for (index = 0; index < max_index; index++) {
		//printk("Error, max_index 0\n");
		avg += arr[index];
	}
	return avg/max_index;
}

static int max_array(unsigned long *arr, unsigned int max_index ) {
	sort(arr, max_index, sizeof(unsigned long), ulong_cmp, NULL); 
	return arr[max_index-1];
}
#endif
static int proc_read_hal_stats(struct seq_file *m, void *v) {
#ifdef CONFIG_PERF_PROFILING
	int index, max_index = 20;
	seq_printf(m, "************* Host HAL Stats ***********\n");
	seq_printf(m, "IRQ TIME: AVG: %d, MAX: %d\n",avg_array(irq_timestamp, 20), max_array(irq_timestamp, 20));
	for (index = 0; index < max_index; index++) {
		seq_printf(m, "IRQ[%d] = %ld\n", index, irq_timestamp[index]);
	}
	seq_printf(m, "RCV Handler TIME: AVG: %d, MAX: %d\n",avg_array(rcv_hdlr_time, 20), max_array(rcv_hdlr_time, 20));
	for (index = 0; index < max_index; index++) {
		seq_printf(m, "RH[%d] = %ld\n", index, rcv_hdlr_time[index]);
	}
	seq_printf(m, "Packetx Rx with HAL Internal: AVG: %d, MAX: %d\n",avg_array(rx_pkts_halint_event, 20), max_array(rx_pkts_halint_event, 20));
	for (index = 0; index < max_index; index++) {
		seq_printf(m, "RXPKT[%d] = %ld\n", index, rx_pkts_halint_event[index]);
	}
	seq_printf(m, "HAL Internal Event Handling Time: AVG: %d, MAX: %d\n",avg_array(halint_event_handling_time, 20), max_array(halint_event_handling_time, 20));
	for (index = 0; index < max_index; index++) {
		seq_printf(m, "HALINT[%d] = %ld\n", index, halint_event_handling_time[index]);
	}
#endif
	seq_printf(m, "Alloc SKB Failures: %d\n", alloc_skb_failures);
	seq_printf(m, "Alloc SKB in 60 MB DMA Region  %d\n", alloc_skb_dma_region);
	seq_printf(m, "Alloc SKB in Priv 4 MB Region: %d\n", alloc_skb_priv_region);
	seq_printf(m, "Alloc SKB Run time: %d\n", alloc_skb_priv_runtime);
	return 0;
}
static int proc_open_hal_stats(struct inode *inode, struct file *file) {
	return single_open(file, proc_read_hal_stats, NULL); }

static const struct file_operations params_fops_hal_stats = {
	.open = proc_open_hal_stats,
	.read = seq_read,
	.llseek = seq_lseek,
	.write = NULL,
	.release = single_release
};
static int hal_proc_init(struct proc_dir_entry *hal_proc_dir_entry)
{
	struct proc_dir_entry *entry;
	int err = 0;

	entry = proc_create("hal_stats", 0444, hal_proc_dir_entry,
			&params_fops_hal_stats);
	if (!entry) {
		printk(KERN_ERR "Failed to create HAL proc entry\n");
		err = -ENOMEM;
	}
	return err;
}
#ifdef CONFIG_PERF_PROFILING
static void stats_timer_expiry(unsigned long data) {
	if (alloc_skb_dma_region) {
		printk("Alloc SKB in 60 MB DMA Region  %d\n", alloc_skb_dma_region);
		alloc_skb_dma_region=0;
	}
	if (alloc_skb_priv_region) {
		printk("Alloc SKB in Priv 4 MB Region: %d\n", alloc_skb_priv_region);
		alloc_skb_priv_region=0;
	}
	if (alloc_skb_failures) {
		printk("Alloc SKB Failures: %d\n", alloc_skb_failures);
		alloc_skb_failures=0;
	}
	if (alloc_skb_priv_runtime) {
		printk("Alloc SKB Run time: %d\n", alloc_skb_priv_runtime);
		alloc_skb_priv_runtime=0;
	}

	mod_timer(&stats_timer, jiffies + msecs_to_jiffies(1000));
}
#endif
	
	
	
	
	
int hal_start(struct proc_dir_entry *main_dir_entry) 
{
	unsigned int value = 0;

	printk(KERN_DEBUG "%s: hal_start START\n",__func__);
#ifdef CONFIG_PERF_PROFILING
	init_timer(&stats_timer);	
	stats_timer.function = stats_timer_expiry;
	stats_timer.data = (unsigned long) NULL;
	mod_timer(&stats_timer, jiffies + msecs_to_jiffies(1000));
#endif
	hal_proc_init(main_dir_entry);	

	/* JANA NOTE: bellow code to enable PCIE interrupt */
	/* Enable PCIE Interrupts  by enabling TCF interrupt control registers*/
#if 1
	value = 0;
	value = BIT(TCF_INT_ENABLE_SHIFT);
	value |= BIT(TCF_INT_MASTER_ENABLE_SHIFT);
	writel(*((unsigned long *)&(value)), (void __iomem *)(TCF_INT_ENABLE_ADDR ));
#endif

	/* JANA - this code for debug */
	value = 0;
	value =  readl((void __iomem *)(TCF_INT_ENABLE_ADDR ));
	printk(KERN_DEBUG "hal_enable_int: TCF_INT_ENABLE_ADDR 0x%x and Value is: 0x%x \n", (unsigned int)TCF_INT_ENABLE_ADDR , (unsigned int)value);
  /* JANA added above is only for dbug */

	/* Enable host_int and uccp_int */
	hal_enable_int(NULL);
	return 0;
}

int hal_stop(struct proc_dir_entry *main_dir_entry) {
	printk(KERN_DEBUG "%s: hal_stop START\n",__func__);
	/*This is created in hal_start*/
	remove_proc_entry("hal_stats", main_dir_entry);
	/* Disable host_int and uccp_irq */
	hal_disable_int(NULL);
	return 0;
}

/*unmap and release all resoruces*/
static int cleanup_all_resources(void) {

	/* unmap UCCP memory */
	//iounmap((void __iomem *)hpriv->uccp_mem_addr);
	//release_mem_region(HAL_HOST_UCCP_BASE, HAL_HOST_UCCP_LEN);
	/* unmap GRAM */
	//iounmap((void __iomem *)hpriv->gram_mem_addr);
	//release_mem_region(HAL_WLAN_GRAM_START, HAL_WLAN_GRAM_LEN);
	/* unmap UCCP Host RAM */
	printk(KERN_DEBUG "%s: cleanup_all_resources START\n",__func__);
#ifdef CONFIG_UCCP_DMA_ZONE
	if (hpriv->base_addr_uccp_host_ram) {
		kfree(hpriv->base_addr_uccp_host_ram);
		hpriv->base_addr_uccp_host_ram = NULL;
	}
#else
	//iounmap(hpriv->base_addr_uccp_host_ram);
	//release_mem_region(HAL_HOST_UCCP_RAM_START, HAL_HOST_UCCP_RAM_LEN);
#endif
	//iounmap(hal_pcie_base_addr);
	hpriv->base_addr_uccp_host_ram = NULL;
	kfree(hpriv);
	return 0;
}

static int hal_deinit(struct pci_dev *pdev)
{
	struct sk_buff *skb;
	printk(KERN_DEBUG "%s: hal_deinit START\n",__func__);

	_uccp420wlan_80211if_exit();

	/* Free irq line */
	free_irq(pdev->irq, hpriv);

	/* Kill the HAL tasklet */
	tasklet_kill(&hpriv->tx_tasklet);
	tasklet_kill(&hpriv->rx_tasklet);
	tasklet_kill(&hpriv->int_tasklet);


	while ((skb = skb_dequeue(&hpriv->rxq)))
		dev_kfree_skb_any(skb);
	while ((skb = skb_dequeue(&hpriv->txq)))
		dev_kfree_skb_any(skb);

#ifdef IMG_PCIE_USE_POLLING
	del_timer(&int_poll_timer);
#endif
	cleanup_all_resources();
	return 0;
}

static int hal_init(struct pci_dev *pdev)
{
	printk(KERN_DEBUG "%s: hal_init START\n",__func__);


	hpriv->shm_offset =  shm_offset;

	if (hpriv->shm_offset != HAL_SHARED_MEM_OFFSET)
		printk(KERN_DEBUG "%s: Using shared memory offset 0x%lx\n", hal_name, hpriv->shm_offset);
		printk(KERN_DEBUG "hal_init: uccp_mem_addr 0x%lx\n",hpriv->uccp_mem_addr);
		printk(KERN_DEBUG "hal_init: gram_mem_addr 0x%lx\n",hpriv->gram_mem_addr);
		printk(KERN_DEBUG "hal_init: tcf_reg_base_addr 0x%lx\n",hpriv->tcf_reg_base_addr);

#ifdef CONFIG_UCCP_DMA_ZONE
	printk(KERN_DEBUG "%s: hal_init CONFIG_UCCP_DMA_ZONE\n");

	hpriv->base_addr_uccp_host_ram = kmalloc(HAL_HOST_UCCP_RAM_LEN, 
						 GFP_DMA);

	if (!hpriv->base_addr_uccp_host_ram) {
		printk(KERN_ERR "%s: Alloc for UCCP DMA area failed\n",
		       __func__);
		iounmap((void __iomem *)hpriv->uccp_mem_addr);
		//release_mem_region(HAL_HOST_UCCP_BASE, HAL_HOST_UCCP_LEN);
		iounmap((void __iomem *)hpriv->gram_mem_addr);
		//release_mem_region(HAL_WLAN_GRAM_START, HAL_WLAN_GRAM_LEN);
		kfree(hpriv);
		return -ENOMEM;
	} 

#endif

	/* Register irq handler */
#ifdef IMG_PCIE_USE_POLLING
#else
	//printk(KERN_DEBUG "hal_int request_irq :Irq number: %d\n",pcie_int_line);
	printk(KERN_DEBUG "hal_int request_irq :Irq number: %d\n",pdev->irq);
	if (request_irq(pdev->irq, hal_irq_handler, IRQF_SHARED, "wlan", hpriv) != 0) {
		printk(KERN_ERR "%s: Unable to register the Interrupt handler with kernel\n", hal_name);
		cleanup_all_resources();
		return -ENOMEM;
	}
#endif
	/*Allocate space do update data pointers to DCP*/
	hpriv->hal_tx_data = kzalloc((NUM_TX_DESC * NUM_FRAMES_IN_TX_DESC * sizeof(struct hal_tx_data)), 
			     GFP_KERNEL);
	/* Intialize HAL tasklets */
	tasklet_init(&hpriv->tx_tasklet, tx_tasklet_fn, (unsigned long)hpriv);
	tasklet_init(&hpriv->rx_tasklet, rx_tasklet_fn, (unsigned long)hpriv);
	tasklet_init(&hpriv->int_tasklet, hal_irq_handler, (unsigned long)hpriv);

	skb_queue_head_init(&hpriv->rxq);
	skb_queue_head_init(&hpriv->txq);
	skb_queue_head_init(&hpriv->refillq);
#ifdef CONFIG_PERF_PROFILING
	spin_lock_init(&timing_lock);
#endif
	spin_lock_init(&hpriv->uccp_off_lock);

	if (_uccp420wlan_80211if_init() < 0) {
		printk(KERN_ERR "%s: wlan_init failed\n", hal_name);
		cleanup_all_resources();
		return -ENOMEM;
	}

	hpriv->cmd_cnt = COMMAND_START_MAGIC;
	hpriv->event_cnt = 0;

#ifdef IMG_PCIE_USE_POLLING
	tst_init(); /* JANA - Polling for interrupt */
#endif
	printk(KERN_DEBUG "%s: hal_init END\n",__func__);
	return 0;

}

static void hal_deinit_bufs(void)
{
#ifdef CONFIG_UCCP_DMA_ZONE
	int i = 0, j = 0;
	tasklet_disable(&hpriv->rx_tasklet);
	if (hpriv->rx_buf_info) {
		for (i = 0; i < hpriv->rx_bufs_2k + hpriv->rx_bufs_12k; i++) {
			if (hpriv->rx_buf_info[i].dma_buf) {
				dma_unmap_single(NULL, 
						 hpriv->rx_buf_info[i].dma_buf,
						 hpriv->rx_buf_info[i].dma_buf_len,
						 DMA_FROM_DEVICE);
				hpriv->rx_buf_info[i].dma_buf = 0;
				hpriv->rx_buf_info[i].dma_buf_len = 0;
			}

			if (hpriv->rx_buf_info[i].skb) {
				kfree_skb(hpriv->rx_buf_info[i].skb);
				hpriv->rx_buf_info[i].skb = NULL;
			}
		}

		kfree(hpriv->rx_buf_info);
		hpriv->rx_buf_info = NULL;
	}

	if (hpriv->tx_buf_info) {
		for (i = 0; i < hpriv->tx_bufs; i++) {
			for (j = 0; i < NUM_FRAMES_IN_TX_DESC; i++) {
				if (hpriv->tx_buf_info[i + j].dma_buf) {
					dma_unmap_single(NULL, 
							 hpriv->tx_buf_info[i + j].dma_buf,
							 hpriv->tx_buf_info[i + j].dma_buf_len,
							 DMA_TO_DEVICE);
					hpriv->tx_buf_info[i + j].dma_buf = 0;
					hpriv->tx_buf_info[i + j].dma_buf_len = 0;
				}
			}
		}

		kfree(hpriv->tx_buf_info);
		hpriv->tx_buf_info = NULL;
	}
	tasklet_enable(&hpriv->rx_tasklet);
#endif

	return;
}


static int hal_init_bufs(unsigned int tx_bufs, unsigned int rx_bufs_2k, unsigned int rx_bufs_12k, unsigned int max_data_size )
{
	struct cmd_hal cmd_rx;
	struct sk_buff *nbuf = NULL;
	unsigned int count = 0, cmd_count = 0, pkt_desc = 0;
	dma_addr_t dma_buf = 0;
	unsigned int cmd_buf_count = ((rx_bufs_2k + rx_bufs_12k)/MAX_RX_BUF_PTR_PER_CMD);
#ifdef CONFIG_UCCP_DMA_ZONE
	int result = -1;
#else
	void __iomem *src_ptr = NULL;
#endif

	if (max_data_size == 0) 
		max_data_size = MAX_DATA_SIZE_2K;
	hpriv->tx_bufs = tx_bufs;
	hpriv->rx_bufs_2k = rx_bufs_2k;
	hpriv->rx_bufs_12k = rx_bufs_12k;
	hpriv->max_data_size = max_data_size;
	hpriv->tx_base_addr_uccp_host_ram = hpriv->base_addr_uccp_host_ram;
	hpriv->rx_base_addr_uccp_host_ram = hpriv->base_addr_uccp_host_ram + (tx_bufs * NUM_FRAMES_IN_TX_DESC * MAX_DATA_SIZE_2K);

	if (((tx_bufs * NUM_FRAMES_IN_TX_DESC * MAX_DATA_SIZE_2K) + ((rx_bufs_2k * max_data_size + rx_bufs_12k * MAX_DATA_SIZE_12K))) > HAL_HOST_UCCP_RAM_LEN) {
		printk(KERN_ERR "%s Cannot accomodate tx_bufs: %d, frames/desc: %d and rx_bufs_2k: %d rx_bufs_12k: %d in %d UCCP Host RAM\n", 
		    		hal_name, tx_bufs, NUM_FRAMES_IN_TX_DESC, rx_bufs_2k, rx_bufs_12k, HAL_HOST_UCCP_RAM_LEN);
		goto err;
	}

#ifdef CONFIG_UCCP_DMA_ZONE
	hpriv->rx_buf_info = kzalloc(((rx_bufs_2k + rx_bufs_12k) * sizeof(struct buf_info)), 
				     GFP_KERNEL);

	if (!hpriv->rx_buf_info) {
		printk(KERN_ERR "%s out of memory\n", hal_name);
		goto err;
	}	

	hpriv->tx_buf_info = kzalloc((tx_bufs * NUM_FRAMES_IN_TX_DESC * sizeof(struct buf_info)), 
				     GFP_KERNEL);

	if (!hpriv->tx_buf_info) {
		printk(KERN_ERR "%s out of memory\n", hal_name);
		goto err;
	}
	memset(hpriv->tx_buf_info, 0, (tx_bufs * NUM_FRAMES_IN_TX_DESC * sizeof(struct buf_info)));	
	
#endif


	for (cmd_count = 0; cmd_count < cmd_buf_count; cmd_count++) {
		memset(&cmd_rx, 0, sizeof(struct cmd_hal));
		/* Last Chunk is for AMSDU 64 -80: 12K Buffers*/
		if (cmd_count == cmd_buf_count-1) 
			max_data_size = MAX_DATA_SIZE_12K;

		printk(KERN_DEBUG "%s: Loop :%d: max_data_size: %d\n", hal_name, cmd_count, max_data_size);
		for (count = 0; count < MAX_RX_BUF_PTR_PER_CMD; count++, pkt_desc++) {
#ifdef CONFIG_UCCP_DMA_ZONE
			result = init_rx_buf(pkt_desc, max_data_size, &dma_buf);

			if(result) {
				printk(KERN_ERR "%s Failed to initialize RX buf"
				       " %d\n", hal_name, pkt_desc);
				goto err;
			}	
#else
			src_ptr = hpriv->rx_base_addr_uccp_host_ram + 
				  (pkt_desc * max_data_size);
			dma_buf = VIRT_TO_PHYS(src_ptr);
#endif

			cmd_rx.rx_pkt_data.rx_pkt_cnt++;
			cmd_rx.rx_pkt_data.rx_pkt[count].rx_pkt_desc = pkt_desc;
			cmd_rx.rx_pkt_data.rx_pkt[count].rx_pkt_ptr = dma_buf;	
		}

		cmd_rx.hdr.id = 0xFFFFFFFF;
		
		nbuf = alloc_skb(sizeof(struct cmd_hal), GFP_ATOMIC);
		
		if(!nbuf) {
			printk(KERN_ERR "%s out of memory\n", hal_name);
        		goto err;
		}	

		memcpy(skb_put(nbuf, sizeof(struct cmd_hal)), (unsigned char*)&cmd_rx, sizeof(struct cmd_hal));
		hostport_send(hpriv, nbuf);
	}

	return 0;
err:
	if (nbuf) {
		kfree_skb(nbuf);
		nbuf = NULL;
	}

	hal_deinit_bufs();

	return -1;
}



int hal_map_tx_buf(int pkt_desc, int frame_id, unsigned char *data, int len)
{
#ifdef CONFIG_UCCP_DMA_ZONE
	dma_addr_t dma_buf = 0;
	void __iomem  *tx_address = NULL;
	unsigned int index = (pkt_desc * NUM_FRAMES_IN_TX_DESC) + frame_id;

	/* Sanity check */
	dma_buf = ((struct buf_info)(hpriv->tx_buf_info[index])).dma_buf;

	if (dma_buf) {
		printk(KERN_ERR "%s called for already mapped packet "
		       "descriptor: %d and frame: %d dma_buf: 0x%x dma_buf: 0x%x index: %d\n", __func__, pkt_desc, frame_id, hpriv->tx_buf_info[(pkt_desc * NUM_FRAMES_IN_TX_DESC) + frame_id].dma_buf, dma_buf, index);
	#if 0
		for (i=0; i < NUM_TX_DESC ; i++) {
			for (j=0; j < NUM_FRAMES_IN_TX_DESC ; j++) {
			       printk ("%s: TX: descriptor: %d and frame: %d dma_buf: 0x%x\n", __func__, i, j , hpriv->tx_buf_info[i + j].dma_buf);
			}
		}
		for (i=0; i < 80; i++) {
		       printk ("%s: RX: descriptor: %d dma_buf: 0x%x\n", __func__, i , hpriv->rx_buf_info[i].dma_buf);
		}
	#endif
		return -1;
	}

	if (!is_mem_dma(data, len)) {
		/* Copy SKB to the UCCP Private Area */
		tx_address = hpriv->tx_base_addr_uccp_host_ram + 
			     (((pkt_desc * NUM_FRAMES_IN_TX_DESC) + frame_id) * MAX_DATA_SIZE_2K);

		memcpy(tx_address, data, len); 
	} 
	else 
		tx_address = data;

	dma_buf = dma_map_single(NULL,
				 tx_address,
				 len,
				 DMA_TO_DEVICE);

	if (unlikely(dma_mapping_error(NULL, 
				       dma_buf))) {
		printk(KERN_ERR "%s Unable to map DMA "
		       "on TX\n", hal_name);
		return -1;
	}

	hpriv->tx_buf_info[(pkt_desc * NUM_FRAMES_IN_TX_DESC) + frame_id].dma_buf = dma_buf;
	hpriv->tx_buf_info[(pkt_desc * NUM_FRAMES_IN_TX_DESC) + frame_id].dma_buf_len = len;
#endif

	return 0;
}


int hal_unmap_tx_buf(int pkt_desc, int frame_id)
{
#ifdef CONFIG_UCCP_DMA_ZONE
	/* Sanity check */
	if (!hpriv->tx_buf_info[(pkt_desc * NUM_FRAMES_IN_TX_DESC) + frame_id].dma_buf) {
		printk(KERN_ERR "%s called for unmapped packet "
		       "descriptor: %d , frame: %d \n", __func__, pkt_desc, frame_id);
		return -1;
	}

	dma_unmap_single(NULL,
			 hpriv->tx_buf_info[(pkt_desc * NUM_FRAMES_IN_TX_DESC) + frame_id].dma_buf,
			 hpriv->tx_buf_info[(pkt_desc * NUM_FRAMES_IN_TX_DESC) + frame_id].dma_buf_len,
			 DMA_TO_DEVICE);

	memset(&hpriv->tx_buf_info[(pkt_desc * NUM_FRAMES_IN_TX_DESC) + frame_id], 0, sizeof(struct buf_info));
#endif

	return 0;
}


#ifdef CONFIG_UCCP_DMA_ZONE
static int is_mem_dma(void * virt_addr, int len)
{
	phys_addr_t phy_addr = 0;

	phy_addr = virt_to_phys(virt_addr);

	if(phy_addr >= HAL_HOST_ZONE_DMA_START && 
	   (phy_addr + len) < (HAL_HOST_ZONE_DMA_START + 
			       HAL_HOST_ZONE_DMA_LEN))
		return 1;

	return 0;
}

static int init_rx_buf(int pkt_desc, unsigned int max_data_size, dma_addr_t *dma_buf)
{
	struct sk_buff *rx_skb = NULL;
	void __iomem *src_ptr = NULL;

	memset(&hpriv->rx_buf_info[pkt_desc], 0, sizeof(struct buf_info));

	rx_skb = alloc_skb(max_data_size, GFP_ATOMIC);

	if (!rx_skb)
		alloc_skb_failures++;

	if((rx_skb) && (is_mem_dma(rx_skb->data, 
				   max_data_size))) {
		src_ptr = rx_skb->data;
		alloc_skb_dma_region++;
	}
	else {
		src_ptr = hpriv->rx_base_addr_uccp_host_ram + 
		  	  (pkt_desc * max_data_size);

		hpriv->rx_buf_info[pkt_desc].dma_buf_priv = 1;
		alloc_skb_priv_region++;
	}
				
	*dma_buf = dma_map_single(NULL, 
				 src_ptr,
				 max_data_size, 
				 DMA_FROM_DEVICE);

	if (unlikely(dma_mapping_error(NULL, 
				       *dma_buf))) {
		printk(KERN_ERR "%s Unable to map DMA on RX\n", hal_name);

		if (rx_skb)
			dev_kfree_skb_any(rx_skb);

		return -1;
	}

	hpriv->rx_buf_info[pkt_desc].skb = rx_skb;
	hpriv->rx_buf_info[pkt_desc].dma_buf = *dma_buf;
	hpriv->rx_buf_info[pkt_desc].dma_buf_len = max_data_size;

	return 0;
}
#endif




struct hal_ops_tag  hal_ops = {
	.init 			= hal_init,
	.deinit		 	= hal_deinit,
	.start 			= hal_start,
	.stop  			= hal_stop,
	.register_callback 	= hal_register_callback,
	.send 			= hal_send,
	.init_bufs 		= hal_init_bufs,
	.deinit_bufs 		= hal_deinit_bufs,
	.map_tx_buf 		= hal_map_tx_buf,
	.unmap_tx_buf 		= hal_unmap_tx_buf,
};


/* ********************** HOSTPORT END ***************************** */


static int
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,8,0))
__devinit
#endif
img_pcie_probe (struct pci_dev *pdev, const struct pci_device_id *ent)
{
        //const unsigned int region = fp_cfg_info[ent->driver_data].region;
        //struct img_private *imgpriv;
	//unsigned long vmem_addr_start = 0;
	void __iomem *vmem_addr_start[2] = {NULL, NULL};
	int rc;
        //volatile unsigned int *addr;
        //volatile unsigned int data;
        unsigned int mem_start[2], mem_end[2],mem_len[2];
        //io_start, io_end,io_len;
	unsigned int   value = 0;

        printk("\nImg_pci_probe - START"); 
        
        rc = pci_enable_device(pdev);
        if(rc < 0)
        {
          printk("\n PCIE dev enable failure");
          goto err_out_free_dev;
        }
        printk("\n PCIE device enabled"); 

        mem_start[0] = pci_resource_start(pdev, 0);
        printk("\n TCF Local Registers start address:%x ",mem_start[0]); 

        mem_end[0] = pci_resource_end(pdev, 0);
        printk("\n TCF Local Registers end address:%x ",mem_end[0]); 

        mem_len[0] = pci_resource_len(pdev, 0);
        printk("\n TCF Local Registers memory length :%x ",mem_len[0]); 

        if(!(pci_resource_flags(pdev, 0) & IORESOURCE_MEM))
        {
          printk("\n cann't read TCF Local Register Address Bar0");
          goto err_out_disable_pdev;
        }
        printk("\n TCF Local registers read as MEM mapped");

        
        mem_start[1] = pci_resource_start(pdev, 1);
        printk("\n VOLT Base addres (Bar1) :%x ",mem_start[1]); 

        mem_end[1] = pci_resource_end(pdev, 1);
        printk("\n VOLT End AddresS:%x ",mem_end[1]); 

        mem_len[1] = pci_resource_len(pdev, 1);
        printk("\n VOLT Address Bar length:%x ",mem_len[1]); 

        if(!(pci_resource_flags(pdev, 1) & IORESOURCE_MEM))
        {
          printk("\n cann't read VOLT PCIE resource flags");
          goto err_out_disable_pdev;
        }
        printk("\n VOLT PCIE resource flags read as MEM mapped");

        if((rc = pci_request_regions(pdev, DRV_NAME))){
          printk("\n Cann't obtain PCIE resources");
          goto err_out_disable_pdev;
        }
	printk("\n PCIE acquired regions");
        if((!pci_dma_supported(pdev, 0x00ffffff))){//DMA_32BIT_MASK
	
          printk("\n No DMA supported");
          goto err_out_free_res;
	}

        if((rc = pci_set_dma_mask(pdev, 0x00ffffff))){//DMA_32BIT_MASK
          printk("\n No usable DMA configuration");
          goto err_out_free_res;
        }
	hpriv = kzalloc(sizeof(struct hal_priv), GFP_KERNEL);
	if (!hpriv) {
          	goto err_out_free_res;
	}

	vmem_addr_start[0] = ioremap_nocache(mem_start[0], mem_len[0]);
    	printk("\n vmem_addr_start - TCF:0x%x ",(unsigned int)vmem_addr_start[0]  ); 

	hpriv->tcf_reg_base_addr = (unsigned int)vmem_addr_start[0];
        
	vmem_addr_start[1] = ioremap_nocache(mem_start[1], mem_len[1]);
    	printk("\n vmem_addr_start VOLT address base:0x%x ",(unsigned int)vmem_addr_start[1]  ); 

	hpriv->uccp_mem_addr = ((unsigned int)(vmem_addr_start[1] + 0xe00400));
	hpriv->gram_mem_addr = ((unsigned int)(vmem_addr_start[1] + shm_offset +0xc00000));
	hpriv->wifi_t0_addr = hpriv->gram_mem_addr ;
	
    	printk("\n priv->uccp_mem_addr:0x%lx ",hpriv->uccp_mem_addr ); 
    	printk("\n priv->gram_mem_addr:0x%lx ",hpriv->gram_mem_addr ); 
	#if 0
    	printk("\n priv->tcf_reg_base_addr:0x%lx ",hpriv->tcf_reg_base_addr ); 
	printk("\n priv->wifi_t0_addr:0x%lx ",hpriv->wifi_t0_addr); 
	#endif
    	printk("\n value at priv->gram_mem_addr:0x%lx is 0x%x ",hpriv->gram_mem_addr,*(unsigned int*)hpriv->gram_mem_addr ); 

        if(pci_read_config_byte(pdev, PCI_INTERRUPT_LINE, &pcie_int_line))
	{
		printk("\nInterrupt line reading Error");
        	goto err_out_free_res;
	}
	printk("\nPCIE Interrupt line int_line : %d", pcie_int_line);
	printk("\nPCIE Interrupt line pdev->irq : %d", pdev->irq);

    printk("\n write and read the PCIE memory space");
#if 0
    	addr = (unsigned int *)(hpriv->uccp_mem_addr); 
	data = 0x1234567;
    printk("DEBUG: Write: \n data value write at 0x%x is  0x%x ", addr, data); 
	*addr = data ;
	data = 0;
    	data = (unsigned int)(*addr);
    printk("DEBUG: Read: \n data value read at 0x%x is  0x%x ", addr, data); 
#endif
	/* JANA bellow prints are only for debug */
	value =0;
	value =  readl((void __iomem *)(hpriv->tcf_reg_base_addr + 0x00c8));
	printk(KERN_DEBUG "probe: 0xC8 Value is: 0x%x \n", (unsigned int)value);
	value =0;
	value =0;
	value =  readl((void __iomem *)(hpriv->tcf_reg_base_addr + 0x00d0));
	printk(KERN_DEBUG "probe: 0xD0 Value is: 0x%x \n", (unsigned int)value);
	value =0;
	value =  readl((void __iomem *)(hpriv->tcf_reg_base_addr + 0x00d8));
	printk(KERN_DEBUG "probe: 0xD8 Value is: 0x%x \n", (unsigned int)value);
	value =0;
	value =  readl((void __iomem *)(hpriv->tcf_reg_base_addr + 0x00e0));
	printk(KERN_DEBUG "probe: 0xE0 Value is: 0x%x \n", (unsigned int)value);

#if 0
    	pci_read_config_dword(pdev, 0x0, &pcie_config_word);
	printk(KERN_DEBUG "pcie_probe: ---------------------------------------- \n" );
    	pci_read_config_dword(pdev, 0x000, &pcie_config_word);
	printk(KERN_DEBUG "pcie_probe: config 0x0 value is: 0x%x \n",pcie_config_word );
	pcie_config_word = 0;
    	pci_read_config_dword(pdev, 0x004, &pcie_config_word);
	printk(KERN_DEBUG "pcie_probe: config 0x004 value is: 0x%x \n",pcie_config_word );
	pcie_config_word |= (1<< 10);
    	pci_write_config_dword(pdev, 0x004, pcie_config_word);
	pcie_config_word = 0;
    	pci_read_config_dword(pdev, 0x004, &pcie_config_word);
	printk(KERN_DEBUG "pcie_probe: config after write:  0x004 value is: 0x%x \n",pcie_config_word );
	pcie_config_word = 0;
    	pci_read_config_dword(pdev, 0x050, &pcie_config_word);
	printk(KERN_DEBUG "pcie_probe: config 0x050 value is: 0x%x \n",pcie_config_word );
	pcie_config_word |= (1<< 16);
    	pci_write_config_dword(pdev, 0x050, pcie_config_word);
	pcie_config_word = 0;
    	pci_read_config_dword(pdev, 0x050, &pcie_config_word);
	printk(KERN_DEBUG "pcie_probe: config after write:  0x050 value is: 0x%x \n",pcie_config_word );
	printk(KERN_DEBUG "pcie_probe: ---------------------------------------- \n" );

	/* JANA - enable pcie interrupts */
	pci_set_master(pdev);
	value = pci_enable_msi(pdev);	
	printk(KERN_DEBUG "pcie_probe: MSI enable function result %d \n", value );
#endif
	/* Initialize the rest of the layer */
	hal_ops.init(pdev);
	return 0;

err_out_free_res:
  pci_release_regions(pdev);
err_out_disable_pdev:
  pci_disable_device(pdev);
err_out_free_dev:


	return 0;
	
}

void
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,8,0))
__devexit
#endif
img_pcie_remove (struct pci_dev *pdev)
{

	printk ("<0> Cleaning Up the Module\n");

    if(pdev)
	{	
		pci_release_regions(pdev);
		pci_disable_device(pdev);
		pci_set_drvdata(pdev, NULL);		
		pci_disable_msi(pdev);
		pci_clear_master(pdev);
	}
		hal_ops.deinit(pdev);
	return;
}

static struct pci_device_id img_pcie_ids[] =
{
	{
		.vendor =       DEFAULT_IMGPCI_VENDOR_ID,
		.device =       DEFAULT_IMGPCI_DEVICE_ID,
		.subvendor =    PCI_ANY_ID,
		.subdevice =    PCI_ANY_ID,
	},
	{
		0,
	}
};


static struct pci_driver imgpcie_driver =
{
	.name = "imgpcie",
	.id_table = img_pcie_ids,
	.probe = img_pcie_probe,
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,8,0))
	.remove    = __devexit_p(img_pcie_remove),
#else
	.remove    = img_pcie_remove,
#endif
	
};


/*!
******************************************************************************

 @Function              imgpci_exit_module

******************************************************************************/
static int __init imgpci_init_module(void)
{
	int ret = 0;
	printk("\nDEBUG: IMG PCIE Driver Module Loaded"); 
	ret = pci_register_driver(&imgpcie_driver);

	if (ret) {
		printk("DEBUG: IMG PCIE Driver Initialization failed"); 
		return ret;
	}
	return 0;
}


/*!
******************************************************************************

 @Function              imgpci_exit_module

******************************************************************************/
static void __exit imgpci_exit_module(void)
{
	pci_unregister_driver(&imgpcie_driver);
	printk("\nDEBUG: IMG PCIE Driver Module unLoaded"); 
}

module_init(imgpci_init_module);
module_exit(imgpci_exit_module);
MODULE_LICENSE("GPL v2");

