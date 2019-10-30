/**
* Support for Intel Camera Imaging ISP subsystem.
 * Copyright (c) 2010 - 2018, Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
*/

#ifndef __IA_CSS_ISYSAPI_PROXY_REGION_DEFS_H
#define __IA_CSS_ISYSAPI_PROXY_REGION_DEFS_H

#include "ia_css_isysapi_proxy_region_types.h"

/*
 * Definitions for IPU4_B0_PROXY_INT
 */

#if defined(IPU4_B0_PROXY_INT)

/**
 * enum ipu4_b0_ia_css_proxy_write_region. Provides the list of regions for ipu4B0 that
 * can be accessed (for writing purpose) through the proxy interface
 */
enum ipu4_b0_ia_css_proxy_write_region {
	IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_0_ERROR_FILL_RATE = 0,
	IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_1_ERROR_FILL_RATE,
	IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_2_ERROR_FILL_RATE,
	IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_3_ERROR_FILL_RATE,
	IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_4_ERROR_FILL_RATE,
	IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_5_ERROR_FILL_RATE,
	IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_6_ERROR_FILL_RATE,
	IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_7_ERROR_FILL_RATE,
	IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_8_ERROR_FILL_RATE,
	IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_9_ERROR_FILL_RATE,
	IPU4_B0_IA_CSS_PROXY_WRITE_REGION_GDA_IRQ_URGENT_THRESHOLD,
	IPU4_B0_IA_CSS_PROXY_WRITE_REGION_GDA_IRQ_CRITICAL_THRESHOLD,
	N_IPU4_B0_IA_CSS_PROXY_WRITE_REGION
};

struct ia_css_proxy_write_region_description ipu4_b0_reg_write_desc[N_IPU4_B0_IA_CSS_PROXY_WRITE_REGION] = {
	/* base_addr, 										offset */
	{0x64128,	/*input_system_csi2_logic_s2m_a_stream2mmio_err_mode_dc_ctrl_reg_id*/		4},	/*IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_0_ERROR_FILL_RATE*/
	{0x65128,	/*input_system_csi2_logic_s2m_b_stream2mmio_err_mode_dc_ctrl_reg_id*/		4},	/*IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_1_ERROR_FILL_RATE*/
	{0x66128,	/*input_system_csi2_logic_s2m_c_stream2mmio_err_mode_dc_ctrl_reg_id*/		4},	/*IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_2_ERROR_FILL_RATE*/
	{0x67128,	/*input_system_csi2_logic_s2m_d_stream2mmio_err_mode_dc_ctrl_reg_id*/		4},	/*IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_3_ERROR_FILL_RATE*/
	{0x6C128,	/*input_system_csi2_3ph_logic_s2m_a_stream2mmio_err_mode_dc_ctrl_reg_id*/	4},	/*IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_4_ERROR_FILL_RATE*/
	{0x6C928,	/*input_system_csi2_3ph_logic_s2m_b_stream2mmio_err_mode_dc_ctrl_reg_id*/	4},	/*IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_5_ERROR_FILL_RATE*/
	{0x6D128,	/*input_system_csi2_3ph_logic_s2m_0_stream2mmio_err_mode_dc_ctrl_reg_id*/	4},	/*IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_6_ERROR_FILL_RATE*/
	{0x6D928,	/*input_system_csi2_3ph_logic_s2m_1_stream2mmio_err_mode_dc_ctrl_reg_id*/	4},	/*IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_7_ERROR_FILL_RATE*/
	{0x6E128,	/*input_system_csi2_3ph_logic_s2m_2_stream2mmio_err_mode_dc_ctrl_reg_id*/	4},	/*IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_8_ERROR_FILL_RATE*/
	{0x6E928,	/*input_system_csi2_3ph_logic_s2m_3_stream2mmio_err_mode_dc_ctrl_reg_id*/	4},	/*IPU4_B0_IA_CSS_PROXY_WRITE_REGION_STR2MMIO_MIPI_9_ERROR_FILL_RATE*/
	{0x7800C,	/*input_system_unis_logic_gda_irq_urgent_threshold*/				4},	/*IPU4_B0_IA_CSS_PROXY_WRITE_REGION_GDA_IRQ_URGENT_THRESHOLD*/
	{0x78010,	/*input_system_unis_logic_gda_irq_critical_threshold*/				4}	/*IPU4_B0_IA_CSS_PROXY_WRITE_REGION_GDA_IRQ_CRITICAL_THRESHOLD*/
};

#endif /*defined(IPU4_B0_PROXY_INT)*/

/*
 * Definitions for IPU4P_A0_PROXY_INT
 */

#if defined(IPU4P_A0_PROXY_INT)

/**
 * enum ipu4p_a0_ia_css_proxy_write_region. Provides the list of regions for ipu4pA0 that
 * can be accessed (for writing purpose) through the proxy interface
 */
enum ipu4p_a0_ia_css_proxy_write_region {
	N_IPU4P_A0_IA_CSS_PROXY_WRITE_REGION
};

#define IPU4P_A0_NO_PROXY_WRITE_REGION_AVAILABLE

#ifndef IPU4P_A0_NO_PROXY_WRITE_REGION_AVAILABLE
struct ia_css_proxy_write_region_description ipu4p_a0_reg_write_desc[N_IPU4P_A0_IA_CSS_PROXY_WRITE_REGION] = {
}
#endif /*IPU4P_A0_NO_PROXY_WRITE_REGION_AVAILABLE*/

#endif /*defined(IPU4P_A0_PROXY_INT)*/

/*
 * Definitions for IPU4P_B0_PROXY_INT
 */

#if defined(IPU4P_B0_PROXY_INT)

/**
 * enum ipu4p_b0_ia_css_proxy_write_region. Provides the list of regions for ipu4pB0 that
 * can be accessed (for writing purpose) through the proxy interface
 */
enum ipu4p_b0_ia_css_proxy_write_region {
	IPU4P_B0_IA_CSS_PROXY_WRITE_REGION_GDA_IWAKE_THRESHOLD = 0,
	IPU4P_B0_IA_CSS_PROXY_WRITE_REGION_GDA_ENABLE_IWAKE,
	N_IPU4P_B0_IA_CSS_PROXY_WRITE_REGION
};

struct ia_css_proxy_write_region_description ipu4p_b0_reg_write_desc[N_IPU4P_B0_IA_CSS_PROXY_WRITE_REGION] = {
	/* base_addr, max_offset */
		/*input_system_unis_logic_gda_iwake_threshold*/
	{0x78014, 4}, /*IPU4P_B0_IA_CSS_PROXY_WRITE_REGION_GDA_IWAKE_THRESHOLD*/
		/*input_system_unis_logic_gda_enable_iwake*/
	{0x7801C, 4} /*IPU4P_B0_IA_CSS_PROXY_WRITE_REGION_GDA_ENABLE_IWAKE*/
};

#endif /*defined(IPU4P_B0_PROXY_INT)*/

/*
 * Definitions for IPU5_A0_PROXY_INT
 */

#if defined(IPU5_A0_PROXY_INT)

/**
 * enum ipu5_a0_ia_css_proxy_write_region. Provides the list of regions for ipu5A0 that
 * can be accessed (for writing purpose) through the proxy interface
 */
enum ipu5_a0_ia_css_proxy_write_region {
	GLVA0_IA_CSS_PROXY_WRITE_REGION_GDA_IRQ_CRITICAL_THRESHOLD = 0,
	GLVA0_IA_CSS_PROXY_WRITE_REGION_GDA_IWAKE_THRESHOLD,
	GLVA0_IA_CSS_PROXY_WRITE_REGION_GDA_ENABLE_IWAKE,
	N_IPU5_A0_IA_CSS_PROXY_WRITE_REGION
};

struct ia_css_proxy_write_region_description ipu5_a0_reg_write_desc[N_IPU5_A0_IA_CSS_PROXY_WRITE_REGION] = {
	/*Note: values are taken from rdl file. Also note that we subtruct 0x100000 from values in rdl as this
	  addresses shuold be what FW sees and not the host*/
	/* base_addr, max_offset */
		/* ipu_isf_dma_top_gda_irq_critical_threshold */
	{0x78010, 4}, /*GLVA0_IA_CSS_PROXY_WRITE_REGION_GDA_URQ_CRITICAL_THRESHOLD*/
		/*ipu_isf_dma_top_gda_iwake_threshold*/
	{0x78014, 4}, /*GLVA0_IA_CSS_PROXY_WRITE_REGION_GDA_IWAKE_THRESHOLD*/
		/*ipu_isf_dma_top_gda_enable_iwake*/
	{0x7801C, 4} /*GLVA0_IA_CSS_PROXY_WRITE_REGION_GDA_ENABLE_IWAKE*/
};

#endif /*defined(IPU5_A0_PROXY_INT)*/


/*
 * Definitions for IPU6_V1_PROXY_INT
 */

#if defined(IPU6_V1_PROXY_INT)

/**
 * enum ipu6_v1_ia_css_proxy_write_region. Provides the list of regions for ipu6A0 that
 * can be accessed (for writing purpose) through the proxy interface
 */
enum ipu6_v1_ia_css_proxy_write_region {
	IPU6_V1_IA_CSS_PROXY_WRITE_REGION_GDA_IRQ_CRITICAL_THRESHOLD = 0,
	IPU6_V1_IA_CSS_PROXY_WRITE_REGION_GDA_IWAKE_THRESHOLD,
	IPU6_V1_IA_CSS_PROXY_WRITE_REGION_GDA_ENABLE_IWAKE,
	N_IPU6_V1_IA_CSS_PROXY_WRITE_REGION
};

struct ia_css_proxy_write_region_description ipu6_v1_reg_write_desc[N_IPU6_V1_IA_CSS_PROXY_WRITE_REGION] = {
	/*
	 * Note: values are taken from rdl file. Also note that we take the addresses as it is
	 * in rdl, without subtructing any offset like we do in ipu5
	 */
	/* base_addr, max_offset */
		/* ipu_isf_dma_top_gda_irq_critical_threshold */
	{0x278010, 4}, /* IPU6_V1_IA_CSS_PROXY_WRITE_REGION_GDA_IRQ_CRITICAL_THRESHOLD */
		/*ipu_isf_dma_top_gda_iwake_threshold*/
	{0x278014, 4}, /*IPU6_V1_IA_CSS_PROXY_WRITE_REGION_GDA_IWAKE_THRESHOLD*/
		/*ipu_isf_dma_top_gda_enable_iwake*/
	{0x27801C, 4} /*IPU6_V1_IA_CSS_PROXY_WRITE_REGION_GDA_ENABLE_IWAKE*/
};

#endif /*defined(IPU6_V1_PROXY_INT)*/

/*
 * Definitions for IPU6_V2_PROXY_INT
 */

#if defined(IPU6_V2_PROXY_INT)

/**
 * enum ipu6_v2_ia_css_proxy_write_region. Provides the list of regions for ipu6 slim that
 * can be accessed (for writing purpose) through the proxy interface
 */
enum ipu6_v2_ia_css_proxy_write_region {
	IPU6_V2_IA_CSS_PROXY_WRITE_REGION_GDA_IRQ_CRITICAL_THRESHOLD = 0,
	IPU6_V2_IA_CSS_PROXY_WRITE_REGION_GDA_IWAKE_THRESHOLD,
	IPU6_V2_IA_CSS_PROXY_WRITE_REGION_GDA_ENABLE_IWAKE,
	N_IPU6_V2_IA_CSS_PROXY_WRITE_REGION
};

struct ia_css_proxy_write_region_description ipu6_v2_reg_write_desc[N_IPU6_V2_IA_CSS_PROXY_WRITE_REGION] = {
		/*
			 * Note: values are taken from rdl file. Also note that we take the addresses as it is
			 * in rdl, without subtructing any offset like we do in ipu5
			 */
			/* base_addr, max_offset */
				/* ipu_isf_dma_top_gda_irq_critical_threshold */
			{0x278010, 4}, /* IPU6_V2_IA_CSS_PROXY_WRITE_REGION_GDA_IRQ_CRITICAL_THRESHOLD */
				/*ipu_isf_dma_top_gda_iwake_threshold*/
			{0x278014, 4}, /*IPU6_V2_IA_CSS_PROXY_WRITE_REGION_GDA_IWAKE_THRESHOLD*/
				/*ipu_isf_dma_top_gda_enable_iwake*/
			{0x27801C, 4} /*IPU6_V2_IA_CSS_PROXY_WRITE_REGION_GDA_ENABLE_IWAKE*/
};

#endif /*defined(IPU6_V2_PROXY_INT)*/

/*
 * Definitions for IPU7_V1_PROXY_INT
 */

#if defined(IPU7_V1_PROXY_INT)

/**
 * enum ipu7_v1_ia_css_proxy_write_region. Provides the list of regions for ipu7v1 that
 * can be accessed (for writing purpose) through the proxy interface
 */
enum ipu7_v1_ia_css_proxy_write_region {
	IPU7_V1_IA_CSS_PROXY_WRITE_REGION_GDA_CWM = 0,
	IPU7_V1_IA_CSS_PROXY_WRITE_REGION_GDA_UWM,
	IPU7_V1_IA_CSS_PROXY_WRITE_REGION_GDA_HWM,
	IPU7_V1_IA_CSS_PROXY_WRITE_REGION_GDA_MOWM,
	IPU7_V1_IA_CSS_PROXY_WRITE_REGION_GDA_DDWM,
	IPU7_V1_IA_CSS_PROXY_WRITE_REGION_GDA_SWM,
	IPU7_V1_IA_CSS_PROXY_WRITE_REGION_GDA_RWM,
	N_IPU7_V1_IA_CSS_PROXY_WRITE_REGION
};

struct ia_css_proxy_write_region_description ipu7_v1_reg_write_desc[N_IPU7_V1_IA_CSS_PROXY_WRITE_REGION] = {
	/* Note: values are taken from HAS file. Also note that we take the addresses as it is */

	{0x270004, 4}, /* IPU7_V1_IA_CSS_PROXY_WRITE_REGION_GDA_CWM	*/
	{0x270008, 4}, /* IPU7_V1_IA_CSS_PROXY_WRITE_REGION_GDA_UWM	*/
	{0x27000C, 4}, /* IPU7_V1_IA_CSS_PROXY_WRITE_REGION_GDA_HWM	*/
	{0x270010, 4}, /* IPU7_V1_IA_CSS_PROXY_WRITE_REGION_GDA_MOWM*/
	{0x270014, 4}, /* IPU7_V1_IA_CSS_PROXY_WRITE_REGION_GDA_DDWM*/
	{0x270018, 4}, /* IPU7_V1_IA_CSS_PROXY_WRITE_REGION_GDA_SWM	*/
	{0x27001C, 4}  /* IPU7_V1_IA_CSS_PROXY_WRITE_REGION_GDA_RWM	*/
};

#endif /* defined(IPU7_V1_PROXY_INT) */

#endif /* __IA_CSS_ISYSAPI_PROXY_REGION_DEFS_H */
