
enum {
        MCUSYS_BASE     = 0x0C530000,
        IO_PHYS         = 0x10000000,
};

enum {
        MCUCFG_BASE             = MCUSYS_BASE + 0x00008000,
};

enum {
        CKSYS_BASE              = IO_PHYS,
        INFRACFG_AO_BASE        = IO_PHYS + 0x00001000,
        GPIO_BASE               = IO_PHYS + 0x00005000,
        SPM_BASE                = IO_PHYS + 0x00006000,
        RGU_BASE                = IO_PHYS + 0x00007000,
        GPT_BASE                = IO_PHYS + 0x00008000,
        EINT_BASE               = IO_PHYS + 0x0000B000,
        APMIXED_BASE            = IO_PHYS + 0x0000C000,
        PWRAP_BASE              = IO_PHYS + 0x0000D000,
        EMI_BASE                = IO_PHYS + 0x00219000,
        EMI_MPU_BASE            = IO_PHYS + 0x00226000,
        DRAMC_CH_BASE           = IO_PHYS + 0x00228000,
        SSPM_SRAM_BASE          = IO_PHYS + 0x00400000,
        SSPM_CFG_BASE           = IO_PHYS + 0x00440000,
        I2C_DMA_BASE            = IO_PHYS + 0x01000080,
        AUXADC_BASE             = IO_PHYS + 0x01001000,
        UART0_BASE              = IO_PHYS + 0x01002000,
        I2C_BASE                = IO_PHYS + 0x01005000,
        SPI0_BASE               = IO_PHYS + 0x0100A000,
        SPI1_BASE               = IO_PHYS + 0x01010000,
        SPI2_BASE               = IO_PHYS + 0x01012000,
        SPI3_BASE               = IO_PHYS + 0x01013000,
        SPI4_BASE               = IO_PHYS + 0x01014000,
        SPI5_BASE               = IO_PHYS + 0x01015000,
        SSUSB_MAC_BASE          = IO_PHYS + 0x01200000,
        SSUSB_IPPC_BASE         = IO_PHYS + 0x01203e00,
        IOCFG_RT_BASE           = IO_PHYS + 0x01C50000,
        IOCFG_RM_BASE           = IO_PHYS + 0x01D20000,
        IOCFG_RB_BASE           = IO_PHYS + 0x01D30000,
        SSUSB_SIF_BASE          = IO_PHYS + 0x01E40000,
        MIPITX_BASE             = IO_PHYS + 0x01E50000,
        IOCFG_LB_BASE           = IO_PHYS + 0x01E70000,
        IOCFG_LM_BASE           = IO_PHYS + 0x01E80000,
        IOCFG_BL_BASE           = IO_PHYS + 0x01E90000,
        EFUSEC_BASE             = IO_PHYS + 0x01F10000,
        IOCFG_LT_BASE           = IO_PHYS + 0x01F20000,
        IOCFG_TL_BASE           = IO_PHYS + 0x01F30000,

        MSDC0_TOP_BASE          = IO_PHYS + 0x01F50000,
        MSDC0_BASE              = IO_PHYS + 0x01F60000,
        MMSYS_BASE              = IO_PHYS + 0x04000000,
        DISP_OVL0_BASE          = IO_PHYS + 0x04008000,
        DISP_OVL1_BASE          = IO_PHYS + 0x04009000,
        DISP_OVL1_2L_BASE       = IO_PHYS + 0x0400A000,
        DISP_RDMA0_BASE         = IO_PHYS + 0x0400B000,
        DISP_RDMA1_BASE         = IO_PHYS + 0x0400C000,
        DISP_COLOR0_BASE        = IO_PHYS + 0x0400E000,
        DISP_CCORR0_BASE        = IO_PHYS + 0x0400F000,
        DISP_AAL0_BASE          = IO_PHYS + 0x04010000,
        DISP_GAMMA0_BASE        = IO_PHYS + 0x04011000,
        DISP_DITHER0_BASE       = IO_PHYS + 0x04012000,
        DSI0_BASE               = IO_PHYS + 0x04014000,
        DISP_MUTEX_BASE         = IO_PHYS + 0x04016000,
        SMI_LARB0               = IO_PHYS + 0x04017000,
        SMI_BASE                = IO_PHYS + 0x04019000,
};

struct mt8192_infracfg_regs {
        u32 reserved1[20];
        u32 infra_globalcon_dcmctl;     /* 0x0050 */
        u32 reserved2[7];
        u32 infra_bus_dcm_ctrl; /* 0x0070 */
        u32 peri_bus_dcm_ctrl;
        u32 mem_dcm_ctrl;
        u32 dfs_mem_dcm_ctrl;
        u32 module_sw_cg_0_set;
        u32 module_sw_cg_0_clr;
        u32 module_sw_cg_1_set;
        u32 module_sw_cg_1_clr;
        u32 module_sw_cg_0_sta;
        u32 module_sw_cg_1_sta;
        u32 module_clk_sel;
        u32 mem_cg_ctrl;
        u32 p2p_rx_clk_on;
        u32 module_sw_cg_2_set;
        u32 module_sw_cg_2_clr;
        u32 module_sw_cg_2_sta;
        u32 reserved3[1];
        u32 dramc_wbr;  /* 0x00b4 */
        u32 reserved4[2];
        u32 module_sw_cg_3_set; /* 0x00c0 */
        u32 module_sw_cg_3_clr;
        u32 module_sw_cg_3_sta;
        u32 reserved5[5];
        u32 module_sw_cg_4_set; /* 0x00e0 */
        u32 module_sw_cg_4_clr;
        u32 module_sw_cg_4_sta;
        u32 reserved6[5];
        u32 i2c_dbtool_misc;    /* 0x0100 */
        u32 md_sleep_ctrl_mask;
        u32 pmicw_clock_ctrl;
        u32 reserved7[5];
        u32 infra_globalcon_rst0_set;   /* 0x0120 */
        u32 infra_globalcon_rst0_clr;
        u32 infra_globalcon_rst0_sta;
        u32 reserved8[1];
        u32 infra_globalcon_rst1_set;   /* 0x0130 */
        u32 infra_globalcon_rst1_clr;
        u32 infra_globalcon_rst1_sta;
        u32 reserved9[1];
        u32 infra_globalcon_rst2_set;   /* 0x0140 */
        u32 infra_globalcon_rst2_clr;
        u32 infra_globalcon_rst2_sta;
        u32 reserved10[1];
        u32 infra_globalcon_rst3_set;   /* 0x0150 */
        u32 infra_globalcon_rst3_clr;
        u32 infra_globalcon_rst3_sta;
        u32 reserved11[41];
        u32 infra_topaxi_si0_ctl;       /* 0x0200 */
        u32 infra_topaxi_si1_ctl;
        u32 infra_topaxi_mdbus_ctl;
        u32 infra_mci_si0_ctl;
        u32 infra_mci_si1_ctl;
        u32 infra_mci_si2_ctl;
        u32 infra_mci_async_ctl;
        u32 infra_mci_cg_mfg_sec_sta;
        u32 infra_topaxi_protecten;
        u32 infra_topaxi_protecten_sta0;
        u32 infra_topaxi_protecten_sta1;
        u32 reserved12[1];
        u32 infra_apb_async_sta;        /* 0x0230 */
        u32 infra_topaxi_si2_ctl;
        u32 infra_topaxi_fmem_mdhw_ctrl;
        u32 infra_conn_gals_ctl;
        u32 infra_mci_trans_con_read;
        u32 infra_mci_trans_con_write;
        u32 infra_mci_id_remap_con;
        u32 infra_mci_emi_trans_con;
        u32 infra_topaxi_protecten_1;
        u32 infra_topaxi_protecten_sta0_1;
        u32 infra_topaxi_protecten_sta1_1;
        u32 reserved13[1];
        u32 infra_topaxi_aslice_ctrl;   /* 0x0260 */
        u32 infra_topaxi_aslice_ctrl_1;
        u32 infra_topaxi_aslice_ctrl_2;
        u32 infra_topaxi_aslice_ctrl_3;
        u32 infra_topaxi_mi_ctrl;
        u32 infra_topaxi_cbip_aslice_ctrl;
        u32 infra_topaxi_cbip_slice_ctrl;
        u32 infra_top_master_sideband;
        u32 infra_ssusb_dev;
        u32 reserved14[1];
        u32 infra_topaxi_emi_gmc_l2c_ctrl;      /* 0x0288 */
        u32 infra_topaxi_cbip_slice_ctrl_1;
        u32 infra_mfg_slave_gals_ctrl;
        u32 infra_mfg_master_m0_gals_ctrl;
        u32 infra_mfg_master_m1_gals_ctrl;
        u32 infra_top_master_sideband_1;
        u32 infra_topaxi_protecten_set;
        u32 infra_topaxi_protecten_clr;
        u32 infra_topaxi_protecten_1_set;
        u32 infra_topaxi_protecten_1_clr;
        u32 infra_topaxi_cbip_slice_ctrl_2;
        u32 reserved15[1];
        u32 infra_topaxi_aslice_ctrl_4; /* 0x02b8 */
        u32 reserved16[1];
        u32 infra_topaxi_protecten_mcu; /* 0x02c0 */
        u32 infra_topaxi_protecten_mcu_set;
        u32 infra_topaxi_protecten_mcu_clr;
        u32 reserved17[1];
        u32 infra_topaxi_protecten_mm;  /* 0x02d0 */
        u32 infra_topaxi_protecten_mm_set;
        u32 infra_topaxi_protecten_mm_clr;
        u32 reserved18[1];
        u32 infra_topaxi_protecten_mcu_sta0;    /* 0x02e0 */
        u32 infra_topaxi_protecten_mcu_sta1;
        u32 infra_topaxi_protecten_mm_sta0;
        u32 infra_topaxi_protecten_mm_sta1;
        u32 reserved19[1];
        u32 infra_apu_master_m0_gals_ctl;       /* 0x02f4 */
        u32 infra_apu_master_m1_gals_ctl;
        u32 infra_topaxi_bus_dbg_con_ao;
        u32 md1_bank0_map0;
        u32 md1_bank0_map1;
        u32 md1_bank0_map2;
        u32 md1_bank0_map3;
        u32 md1_bank1_map0;
        u32 md1_bank1_map1;
        u32 md1_bank1_map2;
        u32 md1_bank1_map3;
        u32 md1_bank4_map0;
        u32 md1_bank4_map1;
        u32 md1_bank4_map2;
        u32 md1_bank4_map3;
        u32 md2_bank0_map0;
        u32 md2_bank0_map1;
        u32 md2_bank0_map2;
        u32 md2_bank0_map3;
        u32 reserved20[4];
        u32 md2_bank4_map0;     /* 0x0350 */
        u32 md2_bank4_map1;
        u32 md2_bank4_map2;
        u32 md2_bank4_map3;
        u32 c2k_config;
        u32 c2k_status;
        u32 c2k_spm_ctrl;
        u32 reserved21[1];
        u32 ap2md_dummy;        /* 0x0370 */
        u32 reserved22[3];
        u32 conn_map0;  /* 0x0380 */
        u32 cldma_map0;
        u32 conn_map1;
        u32 conn_bus_con;
        u32 mcusys_dfd_map;
        u32 conn_map2;
        u32 conn_map3;
        u32 conn_map4;
        u32 module_clk_sel_set;
        u32 module_clk_sel_clr;
        u32 pmicw_clock_ctrl_set;
        u32 pmicw_clock_ctrl_clr;
        u32 dramc_wbr_set;
        u32 dramc_wbr_clr;
        u32 topaxi_si0_ctl_set;
        u32 topaxi_si0_ctl_clr;
        u32 topaxi_si1_ctl_set;
        u32 topaxi_si1_ctl_clr;
        u32 reserved23[14];
        u32 peri_cci_sideband_con;      /* 0x0400 */
        u32 mfg_cci_sideband_con;
        u32 reserved24[2];
        u32 infra_pwm_cksw_ctrl;        /* 0x0410 */
        u32 reserved25[59];
        u32 infra_ao_dbg_con0;  /* 0x0500 */
        u32 infra_ao_dbg_con1;
        u32 infra_ao_dbg_con2;
        u32 infra_ao_dbg_con3;
        u32 md_dbg_ck_con;
        u32 infra_ao_dbg_sta;
        u32 reserved26[58];
        u32 mfg_misc_con;       /* 0x0600 */
        u32 reserved27[63];
        u32 infra_rsvd0;        /* 0x0700 */
        u32 infra_rsvd1;
        u32 infra_rsvd2;
        u32 infra_rsvd3;
        u32 infra_topaxi_protecten_2;
        u32 infra_topaxi_protecten_set_2;
        u32 infra_topaxi_protecten_clr_2;
        u32 reserved28[1];
        u32 infra_topaxi_protecten_sta0_2;      /* 0x0720 */
        u32 infra_topaxi_protecten_sta1_2;
        u32 reserved29[2];
        u32 infra_globalcon_rst4_set;   /* 0x0730 */
        u32 infra_globalcon_rst4_clr;
        u32 infra_globalcon_rst4_sta;
        u32 infra_ao_sec_rst_con4;
        u32 reserved30[16];
        u32 mcu2emi_m0_parity;  /* 0x0780 */
        u32 mcu2emi_m0_parity_dbg_aw_1;
        u32 mcu2emi_m0_parity_dbg_aw_2;
        u32 mcu2emi_m0_parity_dbg_ar_1;
        u32 mcu2emi_m0_parity_dbg_ar_2;
        u32 mcu2emi_m1_parity;
        u32 mcu2emi_m1_parity_dbg_aw_1;
        u32 mcu2emi_m1_parity_dbg_aw_2;
        u32 mcu2emi_m1_parity_dbg_ar_1;
        u32 mcu2emi_m1_parity_dbg_ar_2;
        u32 mcu2ifr_reg_parity;
        u32 mcu2ifr_reg_parity_dbg_aw_1;
        u32 mcu2ifr_reg_parity_dbg_aw_2;
        u32 mcu2ifr_reg_parity_dbg_ar_1;
        u32 mcu2ifr_reg_parity_dbg_ar_2;
        u32 ifr_l3c2mcu_parity;
        u32 ifr_l3c2mcu_parity_dbg_r_1;
        u32 reserved31[47];
        u32 md1_sbc_key0;       /* 0x0880 */
        u32 md1_sbc_key1;
        u32 md1_sbc_key2;
        u32 md1_sbc_key3;
        u32 md1_sbc_key4;
        u32 md1_sbc_key5;
        u32 md1_sbc_key6;
        u32 md1_sbc_key7;
        u32 md1_sbc_key_lock;
        u32 reserved32[1];
        u32 md1_misc_lock;      /* 0x08a8 */
        u32 md1_misc;
        u32 c2k_sbc_key0;
        u32 c2k_sbc_key1;
        u32 c2k_sbc_key2;
        u32 c2k_sbc_key3;
        u32 c2k_sbc_key4;
        u32 c2k_sbc_key5;
        u32 c2k_sbc_key6;
        u32 c2k_sbc_key7;
        u32 c2k_sbc_key_lock;
        u32 reserved33[11];
        u32 infra_bonding;      /* 0x0900 */
        u32 reserved34[63];
        u32 infra_ao_scpsys_apb_async_sta;      /* 0x0a00 */
        u32 infra_ao_md32_tx_apb_async_sta;
        u32 infra_ao_md32_rx_apb_async_sta;
        u32 infra_ao_cksys_apb_async_sta;
        u32 infra_ao_pmic_wrap_tx_apb_async_sta;
        u32 infra_mcu2apu_asl0_ctl;
        u32 infra_mcu2reg_asl0_ctl;
        u32 infra_mcu_decoder_infra_ctl;
        u32 infra_mcu_decoder_sta0;
        u32 infra_mcu_decoder_sta1;
        u32 infra_idle_async_bit_en_0;
        u32 infra_apu_slave_gals_ctrl;
        u32 infra_aximem_idle_bit_en_0;
        u32 infra_mcu_path_sync_ctl;
        u32 infra_conn2ap_int_mask;
        u32 infra_mcu_pwr_ctl_mask;
        u32 infra_md_rsv;
        u32 reserved35[7];
        u32 infra_mem_26m_cksel;        /* 0x0a60 */
        u32 reserved36[39];
        u32 pll_ulposc_con0;    /* 0x0b00 */
        u32 pll_ulposc_con1;
        u32 reserved37[2];
        u32 pll_auxadc_con0;    /* 0x0b10 */
        u32 scp_infra_irq_set;
        u32 scp_infra_irq_clr;
        u32 scp_infra_ctrl;
        u32 reserved38[24];
        u32 infra_topaxi_protecten_vdnr;        /* 0x0b80 */
        u32 infra_topaxi_protecten_vdnr_set;
        u32 infra_topaxi_protecten_vdnr_clr;
        u32 infra_topaxi_protecten_vdnr_sta0;
        u32 infra_topaxi_protecten_vdnr_sta1;
        u32 reserved39[3];
        u32 infra_topaxi_protecten_vdnr_1;      /* 0x0ba0 */
        u32 infra_topaxi_protecten_vdnr_set_1;
        u32 infra_topaxi_protecten_vdnr_clr_1;
        u32 infra_topaxi_protecten_vdnr_sta0_1;
        u32 infra_topaxi_protecten_vdnr_sta1_1;
        u32 reserved40[19];
        u32 cldma_ctrl; /* 0x0c00 */
        u32 reserved41[63];
        u32 infrabus_dbg0;      /* 0x0d00 */
        u32 infrabus_dbg1;
        u32 infrabus_dbg2;
        u32 infrabus_dbg3;
        u32 infrabus_dbg4;
        u32 infrabus_dbg5;
        u32 infrabus_dbg6;
        u32 infrabus_dbg7;
        u32 infrabus_dbg8;
        u32 infrabus_dbg9;
        u32 infrabus_dbg10;
        u32 infrabus_dbg11;
        u32 infrabus_dbg12;
        u32 infrabus_dbg13;
        u32 infrabus_dbg14;
        u32 infrabus_dbg15;
        u32 infrabus_dbg16;
        u32 infrabus_dbg17;
        u32 infrabus_dbg18;
        u32 infrabus_dbg19;
        u32 infrabus_dbg20;
        u32 infrabus_dbg21;
        u32 infrabus_dbg22;
        u32 infrabus_dbg23;
        u32 infrabus_dbg24;
        u32 infrabus_dbg25;
        u32 infrabus_dbg26;
        u32 infrabus_dbg27;
        u32 infrabus_dbg28;
        u32 infrabus_dbg29;
        u32 infrabus_dbg30;
        u32 infrabus_dbg31;
        u32 infrabus_dbg32;
        u32 infrabus_dbg33;
        u32 infrabus_dbg34;
        u32 infrabus_dbg35;
        u32 infrabus_dbg36;
        u32 infrabus_dbg37;
        u32 infrabus_dbg38;
        u32 infrabus_dbg39;
        u32 infrabus_dbg40;
        u32 infrabus_dbg41;
        u32 infrabus_dbg42;
        u32 infrabus_dbg43;
        u32 infrabus_dbg44;
        u32 infrabus_dbg45;
        u32 reserved42[4];
        u32 infra_topaxi_protecten_mm_2;        /* 0x0dc8 */
        u32 infra_topaxi_protecten_mm_set_2;
        u32 infra_topaxi_protecten_mm_clr_2;
        u32 infra_topaxi_protecten_mm_sta0_2;
        u32 infra_topaxi_protecten_mm_sta1_2;
        u32 reserved43[5];
        u32 infrabus_dbg_mask2; /* 0x0df0 */
        u32 reserved44[19];
        u32 infra_ao_sec_mm0;   /* 0x0e40 */
        u32 infra_ao_sec_mm1;
        u32 infra_ao_sec_mm2;
        u32 infra_ao_sec_mm3;
        u32 infra_ao_sec_mm4;
        u32 infra_ao_sec_mm5;
        u32 infra_ao_sec_mm6;
        u32 infra_ao_sec_mm7;
        u32 infra_ao_sec_mm8;
        u32 infra_ao_sec_mm9;
        u32 infra_ao_sec_mm10;
        u32 infra_ao_sec_mm11;
        u32 infra_ao_sec_mm12;
        u32 infra_ao_sec_mm13;
        u32 infra_ao_sec_mm14;
        u32 infra_ao_sec_mm15;
        u32 infra_ao_sec_mm16;
        u32 reserved45[5];
        u32 infra_ao_mm_hang_free;      /* 0x0e98 */
        u32 infra_ao_module_hang_free;
        u32 reserved46[24];
        u32 infra_misc; /* 0x0f00 */
        u32 infra_acp;
        u32 misc_config;
        u32 infra_misc2;
        u32 mdsys_misc_con;
        u32 reserved47[27];
        u32 infra_ao_sec_con;   /* 0x0f80 */
        u32 infra_ao_sec_cg_con0;
        u32 infra_ao_sec_cg_con1;
        u32 infra_ao_sec_rst_con0;
        u32 infra_ao_sec_rst_con1;
        u32 infra_ao_sec_rst_con2;
        u32 reserved48[1];
        u32 infra_ao_sec_cg_con2;       /* 0x0f9c */
        u32 infra_ao_sec_rst_con3;
        u32 infra_ao_sec_cg_con3;
        u32 reserved49[2];
        u32 infra_ao_sec_hyp;   /* 0x0fb0 */
        u32 infra_ao_sec_mfg_hyp;
};

struct mtk_topckgen_regs {
        u32 clk_mode;
        u32 clk_cfg_update;
        u32 clk_cfg_update1;
        u32 clk_cfg_update2;
        u32 clk_cfg_0;
        u32 clk_cfg_0_set;
        u32 clk_cfg_0_clr;
        u32 reserved1[1];
        u32 clk_cfg_1;  /* 0x0020 */
        u32 clk_cfg_1_set;
        u32 clk_cfg_1_clr;
        u32 reserved2[1];
        u32 clk_cfg_2;  /* 0x0030 */
        u32 clk_cfg_2_set;
        u32 clk_cfg_2_clr;
        u32 reserved3[1];
        u32 clk_cfg_3;  /* 0x0040 */
        u32 clk_cfg_3_set;
        u32 clk_cfg_3_clr;
        u32 reserved4[1];
        u32 clk_cfg_4;  /* 0x0050 */
        u32 clk_cfg_4_set;
        u32 clk_cfg_4_clr;
        u32 reserved5[1];
        u32 clk_cfg_5;  /* 0x0060 */
        u32 clk_cfg_5_set;
        u32 clk_cfg_5_clr;
        u32 reserved6[1];
        u32 clk_cfg_6;  /* 0x0070 */
        u32 clk_cfg_6_set;
        u32 clk_cfg_6_clr;
        u32 reserved7[1];
        u32 clk_cfg_7;  /* 0x0080 */
        u32 clk_cfg_7_set;
        u32 clk_cfg_7_clr;
        u32 reserved8[1];
        u32 clk_cfg_8;  /* 0x0090 */
        u32 clk_cfg_8_set;
        u32 clk_cfg_8_clr;
        u32 reserved9[1];
        u32 clk_cfg_9;  /* 0x00a0 */
        u32 clk_cfg_9_set;
        u32 clk_cfg_9_clr;
        u32 reserved10[1];
        u32 clk_cfg_10; /* 0x00b0 */
        u32 clk_cfg_10_set;
        u32 clk_cfg_10_clr;
        u32 reserved11[1];
        u32 clk_cfg_11; /* 0x00c0 */
        u32 clk_cfg_11_set;
        u32 clk_cfg_11_clr;
        u32 reserved12[1];
        u32 clk_cfg_12; /* 0x00d0 */
        u32 clk_cfg_12_set;
        u32 clk_cfg_12_clr;
        u32 reserved13[1];
        u32 clk_cfg_13; /* 0x00e0 */
        u32 clk_cfg_13_set;
        u32 clk_cfg_13_clr;
        u32 reserved14[1];
        u32 clk_cfg_14; /* 0x00f0 */
        u32 clk_cfg_14_set;
        u32 clk_cfg_14_clr;
        u32 reserved15[1];
        u32 clk_cfg_15; /* 0x0100 */
        u32 clk_cfg_15_set;
        u32 clk_cfg_15_clr;
        u32 reserved16[1];
        u32 clk_cfg_16; /* 0x0110 */
        u32 clk_cfg_16_set;
        u32 clk_cfg_16_clr;
        u32 reserved17[9];
        u32 clk_misc_cfg_0;     /* 0x0140 */
        u32 reserved18[3];
        u32 clk_misc_cfg_1;     /* 0x0150 */
        u32 reserved19[10];
        u32 clk_dbg_cfg;        /* 0x017c */
        u32 reserved20[32];
        u32 clk_scp_cfg_0;      /* 0x0200 */
        u32 reserved21[3];
        u32 clk_scp_cfg_1;      /* 0x0210 */
        u32 reserved22[3];
        u32 clk26cali_0;        /* 0x0220 */
        u32 clk26cali_1;
        u32 reserved23[2];
        u32 cksta_reg;  /* 0x0230 */
        u32 cksta_reg1;
        u32 cksta_reg2;
        u32 reserved24[49];
        u32 clkmon_clk_sel_reg; /* 0x0300 */
        u32 clkmon_k1_reg;
        u32 reserved25[6];
        u32 clk_auddiv_0;       /* 0x0320 */
        u32 clk_auddiv_1;
        u32 clk_auddiv_2;
        u32 aud_top_cfg;
        u32 aud_top_mon;
        u32 clk_auddiv_3;
        u32 clk_auddiv_4;
        u32 reserved26[113];
        u32 clk_extck_reg;      /* 0x0500 */
};

struct phy_v2_regs {
        /**
         * Module name:
         * ssusb_sifslv_misc
         * Base address: (+0x0000)
         */
        u32 misc_reg0;  /* USB20 SIFSLV Miscellaneous Control Register 0 */
        u32 misc_reg1;  /* USB20 SIFSLV Miscellaneous Control Register 1 */
        u32 misc_reg2;  /* USB20 SIFSLV Miscellaneous Control Register 2 */
        u32 misc_reg3;  /* USB20 SIFSLV Miscellaneous Control Register 3 */
        u32 misc_reg4;  /* USB20 SIFSLV Miscellaneous Control Register 4 */
        u32 reserved000[3];
        u32 misc_rgs0;  /* USB20 SIFSLV Miscellaneous Status Register 0 */
        u32 misc_rgs1;  /* USB20 SIFSLV Miscellaneous Status Register 1 */
        u32 reserved001[54];

        /**
         * Module name:
         * ssusb_sifslv_fmreg
         * Base address: (+0x0100)
         */
        u32 fmcr0;              /* Frequency Meter Control 0 Register */
        u32 fmcr1;          /* Frequency Meter Control 1 Register */
        u32 fmcr2;      /* Frequency Meter Control 2 Register */
        u32 fmmonr0;    /* Frequency Meter Monitor 0 Register */
        u32 fmmonr1;    /* Frequency Meter Monitor 1 Register */
        u32 reserved100[59];


        u32 reserved200[64];

        /**
         * Module name:
         * ssusb_sifslv_u2phy_com_T7FF
         * Base address: (+0x0300)
         */
        u32 usbphyacr0; /* */
        u32 usbphyacr1; /* */
        u32 usbphyacr2; /* */
        u32 reserved300;
        u32 usbphyacr4; /* */
        u32 usbphyacr5; /* */
        u32 usbphyacr6; /* */
        u32 u2phyacr3;  /* USB20 PHYA Control 3 Register */
        u32 u2phyacr4;  /* USB20 PHYA Control 4 Register */
        u32 u2phyamon0; /* USB20 PHYA Monitor 0 Register */
        u32 reserved301[14];
        u32 u2phydcr0;  /* USB20 PHYD Control 0 Register */
        u32 u2phydcr1;  /* USB20 PHYD Control 1 Register */
        u32 u2phydtm0;  /* USB20 PHYD Control UTMI 0 Register */
        u32 u2phydtm1;  /* USB20 PHYD Control UTMI 1 Register */
        u32 u2phydmon0; /* USB20 PHYD Monitor 0 Register */
        u32 u2phydmon1; /* USB20 PHYD Monitor 1 Register */
        u32 u2phydmon2; /* USB20 PHYD Monitor 2 Register */
        u32 u2phydmon3; /* USB20 PHYD Monitor 3 Register */
        u32 u2phybc12c; /* USB20 PHYD BC12 Control Register */
        u32 u2phybc12c1;/* USB20 PHYD BC12 Control Register 1 */
        u32 u2phydfun;  /* USB20 PHYD Function Register */
        u32 reserved302[28];
        u32 regfcom;    /* USB Common Register */

        u32 reserved400[64];
        u32 reserved500[64];
        u32 reserved600[64];

        /**
         * Module name:
         * ssusb_sifslv_spllc
         * Base address: (+0x0700)
         */
        u32 syspll_0;   /* SSUSB SYSPLL Control 0 Register */
        u32 syspll_1;   /* SSUSB SYSPLL Control 1 Register */
        u32 syspll_2;   /* SSUSB SYSPLL Control 2 Register */
        u32 syspll_sdm; /* SSUSB SYSPLL Control 3 Registers for SDM */
        u32 xtalctl_1;  /* SSUSB XTALCTL Control 1 Register */
        u32 xtalctl_2;  /* SSUSB XTALCTL Control 2 Register */
        u32 xtalctl3;   /* SSUSB XTALCTL Control 2 Register */
        u32 syspll_fbdiv; /* PCIe Device syspll_fbdiv */
        u32 syspll_prediv;/* SYSPLL Device Setting */
        u32 reserved700[55];

        /**
         * module name:
         * ssusb_sifslv_chip
         * Base address:(+0x0800)
         */
        u32 gpio_ctla;  /* A60802 Chip PAD Control Register */
        u32 gpio_ctlb;  /* A60802 Chip PAD Control Register */
        u32 gpio_ctlc;  /* A60802 Chip PAD Control Register */
        u32 gpio_ctld;  /* A60802 Chip Reserved */
        u32 gpio_ctle;  /* A60802 Chip Reserved */
        u32 reserved800[59];

        /**
         * module name:
         * ssusb_sifslv_u3phyd_t7ff_sphy
         * Base address: (+0x0900)
         */
        u32 phyd_mix0;  /* SSUSB PHYD Mix 0 Register */
        u32 phyd_mix1;  /* SSUSB PHYD Mix 1 Register */
        u32 phyd_lfps0; /* SSUSB PHYD LFPS 0 Register */
        u32 phyd_lfps1; /* SSUSB PHYD LFPS 1 Register */
        u32 phyd_impcal0;/* SSUSB PHYD Impedance Calibration 0 Register */
        u32 phyd_impcal1;/* SSUSB PHYD Impedance Calibration 1 Register */
        u32 phyd_txpll0;/* SSUSB PHYD Tx PLL 0 Register */
        u32 phyd_txpll1;/* SSUSB PHYD Tx PLL 1 Register */
        u32 phyd_txpll2;/* SSUSB PHYD Tx PLL 2 Register */
        u32 phyd_fl0;   /* SSUSB PHYD Frequency Lock Detection 0 Register */
        u32 phyd_mix2;  /* SSUSB PHYD Mix 2 Register */
        u32 phyd_rx0;   /* SSUSB PHYD Rx Register */
        u32 phyd_t2rlb; /* SSUSB PHYD T2R Loopback Register */
        u32 phyd_cppat; /* SSUSB PHYD CP Pattern Gen Register */
        u32 phyd_mix3;  /* SSUSB PHYD Mix 3 Register */
        u32 phyd_ebufctl;/* SSUSB PHYD EBUF Control Register */
        u32 phyd_pipe0; /* SSUSB PHYD Pipe Control 0 Register */
        u32 phyd_pipe1; /* SSUSB PHYD Pipe Control 1 Register */
        u32 phyd_mix4;  /* SSUSB PHYD Mix 4 Register */
        u32 phyd_ckgen0;/* SSUSB PHYD CKGEN Control 0 Register */
        u32 phyd_mix5;  /* SSUSB PHYD Mix 5 Register */
        u32 phyd_reserveD; /* SSUSB PHYD Reserved Register */
        u32 phyd_cdr0;  /* SSUSB PHYD CDR Control 0 Register */
        u32 phyd_cdr1;  /* SSUSB PHYD CDR Control 1 Register */
        u32 phyd_pll_0; /* SSUSB PHYD PLL Control 0 Register */
        u32 phyd_pll_1; /* SSUSB PHYD PLL Control 1 Register */
        u32 phyd_bcn_det_1;  /* SSUSB PHYD BCN DET 1 Register */
        u32 phyd_bcn_det_2;  /* SSUSB PHYD BCN DET 2 Register */
        u32 eq0;        /* SSUSB PHYA EQ 0 Register */
        u32 eq1;        /* SSUSB PHYA EQ 1 Register */
        u32 eq2;        /* SSUSB PHYA EQ 2 Register */
        u32 eq3;        /* SSUSB PHYA EQ 3 Register */
        u32 eq_eye0;    /* SSUSB PHYA Eye 0 Register */
        u32 eq_eye1;    /* SSUSB PHYA Eye 1 Register */
        u32 eq_eye2;    /* SSUSB PHYA Eye 2 Register */
        u32 eq_dfe0;    /* */
        u32 eq_dfe1;    /* */
        u32 eq_dfe2;    /* */
        u32 eq_dfe3;    /* */
        u32 eq_dfe4;    /* */
        u32 phyd_mon0;  /* SSUSB PHYD Monitor 0 Register */
        u32 phyd_mon1;  /* SSUSB PHYD Monitor 1 Register */
        u32 phyd_mon2;  /* SSUSB PHYD Monitor 2 Register */
        u32 phyd_mon3;  /* SSUSB PHYD Monitor 3 Register */
        u32 phyd_mon4;  /* SSUSB PHYD Monitor 4 Register */
        u32 phyd_mon5;  /* SSUSB PHYD Monitor 5 Register */
        u32 phyd_mon6;  /* SSUSB PHYD Monitor 6 Register */
        u32 phyd_mon7;  /* SSUSB PHYD Monitor 7 Register */
        u32 phya_rx_mon0; /* SSUSB PHYA Rx Monitor 0 Register */
        u32 phya_rx_mon1; /* SSUSB PHYA Rx Monitor 1 Register */
        u32 phya_rx_mon2; /* SSUSB PHYA Rx Monitor 2 Register */
        u32 phya_rx_mon3; /* SSUSB PHYA Rx Monitor 3 Register */
        u32 phya_rx_mon4; /* SSUSB PHYA Rx Monitor 4 Register */
        u32 phya_rx_mon5; /* SSUSB PHYA Rx Monitor 5 Register */
        u32 phyd_cppat2; /* SSUSB PHYD CP Pattern Gen Register 2 */
        u32 eq_eye3;    /* SSUSB PHYA Eye 3 Register */
        u32 kband_out;  /* KBAND_OUT */
        u32 kband_out1; /* KBAND_OUT1 */
        u32 phyd_mix6;  /* SSUSB PHYD Mix 6 Register */
        u32 phyd_cdr2;  /* SSUSB PHYD CDR Control 2 Register */
        u32 phyd_mix7;  /* SSUSB PHYD Mix 7 Register */
        u32 reserved900[3];

        /**
         * Module name:
         * ssusb_sifslv_u3phyd_bank2_t7ff_sphy
         * Base address: (+0x0A00)
         */
        u32 b2_phyd_top1; /* Bank 2 SSUSB PHYD TOP1 */
        u32 b2_phyd_top2; /* Bank 2 SSUSB PHYD TOP2 */
        u32 b2_phyd_top3; /* Bank 2 SSUSB PHYD TOP3 */
        u32 b2_phyd_top4; /* Bank 2 SSUSB PHYD TOP4 */
        u32 b2_phyd_top5; /* Bank 2 SSUSB PHYD TOP5 */
        u32 b2_phyd_top6; /* Bank 2 SSUSB PHYD TOP6 */
        u32 b2_phyd_top7; /* Bank 2 SSUSB PHYD TOP7 */
        u32 b2_phyd_p_sigdet1; /* Bank 2 SSUSB PHYD_P_SIGDET1 */
        u32 b2_phyd_p_sigdet2; /* */
        u32 b2_phyd_p_sigdet_cal1; /* Bank 2 SSUSB PHYD_P_SIGDET_CAL1 */
        u32 b2_phyd_rxdet1; /* Bank 2 SSUSB PHYD_RXDET1 */
        u32 b2_phyd_rxdet2; /* Bank 2 SSUSB PHYD_RXDET2 */
        u32 b2_phyd_misc0;/* B2_PHYD_MISC0 */
        u32 b2_phyd_misc2;/* B2_PHYD_MISC2 */
        u32 b2_phyd_misc3;/* B2_PHYD_MISC3 */
        u32 b2_phyd_l1ss; /* B2_PHYD_L1SS */
        u32 b2_rosc_0;    /* B2_ROSC_0 */
        u32 b2_rosc_1;    /* B2_ROSC_1 */
        u32 b2_rosc_2;    /* B2_ROSC_2 */
        u32 b2_rosc_3;    /* B2_ROSC_3 */
        u32 b2_rosc_4;    /* B2_ROSC_4 */
        u32 b2_rosc_5;    /* B2_ROSC_5 */
        u32 b2_rosc_6;    /* B2_ROSC_6 */
        u32 b2_rosc_7;    /* B2_ROSC_7 */
        u32 b2_rosc_8;    /* B2_ROSC_8 */
        u32 b2_rosc_9;    /* B2_ROSC_9 */
        u32 b2_rosc_a;    /* B2_ROSC_A */
        u32 reserveda00;
        u32 b2_2step_sigdet; /* B2_2step_sigdet */
        u32 b2_2step_sigdet_1; /* B2_2step_sigdet_1 */
        u32 b2_phyd_top8; /* Bank 2 SSUSB PHYD TOP8 */
        u32 b2_phyd_top9; /* Bank 2 SSUSB PHYD TOP9 */
        u32 b2_phyd_top10;/* Bank 2 SSUSB PHYD TOP10 */
        u32 reserveda01[23];
        u32 phyd_version; /* PHYD_VERSION */
        u32 phyd_model;   /* PHYD_MODEL */
        u32 reserveda02[6];

        /**
         * Module name:
         * ssusb_sifslv_u3phya_t7ff_sphy
         * Base address: (+0x0B00)
         */
        u32 phya_reg0;   /* */
        u32 phya_reg1;   /* */
        u32 phya_reg2;   /* */
        u32 phya_reg3;   /* */
        u32 phya_reg4;   /* */
        u32 phya_reg5;   /* */
        u32 phya_reg6;   /* */
        u32 phya_reg7;   /* */
        u32 phya_reg8;   /* */
        u32 phya_reg9;   /* */
        u32 phya_rega;   /* */
        u32 phya_regb;   /* */
        u32 phya_regc;   /* */
        u32 phya_regd;   /* */
        u32 phya_rege;   /* */
        u32 phya_regf;   /* */
        u32 phya_reg10;  /* */
        u32 phya_reg11;  /* */
        u32 phya_reg12;  /* */
        u32 reservedb00[45];

        /**
         * Module name:
         * ssusb_sifslv_u3phya_da_t7ff_sphy
         * Base address: (+0x0C00)
         */
        u32 reg0;         /* DA_SSUSB_CDR_REFCK_SEL */
        u32 reg4;         /* DA_PCIE_MODE */
        u32 reg8;         /* DA_SSUSB_PLL_KBAND_PREDIV */
        u32 regc;         /* DA_SSUSB_PLL_IC */
        u32 reg10;        /* DA_SSUSB_PLL_IR */
        u32 reg14;        /* DA_SSUSB_PLL_BP */
        u32 reg18;        /* DA_SSUSB_PLL_FBKSEL */
        u32 reservedc00;
        u32 reg20;        /* DA_SSUSB_PLL_PREDIV */
        u32 reg24;        /* DA_SSUSB_PLL_FBKDIV */
        u32 reg28;        /* */
        u32 reg2c;        /* */
        u32 reg30;        /* */
        u32 reg34;        /* */
        u32 reg38;        /* DA_SSUSB_PLL_SSC_DELTA1 */
        u32 reg3c;        /* */
        u32 reg40;        /* */
        u32 reg44;        /* */
        u32 reg48;        /* */
        u32 reg4c;        /* DA_SSUSB_PLL_REFCKDIV */
        u32 reg50;        /* DA_SSUSB_CDR_BPA */
        u32 reg54;        /* DA_SSUSB_CDR_BPB */
        u32 reg58;        /* DA_SSUSB_CDR_BR */
        u32 reg5c;        /* DA_SSUSB_CDR_FBDIV */
        u32 reg60;        /* */
        u32 reg64;        /* DA_SSUSB_EQ_RSTEP2 */
        u32 reg68;        /* DA_SSUSB_PLL_BC */
        u32 reg6c;        /* DA_SSUSB_PLL_BR */
        u32 reg70;        /* DA_SSUSB_PLL_BP2 */
        u32 reg74;        /* */
        u32 reg78;        /* DA_SSUSB_PLL_PFD_OFFSET_EN */
        u32 reg7c;        /* DA_SGDT_LPF */
        u32 reg80;        /* */
        u32 reg84;        /* */
        u32 reg88;        /* DA_SSUSB_CDR_IIR_GAIN */
        u32 reg8c;        /* */
        u32 reg90;        /* */
};

struct mtk_spm_regs {
        u32 poweron_config_set;
        u32 spm_power_on_val0;
        u32 spm_power_on_val1;
        u32 spm_clk_con;
        u32 spm_clk_settle;
        u32 spm_ap_standby_con;
        u32 pcm_con0;
        u32 pcm_con1;
        u32 spm_power_on_val2;
        u32 spm_power_on_val3;
        u32 pcm_reg_data_ini;
        u32 pcm_pwr_io_en;
        u32 pcm_timer_val;
        u32 pcm_wdt_val;
        u32 spm_src6_mask;
        u32 reserved1[1];
        u32 spm_sw_rst_con;     /* 0x0040 */
        u32 spm_sw_rst_con_set;
        u32 spm_sw_rst_con_clr;
        u32 vs1_psr_mask_b;
        u32 vs2_psr_mask_b;
        u32 reserved2[12];
        u32 md32_clk_con;       /* 0x0084 */
        u32 spm_sram_rsv_con;
        u32 spm_swint;
        u32 spm_swint_set;
        u32 spm_swint_clr;
        u32 spm_scp_mailbox;
        u32 scp_spm_mailbox;
        u32 spm_twam_con;
        u32 spm_twam_window_len;
        u32 spm_twam_idle_sel;
        u32 spm_scp_irq;
        u32 spm_cpu_wakeup_event;
        u32 spm_irq_mask;
        u32 spm_src_req;
        u32 spm_src_mask;
        u32 spm_src2_mask;
        u32 spm_src3_mask;
        u32 spm_src4_mask;
        u32 spm_src5_mask;
        u32 spm_wakeup_event_mask;
        u32 spm_wakeup_event_ext_mask;
        u32 spm_twam_event_clear;
        u32 scp_clk_con;
        u32 pcm_debug_con;
        u32 ahb_bus_con;
        u32 ddr_en_dbc_con0;
        u32 ddr_en_dbc_con1;
        u32 spm_resource_ack_con0;
        u32 spm_resource_ack_con1;
        u32 spm_resource_ack_con2;
        u32 spm_resource_ack_con3;
        u32 pcm_reg0_data;
        u32 pcm_reg2_data;
        u32 pcm_reg6_data;
        u32 pcm_reg7_data;
        u32 pcm_reg13_data;
        u32 src_req_sta_0;
        u32 src_req_sta_1;
        u32 src_req_sta_2;
        u32 pcm_timer_out;
        u32 pcm_wdt_out;
        u32 spm_irq_sta;
        u32 src_req_sta_4;
        u32 md32pcm_wakeup_sta;
        u32 md32pcm_event_sta;
        u32 spm_wakeup_sta;
        u32 spm_wakeup_ext_sta;
        u32 spm_wakeup_misc;
        u32 mm_dvfs_halt;
        u32 reserved3[2];
        u32 bus_protect_rdy;    /* 0x0150 */
        u32 bus_protect1_rdy;
        u32 bus_protect2_rdy;
        u32 bus_protect3_rdy;
        u32 subsys_idle_sta;
        u32 pcm_sta;
        u32 src_req_sta_3;
        u32 pwr_status;
        u32 pwr_status_2nd;
        u32 cpu_pwr_status;
        u32 other_pwr_status;
        u32 spm_vtcxo_event_count_sta;
        u32 spm_infra_event_count_sta;
        u32 spm_vrf18_event_count_sta;
        u32 spm_apsrc_event_count_sta;
        u32 spm_ddren_event_count_sta;
        u32 md32pcm_sta;
        u32 md32pcm_pc;
        u32 reserved4[3];
        u32 dvfsrc_event_sta;   /* 0x01a4 */
        u32 bus_protect4_rdy;
        u32 bus_protect5_rdy;
        u32 bus_protect6_rdy;
        u32 bus_protect7_rdy;
        u32 bus_protect8_rdy;
        u32 reserved5[5];
        u32 spm_twam_last_sta0; /* 0x01d0 */
        u32 spm_twam_last_sta1;
        u32 spm_twam_last_sta2;
        u32 spm_twam_last_sta3;
        u32 spm_twam_curr_sta0;
        u32 spm_twam_curr_sta1;
        u32 spm_twam_curr_sta2;
        u32 spm_twam_curr_sta3;
        u32 spm_twam_timer_out;
        u32 spm_cg_check_sta;
        u32 spm_dvfs_sta;
        u32 spm_dvfs_opp_sta;
        u32 spm_mcusys_pwr_con;
        u32 spm_cputop_pwr_con;
        u32 spm_cpu0_pwr_con;
        u32 spm_cpu1_pwr_con;
        u32 spm_cpu2_pwr_con;
        u32 spm_cpu3_pwr_con;
        u32 spm_cpu4_pwr_con;
        u32 spm_cpu5_pwr_con;
        u32 spm_cpu6_pwr_con;
        u32 spm_cpu7_pwr_con;
        u32 reserved6[1];
        u32 armpll_clk_con;     /* 0x022c */
        u32 mcusys_idle_sta;
        u32 gic_wakeup_sta;
        u32 cpu_spare_con;
        u32 cpu_spare_con_set;
        u32 cpu_spare_con_clr;
        u32 armpll_clk_sel;
        u32 ext_int_wakeup_req;
        u32 ext_int_wakeup_req_set;
        u32 ext_int_wakeup_req_clr;
        u32 reserved7[3];
        u32 mp0_cpu0_irq_mask;  /* 0x0260 */
        u32 mp0_cpu1_irq_mask;
        u32 mp0_cpu2_irq_mask;
        u32 mp0_cpu3_irq_mask;
        u32 mp1_cpu0_irq_mask;
        u32 mp1_cpu1_irq_mask;
        u32 mp1_cpu2_irq_mask;
        u32 mp1_cpu3_irq_mask;
        u32 mp0_cpu0_wfi_en;
        u32 mp0_cpu1_wfi_en;
        u32 mp0_cpu2_wfi_en;
        u32 mp0_cpu3_wfi_en;
        u32 mp0_cpu4_wfi_en;
        u32 mp0_cpu5_wfi_en;
        u32 mp0_cpu6_wfi_en;
        u32 mp0_cpu7_wfi_en;
        u32 root_cputop_addr;
        u32 root_core_addr;
        u32 reserved8[10];
        u32 spm2sw_mailbox_0;   /* 0x02d0 */
        u32 spm2sw_mailbox_1;
        u32 spm2sw_mailbox_2;
        u32 spm2sw_mailbox_3;
        u32 sw2spm_int;
        u32 sw2spm_int_set;
        u32 sw2spm_int_clr;
        u32 sw2spm_mailbox_0;
        u32 sw2spm_mailbox_1;
        u32 sw2spm_mailbox_2;
        u32 sw2spm_mailbox_3;
        u32 sw2spm_cfg;
        u32 md1_pwr_con;
        u32 conn_pwr_con;
        u32 mfg0_pwr_con;
        u32 mfg1_pwr_con;
        u32 mfg2_pwr_con;
        u32 mfg3_pwr_con;
        u32 mfg4_pwr_con;
        u32 mfg5_pwr_con;
        u32 mfg6_pwr_con;
        u32 ifr_pwr_con;
        u32 ifr_sub_pwr_con;
        u32 dpy_pwr_con;
        u32 isp_pwr_con;
        u32 isp2_pwr_con;
        u32 ipe_pwr_con;
        u32 vde_pwr_con;
        u32 vde2_pwr_con;
        u32 ven_pwr_con;
        u32 ven_core1_pwr_con;
        u32 mdp_pwr_con;
        u32 dis_pwr_con;
        u32 audio_pwr_con;
        u32 adsp_pwr_con;
        u32 cam_pwr_con;
        u32 cam_rawa_pwr_con;
        u32 cam_rawb_pwr_con;
        u32 cam_rawc_pwr_con;
        u32 sysram_con;
        u32 sysrom_con;
        u32 sspm_sram_con;
        u32 scp_sram_con;
        u32 dpy_shu_sram_con;
        u32 ufs_sram_con;
        u32 devapc_ifr_sram_con;
        u32 devapc_subifr_sram_con;
        u32 devapc_acp_sram_con;
        u32 usb_sram_con;
        u32 dummy_sram_con;
        u32 md_ext_buck_iso_con;
        u32 ext_buck_iso;
        u32 dxcc_sram_con;
        u32 msdc_pwr_con;
        u32 debugtop_sram_con;
        u32 dp_tx_pwr_con;
        u32 dpmaif_sram_con;
        u32 dpy_shu2_sram_con;
        u32 dramc_mcu2_sram_con;
        u32 dramc_mcu_sram_con;
        u32 mcupm_pwr_con;
        u32 dpy2_pwr_con;
        u32 peri_pwr_con;
};

struct ssusb_ippc_regs {
        u32 ip_pw_ctr0;
        u32 ip_pw_ctr1;
        u32 ip_pw_ctr2;
        u32 ip_pw_ctr3;
        u32 ip_pw_sts1;
        u32 ip_pw_sts2;
        u32 reserved0[3];
        u32 ip_xhci_cap;
        u32 reserved1[2];
        u64 u3_ctrl_p[4];
        u64 u2_ctrl_p[5];
};

