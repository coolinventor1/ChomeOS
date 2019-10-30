# IPU6 LB VIDEO

## Composition of the LB-PSA Bypass Program Group

### Image Pipe

Overview of ipu6_lb_video PG. For spatial terminals notation followed is:
```cpp
<Spin/out><no. of terminals>.
```

![ipu6_lb_video_pipe](images/ipu6_lb_video_pg_drawing.png)

The Program Group consists of multiple programs implemented fixed functions in LBPS.
The final Program group has the following Terminals:
- One input Data Terminal for input image data in [YYUVYY / YUV420] format.
- One output Data Terminals with YUV420 planar output format.
- One Cached Parameter Terminal which contains the parameters for the LBPS fixed functions.
- One Program Terminal which contains the parameters for subset of LBPS fixed functions.
- One Input Spatial Parameter Terminal:
  - One containing the coefficient grid for the GammaStar fixed function.

- Three Program init parameters containing previous feature values of DVS stats of Level0, Level1 and Level2 respective order.

- Three Output Spatial Parameter Terminal:
  - Three containing Motion vectors of DVS stats of Level0, Level1 and Level2 in the respective order.

- Three Cached out parameters containing best feature values of DVS stats of Level0, Level1 and Level2 in the respective order.
- Two Output data terminals for hybrid SPP (Stream Processing).
  - One noise metadata stream from BNLM3 block containing data either in YUV420/Bayer

    <span style="color:red">**Note:** Not implemented.</span>
  - One containing input data to the IEFD block.

    <span style="color:red">**Note:** Not implemented.</span>


## Terminal specification for LB PS Bypass PSA PG

```
Note:
  This table is manually generated. Din0 and Dout0 are present only on Visio.
  Generated table below contains actual terminal names.
```


|TYPE                   |NAME                               |FORMAT          | BPP  |SIGNEDNESS        |
|-----------------------|-----------------------------------|----------------|------|------------------|
|Input data             |Din0                               |YYUVYY / YUV420 | TBD  |Signed            |
|Output data            |Dout0                              |YUV420 planar   | TBD  |Unsigned          |
|Cached parameters      |Param                              |NA              | NA   |NA                |
|Program init parameters|Prog                               |NA              | NA   |NA                |
|Program control init   |Program control init               |      -         | -    |        -         |
|Program init           |PG_LB_TERMINAL_ID_DVS_FE_IN_L0,    |      -         | -    |        -         |
|Program init           |PG_LB_TERMINAL_ID_DVS_FE_IN_L1,    |      -         | -    |        -         |
|Program init           |PG_LB_TERMINAL_ID_DVS_FE_IN_L2,    |      -         | -    |        -         |
|Cached out             |PG_LB_TERMINAL_ID_DVS_FE_OUT_L0    |      -         | -    |        -         |
|Cached out             |PG_LB_TERMINAL_ID_DVS_FE_OUT_L1    |      -         | -    |        -         |
|Cached out             |PG_LB_TERMINAL_ID_DVS_FE_OUT_L2    |      -         | -    |        -         |
|Spatial out            |PG_LB_TERMINAL_ID_SPT_DVS_MV_OUT_L0|      -         | -    |        -         |
|Spatial out            |PG_LB_TERMINAL_ID_SPT_DVS_MV_OUT_L1|      -         | -    |        -         |
|Spatial out            |PG_LB_TERMINAL_ID_SPT_DVS_MV_OUT_L2|      -         | -    |        -         |


### Terminal Info

|Class                        |Terminal                                    |Terminal<BR>Id|Format Info
|:----------------------------|:-------------------------------------------|:-------------|:--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
|param_terminal               |PG_LB_VIDEO_TERMINAL_ID_CACHED_PARAMETER_IN |0             | /
|program_terminal             |PG_LB_VIDEO_TERMINAL_ID_PROGRAM_INIT        |1             | /
|program_control_init_terminal|PG_LB_VIDEO_TERMINAL_ID_PROGRAM_CONTROL_INIT|2             | /
|data_terminal                |PG_LB_VIDEO_TERMINAL_ID_GET                 |3             |formats = [<BR>IA_CSS_DATA_FORMAT_YYUVYY_VECTORIZED,<BR>IA_CSS_DATA_FORMAT_BAYER_VECTORIZED,<BR>IA_CSS_DATA_FORMAT_YUV420<BR>]<BR>max_frame_dimension={4608, 4608}<BR>min_frame_dimension={64, 24}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YYUVYY_VECTORIZED**<BR>16 bit YUV 420, YYUVYY vector interleaved<BR> bpp = **/**<BR> bpe = **/**<BR>signed = yes<BR><BR>For:**IA_CSS_DATA_FORMAT_BAYER_VECTORIZED**<BR>Gr R B Gb Gr R B Gb  in VECTORS (VCC IMAGE, ISP NWAY dependent)<BR> bpp = **/**(TBD)<BR> bpe = **/**(TBD)<BR>signed = yes<BR><BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/** (TBD); bpe = **/** (TBD);signed = no }<BR><BR>plane = U<BR>{ bpp = **/** (TBD); bpe = **/** (TBD);signed = no }<BR><BR>plane = V<BR>{ bpp = **/** (TBD); bpe = **/** (TBD);signed = no }<BR><BR>
|data_terminal                |PG_LB_VIDEO_TERMINAL_ID_PUT                 |4             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420,<BR>IA_CSS_DATA_FORMAT_NV12<BR>]<BR>max_frame_dimension={4608, 4608}<BR>min_frame_dimension={2, 2}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/** (TBD); bpe = **/** (TBD);signed = no }<BR><BR>plane = U<BR>{ bpp = **/** (TBD); bpe = **/** (TBD);signed = no }<BR><BR>plane = V<BR>{ bpp = **/** (TBD); bpe = **/** (TBD);signed = no }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>
|spatial_param_terminal       |PG_LB_VIDEO_TERMINAL_ID_GAMMASTAR_GRID      |5             |<BR>max_frame_dimension={145, 109}<BR>min_frame_dimension={2, 2}<BR>max_fragment_dimension={145, 109}<BR>min_fragment_dimension={2, 2}
|spatial_param_terminal       |PG_LB_VIDEO_TERMINAL_ID_SPT_DVS_MV_OUT_L0   |6             |<BR>max_frame_dimension={22, 16}<BR>min_frame_dimension={1, 1}<BR>max_fragment_dimension={22, 16}<BR>min_fragment_dimension={1, 1}
|spatial_param_terminal       |PG_LB_VIDEO_TERMINAL_ID_SPT_DVS_MV_OUT_L1   |7             |<BR>max_frame_dimension={20, 16}<BR>min_frame_dimension={1, 1}<BR>max_fragment_dimension={20, 16}<BR>min_fragment_dimension={1, 1}
|spatial_param_terminal       |PG_LB_VIDEO_TERMINAL_ID_SPT_DVS_MV_OUT_L2   |8             |<BR>max_frame_dimension={17, 16}<BR>min_frame_dimension={1, 1}<BR>max_fragment_dimension={17, 16}<BR>min_fragment_dimension={1, 1}
|program_terminal             |PG_LB_VIDEO_TERMINAL_ID_DVS_FE_IN_L0        |9             | /
|program_terminal             |PG_LB_VIDEO_TERMINAL_ID_DVS_FE_IN_L1        |10            | /
|program_terminal             |PG_LB_VIDEO_TERMINAL_ID_DVS_FE_IN_L2        |11            | /
|param_terminal               |PG_LB_VIDEO_TERMINAL_ID_DVS_FE_OUT_L0       |12            | /
|param_terminal               |PG_LB_VIDEO_TERMINAL_ID_DVS_FE_OUT_L1       |13            | /
|param_terminal               |PG_LB_VIDEO_TERMINAL_ID_DVS_FE_OUT_L2       |14            | /




# Identifiers within program group


##  Program Group Kernel ID's
The kernels enabled for each program group are specified in the program group manifest. The listings below show the identifiers for the kernels, terminals and programs.

|Order|Kernel                                 |    Id
|----:|:--------------------------------------|-----:
|    0|undefined                              |     0
|    1|PG_LB_VIDEO_KERNEL_ID_BNLM_FF          |     3
|    2|PG_LB_VIDEO_KERNEL_ID_CCM_FF           |     5
|    3|PG_LB_VIDEO_KERNEL_ID_ACM_FF           |     6
|    4|PG_LB_VIDEO_KERNEL_ID_VCR2_FF          |     7
|    5|PG_LB_VIDEO_KERNEL_ID_GAMMASTAR_FF     |     8
|    6|PG_LB_VIDEO_KERNEL_ID_CSC_CDS_FF       |     9
|    7|PG_LB_VIDEO_KERNEL_ID_FF_GAMMA_TM_FF   |    10
|    8|PG_LB_VIDEO_KERNEL_ID_YUV_SPLITTER_FF  |    11
|    9|PG_LB_VIDEO_KERNEL_ID_IEFD_FF          |    12
|   10|PG_LB_VIDEO_KERNEL_ID_Y_BIN_FF         |    15
|   11|PG_LB_VIDEO_KERNEL_ID_DVS_FF           |    16
|   12|PG_LB_VIDEO_KERNEL_ID_GLTM_FF          |    18
|   13|PG_LB_VIDEO_KERNEL_ID_XNR5_VHF_FF      |    19
|   14|PG_LB_VIDEO_KERNEL_ID_XNR5_HF_FF       |    20
|   15|PG_LB_VIDEO_KERNEL_ID_XNR5_SE_FF       |    21
|   16|PG_LB_VIDEO_KERNEL_ID_XNR5_MF_FF       |    22
|   17|PG_LB_VIDEO_KERNEL_ID_XNR5_SE_MF_FF    |    23
|   18|PG_LB_VIDEO_KERNEL_ID_XNR5_LF_FF       |    24
|   19|PG_LB_VIDEO_KERNEL_ID_XNR5_SE_LF_FF    |    25
|   20|PG_LB_VIDEO_KERNEL_ID_XNR5_LFE_FF      |    26
|   21|PG_LB_VIDEO_KERNEL_ID_XNR5_VLF_FF      |    27
|   22|PG_LB_VIDEO_KERNEL_ID_XNR5_SE_VLF_FF   |    28
|   23|PG_LB_VIDEO_KERNEL_ID_ESPA_FF          |    29
|   24|PG_LB_VIDEO_KERNEL_ID_ESPA_V2S_PSA_1_FF|    30
|   25|PG_LB_VIDEO_KERNEL_ID_GLIM_FF          |    31
|   26|PG_LB_VIDEO_KERNEL_ID_STRMCROP_FF_PSA_H|    32
|   27|PG_LB_VIDEO_KERNEL_ID_DVS_STATS_L0     |    33
|   28|PG_LB_VIDEO_KERNEL_ID_DVS_STATS_L1     |    34
|   29|PG_LB_VIDEO_KERNEL_ID_DVS_STATS_L2     |    35
|   30|PG_LB_VIDEO_KERNEL_ID_GET              |    36
|   31|PG_LB_VIDEO_KERNEL_ID_PUT              |    37
|   32|PG_LB_VIDEO_KERNEL_ID_GAMMASTAR_GRID   |    38




##  Terminal ID's

|Order|Terminal                                    |Terminal<BR>Id|Class
|----:|:-------------------------------------------|-------------:|:----------------------------
|    0|PG_LB_VIDEO_TERMINAL_ID_CACHED_PARAMETER_IN |             0|param_terminal
|    1|PG_LB_VIDEO_TERMINAL_ID_PROGRAM_INIT        |             1|program_terminal
|    2|PG_LB_VIDEO_TERMINAL_ID_PROGRAM_CONTROL_INIT|             2|program_control_init_terminal
|    3|PG_LB_VIDEO_TERMINAL_ID_GET                 |             3|data_terminal
|    4|PG_LB_VIDEO_TERMINAL_ID_PUT                 |             4|data_terminal
|    5|PG_LB_VIDEO_TERMINAL_ID_GAMMASTAR_GRID      |             5|spatial_param_terminal
|    6|PG_LB_VIDEO_TERMINAL_ID_SPT_DVS_MV_OUT_L0   |             6|spatial_param_terminal
|    7|PG_LB_VIDEO_TERMINAL_ID_SPT_DVS_MV_OUT_L1   |             7|spatial_param_terminal
|    8|PG_LB_VIDEO_TERMINAL_ID_SPT_DVS_MV_OUT_L2   |             8|spatial_param_terminal
|    9|PG_LB_VIDEO_TERMINAL_ID_DVS_FE_IN_L0        |             9|program_terminal
|   10|PG_LB_VIDEO_TERMINAL_ID_DVS_FE_IN_L1        |            10|program_terminal
|   11|PG_LB_VIDEO_TERMINAL_ID_DVS_FE_IN_L2        |            11|program_terminal
|   12|PG_LB_VIDEO_TERMINAL_ID_DVS_FE_OUT_L0       |            12|param_terminal
|   13|PG_LB_VIDEO_TERMINAL_ID_DVS_FE_OUT_L1       |            13|param_terminal
|   14|PG_LB_VIDEO_TERMINAL_ID_DVS_FE_OUT_L2       |            14|param_terminal




## Parameter sections
### CACHED PARAMETER TERMINAL SECTIONS

Terminal ID = 0

|Type                                          |  Size|param id                          |kernel id|region id
|:---------------------------------------------|-----:|:---------------------------------|--------:|--------:
|struct espa_param_in_terminal_section_0       |    56|RYNR_ACC_ESPA_V2S_PSA_1_FF_PAR0_ID|       30|        0
|struct ia_css_bnlm_parameter                  |   852|RYNR_ACC_BNLM_FF_PAR_ID           |        3|        0
|struct ia_css_gltm_parameter0                 |     4|GLTM_ACC_GLTM_FF_PAR0_ID          |       18|        0
|struct ia_css_gltm_parameter1                 |    56|GLTM_ACC_GLTM_FF_PAR1_ID          |       18|        1
|struct ia_css_gltm_parameter2                 |   768|GLTM_ACC_GLTM_FF_PAR2_ID          |       18|        2
|struct xnr5_lfe_param_in_terminal_section_0   |    28|XNR_ACC_XNR5_LFE_FF_PAR0_ID       |       26|        0
|struct xnr5_lfe_param_in_terminal_section_1   |    28|XNR_ACC_XNR5_LFE_FF_PAR1_ID       |       26|        1
|struct xnr5_vlf_param_in_terminal_section_0   |     4|XNR_ACC_XNR5_VLF_FF_PAR0_ID       |       27|        0
|struct xnr5_vlf_param_in_terminal_section_1   |    28|XNR_ACC_XNR5_VLF_FF_PAR1_ID       |       27|        1
|struct xnr5_vlf_param_in_terminal_section_2   |   328|XNR_ACC_XNR5_VLF_FF_PAR2_ID       |       27|        2
|struct xnr5_se_vlf_param_in_terminal_section_0|   384|XNR_ACC_XNR5_SE_VLF_FF_PAR0_ID    |       28|        0
|struct xnr5_lf_param_in_terminal_section_0    |     4|XNR_ACC_XNR5_LF_FF_PAR0_ID        |       24|        0
|struct xnr5_lf_param_in_terminal_section_1    |    28|XNR_ACC_XNR5_LF_FF_PAR1_ID        |       24|        1
|struct xnr5_lf_param_in_terminal_section_2    |   384|XNR_ACC_XNR5_LF_FF_PAR2_ID        |       24|        2
|struct xnr5_se_lf_param_in_terminal_section_0 |   384|XNR_ACC_XNR5_SE_LF_FF_PAR0_ID     |       25|        0
|struct xnr5_mf_param_in_terminal_section_0    |     4|XNR_ACC_XNR5_MF_FF_PAR0_ID        |       22|        0
|struct xnr5_mf_param_in_terminal_section_1    |    28|XNR_ACC_XNR5_MF_FF_PAR1_ID        |       22|        1
|struct xnr5_mf_param_in_terminal_section_2    |   412|XNR_ACC_XNR5_MF_FF_PAR2_ID        |       22|        2
|struct xnr5_se_mf_param_in_terminal_section_0 |   384|XNR_ACC_XNR5_SE_MF_FF_PAR0_ID     |       23|        0
|struct xnr5_hf_param_in_terminal_section_0    |    24|XNR_ACC_XNR5_HF_FF_PAR0_ID        |       20|        0
|struct xnr5_hf_param_in_terminal_section_1    |   424|XNR_ACC_XNR5_HF_FF_PAR1_ID        |       20|        1
|struct xnr5_se_param_in_terminal_section_0    |   384|XNR_ACC_XNR5_SE_FF_PAR0_ID        |       21|        0
|struct xnr5_vhf_param_in_terminal_section_0   |    12|XNR_ACC_XNR5_VHF_FF_PAR0_ID       |       19|        0
|struct xnr5_vhf_param_in_terminal_section_1   |    60|XNR_ACC_XNR5_VHF_FF_PAR1_ID       |       19|        1
|struct ia_css_vcr2_parameter                  |    16|ACM_ACC_VCR2_FF_PAR_ID            |        7|        0
|struct ia_css_ccm_parameter0                  |     4|ACM_ACC_CCM_FF_PAR0_ID            |        5|        0
|struct ia_css_ccm_parameter1                  |    24|ACM_ACC_CCM_FF_PAR1_ID            |        5|        1
|struct ia_css_glim_parameter0                 |     4|ACM_ACC_GLIM_FF_PAR0_ID           |       31|        0
|struct ia_css_glim_parameter1                 |    36|ACM_ACC_GLIM_FF_PAR1_ID           |       31|        1
|struct ia_css_glim_parameter2                 |   768|ACM_ACC_GLIM_FF_PAR2_ID           |       31|        2
|struct ia_css_acm_parameter0                  |     4|ACM_ACC_ACM_FF_PAR0_ID            |        6|        0
|struct ia_css_acm_parameter1                  |   856|ACM_ACC_ACM_FF_PAR1_ID            |        6|        1
|struct ia_css_gammastar_parameter1            |   200|GAMMASTAR_ACC_GAMMASTAR_FF_PAR1_ID|        8|        0
|struct ff_Gamma_TM_param_in_terminal_section_0|  3076|GTC_ACC_FF_GAMMA_TM_FF_PAR0_ID    |       10|        0
|struct ff_Gamma_TM_param_in_terminal_section_1|  4100|GTC_ACC_FF_GAMMA_TM_FF_PAR1_ID    |       10|        1
|struct ff_Gamma_TM_param_in_terminal_section_2|    52|GTC_ACC_FF_GAMMA_TM_FF_PAR2_ID    |       10|        2
|struct ia_css_csc_cds_parameter0              |     4|GTC_ACC_CSC_CDS_FF_PAR0_ID        |        9|        0
|struct ia_css_csc_cds_parameter1              |    24|GTC_ACC_CSC_CDS_FF_PAR1_ID        |        9|        1
|struct ia_css_iefd_parameter0                 |     4|YUV1_ACC_IEFD_FF_PAR0_ID          |       12|        0
|struct ia_css_iefd_parameter1                 |   112|YUV1_ACC_IEFD_FF_PAR1_ID          |       12|        1
|struct ia_css_iefd_parameter2                 |    52|YUV1_ACC_IEFD_FF_PAR2_ID          |       12|        2
|struct ia_css_iefd_parameter3                 |    52|YUV1_ACC_IEFD_FF_PAR3_ID          |       12|        3
|struct espa_param_in_terminal_section_0       |    56|YUV1_ACC_ESPA_FF_PAR0_ID          |       29|        0
|struct ia_css_y_bin_private_config            |     4|DVS_ACC_Y_BIN_FF_PARAM_ID         |       15|        0



### CACHED PARAMETER OUT TERMINAL SECTIONS

Terminal ID = 12

|Type                           |  Size|param id              |kernel id|region id
|:------------------------------|-----:|:---------------------|--------:|--------:
|struct ia_css_dvs_private_fe_l0|  6160|DVS_FE_L0_CACHEDOUT_ID|       33|        0

Terminal ID = 13

|Type                           |  Size|param id              |kernel id|region id
|:------------------------------|-----:|:---------------------|--------:|--------:
|struct ia_css_dvs_private_fe_l1|  4800|DVS_FE_L1_CACHEDOUT_ID|       34|        0

Terminal ID = 14

|Type                           |  Size|param id              |kernel id|region id
|:------------------------------|-----:|:---------------------|--------:|--------:
|struct ia_css_dvs_private_fe_l2|  3400|DVS_FE_L2_CACHEDOUT_ID|       35|        0



### PROGRAM INIT TERMINAL SECTIONS

Terminal ID = 1

|Type                                      |  Size|param id                                    |kernel id|region id
|:-----------------------------------------|-----:|:-------------------------------------------|--------:|--------:
|struct ia_css_bnlm_proginit               |    12|RYNR_ACC_BNLM_FF_PROGINIT_ID                |        3|        0
|struct xnr5_lfe_program_terminal_section_0|     4|XNR_ACC_XNR5_LFE_FF_PROGINIT0_ID            |       26|        0
|struct xnr5_vlf_program_terminal_section_0|     4|XNR_ACC_XNR5_VLF_FF_PROGINIT0_ID            |       27|        0
|struct xnr5_vlf_program_terminal_section_1|    16|XNR_ACC_XNR5_VLF_FF_PROGINIT1_ID            |       27|        1
|struct xnr5_lf_program_terminal_section_0 |     4|XNR_ACC_XNR5_LF_FF_PROGINIT0_ID             |       24|        0
|struct xnr5_lf_program_terminal_section_1 |    16|XNR_ACC_XNR5_LF_FF_PROGINIT1_ID             |       24|        1
|struct xnr5_mf_program_terminal_section_0 |     4|XNR_ACC_XNR5_MF_FF_PROGINIT0_ID             |       22|        0
|struct xnr5_mf_program_terminal_section_1 |    16|XNR_ACC_XNR5_MF_FF_PROGINIT1_ID             |       22|        1
|struct xnr5_hf_program_terminal_section_0 |     4|XNR_ACC_XNR5_HF_FF_PROGINIT0_ID             |       20|        0
|struct xnr5_hf_program_terminal_section_1 |    16|XNR_ACC_XNR5_HF_FF_PROGINIT1_ID             |       20|        1
|struct xnr5_vhf_program_terminal_section_0|     4|XNR_ACC_XNR5_VHF_FF_PROGINIT0_ID            |       19|        0
|struct xnr5_vhf_program_terminal_section_1|    16|XNR_ACC_XNR5_VHF_FF_PROGINIT1_ID            |       19|        1
|struct ia_css_vcr2_proginit               |     4|ACM_ACC_VCR2_FF_PROGINIT_ID                 |        7|        0
|struct ia_css_gammastar_parameter0        |     8|GAMMASTAR_ACC_GAMMASTAR_FF_PAR0_ID          |        8|        0
|struct ia_css_yuv_splitter_private_config |     4|YUV1_ACC_YUV_SPLITTER_FF_PARAM_ID           |       11|        0
|struct ia_css_iefd_proginit0              |    12|YUV1_ACC_IEFD_FF_PROGINIT0_ID               |       12|        0
|struct ia_css_dvs_private_config          |    52|DVS_ACC_DVS_FF_PARAM_ID                     |       16|        0
|struct StrmCrop_program_terminal_section_0|    12|STRM_CROP_PSA_STRMCROP_FF_PSA_H_PROGINIT0_ID|       32|        0
|struct StrmCrop_program_terminal_section_1|     4|STRM_CROP_PSA_STRMCROP_FF_PSA_H_PROGINIT1_ID|       32|        1

Terminal ID = 9

|Type                           |  Size|param id             |kernel id|region id
|:------------------------------|-----:|:--------------------|--------:|--------:
|struct ia_css_dvs_private_fe_l0|  6160|DVS_FE_L0_PROGINIT_ID|       33|        0

Terminal ID = 10

|Type                           |  Size|param id             |kernel id|region id
|:------------------------------|-----:|:--------------------|--------:|--------:
|struct ia_css_dvs_private_fe_l1|  4800|DVS_FE_L1_PROGINIT_ID|       34|        0

Terminal ID = 11

|Type                           |  Size|param id             |kernel id|region id
|:------------------------------|-----:|:--------------------|--------:|--------:
|struct ia_css_dvs_private_fe_l2|  3400|DVS_FE_L2_PROGINIT_ID|       35|        0



# KUP - kernel user properties definition

The Code that we use to generated the KUP (for testing internally) can be found in:
[Link to Gerrit bxt_sandbox/pg/ipu6_lb/kupbingen/host.c](../../ipu6_lb/kupbingen/host.c)


There is two type of structures used by this PG:
1. uint8_t ia_css_dvs_y_bin_mode_t for KERNEL_ID_DVS_DVS
2. ia_css_kup_frag_seq_info – 48 Bytes (only one section):
  ```cpp
     uint32_t fragment_width;            /* In pixels */
     uint32_t fragment_height;           /* In pixels */
     int32_t  fragment_start_x;          /* From pixel fragment to grid fragment. In pixels */
     int32_t  fragment_start_y;          /* From pixel fragment to grid fragment. In pixels */
     uint32_t fragment_block_width;      /* In pixels */
     uint32_t fragment_block_height;     /* In pixels */
     uint32_t fragment_grid_width;       /* In number of block width */
     uint32_t fragment_grid_height;      /* In number of block height */
     uint32_t fragment_slice_width;      /* In number of block width */
     uint32_t fragment_slice_height;     /* In number of block height */
     uint32_t fragment_slice_count_x;    /* Number of slices x-axis */
     uint32_t fragment_slice_count_y;    /* Number of slices y-axis */
  ```
  - This struct supply the info for the FF the have spatial (DVS L0, L1, L2 and Gamma*)

- **KUP ia_css_kup_frag_seq_info for each kernel from this list should be supplied to the following kernels (When those kernels are in enabled – in enabling kernel bitmap):**
  - KERNEL_ID_GAMMASTAR
  - KERNEL_ID_DVS_STATS_L0
  - KERNEL_ID_DVS_STATS_L1
  - KERNEL_ID_DVS_STATS_L2


# Dynamic routing of muxes depending on usecase

Muxes in LB_PS are currently statically configured in private manifests of a program.
This means every program should have a separate private manifest per usecase such as still/video.
Going forward, the muxes will be configured dynamically based on the usecase.
However, this effort will be staged and the current status will be captured in this section.

## Routing Bitmap Overview
| Order|Sub system<BR>(where the mux is located)|Sub system<BR>ID|Mux id<BR>Description|Mux<BR>ID|Offset<BR>[bits]|Length<BR>ID|Description
|-----:|:---------------------------------------|---------------:|--------------------:|--------:|---------------:|-----------:|:----------



# Compression

The PG supports compression only on output terminal and compression is applied only on data that is written to DDR.
For the output terminal, compression is supported for the PSA for the following configurations:

Format: YUV420
Precision: 8 bits
Frame BPP: 12 bits
Planar BPE: 8 bits
Stride alignment: a multiple of 256 bytes.
Buffer height alignment: 2

Format: YUV420
Precision: 10 bits (MSB aligned)
Frame BPP: 15 bits
Planar BPE: 16 bits
Stride alignment: a multiple of 256 bytes.
Buffer height alignment: 2

Format: YUV420
Precision: 12 bits (MSB aligned)
Frame BPP: 18 bits
Planar BPE: 16 bits
Stride alignment: a multiple of 256 bytes.
Buffer height alignment: 2

Please note that 10/12 bits pixles must be MSB-aligned, even though this is not implied by the frame format.
It is achieved by configuring the ESPA at the end of the LB pipe to shift the pixel bits.
If the pixels are not MSB-aligned, then DEC400 compresison will result in truncated pixel values.
Errors will be observed during decompression (before GDC), but not during compresison at the output of PSA.

In case compression is enabled in the terminal for a configuration that does not meet the above constraints,
the HW will not be configured to enable compression (system may hang).

In order to enable compression the following needs to be done:
-	The is_compressed field in the terminal descriptor of the terminal,
	should be set to 1 in order to enable compression for this terminal (if supported) and to 0,
	in order to disable compression for this terminal.
-	The DEC400 compressor requires an additional buffer to store compression meta-data,
	that is referred to as Tile-Status (TS) buffer.

Such a buffer should be allocated for each image plane and should start in an address that is 4K-aligned
and be aligned to 4K size.
The ts_offsets field of the terminal should contain the offset between the TS buffer address and
the image base address (for each valid plane).
The TS buffer sizes and other parameters per plane can be obtained for firmware testing
by calling ia_css_psys_cmprs_mem_constraints inside nci_dec400_util.h (or this can be used as reference).

For the output terminal:
-	The image that will be written to DDR will be compressed, if compression is enabled.
-	The TS buffers will contain the Tile-Status information per plane.

During development phase, the VSI toolkit may be used in order to compress or decompress images and generate the TS data.
In addition to the toolkit command-line help, the firmware .haaf files contain a reference of the command that was used with the toolkit

## Tile Status Buffer Allocation

###   Tile Status Buffer Offsets

The first tile-status buffer should (not absolutely required, though) always be located just after the image buffer such that:

> first_tile_status_offset = 4k_alignment(height * stride)

Each additional tile status buffer must follow the previous one at the next available page boundary.


###   Tile Status Buffer size

The hardware requires a minimum tile status memory buffer size, per plane, according to the following formula:

**Format: YUV420:**
> Y-plane:
>> tile_size = 256 (bytes)
>> TILE_STATUS_BITS = 2

> U/V-plane:
>> tile_size = 128 (bytes)
>> TILE_STATUS_BITS = 1

> planar_tile_status_size = ciel_div((height * stride / tile_size) * TILE_STATUS_BITS), 8)

> aligned_planar_tile_status_size = 4k_alignment(planar_tile_status_size)

Aligning the planar_tile_status_size is a simple way to guarantee the 4k alignment of the start of each
following planar tile status buffer.  The aggregate tile status buffer size for all planes will then be the sum of
the aligned_planar_tile_status_size for each plane.




#  Known limitations

1.  This program group has only been tested with bypassed fixed functions.
2.  DVS, Gammastar does not produce any output.
3.  Only YYUVYY input is supported.
4.  Only YUV420 output is supported

