#ifndef _LINUX_HIDEEP_ISP_H
#define _LINUX_HIDEEP_ISP_H

#define PGM_BURST_WR
#define PGM_VERIFY

#define NVM_PAGE_SIZE		128

#define HIDEEP_NVM_DOWNLOAD	0x10000000

/*************************************************************************
 * register map
 *************************************************************************/
#define YRAM_BASE						(0x40000000)
#define PERIPHERAL_BASE		(0x50000000)
#define ESI_BASE							(PERIPHERAL_BASE + 0x00000000)
#define FLASH_BASE					(PERIPHERAL_BASE + 0x01000000)
#define SYSCON_BASE				(PERIPHERAL_BASE + 0x02000000)

#define SYSCON_MOD_CON		(SYSCON_BASE + 0x0000)
#define SYSCON_SPC_CON		(SYSCON_BASE + 0x0004)
#define SYSCON_CLK_CON		(SYSCON_BASE + 0x0008)
#define SYSCON_CLK_ENA		(SYSCON_BASE + 0x000C)
#define SYSCON_RST_CON		(SYSCON_BASE + 0x0010)
#define SYSCON_WDT_CON		(SYSCON_BASE + 0x0014)
#define SYSCON_WDT_CNT		(SYSCON_BASE + 0x0018)
#define SYSCON_PWR_CON		(SYSCON_BASE + 0x0020)
#define SYSCON_PGM_ID			(SYSCON_BASE + 0x00F4)

#define FLASH_CON					(FLASH_BASE + 0x0000)
#define FLASH_STA						(FLASH_BASE + 0x0004)
#define FLASH_CFG						(FLASH_BASE + 0x0008)
#define FLASH_TIM						(FLASH_BASE + 0x000C)
#define FLASH_CACHE_CFG		(FLASH_BASE + 0x0010)

#define ESI_TX_INVALID				(ESI_BASE + 0x0008)

/*************************************************************************
 * flash commands
 *************************************************************************/
#define MERASE			(0x00010000)
#define SERASE			(0x00020000)
#define PERASE			(0x00040000)
#define PROG				(0x00080000)
#define WRONLY			(0x00100000)
#define INF						(0x00200000)

/*************************************************************************
 * NVM Mask
 *************************************************************************/
#ifdef CONFIG_TOUCHSCREEN_HIDEEP_CRIMSON
#define NVM_MASK_OFS		0x0000000C
#define NVM_MASK 					0x00310000
#define INF_SECTION				0x0000C000
#endif
#ifdef CONFIG_TOUCHSCREEN_HIDEEP_LIME
#define NVM_MASK_OFS		0x0000000C
#define NVM_MASK 					0x0030027B
#define INF_SECTION				0x00010000
#endif

/*************************************************************************
 * DWZ info
 *************************************************************************/
#define HIDEEP_BOOT_SECTION		0x00000400
#define HIDEEP_BOOT_LEN				0x00000400
#define HIDEEP_DWZ_SECTION      	0x00000280
#define HIDEEP_DWZ_INFO_OFS		0x000002C0
#define HIDEEP_DWZ_LEN					(HIDEEP_BOOT_SECTION - HIDEEP_DWZ_SECTION)

typedef struct pgm_packet {
	union {
		unsigned char b[8];
		unsigned int w[2];
	} header;

	unsigned int payload[NVM_PAGE_SIZE / sizeof(unsigned int)];
} pgm_packet_t;

int hideep_pgm_w_mem(struct hideep_t *ts, unsigned int addr, struct pgm_packet *packet, unsigned int len);
int hideep_pgm_r_mem(struct hideep_t *ts, unsigned int addr, struct pgm_packet *packet, unsigned int len);
int hideep_pgm_w_reg(struct hideep_t *ts, unsigned int addr, unsigned int data);
int hideep_pgm_r_reg(struct hideep_t *ts, unsigned int addr, unsigned int *val);

#endif /* _LINUX_HIDEEP_ISP_H */
