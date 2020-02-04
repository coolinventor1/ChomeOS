/*
 * max98390.c  --  MAX98390 ALSA Soc Audio driver
 *
 * Copyright (C) 2018-2019 Maxim Integrated Products
 * Author: Vincent Dong <vincent.dong@maximintegrated.com>
 *
 *  This program is free software; you can redistribute  it and/or modify it
 *  under  the terms of  the GNU General  Public License as published by the
 *  Free Software Foundation;  either version 2 of the  License, or (at your
 *  option) any later version.
 */

#include <linux/acpi.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/regmap.h>
#include <linux/slab.h>
#include <linux/cdev.h>
#include <sound/pcm.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>
#include <linux/gpio.h>
#include <linux/of_gpio.h>
#include <sound/tlv.h>
#include "max98390.h"

static struct reg_default max98390_reg_defaults[] = {
	{ SOFTWARE_RESET , 0x00},
	{ INT_RAW1 , 0x00},
	{ INT_RAW2 , 0x00},
	{ INT_RAW3 , 0x00},
	{ INT_STATE1 , 0x00},
	{ INT_STATE2 , 0x00},
	{ INT_STATE3 , 0x00},
	{ INT_FLAG1 , 0x00},
	{ INT_FLAG2 , 0x00},
	{ INT_FLAG3 , 0x00},
	{ INT_EN1 , 0x00},
	{ INT_EN2 , 0x00},
	{ INT_EN3 , 0x00},
	{ INT_FLAG_CLR1 , 0x00},
	{ INT_FLAG_CLR2 , 0x00},
	{ INT_FLAG_CLR3 , 0x00},
	{ IRQ_CTRL , 0x00},
	{ CLK_MON , 0x00},
	{ DAT_MON , 0x00},
	{ WDOG_CTRL , 0x00},
	{ WDOG_RST , 0x00},
	{ MEAS_ADC_THERM_WARN_THRESH , 0x00},
	{ MEAS_ADC_THERM_SHDN_THRESH , 0x00},
	{ MEAS_ADC_THERM_HYSTERESIS , 0x00}, 
	{ PIN_CFG , 0x00},
	{ PCM_RX_EN_A , 0x00}, 
	{ PCM_RX_EN_B , 0x00},	
	{ PCM_TX_EN_A , 0x00},	
	{ PCM_TX_EN_B , 0x00},	
	{ PCM_TX_HIZ_CTRL_A , 0x00},
	{ PCM_TX_HIZ_CTRL_B , 0x00},
	{ PCM_CH_SRC_1 , 0x00}, 	
	{ PCM_CH_SRC_2 , 0x00}, 	
	{ PCM_CH_SRC_3 , 0x00}, 	
	{ PCM_MODE_CFG , 0x00}, 	
	{ PCM_MASTER_MODE , 0x00},	
	{ PCM_CLK_SETUP , 0x00},	
	{ PCM_SR_SETUP , 0x00}, 	
	{ ICC_RX_EN_A , 0x00},		
	{ ICC_RX_EN_B , 0x00},		
	{ ICC_TX_EN_A , 0x00},		
	{ ICC_TX_EN_B , 0x00},		
	{ ICC_HIZ_MANUAL_MODE , 0x00},
	{ ICC_TX_HIZ_EN_A , 0x00},	  
	{ ICC_TX_HIZ_EN_B , 0x00},	  
	{ ICC_LNK_EN , 0x00},		 
	{ AMP_DSP_CFG , 0x00},	  
	{ MAX98390_R203A_AMP_EN , 0x00},	   
	{ TONE_GEN_DC_CFG , 0x00},	 
	{ SPK_SRC_SEL , 0x00},		
	{ SSM_CFG , 0x00},	  
	{ MEAS_EN , 0x00},		
	{ MEAS_DSP_CFG , 0x00}, 	 
	{ BOOST_CTRL0 , 0x00},	   
	{ BOOST_CTRL3 , 0x00},	   
	{ BOOST_CTRL1 , 0x00},		 
	{ MEAS_ADC_CFG , 0x00}, 	 
	{ MEAS_ADC_BASE_MSB , 0x00},	
	{ MEAS_ADC_BASE_LSB , 0x00},	 
	{ ADC_CH0_DIVIDE , 0x00},	 
	{ ADC_CH1_DIVIDE , 0x00},	 
	{ ADC_CH2_DIVIDE , 0x00},	 
	{ ADC_CH0_FILT_CFG , 0x00}, 
	{ ADC_CH1_FILT_CFG , 0x00}, 
	{ ADC_CH2_FILT_CFG , 0x00}, 
	{ MEAS_ADC_CH0_READ , 0x00},
	{ MEAS_ADC_CH1_READ , 0x00},
	{ MEAS_ADC_CH2_READ , 0x00},
	{ PWR_GATE_CTL , 0x00}, 	
	{ PWR_GATE_STATUS , 0x00},	
	{ VBAT_LOW_STATUS , 0x00},	
	{ PVDD_LOW_STATUS , 0x00},	
	{ BROWNOUT_STATUS , 0x00},	
	{ BROWNOUT_EN , 0x00},		
	{ BROWNOUT_INFINITE_HOLD , 0x00},	 
	{ BROWNOUT_INFINITE_HOLD_CLR , 0x00},	  
	{ BROWNOUT_LVL_HOLD , 0x00},	 
	{ BROWNOUT_LVL1_THRESH , 0x00},  
	{ BROWNOUT_LVL2_THRESH , 0x00},  
	{ BROWNOUT_LVL3_THRESH , 0x00},  
	{ BROWNOUT_LVL4_THRESH , 0x00},  
	{ BROWNOUT_THRESH_HYSTERYSIS , 0x00},		
	{ BROWNOUT_AMP_LIMITER_ATK_REL , 0x00}, 	
	{ BROWNOUT_AMP_GAIN_ATK_REL , 0x00},	   
	{ BROWNOUT_AMP1_CLIP_MODE , 0x00},	 
	{ BROWNOUT_LVL1_CUR_LIMIT , 0x00},	 
	{ BROWNOUT_LVL1_AMP1_CTRL1 , 0x00},  
	{ BROWNOUT_LVL1_AMP1_CTRL2 , 0x00},  
	{ BROWNOUT_LVL1_AMP1_CTRL3 , 0x00},  
	{ BROWNOUT_LVL2_CUR_LIMIT , 0x00},	 
	{ BROWNOUT_LVL2_AMP1_CTRL1 , 0x00},  
	{ BROWNOUT_LVL2_AMP1_CTRL2 , 0x00},  
	{ BROWNOUT_LVL2_AMP1_CTRL3 , 0x00},  
	{ BROWNOUT_LVL3_CUR_LIMIT , 0x00},	 
	{ BROWNOUT_LVL3_AMP1_CTRL1 , 0x00},  
	{ BROWNOUT_LVL3_AMP1_CTRL2 , 0x00},  
	{ BROWNOUT_LVL3_AMP1_CTRL3 , 0x00},  
	{ BROWNOUT_LVL4_CUR_LIMIT , 0x00},	 
	{ BROWNOUT_LVL4_AMP1_CTRL1 , 0x00},  
	{ BROWNOUT_LVL4_AMP1_CTRL2 , 0x00},  
	{ BROWNOUT_LVL4_AMP1_CTRL3 , 0x00},  
	{ BROWNOUT_LOWEST_STATUS , 0x00},	 
	{ BROWNOUT_ILIM_HLD , 0x00},	
	{ BROWNOUT_LIM_HLD , 0x00}, 	
	{ BROWNOUT_CLIP_HLD , 0x00},	
	{ BROWNOUT_GAIN_HLD , 0x00},	
	{ ENV_TRACK_VOUT_HEADROOM , 0x00},	   
	{ ENV_TRACK_BOOST_VOUT_DELAY , 0x00},  
	{ ENV_TRACK_REL_RATE , 0x00}, 
	{ ENV_TRACK_HOLD_RATE , 0x00},	
	{ ENV_TRACK_CTRL , 0x00},		
	{ ENV_TRACK_BOOST_VOUT_READ , 0x00},   
	{ BOOST_BYPASS1 , 0x00},  
	{ BOOST_BYPASS2 , 0x00},  
	{ BOOST_BYPASS3 , 0x00},  
	{ FET_SCALING1 , 0x00},   
	{ FET_SCALING2 , 0x00},   
	{ FET_SCALING3 , 0x00},   
	{ FET_SCALING4 , 0x00},   
	{ SPK_SPEEDUP , 0x00},	  
	{ DSM_STBASS_HPF_B0_BYTE0		, 0x00},  
	{ DSM_STBASS_HPF_B0_BYTE1		, 0x00},  
	{ DSM_STBASS_HPF_B0_BYTE2		, 0x00},  
	{ DSM_STBASS_HPF_B1_BYTE0		, 0x00},  
	{ DSM_STBASS_HPF_B1_BYTE1		, 0x00},  
	{ DSM_STBASS_HPF_B1_BYTE2		, 0x00},  
	{ DSM_STBASS_HPF_B2_BYTE0		, 0x00},  
	{ DSM_STBASS_HPF_B2_BYTE1		, 0x00},  
	{ DSM_STBASS_HPF_B2_BYTE2		, 0x00},  
	{ DSM_STBASS_HPF_A1_BYTE0		, 0x00},  
	{ DSM_STBASS_HPF_A1_BYTE1		, 0x00},  
	{ DSM_STBASS_HPF_A1_BYTE2		, 0x00},  
	{ DSM_STBASS_HPF_A2_BYTE0		, 0x00},  
	{ DSM_STBASS_HPF_A2_BYTE1		, 0x00},  
	{ DSM_STBASS_HPF_A2_BYTE2		, 0x00},  
	{ DSM_STBASS_LPF_B0_BYTE0		, 0x00},  
	{ DSM_STBASS_LPF_B0_BYTE1		, 0x00},  
	{ DSM_STBASS_LPF_B0_BYTE2		, 0x00},  
	{ DSM_STBASS_LPF_B1_BYTE0		, 0x00},  
	{ DSM_STBASS_LPF_B1_BYTE1		, 0x00},  
	{ DSM_STBASS_LPF_B1_BYTE2		, 0x00},  
	{ DSM_STBASS_LPF_B2_BYTE0		, 0x00},  
	{ DSM_STBASS_LPF_B2_BYTE1		, 0x00},  
	{ DSM_STBASS_LPF_B2_BYTE2		, 0x00},  
	{ DSM_STBASS_LPF_A1_BYTE0		, 0x00},  
	{ DSM_STBASS_LPF_A1_BYTE1		, 0x00},  
	{ DSM_STBASS_LPF_A1_BYTE2		, 0x00},  
	{ DSM_STBASS_LPF_A2_BYTE0		, 0x00},  
	{ DSM_STBASS_LPF_A2_BYTE1		, 0x00},  
	{ DSM_STBASS_LPF_A2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ1_B0_BYTE0		, 0x00},  
	{ DSM_EQ_BQ1_B0_BYTE1		, 0x00},  
	{ DSM_EQ_BQ1_B0_BYTE2		, 0x00},  
	{ DSM_EQ_BQ1_B1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ1_B1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ1_B1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ1_B2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ1_B2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ1_B2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ1_A1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ1_A1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ1_A1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ1_A2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ1_A2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ1_A2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ2_B0_BYTE0		, 0x00},  
	{ DSM_EQ_BQ2_B0_BYTE1		, 0x00},  
	{ DSM_EQ_BQ2_B0_BYTE2		, 0x00},  
	{ DSM_EQ_BQ2_B1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ2_B1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ2_B1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ2_B2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ2_B2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ2_B2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ2_A1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ2_A1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ2_A1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ2_A2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ2_A2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ2_A2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ3_B0_BYTE0		, 0x00},  
	{ DSM_EQ_BQ3_B0_BYTE1		, 0x00},  
	{ DSM_EQ_BQ3_B0_BYTE2		, 0x00},  
	{ DSM_EQ_BQ3_B1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ3_B1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ3_B1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ3_B2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ3_B2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ3_B2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ3_A1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ3_A1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ3_A1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ3_A2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ3_A2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ3_A2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ4_B0_BYTE0		, 0x00},  
	{ DSM_EQ_BQ4_B0_BYTE1		, 0x00},  
	{ DSM_EQ_BQ4_B0_BYTE2		, 0x00},  
	{ DSM_EQ_BQ4_B1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ4_B1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ4_B1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ4_B2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ4_B2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ4_B2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ4_A1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ4_A1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ4_A1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ4_A2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ4_A2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ4_A2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ5_B0_BYTE0		, 0x00},  
	{ DSM_EQ_BQ5_B0_BYTE1		, 0x00},  
	{ DSM_EQ_BQ5_B0_BYTE2		, 0x00},  
	{ DSM_EQ_BQ5_B1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ5_B1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ5_B1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ5_B2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ5_B2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ5_B2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ5_A1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ5_A1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ5_A1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ5_A2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ5_A2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ5_A2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ6_B0_BYTE0		, 0x00},  
	{ DSM_EQ_BQ6_B0_BYTE1		, 0x00},  
	{ DSM_EQ_BQ6_B0_BYTE2		, 0x00},  
	{ DSM_EQ_BQ6_B1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ6_B1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ6_B1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ6_B2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ6_B2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ6_B2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ6_A1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ6_A1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ6_A1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ6_A2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ6_A2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ6_A2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ7_B0_BYTE0		, 0x00},  
	{ DSM_EQ_BQ7_B0_BYTE1		, 0x00},  
	{ DSM_EQ_BQ7_B0_BYTE2		, 0x00},  
	{ DSM_EQ_BQ7_B1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ7_B1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ7_B1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ7_B2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ7_B2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ7_B2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ7_A1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ7_A1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ7_A1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ7_A2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ7_A2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ7_A2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ8_B0_BYTE0		, 0x00},  
	{ DSM_EQ_BQ8_B0_BYTE1		, 0x00},  
	{ DSM_EQ_BQ8_B0_BYTE2		, 0x00},  
	{ DSM_EQ_BQ8_B1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ8_B1_BYTE1		, 0x00},  
	{ DSM_EQ_BQ8_B1_BYTE2		, 0x00},  
	{ DSM_EQ_BQ8_B2_BYTE0		, 0x00},  
	{ DSM_EQ_BQ8_B2_BYTE1		, 0x00},  
	{ DSM_EQ_BQ8_B2_BYTE2		, 0x00},  
	{ DSM_EQ_BQ8_A1_BYTE0		, 0x00},  
	{ DSM_EQ_BQ8_A1_BYTE1		, 0x00}, 
	{ DSM_EQ_BQ8_A1_BYTE2		, 0x00}, 
	{ DSM_EQ_BQ8_A2_BYTE0		, 0x00}, 
	{ DSM_EQ_BQ8_A2_BYTE1		, 0x00}, 
	{ DSM_EQ_BQ8_A2_BYTE2		, 0x00}, 
	{ DSM_LFX_BQ_B0_BYTE0		, 0x00}, 
	{ DSM_LFX_BQ_B0_BYTE1		, 0x00}, 
	{ DSM_LFX_BQ_B0_BYTE2		, 0x00}, 
	{ DSM_LFX_BQ_B1_BYTE0		, 0x00}, 
	{ DSM_LFX_BQ_B1_BYTE1		, 0x00}, 
	{ DSM_LFX_BQ_B1_BYTE2		, 0x00}, 
	{ DSM_LFX_BQ_B2_BYTE0		, 0x00}, 
	{ DSM_LFX_BQ_B2_BYTE1		, 0x00}, 
	{ DSM_LFX_BQ_B2_BYTE2		, 0x00}, 
	{ DSM_LFX_BQ_A1_BYTE0		, 0x00}, 
	{ DSM_LFX_BQ_A1_BYTE1		, 0x00}, 
	{ DSM_LFX_BQ_A1_BYTE2		, 0x00}, 
	{ DSM_LFX_BQ_A2_BYTE0		, 0x00}, 
	{ DSM_LFX_BQ_A2_BYTE1		, 0x00}, 
	{ DSM_LFX_BQ_A2_BYTE2		, 0x00}, 
	{ DSM_PPR_HPF_B0_BYTE0	, 0x00},  
	{ DSM_PPR_HPF_B0_BYTE1	, 0x00},  
	{ DSM_PPR_HPF_B0_BYTE2	, 0x00},  
	{ DSM_PPR_HPF_B1_BYTE0	, 0x00},  
	{ DSM_PPR_HPF_B1_BYTE1	, 0x00},  
	{ DSM_PPR_HPF_B1_BYTE2	, 0x00},  
	{ DSM_PPR_HPF_B2_BYTE0	, 0x00},  
	{ DSM_PPR_HPF_B2_BYTE1	, 0x00},  
	{ DSM_PPR_HPF_B2_BYTE2	, 0x00},  
	{ DSM_PPR_HPF_A1_BYTE0	, 0x00},  
	{ DSM_PPR_HPF_A1_BYTE1	, 0x00},  
	{ DSM_PPR_HPF_A1_BYTE2	, 0x00},  
	{ DSM_PPR_HPF_A2_BYTE0	, 0x00},  
	{ DSM_PPR_HPF_A2_BYTE1	, 0x00},  
	{ DSM_PPR_HPF_A2_BYTE2	, 0x00},  
	{ DSM_PPR_LPF_B0_BYTE0	, 0x00},  
	{ DSM_PPR_LPF_B0_BYTE1	, 0x00},  
	{ DSM_PPR_LPF_B0_BYTE2	, 0x00},  
	{ DSM_PPR_LPF_B1_BYTE0	, 0x00},  
	{ DSM_PPR_LPF_B1_BYTE1	, 0x00},  
	{ DSM_PPR_LPF_B1_BYTE2	, 0x00},  
	{ DSM_PPR_LPF_B2_BYTE0	, 0x00},  
	{ DSM_PPR_LPF_B2_BYTE1	, 0x00},  
	{ DSM_PPR_LPF_B2_BYTE2	, 0x00},  
	{ DSM_PPR_LPF_A1_BYTE0	, 0x00},  
	{ DSM_PPR_LPF_A1_BYTE1	, 0x00},  
	{ DSM_PPR_LPF_A1_BYTE2	, 0x00},  
	{ DSM_PPR_LPF_A2_BYTE0	, 0x00},  
	{ DSM_PPR_LPF_A2_BYTE1	, 0x00},  
	{ DSM_PPR_LPF_A2_BYTE2	, 0x00},  
	{ DSM_SPL_BQ_B0_BYTE0		, 0x00},  
	{ DSM_SPL_BQ_B0_BYTE1		, 0x00},  
	{ DSM_SPL_BQ_B0_BYTE2		, 0x00},  
	{ DSM_SPL_BQ_B1_BYTE0		, 0x00},  
	{ DSM_SPL_BQ_B1_BYTE1		, 0x00},  
	{ DSM_SPL_BQ_B1_BYTE2		, 0x00},  
	{ DSM_SPL_BQ_B2_BYTE0		, 0x00},  
	{ DSM_SPL_BQ_B2_BYTE1		, 0x00},  
	{ DSM_SPL_BQ_B2_BYTE2		, 0x00},  
	{ DSM_SPL_BQ_A1_BYTE0		, 0x00},  
	{ DSM_SPL_BQ_A1_BYTE1		, 0x00},  
	{ DSM_SPL_BQ_A1_BYTE2		, 0x00},  
	{ DSM_SPL_BQ_A2_BYTE0		, 0x00},  
	{ DSM_SPL_BQ_A2_BYTE1		, 0x00},	  
	{ DSM_SPL_BQ_A2_BYTE2		, 0x00},	  
	{ DSM_EXCUR_BQ_B0_BYTE0 	, 0x00},  
	{ DSM_EXCUR_BQ_B0_BYTE1 	, 0x00},  
	{ DSM_EXCUR_BQ_B0_BYTE2 	, 0x00},  
	{ DSM_EXCUR_BQ_B1_BYTE0 	, 0x00},  
	{ DSM_EXCUR_BQ_B1_BYTE1 	, 0x00},  
	{ DSM_EXCUR_BQ_B1_BYTE2 	, 0x00},  
	{ DSM_EXCUR_BQ_B2_BYTE0 	, 0x00},  
	{ DSM_EXCUR_BQ_B2_BYTE1 	, 0x00},  
	{ DSM_EXCUR_BQ_B2_BYTE2 	, 0x00},  
	{ DSM_EXCUR_BQ_A1_BYTE0 	, 0x00},  
	{ DSM_EXCUR_BQ_A1_BYTE1 	, 0x00},  
	{ DSM_EXCUR_BQ_A1_BYTE2 	, 0x00},  
	{ DSM_EXCUR_BQ_A2_BYTE0 	, 0x00},  
	{ DSM_EXCUR_BQ_A2_BYTE1 	, 0x00},  
	{ DSM_EXCUR_BQ_A2_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF1_B0_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF1_B0_BYTE1 	, 0x00},  
	{ DSM_EXCPROT_HPF1_B0_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF1_B1_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF1_B1_BYTE1 	, 0x00},  
	{ DSM_EXCPROT_HPF1_B1_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF1_B2_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF1_B2_BYTE1 	, 0x00},  
	{ DSM_EXCPROT_HPF1_B2_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF1_A1_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF1_A1_BYTE1 	, 0x00},  
	{ DSM_EXCPROT_HPF1_A1_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF1_A2_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF1_A2_BYTE1 	, 0x00},  
	{ DSM_EXCPROT_HPF1_A2_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF2_B0_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF2_B0_BYTE1 	, 0x00},  
	{ DSM_EXCPROT_HPF2_B0_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF2_B1_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF2_B1_BYTE1 	, 0x00},  
	{ DSM_EXCPROT_HPF2_B1_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF2_B2_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF2_B2_BYTE1 	, 0x00},  
	{ DSM_EXCPROT_HPF2_B2_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF2_A1_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF2_A1_BYTE1 	, 0x00},  
	{ DSM_EXCPROT_HPF2_A1_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF2_A2_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF2_A2_BYTE1 	, 0x00},  
	{ DSM_EXCPROT_HPF2_A2_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF3_B0_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF3_B0_BYTE1 	, 0x00},  
	{ DSM_EXCPROT_HPF3_B0_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF3_B1_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF3_B1_BYTE1 	, 0x00},  
	{ DSM_EXCPROT_HPF3_B1_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF3_B2_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF3_B2_BYTE1 	, 0x00},  
	{ DSM_EXCPROT_HPF3_B2_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF3_A1_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF3_A1_BYTE1 	, 0x00},  
	{ DSM_EXCPROT_HPF3_A1_BYTE2 	, 0x00},  
	{ DSM_EXCPROT_HPF3_A2_BYTE0 	, 0x00},  
	{ DSM_EXCPROT_HPF3_A2_BYTE1 	, 0x00}, 
	{ DSM_EXCPROT_HPF3_A2_BYTE2 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_B0_BYTE0 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_B0_BYTE1 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_B0_BYTE2 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_B1_BYTE0 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_B1_BYTE1 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_B1_BYTE2 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_B2_BYTE0 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_B2_BYTE1 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_B2_BYTE2 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_A1_BYTE0 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_A1_BYTE1 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_A1_BYTE2 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_A2_BYTE0 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_A2_BYTE1 	, 0x00}, 
	{ DSM_EXCPROT_HPF4_A2_BYTE2 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_B0_BYTE0 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_B0_BYTE1 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_B0_BYTE2 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_B1_BYTE0 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_B1_BYTE1 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_B1_BYTE2 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_B2_BYTE0 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_B2_BYTE1 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_B2_BYTE2 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_A1_BYTE0 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_A1_BYTE1 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_A1_BYTE2 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_A2_BYTE0 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_A2_BYTE1 	, 0x00}, 
	{ DSM_EXCPROT_HPF5_A2_BYTE2 	, 0x00}, 
	{ DSM_DEBUZZ_BPF_B0_BYTE0		, 0x00},  
	{ DSM_DEBUZZ_BPF_B0_BYTE1		, 0x00},  
	{ DSM_DEBUZZ_BPF_B0_BYTE2		, 0x00},  
	{ DSM_DEBUZZ_BPF_B1_BYTE0		, 0x00},  
	{ DSM_DEBUZZ_BPF_B1_BYTE1		, 0x00},  
	{ DSM_DEBUZZ_BPF_B1_BYTE2		, 0x00},  
	{ DSM_DEBUZZ_BPF_B2_BYTE0		, 0x00},  
	{ DSM_DEBUZZ_BPF_B2_BYTE1		, 0x00},  
	{ DSM_DEBUZZ_BPF_B2_BYTE2		, 0x00},  
	{ DSM_DEBUZZ_BPF_A1_BYTE0		, 0x00},  
	{ DSM_DEBUZZ_BPF_A1_BYTE1		, 0x00},  
	{ DSM_DEBUZZ_BPF_A1_BYTE2		, 0x00},  
	{ DSM_DEBUZZ_BPF_A2_BYTE0		, 0x00},  
	{ DSM_DEBUZZ_BPF_A2_BYTE1		, 0x00},  
	{ DSM_DEBUZZ_BPF_A2_BYTE2		, 0x00},  
	{ DSM_DEBUZZ_PORT_B0_BYTE0		, 0x00},   
	{ DSM_DEBUZZ_PORT_B0_BYTE1		, 0x00},   
	{ DSM_DEBUZZ_PORT_B0_BYTE2		, 0x00},   
	{ DSM_DEBUZZ_PORT_B1_BYTE0		, 0x00},   
	{ DSM_DEBUZZ_PORT_B1_BYTE1		, 0x00},   
	{ DSM_DEBUZZ_PORT_B1_BYTE2		, 0x00},   
	{ DSM_DEBUZZ_PORT_B2_BYTE0		, 0x00},   
	{ DSM_DEBUZZ_PORT_B2_BYTE1		, 0x00},   
	{ DSM_DEBUZZ_PORT_B2_BYTE2		, 0x00},   
	{ DSM_DEBUZZ_PORT_A1_BYTE0		, 0x00},   
	{ DSM_DEBUZZ_PORT_A1_BYTE1		, 0x00},   
	{ DSM_DEBUZZ_PORT_A1_BYTE2		, 0x00},   
	{ DSM_DEBUZZ_PORT_A2_BYTE0		, 0x00},   
	{ DSM_DEBUZZ_PORT_A2_BYTE1		, 0x00},   
	{ DSM_DEBUZZ_PORT_A2_BYTE2		, 0x00},   
	{ DSM_DEBUZZ_NOTCH_B0_BYTE0 	, 0x00},   
	{ DSM_DEBUZZ_NOTCH_B0_BYTE1 	, 0x00},   
	{ DSM_DEBUZZ_NOTCH_B0_BYTE2 	, 0x00},   
	{ DSM_DEBUZZ_NOTCH_B1_BYTE0 	, 0x00},   
	{ DSM_DEBUZZ_NOTCH_B1_BYTE1 	, 0x00},   
	{ DSM_DEBUZZ_NOTCH_B1_BYTE2 	, 0x00},   
	{ DSM_DEBUZZ_NOTCH_B2_BYTE0 	, 0x00},   
	{ DSM_DEBUZZ_NOTCH_B2_BYTE1 	, 0x00},   
	{ DSM_DEBUZZ_NOTCH_B2_BYTE2 	, 0x00},   
	{ DSM_DEBUZZ_NOTCH_A1_BYTE0 	, 0x00},   
	{ DSM_DEBUZZ_NOTCH_A1_BYTE1 	, 0x00},   
	{ DSM_DEBUZZ_NOTCH_A1_BYTE2 	, 0x00},   
	{ DSM_DEBUZZ_NOTCH_A2_BYTE0 	, 0x00},   
	{ DSM_DEBUZZ_NOTCH_A2_BYTE1 	, 0x00},   
	{ DSM_DEBUZZ_NOTCH_A2_BYTE2 	, 0x00},   
	{ DSM_THERMAL_BQ_B0_BYTE0		, 0x00}, 
	{ DSM_THERMAL_BQ_B0_BYTE1		, 0x00}, 
	{ DSM_THERMAL_BQ_B0_BYTE2		, 0x00}, 
	{ DSM_THERMAL_BQ_B1_BYTE0		, 0x00}, 
	{ DSM_THERMAL_BQ_B1_BYTE1		, 0x00}, 
	{ DSM_THERMAL_BQ_B1_BYTE2		, 0x00}, 
	{ DSM_THERMAL_BQ_B2_BYTE0		, 0x00}, 
	{ DSM_THERMAL_BQ_B2_BYTE1		, 0x00}, 
	{ DSM_THERMAL_BQ_B2_BYTE2		, 0x00}, 
	{ DSM_THERMAL_BQ_A1_BYTE0		, 0x00}, 
	{ DSM_THERMAL_BQ_A1_BYTE1		, 0x00}, 
	{ DSM_THERMAL_BQ_A1_BYTE2		, 0x00}, 
	{ DSM_THERMAL_BQ_A2_BYTE0		, 0x00}, 
	{ DSM_THERMAL_BQ_A2_BYTE1		, 0x00}, 
	{ DSM_THERMAL_BQ_A2_BYTE2		, 0x00}, 
	{ DSM_WBDRC_FILT1_B0_BYTE0		, 0x00},   
	{ DSM_WBDRC_FILT1_B0_BYTE1		, 0x00},   
	{ DSM_WBDRC_FILT1_B0_BYTE2		, 0x00},   
	{ DSM_WBDRC_FILT1_B1_BYTE0		, 0x00},   
	{ DSM_WBDRC_FILT1_B1_BYTE1		, 0x00},   
	{ DSM_WBDRC_FILT1_B1_BYTE2		, 0x00},   
	{ DSM_WBDRC_FILT1_B2_BYTE0		, 0x00},   
	{ DSM_WBDRC_FILT1_B2_BYTE1		, 0x00},   
	{ DSM_WBDRC_FILT1_B2_BYTE2		, 0x00},   
	{ DSM_WBDRC_FILT1_A1_BYTE0		, 0x00},   
	{ DSM_WBDRC_FILT1_A1_BYTE1		, 0x00},   
	{ DSM_WBDRC_FILT1_A1_BYTE2		, 0x00},   
	{ DSM_WBDRC_FILT1_A2_BYTE0		, 0x00},   
	{ DSM_WBDRC_FILT1_A2_BYTE1		, 0x00},   
	{ DSM_WBDRC_FILT1_A2_BYTE2		, 0x00},   
	{ DSM_WBDRC_FILT2_B0_BYTE0		, 0x00},   
	{ DSM_WBDRC_FILT2_B0_BYTE1		, 0x00},   
	{ DSM_WBDRC_FILT2_B0_BYTE2		, 0x00},   
	{ DSM_WBDRC_FILT2_B1_BYTE0		, 0x00},   
	{ DSM_WBDRC_FILT2_B1_BYTE1		, 0x00},   
	{ DSM_WBDRC_FILT2_B1_BYTE2		, 0x00},   
	{ DSM_WBDRC_FILT2_B2_BYTE0		, 0x00},   
	{ DSM_WBDRC_FILT2_B2_BYTE1		, 0x00},   
	{ DSM_WBDRC_FILT2_B2_BYTE2		, 0x00},   
	{ DSM_WBDRC_FILT2_A1_BYTE0		, 0x00},   
	{ DSM_WBDRC_FILT2_A1_BYTE1		, 0x00},   
	{ DSM_WBDRC_FILT2_A1_BYTE2		, 0x00},   
	{ DSM_WBDRC_FILT2_A2_BYTE0		, 0x00},   
	{ DSM_WBDRC_FILT2_A2_BYTE1		, 0x00},   
	{ DSM_WBDRC_FILT2_A2_BYTE2		, 0x00},   
	{ DSM_PPR_RELEASE_TIME_BYTE0	, 0x00},   
	{ DSM_PPR_RELEASE_TIME_BYTE1	, 0x00},   
	{ DSM_PPR_RELEASE_TIME_BYTE2	, 0x00},   
	{ DSM_PPR_ATTACK_TIME_BYTE0 	, 0x00},   
	{ DSM_PPR_ATTACK_TIME_BYTE1 	, 0x00},   
	{ DSM_PPR_ATTACK_TIME_BYTE2 	, 0x00},   
	{ DSM_DEBUZZER_RELEASE_TIME_BYTE0		, 0x00},  
	{ DSM_DEBUZZER_RELEASE_TIME_BYTE1		, 0x00},  
	{ DSM_DEBUZZER_RELEASE_TIME_BYTE2		, 0x00},  
	{ DSM_DEBUZZER_ATTACK_TIME_BYTE0		, 0x00},  
	{ DSM_DEBUZZER_ATTACK_TIME_BYTE1		, 0x00},  
	{ DSM_DEBUZZER_ATTACK_TIME_BYTE2		, 0x00},  
	{ DSMIG_WB_DRC_RELEASE_TIME_1		, 0x00},   
	{ DSMIG_WB_DRC_RELEASE_TIME_2		, 0x00},   
	{ DSMIG_WB_DRC_ATTACK_TIME_1		, 0x00},   
	{ DSMIG_WB_DRC_ATTACK_TIME_2		, 0x00},   
	{ DSMIG_WB_DRC_COMPRESSION_RATIO	, 0x00},	  
	{ DSMIG_WB_DRC_COMPRESSION_THRESHOLD	, 0x00},  
	{ DSMIG_WB_DRC_MAKEUPGAIN				, 0x00},	 
	{ DSMIG_WB_DRC_NOISE_GATE_THRESHOLD 	, 0x00},   
	{ DSMIG_WBDRC_HPF_ENABLE				, 0x00}, 
	{ DSMIG_WB_DRC_TEST_SMOOTHER_OUT_EN 	, 0x00}, 
	{ DSMIG_PPR_THRESHOLD					, 0x00},	
	{ DSM_Stereo_Bass_Channel_Select		, 0x00}, 
	{ DSM_TPROT_THRESHOLD_BYTE0 			, 0x00},   
	{ DSM_TPROT_THRESHOLD_BYTE1 			, 0x00},   
	{ DSM_TPROT_ROOM_TEMPERATURE_BYTE0		, 0x00},
	{ DSM_TPROT_ROOM_TEMPERATURE_BYTE1		, 0x00}, 
	{ DSM_TPROT_RECIP_RDC_ROOM_BYTE0		, 0x00},  
	{ DSM_TPROT_RECIP_RDC_ROOM_BYTE1		, 0x00},  
	{ DSM_TPROT_RECIP_RDC_ROOM_BYTE2		, 0x00},  
	{ DSM_TPROT_RECIP_TCONST_BYTE0			, 0x00},  
	{ DSM_TPROT_RECIP_TCONST_BYTE1			, 0x00},  
	{ DSM_TPROT_RECIP_TCONST_BYTE2			, 0x00},  
	{ DSM_THERMAL_ATTENUATION_SETTINGS		, 0x00},
	{ DSM_THERMAL_PILOT_TONE_ATTENUATION	, 0x00}, 
	{ DSM_TPROT_PG_TEMP_THRESH_BYTE0		, 0x00}, 
	{ DSM_TPROT_PG_TEMP_THRESH_BYTE1		, 0x00}, 
	{ THERMAL_RDC_RD_BACK_BYTE1 , 0x00},	 
	{ THERMAL_RDC_RD_BACK_BYTE0 , 0x00},	 
	/* Hidden in datasheet 0x239e - 0x23b1 */
	{ THERMAL_COILTEMP_RD_BACK_BYTE1 , 0x00},  
	{ THERMAL_COILTEMP_RD_BACK_BYTE0 , 0x00},  
	{ DSMIG_EXCURSION_PROTECTION_RELEASE_TIME_BYTE_0	, 0x00},  
	{ DSMIG_EXCURSION_PROTECTION_RELEASE_TIME_BYTE_1	, 0x00},  
	{ DSMIG_EXCURSION_PROTECTION_THRESHOLD		, 0x00}, 
	{ DSMIG_EXCURSION_PROTECTION_DEL_BUFFER 	, 0x00}, 
	{ SHP_FILTER_INDEX_BYTE3 , 0x00},	  
	{ SHP_FILTER_INDEX_BYTE2 , 0x00},	 
	{ SHP_FILTER_INDEX_BYTE1 , 0x00},	 
	{ SHP_FILTER_INDEX_BYTE0 , 0x00},	 
	{ TEST_SHP_FI_OVERRIDE_EN , 0x00},	 
	{ SHP_FILTER_INDEX_RD_BACK_BYTE3 , 0x00},  
	{ SHP_FILTER_INDEX_RD_BACK_BYTE2 , 0x00},  
	{ SHP_FILTER_INDEX_RD_BACK_BYTE1 , 0x00},  
	{ SHP_FILTER_INDEX_RD_BACK_BYTE0 , 0x00},  
	{ DSMIG_DEBUZZER_THRESHOLD		, 0x00}, 
	{ DSMIG_DEBUZZER_ALPHA_COEF_TEST_ONLY		, 0x00}, 
	{ DSM_VOL_ENA	   , 0x00},   
	{ DSM_VOL_CTRL	   , 0x00},   
	{ DSMIG_EN		   , 0x00},   
	{ DSP_GLOBAL_EN    , 0x00},   
	{ DSM_THERMAL_GAIN , 0x00}, 
	{ DSM_PPR_GAIN	   , 0x00}, 	
	{ DSM_DBZ_GAIN	   , 0x00}, 	
	{ DSM_WBDRC_GAIN   , 0x00},   
	{ MAX98390_R23FF_GLOBAL_EN , 0x01},   
	{ MAX98390_R24FF_REV_ID    , 0xFF}, 	 
};


static int max98390_dai_set_fmt(struct snd_soc_dai *codec_dai, unsigned int fmt)
{
	struct snd_soc_codec *codec = codec_dai->codec;
	struct max98390_priv *max98390 = snd_soc_codec_get_drvdata(codec);
	unsigned int mode = 0;
	unsigned int format = 0;
	bool use_pdm = false;
	unsigned int invert = 0;

	printk("%s:Enter\n", __func__);

	dev_dbg(codec->dev, "%s: fmt 0x%08X\n", __func__, fmt);

	return 0;
}

static int max98390_dai_hw_params(struct snd_pcm_substream *substream,
	struct snd_pcm_hw_params *params,
	struct snd_soc_dai *dai)
{
	struct snd_soc_codec *codec = dai->codec;
	struct max98390_priv *max98390 = snd_soc_codec_get_drvdata(codec);
	unsigned int sampling_rate = 0;
	unsigned int chan_sz = 0;

	printk("%s:Enter\n", __func__);

	return 0;
}

static int max98390_dai_tdm_slot(struct snd_soc_dai *dai,
	unsigned int tx_mask, unsigned int rx_mask,
	int slots, int slot_width)
{
	struct snd_soc_codec *codec = dai->codec;
	struct max98390_priv *max98390 = snd_soc_codec_get_drvdata(codec);
	
	int bsel = 0;
	unsigned int chan_sz = 0;
	printk("%s:Enter\n", __func__);

	if (!tx_mask && !rx_mask && !slots && !slot_width)
		max98390->tdm_mode = false;
	else
		max98390->tdm_mode = true;

	return 0;
}

#define MAX98390_RATES SNDRV_PCM_RATE_8000_48000

#define MAX98390_FORMATS (SNDRV_PCM_FMTBIT_S16_LE | \
	SNDRV_PCM_FMTBIT_S24_LE | SNDRV_PCM_FMTBIT_S32_LE)

static int max98390_dai_set_sysclk(struct snd_soc_dai *dai,
	int clk_id, unsigned int freq, int dir)
{
	struct snd_soc_codec *codec = dai->codec;
	struct max98390_priv *max98390 = snd_soc_codec_get_drvdata(codec);
	printk("%s:Enter\n", __func__);

	max98390->sysclk = freq;
	return 0;
}

static const struct snd_soc_dai_ops max98390_dai_ops = {
	.set_sysclk = max98390_dai_set_sysclk,
	.set_fmt = max98390_dai_set_fmt,
	.hw_params = max98390_dai_hw_params,
	.set_tdm_slot = max98390_dai_tdm_slot,
};

static int max98390_feedforward_event(struct snd_soc_dapm_widget *w,
				      struct snd_kcontrol *kcontrol,
				      int event)
{
	u32  ret = 0;
	struct snd_soc_codec *codec = snd_soc_dapm_to_codec(w->dapm);

	printk("%s:Enter\n", __func__);
	
	switch(event){
		case SND_SOC_DAPM_POST_PMU:
			printk("SND_SOC_DAPM_POST_PMU event in %s\n", __func__);
			break;
		case SND_SOC_DAPM_POST_PMD:
			printk("SND_SOC_DAPM_POST_PMD event in %s\n", __func__);
			break;
		case SND_SOC_DAPM_PRE_PMU:
			printk("SND_SOC_DAPM_PRE_PMU event in %s\n", __func__);
			break;
		case SND_SOC_DAPM_PRE_PMD:
			printk("SND_SOC_DAPM_PRE_PMD event in %s\n", __func__);
			break;
		default:
			break;
	}
	
	return ret;
}

static int max98390_feedback_event(struct snd_soc_dapm_widget *w,
				   struct snd_kcontrol *kcontrol,
				   int event)
{
	u32  ret = 0;
	struct snd_soc_codec *codec = snd_soc_dapm_to_codec(w->dapm);

	printk("%s:Enter\n", __func__);

	switch(event){
		case SND_SOC_DAPM_POST_PMU:
			printk("SND_SOC_DAPM_POST_PMU event in %s\n", __func__);
			break;
		case SND_SOC_DAPM_POST_PMD:
			printk("SND_SOC_DAPM_POST_PMD event in %s\n", __func__);
			break;
		case SND_SOC_DAPM_PRE_PMU:
			printk("SND_SOC_DAPM_PRE_PMU event in %s\n", __func__);
			break;
		case SND_SOC_DAPM_PRE_PMD:
			printk("SND_SOC_DAPM_PRE_PMD event in %s\n", __func__);
			break;
		default:
			break;
	}

	return ret;
}


static const struct snd_soc_dapm_widget max98390_dapm_widgets[] = {
	SND_SOC_DAPM_DAC_E("DACs", "HiFi Playback", SND_SOC_NOPM, 0, 0,
		max98390_feedforward_event,
		SND_SOC_DAPM_PRE_PMU | SND_SOC_DAPM_POST_PMU |
		SND_SOC_DAPM_PRE_PMD | SND_SOC_DAPM_POST_PMD),
	SND_SOC_DAPM_ADC_E("ADCs", "HiFi Capture", SND_SOC_NOPM, 0, 0,
		max98390_feedback_event,
		SND_SOC_DAPM_PRE_PMU | SND_SOC_DAPM_POST_PMU |
		SND_SOC_DAPM_PRE_PMD | SND_SOC_DAPM_POST_PMD),
	SND_SOC_DAPM_INPUT("MAX98390_IN"),
	SND_SOC_DAPM_OUTPUT("MAX98390_OUT"),
};

static const struct snd_soc_dapm_route max98390_audio_map[] = {
	{"MAX98390_OUT", NULL, "DACs"},
	{"ADCs", NULL, "MAX98390_IN"},
};

static DECLARE_TLV_DB_SCALE(max98390_digital_tlv, -1600, 25, 0);

static bool max98390_readable_register(struct device *dev, unsigned int reg)
{
	printk("%s:Enter\n", __func__);

	switch (reg) {
	case INT_RAW1 ... MAX98390_R24FF_REV_ID:
		return true;
	default:
		return false;
	}
};

static bool max98390_volatile_reg(struct device *dev, unsigned int reg)
{
	printk("%s:Enter\n", __func__);

	switch (reg) {
	case INT_RAW1 ... BROWNOUT_LOWEST_STATUS:
		return true;
	default:
		return false;
	}
}

static const char * const max98390_boost_voltage_text[] = {
	"6.5V", "6.625V", "6.75V", "6.875V", "7V", "7.125V", "7.25V", "7.375V",
	"7.5V", "7.625V", "7.75V", "7.875V", "8V", "8.125V", "8.25V", "8.375V",
	"8.5V", "8.625V", "8.75V", "8.875V", "9V", "9.125V", "9.25V", "9.375V",
	"9.5V", "9.625V", "9.75V", "9.875V", "10V"
};

static SOC_ENUM_SINGLE_DECL(max98390_boost_voltage,
		BOOST_CTRL0, 0,
		max98390_boost_voltage_text);

static const char * const max98390_current_limit_text[] = {
	"1.00A", "1.10A", "1.20A", "1.30A", "1.40A", "1.50A", "1.60A", "1.70A",
	"1.80A", "1.90A", "2.00A", "2.10A", "2.20A", "2.30A", "2.40A", "2.50A",
	"2.60A", "2.70A", "2.80A", "2.90A", "3.00A", "3.10A", "3.20A", "3.30A",
	"3.40A", "3.50A", "3.60A", "3.70A", "3.80A", "3.90A", "4.00A", "4.10A"
};

static SOC_ENUM_SINGLE_DECL(max98390_current_limit,
		BOOST_CTRL1, 1,
		max98390_current_limit_text);

static const struct snd_kcontrol_new max98390_snd_controls[] = {
	/*
	SOC_SINGLE_TLV("Digital Volume", DSM_VOL_CTRL,
		0, (1<<MAX98390_AMP_VOL_WIDTH)-1, 0,
		max98390_digital_tlv),
	SOC_ENUM("Boost Output Voltage", max98390_boost_voltage),
	SOC_ENUM("Current Limit", max98390_current_limit),
	*/
};

static struct snd_soc_dai_driver max98390_dai[] = {
	{
		.name = "max98390-aif1",
		.playback = {
			.stream_name = "HiFi Playback",
			.channels_min = 1,
			.channels_max = 2,
			.rates = MAX98390_RATES,
			.formats = MAX98390_FORMATS,
		},
		.capture = {
			.stream_name = "HiFi Capture",
			.channels_min = 1,
			.channels_max = 2,
			.rates = MAX98390_RATES,
			.formats = MAX98390_FORMATS,
		},
		.ops = &max98390_dai_ops,
	}
};

static int max98390_probe(struct snd_soc_codec *codec)
{
	//struct max98390_priv *max98390 = snd_soc_codec_get_drvdata(codec);
	struct snd_soc_dapm_context *dapm = snd_soc_codec_get_dapm(codec);
	
	int i;

	printk("ASoC: max98390_probe \n");

	snd_soc_dapm_ignore_suspend(dapm, "MAX98390_OUT");
	snd_soc_dapm_ignore_suspend(dapm, "MAX98390_IN");
	snd_soc_dapm_ignore_suspend(dapm, "HiFi Playback");
	snd_soc_dapm_ignore_suspend(dapm, "HiFi Capture");

	snd_soc_dapm_sync(dapm);

	return 0;
}

#ifdef CONFIG_PM_SLEEP
static int max98390_suspend(struct device *dev)
{
	struct max98390_priv *max98390 = dev_get_drvdata(dev);
	printk("%s:Enter\n", __func__);

	regcache_cache_only(max98390->regmap, true);
	regcache_mark_dirty(max98390->regmap);
	return 0;
}
static int max98390_resume(struct device *dev)
{
	struct max98390_priv *max98390 = dev_get_drvdata(dev);
	printk("%s:Enter\n", __func__);

	regmap_write(max98390->regmap,
		SOFTWARE_RESET, SOFT_RESET);
	regcache_cache_only(max98390->regmap, false);
	regcache_sync(max98390->regmap);
	return 0;
}
#endif

static const struct dev_pm_ops max98390_pm = {
	SET_SYSTEM_SLEEP_PM_OPS(max98390_suspend, max98390_resume)
};

static const struct snd_soc_codec_driver soc_codec_dev_max98390 = {
	.probe = max98390_probe,
	.component_driver = {
		.controls = max98390_snd_controls,
		.num_controls = ARRAY_SIZE(max98390_snd_controls),
		.dapm_widgets = max98390_dapm_widgets,
		.num_dapm_widgets = ARRAY_SIZE(max98390_dapm_widgets),
		.dapm_routes = max98390_audio_map,
		.num_dapm_routes = ARRAY_SIZE(max98390_audio_map),
	},
};


static const struct regmap_config max98390_regmap = {
	.reg_bits         = 16,
	.val_bits         = 8,
	.max_register     = MAX98390_R24FF_REV_ID,
//	.reg_defaults     = max98390_reg_defaults,
//	.num_reg_defaults = ARRAY_SIZE(max98390_reg_defaults),
//	.readable_reg	  = max98390_readable_register,
//	.volatile_reg	  = max98390_volatile_reg,
	.cache_type       = REGCACHE_RBTREE,
};


#ifdef CONFIG_OF
static const struct of_device_id max98390_dt_ids[] = {
	{ .compatible = "maxim, max98390", },
	{ }
};
MODULE_DEVICE_TABLE(of, max98390_dt_ids);
#endif


static int max98390_i2c_probe(struct i2c_client *i2c,
	const struct i2c_device_id *id)
{

	int ret = 0;
	int reg = 0;
	int i = 0;
	int loop = 0;
	u32 val;
	u32 len;
	struct reg_default* reg_chg;
	
	struct max98390_priv *max98390 = NULL;
	struct i2c_adapter *adapter = to_i2c_adapter(i2c->dev.parent);

	printk("ASoC: MAX98390 i2c probe \n");

	ret = i2c_check_functionality(adapter,
			I2C_FUNC_SMBUS_BYTE | I2C_FUNC_SMBUS_BYTE_DATA);
	if (!ret) {
		dev_err(&i2c->dev, "I2C check functionality failed\n");
		return -ENXIO;
	}

	max98390 = devm_kzalloc(&i2c->dev, sizeof(*max98390), GFP_KERNEL);

	if (!max98390) {
		ret = -ENOMEM;
		return ret;
	}
	i2c_set_clientdata(i2c, max98390);


	/* regmap initialization */
	max98390->regmap = devm_regmap_init_i2c(i2c, &max98390_regmap);
	if (IS_ERR(max98390->regmap)) {
		ret = PTR_ERR(max98390->regmap);
		dev_err(&i2c->dev,
			"Failed to allocate regmap: %d\n", ret);
		return ret;
	}

	/* Check Revision ID */
	ret = regmap_read(max98390->regmap,	MAX98390_R24FF_REV_ID, &reg);
	if (ret < 0) {
		dev_err(&i2c->dev,
			"ret=%d, Failed to read: 0x%02X\n", ret, MAX98390_R24FF_REV_ID);
		return ret;
	}
	dev_info(&i2c->dev, "MAX98390 revisionID: 0x%02X\n", reg);

	/* default configuration */
	const __be32 * param = of_get_property(i2c->dev.of_node,
		"maxim,param", &len);

	printk("max98390: param len %d\n", len);
	
	if (param != NULL){
		len /= sizeof(u32);
		printk("max98390: param items count %d\n", len);
		for (loop = 0; loop < len; loop+=2){
			reg_chg = (struct reg_default*)&param[loop];
			reg = be32_to_cpu(reg_chg->reg);
			val = be32_to_cpu(reg_chg->def);
			//printk("max98390: loop %d,  len %d\n", loop, len);
			printk("max98390: [W][0x%04X, 0x%02X]\n", reg, val);
			regmap_write(max98390->regmap, reg, val);
		}
	}
	
	ret = snd_soc_register_codec(&i2c->dev, &soc_codec_dev_max98390,
			      max98390_dai, ARRAY_SIZE(max98390_dai));

	return ret;
}

static int max98390_i2c_remove(struct i2c_client *client)
{
	printk("%s:Enter\n", __func__);

	snd_soc_unregister_codec(&client->dev);
	return 0;
}


static const struct i2c_device_id max98390_i2c_ids[] = {
	{ "max98390", 0},
	{ },
};

MODULE_DEVICE_TABLE(i2c, max98390_i2c_id);


static struct i2c_driver max98390_i2c_driver = {
	.driver = {
		.name = "max98390",
#ifdef CONFIG_OF			
		.of_match_table = max98390_dt_ids,
#endif		
		//.pm = &max98390_pm,
	},
	.probe  = max98390_i2c_probe,
	.remove = max98390_i2c_remove,
	.id_table = max98390_i2c_ids,
};

static int __init init_max98390(void)
{
	int ret;

	ret = i2c_add_driver(&max98390_i2c_driver);
	printk(KERN_INFO "max98390 driver registered.\n");

	return ret;
}

static void __exit exit_max98390(void)
{
	i2c_del_driver(&max98390_i2c_driver);
	printk(KERN_INFO "max98390 driver removed.\n");
}

module_init(init_max98390);
module_exit(exit_max98390);


MODULE_DESCRIPTION("ALSA SoC MAX98390 driver");
MODULE_AUTHOR("Vincent Dong <vincent.dong@maximintegrated.com>");
MODULE_LICENSE("GPL");
