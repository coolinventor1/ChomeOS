#ifndef _DW_HDMI_DDC_H
#define _DW_HDMI_DDC_H

#define HDMI_EDID_BLOCK_SIZE		128
#define DDC_SEGMENT_ADDR		0x30

/* Interupt I2CM Registers */
#define IH_I2CM_STAT0			0x0105
#define m_SCDC_READREQ			(1 << 2)
#define m_I2CM_DONE			(1 << 1)
#define m_I2CM_ERROR			(1 << 0)

#define IH_MUTE_I2CM_STAT0		0x0185
#define m_SCDC_READREQ_MUTE		(1 << 2)
#define v_SCDC_READREQ_MUTE(n)		(((n) & 0x01) << 2)
#define m_I2CM_DONE_MUTE		(1 << 1)
#define v_I2CM_DONE_MUTE(n)		(((n) & 0x01) << 1)
#define m_I2CM_ERR_MUTE			(1 << 0)
#define v_I2CM_ERR_MUTE(n)		(((n) & 0x01) << 0)

#define IH_MUTE				0x01ff

/* I2C Master Registers */
#define I2C_MASTER_BASE			0x7e00

#define I2CM_SLAVE			0x7e00
#define I2CM_ADDRESS			0x7e01
#define I2CM_DATAO			0x7e02
#define I2CM_DATAI			0x7e03

#define I2CM_OPERATION			0x7e04
#define m_I2CM_WR			(1 << 4)
#define v_I2CM_WR(n)			(((n) & 0x01) << 4)
#define m_I2CM_RD8_EXT			(1 << 3)
#define v_I2CM_RD8_EXT(n)		(((n) & 0x01) << 3)
#define m_I2CM_RD8			(1 << 2)
#define v_I2CM_RD8(n)			(((n) & 0x01) << 2)
#define m_I2CM_RD_EXT			(1 << 1)
#define v_I2CM_RD_EXT(n)		(((n) & 0x01) << 1)
#define m_I2CM_RD			(1 << 0)
#define v_I2CM_RD(n)			(((n) & 0x01) << 0)

#define I2CM_INT			0x7e05
#define m_I2CM_RD_REQ_MASK		(1 << 6)
#define v_I2CM_RD_REQ_MASK(n)		(((n) & 0x01) << 6)
#define m_I2CM_DONE_MASK		(1 << 2)
#define v_I2CM_DONE_MASK(n)		(((n) & 0x01) << 2)

#define I2CM_CTLINT			0x7e06
#define m_I2CM_NACK_MASK		(1 << 6)
#define v_I2CM_NACK_MASK(n)		(((n) & 0x01) << 6)
#define m_I2CM_ARB_MASK			(1 << 2)
#define v_I2CM_ARB_MASK(n)		(((n) & 0x01) << 2)

#define I2CM_DIV			0x7e07
enum {
	STANDARD_MODE = 0,
	FAST_MODE
};
#define m_I2CM_FAST_STD_MODE		(1 << 3)
#define v_I2CM_FAST_STD_MODE(n)		(((n) & 0x01) << 3)

#define I2CM_SEGADDR			0x7e08
#define m_I2CM_SEG_ADDR			(0x7f << 0)
#define v_I2CM_SEG_ADDR(n)		(((n) & 0x7f) << 0)

#define I2CM_SOFTRSTZ			0x7e09
#define m_I2CM_SOFTRST			(1 << 0)
#define v_I2CM_SOFTRST(n)		(((n) & 0x01) << 0)

#define I2CM_SEGPTR			0x7e0a
#define I2CM_SS_SCL_HCNT_1_ADDR		0x7e0b
#define I2CM_SS_SCL_HCNT_0_ADDR		0x7e0c
#define I2CM_SS_SCL_LCNT_1_ADDR		0x7e0d
#define I2CM_SS_SCL_LCNT_0_ADDR		0x7e0e
#define I2CM_FS_SCL_HCNT_1_ADDR		0x7e0f
#define I2CM_FS_SCL_HCNT_0_ADDR		0x7e10
#define I2CM_FS_SCL_LCNT_1_ADDR		0x7e11
#define I2CM_FS_SCL_LCNT_0_ADDR		0x7e12
#define I2CM_SDA_HOLD			0x7e13

#define I2CM_SCDC_READ_UPDATE		0x7e14
#define m_I2CM_UPRD_VSYNC_EN		(1 << 5)
#define v_I2CM_UPRD_VSYNC_EN(n)		(((n) & 0x01) << 5)
#define m_I2CM_READ_REQ_EN		(1 << 4)
#define v_I2CM_READ_REQ_EN(n)		(((n) & 0x01) << 4)
#define m_I2CM_READ_UPDATE		(1 << 0)
#define v_I2CM_READ_UPDATE(n)		(((n) & 0x01) << 0)

#define I2CM_BUF0			0x7e20	/* buff0~buff7 */
#define I2CM_SCDC_UPDATE0		0x7e30
#define I2CM_SCDC_UPDATE1		0x7e31


#endif
