/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2019 MediaTek Inc.
 */

#ifndef MTK_IMGSYS_SCP_H
#define MTK_IMGSYS_SCP_H

#include <linux/remoteproc/mtk_scp.h>
#include "mtk-img-ipi.h"
#include "mtk_imgsys-dev.h"

/* the size of share buffer between the kernel and SCP */
#define SCP_SHARE_BUF_SIZE      576

/**
 * struct object_info - Represents information associated with a object,
 * particularly in the context of inter-processor communication and media
 * processing.
 *
 * @ipi: Specifies the IPI (Inter-Processor Interrupt) ID, using 5 bits.
 * @ack: Indicates whether an acknowledgment is required, using 1 bit.
 * @req: Holds the media request ID, using 10 bits.
 * @seq: A sequence number, using 16 bits, for tracking the order of
 *       objects or messages.
 * @cmd: Combined command representation.
 */
struct object_info {
	union {
		struct send {
			u32 ipi: 5;  /* IPI ID */
			u32 ack: 1;  /* Acknowledgment flag */
			u32 req: 10; /* Media request ID */
			u32 seq: 16; /* Sequence number */
		} __packed send;
		u32 cmd; /* Combined command representation */
	};
} __packed;

/**
 * struct share_buf - DTCM (Data Tightly-Coupled Memory) buffer shared with
 *                    AP and hardware components of IMGSYS
 *
 * @id:               IPI (Inter-Processor Interrupt) ID
 * @len:              Length of the shared buffer
 * @share_data:       Data contained in the shared buffer
 * @info:             Information associated with the object
 *
 * This structure represents a DTCM buffer that is shared between the AP and
 * the hardware components of the MediaTek Image System (IMGSYS). It includes
 * the IPI ID, the length of the shared buffer, the actual buffer data, and
 * additional object information.
 */
struct share_buf {
	u32 id;                            /* IPI (Inter-Processor Interrupt) ID */
	u32 len;                           /* Length of the shared buffer */
	u8 share_data[SCP_SHARE_BUF_SIZE]; /* Data contained in the shared buffer */
	struct object_info info;           /* Information object */
};

/**
 * enum img_mem_id - Enumeration of image memory IDs
 * 
 * @WPE_MEM_C_ID: Warping Engine (WPE) module command queue (CQ) buffer
 * @WPE_MEM_T_ID: WPE module tile driver (TDR) buffer
 * @TRAW_MEM_C_ID: Tile-Raw (TRAW) module CQ buffer
 * @TRAW_MEM_T_ID: TRAW module TDR buffer
 * @DIP_MEM_C_ID: Digital Image Processing (DIP) module CQ buffer
 * @DIP_MEM_T_ID: DIP module TDR buffer
 * @PQDIP_MEM_C_ID: Picture Quality image processing (PQDIP) CQ buffer
 * @PQDIP_MEM_T_ID: PQDIP TDR buffer
 * @IMG_MEM_G_ID: GCE command buffer
 * @IMG_MEM_ID_COUNT: Total number of memory IDs
 *
 * This enumeration defines the various memory IDs used in the MediaTek
 * image system. Each memory ID corresponds to a specific buffer used
 * by different modules within the image system.
 */
enum img_mem_id {
	WPE_MEM_C_ID,       /* WPE module CQ buffer */
	WPE_MEM_T_ID,       /* WPE module TDR buffer */
	TRAW_MEM_C_ID,      /* TRAW module CQ buffer */
	TRAW_MEM_T_ID,      /* TRAW module TDR buffer */
	DIP_MEM_C_ID,       /* DIP module CQ buffer */
	DIP_MEM_T_ID,       /* DIP module TDR buffer */
	PQDIP_MEM_C_ID,     /* PQDIP CQ buffer */
	PQDIP_MEM_T_ID,     /* PQDIP TDR buffer */
	IMG_MEM_G_ID,       /* GCE command buffer */
	IMG_MEM_ID_COUNT,   /* Total number of memory IDs */
};

/**
 * enum imgsys_ipi_id - Enumeration of IPI (Inter-Processor Interrupt) IDs
 * @IPI_IMGSYS_INIT_ID: ID for initializing the image system
 * @IPI_IMGSYS_FRAME_ID: ID for processing a frame
 * @IPI_IMGSYS_DEQUE_DONE_ID: ID for indicating frame dequeuing is done
 * @IPI_IMGSYS_DEINIT_ID: ID for deinitializing the image system
 * @IPI_MAX_ID: Maximum ID value, used for boundary checking
 */
enum imgsys_ipi_id {
	IPI_IMGSYS_INIT_ID = 0,       /* ID for initializing the image system */
	IPI_IMGSYS_FRAME_ID,          /* ID for processing a frame */
	IPI_IMGSYS_DEQUE_DONE_ID,     /* ID for indicating frame dequeuing is done */
	IPI_IMGSYS_DEINIT_ID,         /* ID for deinitializing the image system */
	IPI_MAX_ID,                   /* Maximum ID value*/
};


/**
 * imgsys_scp_alloc_reserve_mem - allocate reserved memory for use by the
 * kernel and the SCP (System Control Processor)
 *
 * @imgsys_dev:	Pointer to the imgsys platform device structure
 *
 **/
int imgsys_scp_alloc_reserve_mem(struct mtk_imgsys_dev *imgsys_dev);

/**
 * imgsys_scp_free_reserve_mem - free reserved memory for use by the kernel and
 * SCP
 *
 * @imgsys_dev:	Pointer to the imgsys platform device structure
 *
 **/
int imgsys_scp_free_reserve_mem(struct mtk_imgsys_dev *imgsys_dev);

/**
 * imgsys_scp_get_reserve_mem_info - get the information about reserved memory
 *
 * @info: A pointer to an already allocated structure of type img_init_info,
 * where this function will populate the reserved memory details.
 *
 **/
int imgsys_scp_get_reserve_mem_info(struct img_init_info *info);

/**
 * imgsys_scp_get_reserve_mem_virt - get the virtual address of reserved memory
 * by a particular memory ID
 *
 * @id:	The identifier of the reserved memory block
 *
 **/
void *imgsys_scp_get_reserve_mem_virt(enum img_mem_id id);

/**
 * imgsys_scp_get_reserve_mem_size - get the size of reserved memory by a
 * particular memory ID
 *
 * @id:	The identifier of the reserved memory block
 *
 **/
unsigned int imgsys_scp_get_reserve_mem_size(enum img_mem_id id);

/**
 * imgsys_scp_init - start the SCP
 *
 * @imgsys_dev:	Pointer to the imgsys platform device structure
 * @imgsys_scp_handler: Handler for SCP IPI
 **/
int imgsys_scp_init(struct mtk_imgsys_dev *imgsys_dev,
					scp_ipi_handler_t imgsys_scp_handler);

/**
 * imgsys_scp_deinit - stop the SCP
 *
 * @imgsys_dev:	Pointer to the imgsys platform device structure
 *
 **/
void imgsys_scp_deinit(struct mtk_imgsys_dev *imgsys_dev);

/**
 * imgsys_scp_send - send data from AP to SCP
 *
 * @imgsys_dev:	Pointer to the imgsys platform device structure
 * @id:			IPI ID
 * @buf:		the data buffer
 * @len:		the data buffer length
 * @req_fd: 	the file descriptor of media request
 * @wait:		wait until ipi done or not
 *
 * This function is thread-safe. When this function returns,
 * SCP has received the data and starts the processing.
 * When the processing completes, IPI handler registered
 * by scp_ipi_register will be called in interrupt context.
 *
 **/
int imgsys_scp_send(struct mtk_imgsys_dev *imgsys_dev,
					enum imgsys_ipi_id id,
					void *buf,
                    unsigned int len,
					int req_fd,
					unsigned int wait);

#endif /* MTK_IMGSYS_SCP_H */
