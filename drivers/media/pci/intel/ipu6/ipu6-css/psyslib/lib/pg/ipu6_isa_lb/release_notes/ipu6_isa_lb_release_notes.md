# IPU6 ISA LB

![ipu6_isa_lb](images/ipu6_isa_lb_pg_drawing.png)

This Program Group consists of multiple programs implemented fixed functions in ISA and PSA.
The Program group has the following Terminals:
- Three input Data Terminal for input image data in BAYER GRBG format.
	ISA_LB_TERMINAL_ID_GET_HIGH,
	ISA_LB_TERMINAL_ID_GET_SHORT,
	ISA_LB_TERMINAL_ID_GET_MEDIUM,
- One Cached Parameter Terminal, which contains the parameters for LB ISA and PSA fixed functions.
- One Program Terminal, which contains the parameters for subset of LB ISA and PSA fixed functions.
- One Control Init Terminal.
- Six output Data Terminals:
  - Main YUV output – Output Data Terminal with **YUV420 PLANAR/NV12/P010/P012/P016** planar output format
  - Stills - Output Data Terminal with **BAYER VECTORIZED/PLANAR** output format.
  - Video scaled B - Output Data Terminal with **YUV420/NV12/P010/P016** output format.
  - SIS A - Output Data Terminal with **BAYER LINE INTERLEAVED** output format.
  - SIS B - Output Data Terminal with **BAYER LINE INTERLEAVED** output format.
  - Video full - Output Data Terminal with **YUV420 PLANAR/NV12/P010/P016** output format.
  - IR - Output Data Terminal with **IR** output format.

- Nine output Spatial Parameter terminals:
  - AF statistics - Output Spatial Terminal containing AF statistic.<BR>
  - AWB statistic – Output Spatial Terminal containing AWB statistics.<BR>
  - AE statistic – Cached Output Terminal containing AE statistics.<BR>
	ISA_LB_TERMINAL_ID_CACHED_PARAMETER_OUT
  - Three containing Motion vectors of DVS stats of Level0, Level1 and Level2 in the respective order.<BR>
  - Three containing best feature values of DVS stats of Level0, Level1 and Level2 in the respective order.<BR>
  - Three Input Spatial Parameter Terminals:
  - LSC grid – Input Spatial Terminal containing the coefficient grid for LSC FF.<BR>
  - BLC grid – Input Spatial Terminal containing the coefficient grid for BLC FF.<BR>
    <span style="color:red">**Note**: Not POR.</span>
  - GPDPC grid – Input Spatial Terminal containing the coefficient grid for GDDPC FF.<BR>
    <span style="color:red">**Note**: Not POR.</span>


# Manifest Specification

## Terminal specification for ISA_LB PG

|TYPE                     | NAME          | FORMAT                       | BPP                    | SIGNEDNESS        |
|-------------------------|---------------|------------------------------|------------------------|-------------------|
|Input data               | Input         | BAYER GRBG                   | TBD                    | TBD               |
|Input data               | Input         | BAYER GRBG                   | TBD                    | TBD               |
|Input data               | Input         | BAYER GRBG                   | TBD                    | TBD               |
|Output Data              | Main          | YUV420/NV12/P010/P012/P016   | TBD                    | unsigned          |
|Output data              | Stills        | BAYER VECTORIZED/BAYER PLANAR| TBD                    | TBD               |
|Output data              | Video scaled B| YUV420/NV12/P010/P016        | 8,10,16                | TBD               |
|Output data              | SIS A         | BAYER LINE INTERLEAVED       | TBD                    | TBD               |
|Output data              | SIS B         | BAYER LINE INTERLEAVED       | TBD                    | TBD               |
|Output data              | Video full    | YUV420/NV12/P010/P016        | 8,10,16                | TBD               |
|Output data              | IR Depth      | IR                           | NA                     | TBD               |
|Spatial input            | LSC SPT       | NA                           | NA                     | TBD               |
|Spatial input            | BLC SPT       | NA                           | NA                     | TBD               |
|Spatial input            | GDDPC SPT     | NA                           | NA                     | TBD               |
|Spatial output           | AF            | NA                           | NA                     | TBD               |
|Spatial output           | AWB           | NA                           | NA                     | TBD               |
|Cached output            | AE            | NA                           | NA                     | TBD               |
|Spatial output           | DVS MV of L0  | NA                           | NA                     | TBD               |
|Spatial output           | DVS MV of L1  | NA                           | NA                     | TBD               |
|Spatial output           | DVS MV of L2  | NA                           | NA                     | TBD               |
|Spatial output           | DVS BF of L0  | NA                           | NA                     | TBD               |
|Spatial output           | DVS BF of L1  | NA                           | NA                     | TBD               |
|Spatial output           | DVS BF of L2  | NA                           | NA                     | TBD               |
|Cached parameters        | Param         | NA                           | Cached parameters      | Param             |
|Program init parameters  | ProgInit      | NA                           | Program init parameters| ProgInit          |
|Program control init     | ProgCtrlInit  | NA                           | Program control Init   | ProgCtrlInit      |

```
Note:
This table is manually generated. It contain terminal names as defined in the Visio drawing.
Generated table below contains actual terminal names.
```


## Terminal Info

|Class                        |Terminal                                       |Terminal<BR>Id|Format Info
|:----------------------------|:----------------------------------------------|:-------------|:--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
|param_terminal               |ISA_LB_TERMINAL_ID_CACHED_PARAMETER_IN         |0             | /
|program_terminal             |ISA_LB_TERMINAL_ID_PROGRAM_INIT                |1             | /
|program_control_init_terminal|ISA_LB_TERMINAL_ID_PROGRAM_CONTROL_INIT        |2             | /
|data_terminal                |ISA_LB_TERMINAL_ID_GET_HIGH                    |3             |formats = [<BR>IA_CSS_DATA_FORMAT_BAYER_GRBG,<BR>IA_CSS_DATA_FORMAT_IR<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_BAYER_GRBG**<BR>Bpp bit raw, [[Gr, R];[B, Gb]] 1-plane (Bpp == bpe)<BR> bpp = **/**<BR> bpe = **/**<BR>signed = yes<BR><BR>For:**IA_CSS_DATA_FORMAT_IR**<BR>Bpp bit raw, INFRA-RED (IR) 1-plane (Bpp == bpe)<BR> bpp = **/**<BR> bpe = **/**<BR>signed = yes<BR>
|spatial_param_terminal       |ISA_LB_TERMINAL_ID_BLC_GRID                    |4             |<BR>max_frame_dimension={64, 64}<BR>min_frame_dimension={8, 8}<BR>max_fragment_dimension={64, 64}<BR>min_fragment_dimension={8, 8}
|spatial_param_terminal       |ISA_LB_TERMINAL_ID_LSC_GRID                    |5             |<BR>max_frame_dimension={64, 64}<BR>min_frame_dimension={8, 8}<BR>max_fragment_dimension={64, 64}<BR>min_fragment_dimension={8, 8}
|spatial_param_terminal       |ISA_LB_TERMINAL_ID_GAMMASTAR_GRID              |6             |<BR>max_frame_dimension={145, 109}<BR>min_frame_dimension={2, 2}<BR>max_fragment_dimension={145, 109}<BR>min_fragment_dimension={2, 2}
|data_terminal                |ISA_LB_TERMINAL_ID_PUT                         |7             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420,<BR>IA_CSS_DATA_FORMAT_NV12,<BR>IA_CSS_DATA_FORMAT_P010_MSB,<BR>IA_CSS_DATA_FORMAT_P012_MSB,<BR>IA_CSS_DATA_FORMAT_P016_MSB<BR>]<BR>max_frame_dimension={4608, 8192}<BR>min_frame_dimension={64, 24}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB**<BR>MSB aligned version of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P012_MSB**<BR>MSB aligned version of P012<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB**<BR>MSB aligned version of P016<BR>
|data_terminal                |ISA_LB_TERMINAL_ID_PUT_BAYER                   |8             |formats = [<BR>IA_CSS_DATA_FORMAT_BAYER_VECTORIZED,<BR>IA_CSS_DATA_FORMAT_BAYER_PLANAR<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_BAYER_VECTORIZED**<BR>Gr R B Gb Gr R B Gb  in VECTORS (VCC IMAGE, ISP NWAY dependent)<BR> bpp = **/**<BR> bpe = **/**<BR>signed = yes<BR><BR>For:**IA_CSS_DATA_FORMAT_BAYER_PLANAR**<BR>/* Gr R B Gb 4-planes */<BR>plane = Gr<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = R<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = B<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = Gb<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>
|data_terminal                |ISA_LB_TERMINAL_ID_PUT_YUV_B                   |9             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420,<BR>IA_CSS_DATA_FORMAT_NV12,<BR>IA_CSS_DATA_FORMAT_P010_MSB,<BR>IA_CSS_DATA_FORMAT_P016_MSB<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB**<BR>MSB aligned version of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB**<BR>MSB aligned version of P016<BR>
|data_terminal                |ISA_LB_TERMINAL_ID_PUT_SIS_A                   |10            |formats = [<BR>IA_CSS_DATA_FORMAT_BAYER_LINE_INTERLEAVED<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_BAYER_LINE_INTERLEAVED**<BR>Gr R B Gb Gr R B Gb  in PIXELS  (also called isys interleaved)<BR>
|data_terminal                |ISA_LB_TERMINAL_ID_PUT_SIS_B                   |11            |formats = [<BR>IA_CSS_DATA_FORMAT_BAYER_LINE_INTERLEAVED<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_BAYER_LINE_INTERLEAVED**<BR>Gr R B Gb Gr R B Gb  in PIXELS  (also called isys interleaved)<BR>
|data_terminal                |ISA_LB_TERMINAL_ID_PUT_VIDEO_FULL              |12            |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420,<BR>IA_CSS_DATA_FORMAT_NV12,<BR>IA_CSS_DATA_FORMAT_P010_MSB,<BR>IA_CSS_DATA_FORMAT_P016_MSB<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB**<BR>MSB aligned version of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB**<BR>MSB aligned version of P016<BR>
|data_terminal                |ISA_LB_TERMINAL_ID_PUT_IR_DEPTH                |13            |formats = [<BR>IA_CSS_DATA_FORMAT_IR<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_IR**<BR>Bpp bit raw, INFRA-RED (IR) 1-plane (Bpp == bpe)<BR> bpp = **/**<BR> bpe = **/**<BR>signed = yes<BR>
|spatial_param_terminal       |ISA_LB_TERMINAL_ID_SPT_3A_STAT_AF              |14            |<BR>max_frame_dimension={32, 32}<BR>min_frame_dimension={16, 16}<BR>max_fragment_dimension={32, 32}<BR>min_fragment_dimension={16, 16}
|spatial_param_terminal       |ISA_LB_TERMINAL_ID_SPT_3A_STAT_AWB             |15            |<BR>max_frame_dimension={80, 60}<BR>min_frame_dimension={16, 16}<BR>max_fragment_dimension={80, 60}<BR>min_fragment_dimension={16, 16}
|spatial_param_terminal       |ISA_LB_TERMINAL_ID_SPT_PAF                     |16            |<BR>max_frame_dimension={16, 12}<BR>min_frame_dimension={16, 12}<BR>max_fragment_dimension={16, 12}<BR>min_fragment_dimension={16, 12}
|spatial_param_terminal       |ISA_LB_TERMINAL_ID_SPT_DVS_MV_OUT_L0           |17            |<BR>max_frame_dimension={22, 16}<BR>min_frame_dimension={1, 1}<BR>max_fragment_dimension={22, 16}<BR>min_fragment_dimension={1, 1}
|spatial_param_terminal       |ISA_LB_TERMINAL_ID_SPT_DVS_MV_OUT_L1           |18            |<BR>max_frame_dimension={20, 16}<BR>min_frame_dimension={1, 1}<BR>max_fragment_dimension={20, 16}<BR>min_fragment_dimension={1, 1}
|spatial_param_terminal       |ISA_LB_TERMINAL_ID_SPT_DVS_MV_OUT_L2           |19            |<BR>max_frame_dimension={17, 16}<BR>min_frame_dimension={1, 1}<BR>max_fragment_dimension={17, 16}<BR>min_fragment_dimension={1, 1}
|param_terminal               |ISA_LB_TERMINAL_ID_CACHED_PARAMETER_OUT_AE_STAT|20            | /
|program_terminal             |ISA_LB_TERMINAL_ID_DVS_FE_IN_L0                |21            | /
|program_terminal             |ISA_LB_TERMINAL_ID_DVS_FE_IN_L1                |22            | /
|program_terminal             |ISA_LB_TERMINAL_ID_DVS_FE_IN_L2                |23            | /
|param_terminal               |ISA_LB_TERMINAL_ID_DVS_FE_OUT_L0               |24            | /
|param_terminal               |ISA_LB_TERMINAL_ID_DVS_FE_OUT_L1               |25            | /
|param_terminal               |ISA_LB_TERMINAL_ID_DVS_FE_OUT_L2               |26            | /
|data_terminal                |ISA_LB_TERMINAL_ID_GET_SHORT                   |27            |formats = [<BR>IA_CSS_DATA_FORMAT_BAYER_GRBG<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_BAYER_GRBG**<BR>Bpp bit raw, [[Gr, R];[B, Gb]] 1-plane (Bpp == bpe)<BR> bpp = **/**<BR> bpe = **/**<BR>signed = yes<BR>
|data_terminal                |ISA_LB_TERMINAL_ID_GET_MEDIUM                  |28            |formats = [<BR>IA_CSS_DATA_FORMAT_BAYER_GRBG<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_BAYER_GRBG**<BR>Bpp bit raw, [[Gr, R];[B, Gb]] 1-plane (Bpp == bpe)<BR> bpp = **/**<BR> bpe = **/**<BR>signed = yes<BR>
|data_terminal                |ISA_LB_TERMINAL_ID_GET_PAF                     |29            |formats = [<BR>IA_CSS_DATA_FORMAT_PAF_NON_INTERLEAVED,<BR>IA_CSS_DATA_FORMAT_PAF_INTERLEAVED<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_PAF_NON_INTERLEAVED**<BR>consists of L and R PDAF pixel line pairs.<BR>If line n is L pixel line, n+1 will be R pixel line.<BR>Depending on mode - First line can be L or R pixel line and<BR>the line pair sequence can also alternate. 1-plane (Bpp == bpe)<BR><BR>For:**IA_CSS_DATA_FORMAT_PAF_INTERLEAVED**<BR>consists of L and R PDAF pixel pairs.<BR>Depending on mode - Pixel pairs can be LRLR.., RLRL.. and<BR>alternating between the above two as well. 1-plane (Bpp == bpe)<BR>





# Identifiers within program group

The kernels enabled for each program group are specified in the program group manifest.
The listings below show the identifiers for the kernels, terminals and programs.

##  Program Group Kernel ID's
The kernels enabled for each program group are specified in the program group manifest. The listings below show the identifiers for the kernels, terminals and programs.

|Order|Kernel                                                             |    Id
|----:|:------------------------------------------------------------------|-----:
|    0|undefined                                                          |     0
|    1|ISA_LB_KERNEL_ID_BNLM_FF                                           |     3
|    2|ISA_LB_KERNEL_ID_DM_FF                                             |     4
|    3|ISA_LB_KERNEL_ID_CCM_FF                                            |     5
|    4|ISA_LB_KERNEL_ID_ACM_FF                                            |     6
|    5|ISA_LB_KERNEL_ID_VCR2_FF                                           |     7
|    6|ISA_LB_KERNEL_ID_GAMMASTAR_FF                                      |     8
|    7|ISA_LB_KERNEL_ID_CSC_CDS_FF                                        |     9
|    8|ISA_LB_KERNEL_ID_FF_GAMMA_TM_FF                                    |    10
|    9|ISA_LB_KERNEL_ID_YUV_SPLITTER_FF                                   |    11
|   10|ISA_LB_KERNEL_ID_IEFD_FF                                           |    12
|   11|ISA_LB_KERNEL_ID_Y_BIN_FF                                          |    15
|   12|ISA_LB_KERNEL_ID_DVS_FF                                            |    16
|   13|ISA_LB_KERNEL_ID_VCSC_FF                                           |    17
|   14|ISA_LB_KERNEL_ID_GLTM_FF                                           |    18
|   15|ISA_LB_KERNEL_ID_XNR5_VHF_FF                                       |    19
|   16|ISA_LB_KERNEL_ID_XNR5_HF_FF                                        |    20
|   17|ISA_LB_KERNEL_ID_XNR5_SE_FF                                        |    21
|   18|ISA_LB_KERNEL_ID_XNR5_MF_FF                                        |    22
|   19|ISA_LB_KERNEL_ID_XNR5_SE_MF_FF                                     |    23
|   20|ISA_LB_KERNEL_ID_XNR5_LF_FF                                        |    24
|   21|ISA_LB_KERNEL_ID_XNR5_SE_LF_FF                                     |    25
|   22|ISA_LB_KERNEL_ID_XNR5_LFE_FF                                       |    26
|   23|ISA_LB_KERNEL_ID_XNR5_VLF_FF                                       |    27
|   24|ISA_LB_KERNEL_ID_XNR5_SE_VLF_FF                                    |    28
|   25|ISA_LB_KERNEL_ID_ESPA_FF                                           |    29
|   26|ISA_LB_KERNEL_ID_ESPA_V2S_PSA_1_FF                                 |    30
|   27|ISA_LB_KERNEL_ID_GLIM_FF                                           |    31
|   28|ISA_LB_KERNEL_ID_STRMCROP_FF_PSA_H                                 |    32
|   29|ISA_LB_KERNEL_ID_DVS_STATS_L0                                      |    33
|   30|ISA_LB_KERNEL_ID_DVS_STATS_L1                                      |    34
|   31|ISA_LB_KERNEL_ID_DVS_STATS_L2                                      |    35
|   32|ISA_LB_KERNEL_ID_GAMMASTAR_GRID                                    |    36
|   33|ISA_LB_KERNEL_ID_FF_INL_FF                                         |    40
|   34|ISA_LB_KERNEL_ID_BLC_GLOBAL_FF                                     |    41
|   35|ISA_LB_KERNEL_ID_BLC_GRID_OB_FF                                    |    42
|   36|ISA_LB_KERNEL_ID_FF_PCLN_HDR_FF                                    |    43
|   37|ISA_LB_KERNEL_ID_LSC_HDR_FF                                        |    44
|   38|ISA_LB_KERNEL_ID_FF_GDDPC_PEXT_FF                                  |    45
|   39|ISA_LB_KERNEL_ID_FF_PEXT_FF                                        |    46
|   40|ISA_LB_KERNEL_ID_SAM_FF                                            |    47
|   41|ISA_LB_KERNEL_ID_ISA_DM_FF                                         |    48
|   42|ISA_LB_KERNEL_ID_BNR_FF                                            |    49
|   43|ISA_LB_KERNEL_ID_FF_WBA_4PPC_FF                                    |    50
|   44|ISA_LB_KERNEL_ID_FF_LCA_FF                                         |    51
|   45|ISA_LB_KERNEL_ID_FF_R2I_CCM_FF                                     |    52
|   46|ISA_LB_KERNEL_ID_FF_R2I_CSC_FF                                     |    53
|   47|ISA_LB_KERNEL_ID_FF_R2I_USM_FF                                     |    54
|   48|ISA_LB_KERNEL_ID_FF_R2I_GTM_FF                                     |    55
|   49|ISA_LB_KERNEL_ID_FF_R2I_DS_A_FF                                    |    56
|   50|ISA_LB_KERNEL_ID_FF_R2I_DS_B_FF                                    |    57
|   51|ISA_LB_KERNEL_ID_FF_AWB_STATISTICS_FF                              |    58
|   52|ISA_LB_KERNEL_ID_FF_AE_STATISTICS_FF                               |    59
|   53|ISA_LB_KERNEL_ID_FF_CCM_3A_FF                                      |    60
|   54|ISA_LB_KERNEL_ID_FF_AF_STATISTICS_FF                               |    61
|   55|ISA_LB_KERNEL_ID_ISA_ORIG_RES_OUT_STRMPIF_FF_ISA_ORIG              |    62
|   56|ISA_LB_KERNEL_ID_ISA_VIDEO_SCALED_A_RES_OUT_STRMPIF_FF_ISA_SCALED_A|    63
|   57|ISA_LB_KERNEL_ID_ISA_VIDEO_SCALED_B_RES_OUT_STRMPIF_FF_ISA_SCALED_B|    64
|   58|ISA_LB_KERNEL_ID_ISA_VIDEO_FULL_OUT_STRMPIF_FF_ISA_VIDEO_FULL_OUT  |    65
|   59|ISA_LB_KERNEL_ID_ISA_IR_DEPTH_OUT_PIF_IR_DEPTH                     |    66
|   60|ISA_LB_KERNEL_ID_ISA_ORIG_RES_OUT_ESPA_ISA_ORIG_OUT                |    67
|   61|ISA_LB_KERNEL_ID_ISA_VIDEO_SCALED_A_RES_OUT_ESPA_ISA_SCALED_A_OUT  |    68
|   62|ISA_LB_KERNEL_ID_ISA_VIDEO_SCALED_B_RES_OUT_ESPA_ISA_SCALED_B_OUT  |    69
|   63|ISA_LB_KERNEL_ID_ISA_VIDEO_FULL_OUT_ESPA_ISA_VIDEO_FULL_OUT        |    70
|   64|ISA_LB_KERNEL_ID_ISA_IR_DEPTH_OUT_ESPA_IR_DEPTH                    |    71
|   65|ISA_LB_KERNEL_ID_ISA_SIS_A_OUT_ESPA_SIS_A                          |    72
|   66|ISA_LB_KERNEL_ID_ISA_SIS_B_OUT_ESPA_SIS_B                          |    73
|   67|ISA_LB_KERNEL_ID_ESPA_B2B_OUT                                      |    74
|   68|ISA_LB_KERNEL_ID_ISA_SIS_A_OUT_STRMCROP_FF_SIS_A                   |    75
|   69|ISA_LB_KERNEL_ID_ISA_SIS_B_OUT_STRMCROP_FF_SIS_B                   |    76
|   70|ISA_LB_KERNEL_ID_SIS_FF_A                                          |    77
|   71|ISA_LB_KERNEL_ID_SIS_FF_B                                          |    78
|   72|ISA_LB_KERNEL_ID_ISA_SIS_A_OUT_STRMPIF_FF_SIS_A                    |    79
|   73|ISA_LB_KERNEL_ID_ISA_SIS_B_OUT_STRMPIF_FF_SIS_B                    |    80
|   74|ISA_LB_KERNEL_ID_PIXEL_FORMATTER_HIGH                              |    81
|   75|ISA_LB_KERNEL_ID_ISA_ORIG_RES_OUT_PADDER_ISA_ORIG_OUT              |    82
|   76|ISA_LB_KERNEL_ID_ISA_VIDEO_FULL_OUT_PADDER_ISA_FULL_OUT            |    83
|   77|ISA_LB_KERNEL_ID_ISA_VIDEO_SCALED_A_RES_OUT_PADDER_ISA_SCALED_A_OUT|    84
|   78|ISA_LB_KERNEL_ID_ISA_VIDEO_SCALED_B_RES_OUT_PADDER_ISA_SCALED_B_OUT|    85
|   79|ISA_LB_KERNEL_ID_FF_DOL_DOL_FF                                     |    86
|   80|ISA_LB_KERNEL_ID_FF_X2B_MD_FF                                      |    87
|   81|ISA_LB_KERNEL_ID_FF_INL_SHORT_FF                                   |    88
|   82|ISA_LB_KERNEL_ID_BLC_GLOBAL_SHORT_FF                               |    89
|   83|ISA_LB_KERNEL_ID_FF_PCLN_HDR_SHORT_FF                              |    90
|   84|ISA_LB_KERNEL_ID_FF_INL_MEDIUM_FF                                  |    91
|   85|ISA_LB_KERNEL_ID_BLC_GLOBAL_MEDIUM_FF                              |    92
|   86|ISA_LB_KERNEL_ID_FF_PCLN_HDR_MEDIUM_FF                             |    93
|   87|ISA_LB_KERNEL_ID_PIXEL_FORMATTER_SHORT                             |    94
|   88|ISA_LB_KERNEL_ID_PIXEL_FORMATTER_MEDIUM                            |    95
|   89|ISA_LB_KERNEL_ID_FF_X2B_SVE_FF                                     |    96
|   90|ISA_LB_KERNEL_ID_FF_X2B_RGBIR_FF                                   |    97
|   91|ISA_LB_KERNEL_ID_FF_PAF_FF                                         |    98
|   92|ISA_LB_KERNEL_ID_GET_HIGH                                          |   102
|   93|ISA_LB_KERNEL_ID_BLC_GRID                                          |   103
|   94|ISA_LB_KERNEL_ID_LSC_GRID                                          |   104
|   95|ISA_LB_KERNEL_ID_PUT_SIS_A                                         |   105
|   96|ISA_LB_KERNEL_ID_PUT_SIS_B                                         |   106
|   97|ISA_LB_KERNEL_ID_PUT_BAYER                                         |   107
|   98|ISA_LB_KERNEL_ID_PUT_YUV_B                                         |   108
|   99|ISA_LB_KERNEL_ID_PUT_VIDEO_FULL                                    |   109
|  100|ISA_LB_KERNEL_ID_PUT_IR_DEPTH                                      |   110
|  101|ISA_LB_KERNEL_ID_SPT_3A_STAT_AF                                    |   111
|  102|ISA_LB_KERNEL_ID_SPT_3A_STAT_AWB                                   |   112
|  103|ISA_LB_KERNEL_ID_SPT_PAF                                           |   113
|  104|ISA_LB_KERNEL_ID_PUT                                               |   114
|  105|ISA_LB_KERNEL_ID_GET_SHORT                                         |   116
|  106|ISA_LB_KERNEL_ID_GET_MEDIUM                                        |   117
|  107|ISA_LB_KERNEL_ID_GET_PAF                                           |   118


##  Terminal ID's

|Order|Terminal                                       |Terminal<BR>Id|Class
|----:|:----------------------------------------------|-------------:|:----------------------------
|    0|ISA_LB_TERMINAL_ID_CACHED_PARAMETER_IN         |             0|param_terminal
|    1|ISA_LB_TERMINAL_ID_PROGRAM_INIT                |             1|program_terminal
|    2|ISA_LB_TERMINAL_ID_PROGRAM_CONTROL_INIT        |             2|program_control_init_terminal
|    3|ISA_LB_TERMINAL_ID_GET_HIGH                    |             3|data_terminal
|    4|ISA_LB_TERMINAL_ID_BLC_GRID                    |             4|spatial_param_terminal
|    5|ISA_LB_TERMINAL_ID_LSC_GRID                    |             5|spatial_param_terminal
|    6|ISA_LB_TERMINAL_ID_GAMMASTAR_GRID              |             6|spatial_param_terminal
|    7|ISA_LB_TERMINAL_ID_PUT                         |             7|data_terminal
|    8|ISA_LB_TERMINAL_ID_PUT_BAYER                   |             8|data_terminal
|    9|ISA_LB_TERMINAL_ID_PUT_YUV_B                   |             9|data_terminal
|   10|ISA_LB_TERMINAL_ID_PUT_SIS_A                   |            10|data_terminal
|   11|ISA_LB_TERMINAL_ID_PUT_SIS_B                   |            11|data_terminal
|   12|ISA_LB_TERMINAL_ID_PUT_VIDEO_FULL              |            12|data_terminal
|   13|ISA_LB_TERMINAL_ID_PUT_IR_DEPTH                |            13|data_terminal
|   14|ISA_LB_TERMINAL_ID_SPT_3A_STAT_AF              |            14|spatial_param_terminal
|   15|ISA_LB_TERMINAL_ID_SPT_3A_STAT_AWB             |            15|spatial_param_terminal
|   16|ISA_LB_TERMINAL_ID_SPT_PAF                     |            16|spatial_param_terminal
|   17|ISA_LB_TERMINAL_ID_SPT_DVS_MV_OUT_L0           |            17|spatial_param_terminal
|   18|ISA_LB_TERMINAL_ID_SPT_DVS_MV_OUT_L1           |            18|spatial_param_terminal
|   19|ISA_LB_TERMINAL_ID_SPT_DVS_MV_OUT_L2           |            19|spatial_param_terminal
|   20|ISA_LB_TERMINAL_ID_CACHED_PARAMETER_OUT_AE_STAT|            20|param_terminal
|   21|ISA_LB_TERMINAL_ID_DVS_FE_IN_L0                |            21|program_terminal
|   22|ISA_LB_TERMINAL_ID_DVS_FE_IN_L1                |            22|program_terminal
|   23|ISA_LB_TERMINAL_ID_DVS_FE_IN_L2                |            23|program_terminal
|   24|ISA_LB_TERMINAL_ID_DVS_FE_OUT_L0               |            24|param_terminal
|   25|ISA_LB_TERMINAL_ID_DVS_FE_OUT_L1               |            25|param_terminal
|   26|ISA_LB_TERMINAL_ID_DVS_FE_OUT_L2               |            26|param_terminal
|   27|ISA_LB_TERMINAL_ID_GET_SHORT                   |            27|data_terminal
|   28|ISA_LB_TERMINAL_ID_GET_MEDIUM                  |            28|data_terminal
|   29|ISA_LB_TERMINAL_ID_GET_PAF                     |            29|data_terminal



## Parameter sections
### CACHED PARAMETER TERMINAL SECTIONS

Terminal ID = 0

|Type                                                |  Size|param id                                                  |kernel id|region id
|:---------------------------------------------------|-----:|:---------------------------------------------------------|--------:|--------:
|struct ia_css_pixel_formatter_parameter             |     4|PIXEL_FORMATTER_HIGH_PAR_ID                               |       81|        0
|struct ff_inl_param_in_terminal_section_0           |   520|ICA_ACC_FF_INL_FF_PAR0_ID                                 |       40|        0
|struct ia_css_gbl_pal_parameter0                    |     4|ICA_ACC_BLC_GLOBAL_FF_PAR0_ID                             |       41|        0
|struct ia_css_gbl_pal_parameter1                    |    32|ICA_ACC_BLC_GLOBAL_FF_PAR1_ID                             |       41|        1
|struct ia_css_gbl_pal_parameter0                    |     4|ICA_ACC_BLC_GRID_OB_FF_PAR0_ID                            |       42|        0
|struct ff_pcln_hdr_param_in_terminal_section_0      |  8564|ICA_ACC_FF_PCLN_HDR_FF_PAR0_ID                            |       43|        0
|struct ff_lsc_hdr_param_in_terminal_section_0       |   184|LSC_ACC_LSC_HDR_FF_PAR_ID                                 |       44|        0
|struct ff_gddpc_pext_param_in_terminal_section_0    |   880|GDDPC_ACC_FF_GDDPC_PEXT_FF_PAR0_ID                        |       45|        0
|struct ff_gddpc_pext_param_in_terminal_section_1    |    68|GDDPC_ACC_FF_GDDPC_PEXT_FF_PAR1_ID                        |       45|        1
|struct ff_gddpc_pext_param_in_terminal_section_2    |   132|GDDPC_ACC_FF_GDDPC_PEXT_FF_PAR2_ID                        |       45|        2
|struct ff_pext_param_in_terminal_section_0          |     4|GDDPC_ACC_FF_PEXT_FF_PAR0_ID                              |       46|        0
|struct ff_pext_param_in_terminal_section_1          |     8|GDDPC_ACC_FF_PEXT_FF_PAR1_ID                              |       46|        1
|struct ff_sam_param_in_terminal_section_0           |     4|GDDPC_ACC_SAM_FF_PAR0_ID                                  |       47|        0
|struct espa_param_in_terminal_section_0             |    56|B2B_ACC_ESPA_B2B_OUT_PAR0_ID                              |       74|        0
|struct ff_wba_4ppc_param_in_terminal_section_0      |    32|B2B_ACC_FF_WBA_4PPC_FF_PAR0_ID                            |       50|        0
|struct ff_lca_param_in_terminal_section_0           |    12|B2B_ACC_FF_LCA_FF_PAR0_ID                                 |       51|        0
|struct ff_lca_param_in_terminal_section_1           |   204|B2B_ACC_FF_LCA_FF_PAR1_ID                                 |       51|        1
|struct ff_lca_param_in_terminal_section_2           |  1296|B2B_ACC_FF_LCA_FF_PAR2_ID                                 |       51|        2
|struct ff_lca_param_in_terminal_section_3           |  1296|B2B_ACC_FF_LCA_FF_PAR3_ID                                 |       51|        3
|struct ff_lca_param_in_terminal_section_4           |  1296|B2B_ACC_FF_LCA_FF_PAR4_ID                                 |       51|        4
|struct ff_lca_param_in_terminal_section_5           |  1296|B2B_ACC_FF_LCA_FF_PAR5_ID                                 |       51|        5
|struct ff_b2r_bnr_param_in_terminal_section_0       |    40|B2R_ACC_BNR_FF_SEC0_ID                                    |       49|        0
|struct ff_b2r_bnr_param_in_terminal_section_1       |   132|B2R_ACC_BNR_FF_SEC1_ID                                    |       49|        1
|struct ia_css_isa_dm_parameter                      |    44|B2R_ACC_ISA_DM_FF_PAR_ID                                  |       48|        0
|struct ff_r2i_ccm_param_in_terminal_section_0       |    24|R2I_SIE_ACC_FF_R2I_CCM_FF_PAR_ID                          |       52|        0
|struct ff_r2i_gtm_param_in_terminal_section_0       |     4|R2I_SIE_ACC_FF_R2I_GTM_FF_PAR0_ID                         |       55|        0
|struct ff_r2i_gtm_param_in_terminal_section_1       |    32|R2I_SIE_ACC_FF_R2I_GTM_FF_PAR1_ID                         |       55|        1
|struct ff_r2i_gtm_param_in_terminal_section_2       |   772|R2I_SIE_ACC_FF_R2I_GTM_FF_PAR2_ID                         |       55|        2
|struct ff_r2i_gtm_param_in_terminal_section_3       |    12|R2I_SIE_ACC_FF_R2I_GTM_FF_PAR3_ID                         |       55|        3
|struct ff_r2i_gtm_param_in_terminal_section_4       |  1032|R2I_SIE_ACC_FF_R2I_GTM_FF_PAR4_ID                         |       55|        4
|struct ff_r2i_csc_param_in_terminal_section_0       |    56|R2I_SIE_ACC_FF_R2I_CSC_FF_PAR_ID                          |       53|        0
|struct ff_r2i_usm_param_in_terminal_section_0       |   300|R2I_SIE_ACC_FF_R2I_USM_FF_PAR_ID                          |       54|        0
|struct ff_sis_param_in_terminal_section_0           |     4|SIS_A_ACC_SIS_FF_A_PAR0_ID                                |       77|        0
|struct ff_sis_param_in_terminal_section_0           |     4|SIS_B_ACC_SIS_FF_B_PAR0_ID                                |       78|        0
|struct ff_r2i_ds_param_in_terminal_section_0        |     8|R2I_DS_A_ACC_FF_R2I_DS_A_FF_PAR0_ID                       |       56|        0
|struct ff_r2i_ds_param_in_terminal_section_1        |   520|R2I_DS_A_ACC_FF_R2I_DS_A_FF_PAR1_ID                       |       56|        1
|struct ff_r2i_ds_param_in_terminal_section_0        |     8|R2I_DS_B_ACC_FF_R2I_DS_B_FF_PAR0_ID                       |       57|        0
|struct ff_r2i_ds_param_in_terminal_section_1        |   520|R2I_DS_B_ACC_FF_R2I_DS_B_FF_PAR1_ID                       |       57|        1
|struct ff_af_statistics_param_in_terminal_section_0 |    56|AF_STAT_ACC_FF_AF_STATISTICS_FF_PAR0_ID                   |       61|        0
|struct ff_af_statistics_param_in_terminal_section_1 |    96|AF_STAT_ACC_FF_AF_STATISTICS_FF_PAR1_ID                   |       61|        1
|struct ff_ae_statistics_param_in_terminal_section_0 |    32|AE_STAT_ACC_FF_AE_STATISTICS_FF_PAR0_ID                   |       59|        0
|struct ff_ccm_3a_param_in_terminal_section_0        |    68|AE_STAT_ACC_FF_CCM_3A_FF_PAR_ID                           |       60|        0
|struct ff_awb_statistics_param_in_terminal_section_0|    48|AWB_STAT_ACC_FF_AWB_STATISTICS_FF_PAR_ID                  |       58|        0
|struct ff_paf_param_in_terminal_section_0           |    28|PAF_ACC_FF_PAF_FF_PAR0_ID                                 |       98|        0
|struct ff_paf_param_in_terminal_section_1           |     4|PAF_ACC_FF_PAF_FF_PAR1_ID                                 |       98|        1
|struct ff_paf_param_in_terminal_section_2           |   384|PAF_ACC_FF_PAF_FF_PAR2_ID                                 |       98|        2
|struct ff_dol_dol_param_in_terminal_section_0       |    52|DOL_ACC_FF_DOL_DOL_FF_PAR_ID                              |       86|        0
|struct ff_dol_dol_param_in_terminal_section_1       |   492|DOL_ACC_FF_DOL_DOL_FF_PAR1_ID                             |       86|        1
|struct ff_x2b_md_param_in_terminal_section_0        |    32|X2B_MD_ACC_FF_X2B_MD_FF_PAR0_ID                           |       87|        0
|struct ff_x2b_md_param_in_terminal_section_1        |     8|X2B_MD_ACC_FF_X2B_MD_FF_PAR1_ID                           |       87|        1
|struct ff_x2b_md_param_in_terminal_section_2        |    36|X2B_MD_ACC_FF_X2B_MD_FF_PAR2_ID                           |       87|        2
|struct ff_x2b_md_param_in_terminal_section_3        |     4|X2B_MD_ACC_FF_X2B_MD_FF_PAR3_ID                           |       87|        3
|struct ff_x2b_md_param_in_terminal_section_4        |   376|X2B_MD_ACC_FF_X2B_MD_FF_PAR4_ID                           |       87|        4
|struct ff_x2b_sve_param_in_terminal_section_0       |     4|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR0_ID                       |       96|        0
|struct ff_x2b_sve_param_in_terminal_section_1       |    72|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR1_ID                       |       96|        1
|struct ff_x2b_sve_param_in_terminal_section_2       |   212|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR2_ID                       |       96|        2
|struct ff_x2b_sve_param_in_terminal_section_3       |   504|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR3_ID                       |       96|        3
|struct ff_x2b_sve_param_in_terminal_section_4       |    72|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR4_ID                       |       96|        4
|struct ff_x2b_sve_param_in_terminal_section_5       |     8|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR5_ID                       |       96|        5
|struct ff_x2b_sve_param_in_terminal_section_6       |     4|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR6_ID                       |       96|        6
|struct ff_x2b_sve_param_in_terminal_section_7       |   388|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR7_ID                       |       96|        7
|struct ff_x2b_rgbir_param_in_terminal_section_0     |    28|SVE_RGBIR_ACC_FF_X2B_RGBIR_FF_PAR0_ID                     |       97|        0
|struct ff_x2b_rgbir_param_in_terminal_section_1     |   476|SVE_RGBIR_ACC_FF_X2B_RGBIR_FF_PAR1_ID                     |       97|        1
|struct ff_x2b_rgbir_param_in_terminal_section_2     |   712|SVE_RGBIR_ACC_FF_X2B_RGBIR_FF_PAR2_ID                     |       97|        2
|struct ff_x2b_rgbir_param_in_terminal_section_3     |    20|SVE_RGBIR_ACC_FF_X2B_RGBIR_FF_PAR3_ID                     |       97|        3
|struct ff_inl_param_in_terminal_section_0           |   520|ICA_SHORT_ACC_FF_INL_SHORT_FF_PAR0_ID                     |       88|        0
|struct ia_css_gbl_pal_parameter0                    |     4|ICA_SHORT_ACC_BLC_GLOBAL_SHORT_FF_PAR0_ID                 |       89|        0
|struct ia_css_gbl_pal_parameter1                    |    32|ICA_SHORT_ACC_BLC_GLOBAL_SHORT_FF_PAR1_ID                 |       89|        1
|struct ff_pcln_hdr_param_in_terminal_section_0      |  8564|ICA_SHORT_ACC_FF_PCLN_HDR_SHORT_FF_PAR0_ID                |       90|        0
|struct ff_inl_param_in_terminal_section_0           |   520|ICA_MEDIUM_ACC_FF_INL_MEDIUM_FF_PAR0_ID                   |       91|        0
|struct ia_css_gbl_pal_parameter0                    |     4|ICA_MEDIUM_ACC_BLC_GLOBAL_MEDIUM_FF_PAR0_ID               |       92|        0
|struct ia_css_gbl_pal_parameter1                    |    32|ICA_MEDIUM_ACC_BLC_GLOBAL_MEDIUM_FF_PAR1_ID               |       92|        1
|struct ff_pcln_hdr_param_in_terminal_section_0      |  8564|ICA_MEDIUM_ACC_FF_PCLN_HDR_MEDIUM_FF_PAR0_ID              |       93|        0
|struct ia_css_pixel_formatter_parameter             |     4|PIXEL_FORMATTER_SHORT_PAR_ID                              |       94|        0
|struct ia_css_pixel_formatter_parameter             |     4|PIXEL_FORMATTER_MEDIUM_PAR_ID                             |       95|        0
|struct espa_param_in_terminal_section_0             |    56|RYNR_ACC_ESPA_V2S_PSA_1_FF_PAR0_ID                        |       30|        0
|struct ia_css_bnlm_parameter                        |   852|RYNR_ACC_BNLM_FF_PAR_ID                                   |        3|        0
|struct ia_css_dm_parameter                          |    48|DM_ACC_DM_FF_PAR_ID                                       |        4|        0
|struct ia_css_vcsc_parameter0                       |     4|VCSC_ACC_VCSC_FF_PAR0_ID                                  |       17|        0
|struct ia_css_vcsc_parameter1                       |    32|VCSC_ACC_VCSC_FF_PAR1_ID                                  |       17|        1
|struct ia_css_gltm_parameter0                       |     4|GLTM_ACC_GLTM_FF_PAR0_ID                                  |       18|        0
|struct ia_css_gltm_parameter1                       |    56|GLTM_ACC_GLTM_FF_PAR1_ID                                  |       18|        1
|struct ia_css_gltm_parameter2                       |   768|GLTM_ACC_GLTM_FF_PAR2_ID                                  |       18|        2
|struct xnr5_lfe_param_in_terminal_section_0         |    28|XNR_ACC_XNR5_LFE_FF_PAR0_ID                               |       26|        0
|struct xnr5_lfe_param_in_terminal_section_1         |    28|XNR_ACC_XNR5_LFE_FF_PAR1_ID                               |       26|        1
|struct xnr5_vlf_param_in_terminal_section_0         |     4|XNR_ACC_XNR5_VLF_FF_PAR0_ID                               |       27|        0
|struct xnr5_vlf_param_in_terminal_section_1         |    28|XNR_ACC_XNR5_VLF_FF_PAR1_ID                               |       27|        1
|struct xnr5_vlf_param_in_terminal_section_2         |   328|XNR_ACC_XNR5_VLF_FF_PAR2_ID                               |       27|        2
|struct xnr5_se_vlf_param_in_terminal_section_0      |   384|XNR_ACC_XNR5_SE_VLF_FF_PAR0_ID                            |       28|        0
|struct xnr5_lf_param_in_terminal_section_0          |     4|XNR_ACC_XNR5_LF_FF_PAR0_ID                                |       24|        0
|struct xnr5_lf_param_in_terminal_section_1          |    28|XNR_ACC_XNR5_LF_FF_PAR1_ID                                |       24|        1
|struct xnr5_lf_param_in_terminal_section_2          |   384|XNR_ACC_XNR5_LF_FF_PAR2_ID                                |       24|        2
|struct xnr5_se_lf_param_in_terminal_section_0       |   384|XNR_ACC_XNR5_SE_LF_FF_PAR0_ID                             |       25|        0
|struct xnr5_mf_param_in_terminal_section_0          |     4|XNR_ACC_XNR5_MF_FF_PAR0_ID                                |       22|        0
|struct xnr5_mf_param_in_terminal_section_1          |    28|XNR_ACC_XNR5_MF_FF_PAR1_ID                                |       22|        1
|struct xnr5_mf_param_in_terminal_section_2          |   412|XNR_ACC_XNR5_MF_FF_PAR2_ID                                |       22|        2
|struct xnr5_se_mf_param_in_terminal_section_0       |   384|XNR_ACC_XNR5_SE_MF_FF_PAR0_ID                             |       23|        0
|struct xnr5_hf_param_in_terminal_section_0          |    24|XNR_ACC_XNR5_HF_FF_PAR0_ID                                |       20|        0
|struct xnr5_hf_param_in_terminal_section_1          |   424|XNR_ACC_XNR5_HF_FF_PAR1_ID                                |       20|        1
|struct xnr5_se_param_in_terminal_section_0          |   384|XNR_ACC_XNR5_SE_FF_PAR0_ID                                |       21|        0
|struct xnr5_vhf_param_in_terminal_section_0         |    12|XNR_ACC_XNR5_VHF_FF_PAR0_ID                               |       19|        0
|struct xnr5_vhf_param_in_terminal_section_1         |    60|XNR_ACC_XNR5_VHF_FF_PAR1_ID                               |       19|        1
|struct ia_css_vcr2_parameter                        |    16|ACM_ACC_VCR2_FF_PAR_ID                                    |        7|        0
|struct ia_css_ccm_parameter0                        |     4|ACM_ACC_CCM_FF_PAR0_ID                                    |        5|        0
|struct ia_css_ccm_parameter1                        |    24|ACM_ACC_CCM_FF_PAR1_ID                                    |        5|        1
|struct ia_css_glim_parameter0                       |     4|ACM_ACC_GLIM_FF_PAR0_ID                                   |       31|        0
|struct ia_css_glim_parameter1                       |    36|ACM_ACC_GLIM_FF_PAR1_ID                                   |       31|        1
|struct ia_css_glim_parameter2                       |   768|ACM_ACC_GLIM_FF_PAR2_ID                                   |       31|        2
|struct ia_css_acm_parameter0                        |     4|ACM_ACC_ACM_FF_PAR0_ID                                    |        6|        0
|struct ia_css_acm_parameter1                        |   856|ACM_ACC_ACM_FF_PAR1_ID                                    |        6|        1
|struct ia_css_gammastar_parameter1                  |   200|GAMMASTAR_ACC_GAMMASTAR_FF_PAR1_ID                        |        8|        0
|struct ff_Gamma_TM_param_in_terminal_section_0      |  3076|GTC_ACC_FF_GAMMA_TM_FF_PAR0_ID                            |       10|        0
|struct ff_Gamma_TM_param_in_terminal_section_1      |  4100|GTC_ACC_FF_GAMMA_TM_FF_PAR1_ID                            |       10|        1
|struct ff_Gamma_TM_param_in_terminal_section_2      |    52|GTC_ACC_FF_GAMMA_TM_FF_PAR2_ID                            |       10|        2
|struct ia_css_csc_cds_parameter0                    |     4|GTC_ACC_CSC_CDS_FF_PAR0_ID                                |        9|        0
|struct ia_css_csc_cds_parameter1                    |    24|GTC_ACC_CSC_CDS_FF_PAR1_ID                                |        9|        1
|struct ia_css_iefd_parameter0                       |     4|YUV1_ACC_IEFD_FF_PAR0_ID                                  |       12|        0
|struct ia_css_iefd_parameter1                       |   112|YUV1_ACC_IEFD_FF_PAR1_ID                                  |       12|        1
|struct ia_css_iefd_parameter2                       |    52|YUV1_ACC_IEFD_FF_PAR2_ID                                  |       12|        2
|struct ia_css_iefd_parameter3                       |    52|YUV1_ACC_IEFD_FF_PAR3_ID                                  |       12|        3
|struct espa_param_in_terminal_section_0             |    56|YUV1_ACC_ESPA_FF_PAR0_ID                                  |       29|        0
|struct ia_css_y_bin_private_config                  |     4|DVS_ACC_Y_BIN_FF_PARAM_ID                                 |       15|        0
|struct espa_param_in_terminal_section_0             |    56|ISA_SIS_A_OUT_ESPA_SIS_A_PAR0_ID                          |       72|        0
|struct espa_param_in_terminal_section_0             |    56|ISA_SIS_B_OUT_ESPA_SIS_B_PAR0_ID                          |       73|        0
|struct espa_param_in_terminal_section_0             |    56|ISA_IR_DEPTH_OUT_ESPA_IR_DEPTH_PAR0_ID                    |       71|        0
|struct espa_param_in_terminal_section_0             |    56|ISA_ORIG_RES_OUT_ESPA_ISA_ORIG_OUT_PAR0_ID                |       67|        0
|struct ff_padder_param_in_terminal_section_0        |     4|ISA_ORIG_RES_OUT_PADDER_ISA_ORIG_OUT_PAR0_ID              |       82|        0
|struct espa_param_in_terminal_section_0             |    56|ISA_VIDEO_SCALED_A_RES_OUT_ESPA_ISA_SCALED_A_OUT_PAR0_ID  |       68|        0
|struct ff_padder_param_in_terminal_section_0        |     4|ISA_VIDEO_SCALED_A_RES_OUT_PADDER_ISA_SCALED_A_OUT_PAR0_ID|       84|        0
|struct espa_param_in_terminal_section_0             |    56|ISA_VIDEO_SCALED_B_RES_OUT_ESPA_ISA_SCALED_B_OUT_PAR0_ID  |       69|        0
|struct ff_padder_param_in_terminal_section_0        |     4|ISA_VIDEO_SCALED_B_RES_OUT_PADDER_ISA_SCALED_B_OUT_PAR0_ID|       85|        0
|struct espa_param_in_terminal_section_0             |    56|ISA_VIDEO_FULL_OUT_ESPA_ISA_VIDEO_FULL_OUT_PAR0_ID        |       70|        0
|struct ff_padder_param_in_terminal_section_0        |     4|ISA_VIDEO_FULL_OUT_PADDER_ISA_FULL_OUT_PAR0_ID            |       83|        0



### CACHED PARAMETER OUT TERMINAL SECTIONS

Terminal ID = 20

|Type                                              |  Size|param id                                  |kernel id|region id
|:-------------------------------------------------|-----:|:-----------------------------------------|--------:|--------:
|struct ia_css_ff_ae_statistics_hist_private_config|  8192|AE_STAT_ACC_FF_AE_STATISTICS_FF_PAR_OUT_ID|       59|        0

Terminal ID = 24

|Type                           |  Size|param id              |kernel id|region id
|:------------------------------|-----:|:---------------------|--------:|--------:
|struct ia_css_dvs_private_fe_l0|  6160|DVS_FE_L0_CACHEDOUT_ID|       33|        0

Terminal ID = 25

|Type                           |  Size|param id              |kernel id|region id
|:------------------------------|-----:|:---------------------|--------:|--------:
|struct ia_css_dvs_private_fe_l1|  4800|DVS_FE_L1_CACHEDOUT_ID|       34|        0

Terminal ID = 26

|Type                           |  Size|param id              |kernel id|region id
|:------------------------------|-----:|:---------------------|--------:|--------:
|struct ia_css_dvs_private_fe_l2|  3400|DVS_FE_L2_CACHEDOUT_ID|       35|        0



### PROGRAM INIT TERMINAL SECTIONS

Terminal ID = 1

|Type                                               |  Size|param id                                                       |kernel id|region id
|:--------------------------------------------------|-----:|:--------------------------------------------------------------|--------:|--------:
|struct ia_css_pixel_formatter_proginit             |     8|PIXEL_FORMATTER_HIGH_PROGINIT_ID                               |       81|        0
|struct ia_css_gbl_pal_proginit                     |     8|ICA_ACC_BLC_GRID_OB_FF_PROGINIT_ID                             |       42|        0
|struct ff_lsc_hdr_program_terminal_section_0       |     8|LSC_ACC_LSC_HDR_FF_PROGINIT_ID                                 |       44|        0
|struct ff_gddpc_pext_program_terminal_section_0    |   260|GDDPC_ACC_FF_GDDPC_PEXT_FF_PROGINIT0_ID                        |       45|        0
|struct ff_gddpc_pext_program_terminal_section_1    |     8|GDDPC_ACC_FF_GDDPC_PEXT_FF_PROGINIT1_ID                        |       45|        1
|struct ff_pext_program_terminal_section_0          |     4|GDDPC_ACC_FF_PEXT_FF_PROGINIT0_ID                              |       46|        0
|struct ff_lca_program_terminal_section_0           |     4|B2B_ACC_FF_LCA_FF_PROGINIT_PAR_ID                              |       51|        0
|struct ff_b2r_bnr_program_terminal_section_0       |     8|B2R_ACC_BNR_FF_PROGINIT_ID                                     |       49|        0
|struct ff_r2i_ds_program_terminal_section_0        |    16|R2I_DS_A_ACC_FF_R2I_DS_A_FF_PROGINIT0_ID                       |       56|        0
|struct ff_r2i_ds_program_terminal_section_0        |    16|R2I_DS_B_ACC_FF_R2I_DS_B_FF_PROGINIT0_ID                       |       57|        0
|struct ff_af_statistics_program_terminal_section_0 |    12|AF_STAT_ACC_FF_AF_STATISTICS_FF_PROGINIT_PAR_ID                |       61|        0
|struct ff_ae_statistics_program_terminal_section_0 |    12|AE_STAT_ACC_FF_AE_STATISTICS_FF_PROGINIT_PAR0_ID               |       59|        0
|struct ff_ae_statistics_program_terminal_section_1 |   384|AE_STAT_ACC_FF_AE_STATISTICS_FF_PROGINIT_PAR1_ID               |       59|        1
|struct ff_awb_statistics_program_terminal_section_0|    12|AWB_STAT_ACC_FF_AWB_STATISTICS_FF_PROGINIT_PAR_ID              |       58|        0
|struct ff_x2b_md_program_terminal_section_0        |     8|X2B_MD_ACC_FF_X2B_MD_FF_PROGINIT_PAR0_ID                       |       87|        0
|struct ff_x2b_md_program_terminal_section_1        |   512|X2B_MD_ACC_FF_X2B_MD_FF_PROGINIT_PAR1_ID                       |       87|        1
|struct ff_x2b_sve_program_terminal_section_0       |    32|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PROGINIT0_ID                       |       96|        0
|struct ff_x2b_sve_program_terminal_section_1       |    16|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PROGINIT1_ID                       |       96|        1
|struct ff_x2b_sve_program_terminal_section_2       |     8|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PROGINIT2_ID                       |       96|        2
|struct ff_x2b_rgbir_program_terminal_section_0     |     8|SVE_RGBIR_ACC_FF_X2B_RGBIR_FF_PROGINIT_PAR0_ID                 |       97|        0
|struct ff_x2b_rgbir_program_terminal_section_1     |     4|SVE_RGBIR_ACC_FF_X2B_RGBIR_FF_PROGINIT_PAR1_ID                 |       97|        1
|struct ia_css_pixel_formatter_proginit             |     8|PIXEL_FORMATTER_SHORT_PROGINIT_ID                              |       94|        0
|struct ia_css_pixel_formatter_proginit             |     8|PIXEL_FORMATTER_MEDIUM_PROGINIT_ID                             |       95|        0
|struct ia_css_bnlm_proginit                        |    12|RYNR_ACC_BNLM_FF_PROGINIT_ID                                   |        3|        0
|struct ia_css_dm_proginit                          |     4|DM_ACC_DM_FF_PROGINIT_ID                                       |        4|        0
|struct ia_css_vcsc_proginit                        |     4|VCSC_ACC_VCSC_FF_PROGINIT_ID                                   |       17|        0
|struct xnr5_lfe_program_terminal_section_0         |     4|XNR_ACC_XNR5_LFE_FF_PROGINIT0_ID                               |       26|        0
|struct xnr5_vlf_program_terminal_section_0         |     4|XNR_ACC_XNR5_VLF_FF_PROGINIT0_ID                               |       27|        0
|struct xnr5_vlf_program_terminal_section_1         |    16|XNR_ACC_XNR5_VLF_FF_PROGINIT1_ID                               |       27|        1
|struct xnr5_lf_program_terminal_section_0          |     4|XNR_ACC_XNR5_LF_FF_PROGINIT0_ID                                |       24|        0
|struct xnr5_lf_program_terminal_section_1          |    16|XNR_ACC_XNR5_LF_FF_PROGINIT1_ID                                |       24|        1
|struct xnr5_mf_program_terminal_section_0          |     4|XNR_ACC_XNR5_MF_FF_PROGINIT0_ID                                |       22|        0
|struct xnr5_mf_program_terminal_section_1          |    16|XNR_ACC_XNR5_MF_FF_PROGINIT1_ID                                |       22|        1
|struct xnr5_hf_program_terminal_section_0          |     4|XNR_ACC_XNR5_HF_FF_PROGINIT0_ID                                |       20|        0
|struct xnr5_hf_program_terminal_section_1          |    16|XNR_ACC_XNR5_HF_FF_PROGINIT1_ID                                |       20|        1
|struct xnr5_vhf_program_terminal_section_0         |     4|XNR_ACC_XNR5_VHF_FF_PROGINIT0_ID                               |       19|        0
|struct xnr5_vhf_program_terminal_section_1         |    16|XNR_ACC_XNR5_VHF_FF_PROGINIT1_ID                               |       19|        1
|struct ia_css_vcr2_proginit                        |     4|ACM_ACC_VCR2_FF_PROGINIT_ID                                    |        7|        0
|struct ia_css_gammastar_parameter0                 |     8|GAMMASTAR_ACC_GAMMASTAR_FF_PAR0_ID                             |        8|        0
|struct ia_css_yuv_splitter_private_config          |     4|YUV1_ACC_YUV_SPLITTER_FF_PARAM_ID                              |       11|        0
|struct ia_css_iefd_proginit0                       |    12|YUV1_ACC_IEFD_FF_PROGINIT0_ID                                  |       12|        0
|struct ia_css_dvs_private_config                   |    52|DVS_ACC_DVS_FF_PARAM_ID                                        |       16|        0
|struct StrmCrop_program_terminal_section_0         |    12|STRM_CROP_PSA_STRMCROP_FF_PSA_H_PROGINIT0_ID                   |       32|        0
|struct StrmCrop_program_terminal_section_1         |     4|STRM_CROP_PSA_STRMCROP_FF_PSA_H_PROGINIT1_ID                   |       32|        1
|struct StrmCrop_program_terminal_section_0         |    12|ISA_SIS_A_OUT_STRMCROP_FF_SIS_A_PROGINIT0_ID                   |       75|        0
|struct StrmCrop_program_terminal_section_1         |     4|ISA_SIS_A_OUT_STRMCROP_FF_SIS_A_PROGINIT1_ID                   |       75|        1
|struct strmPif_proginit0                           |    12|ISA_SIS_A_OUT_STRMPIF_FF_SIS_A_PROGINIT0_ID                    |       79|        0
|struct strmPif_proginit1                           |     4|ISA_SIS_A_OUT_STRMPIF_FF_SIS_A_PROGINIT1_ID                    |       79|        1
|struct StrmCrop_program_terminal_section_0         |    12|ISA_SIS_B_OUT_STRMCROP_FF_SIS_B_PROGINIT0_ID                   |       76|        0
|struct StrmCrop_program_terminal_section_1         |     4|ISA_SIS_B_OUT_STRMCROP_FF_SIS_B_PROGINIT1_ID                   |       76|        1
|struct strmPif_proginit0                           |    12|ISA_SIS_B_OUT_STRMPIF_FF_SIS_B_PROGINIT0_ID                    |       80|        0
|struct strmPif_proginit1                           |     4|ISA_SIS_B_OUT_STRMPIF_FF_SIS_B_PROGINIT1_ID                    |       80|        1
|struct pif_ir_depth_proginit0                      |    16|ISA_IR_DEPTH_OUT_PIF_IR_DEPTH_PROGINIT0_ID                     |       66|        0
|struct strmPif_proginit0                           |    12|ISA_ORIG_RES_OUT_STRMPIF_FF_ISA_ORIG_PROGINIT0_ID              |       62|        0
|struct strmPif_proginit1                           |     4|ISA_ORIG_RES_OUT_STRMPIF_FF_ISA_ORIG_PROGINIT1_ID              |       62|        1
|struct ff_padder_program_terminal_section_0        |     4|ISA_ORIG_RES_OUT_PADDER_ISA_ORIG_OUT_PROGINIT0_ID              |       82|        0
|struct strmPif_proginit0                           |    12|ISA_VIDEO_SCALED_A_RES_OUT_STRMPIF_FF_ISA_SCALED_A_PROGINIT0_ID|       63|        0
|struct strmPif_proginit1                           |     4|ISA_VIDEO_SCALED_A_RES_OUT_STRMPIF_FF_ISA_SCALED_A_PROGINIT1_ID|       63|        1
|struct ff_padder_program_terminal_section_0        |     4|ISA_VIDEO_SCALED_A_RES_OUT_PADDER_ISA_SCALED_A_OUT_PROGINIT0_ID|       84|        0
|struct strmPif_proginit0                           |    12|ISA_VIDEO_SCALED_B_RES_OUT_STRMPIF_FF_ISA_SCALED_B_PROGINIT0_ID|       64|        0
|struct strmPif_proginit1                           |     4|ISA_VIDEO_SCALED_B_RES_OUT_STRMPIF_FF_ISA_SCALED_B_PROGINIT1_ID|       64|        1
|struct ff_padder_program_terminal_section_0        |     4|ISA_VIDEO_SCALED_B_RES_OUT_PADDER_ISA_SCALED_B_OUT_PROGINIT0_ID|       85|        0
|struct strmPif_proginit0                           |    12|ISA_VIDEO_FULL_OUT_STRMPIF_FF_ISA_VIDEO_FULL_OUT_PROGINIT0_ID  |       65|        0
|struct strmPif_proginit1                           |     4|ISA_VIDEO_FULL_OUT_STRMPIF_FF_ISA_VIDEO_FULL_OUT_PROGINIT1_ID  |       65|        1
|struct ff_padder_program_terminal_section_0        |     4|ISA_VIDEO_FULL_OUT_PADDER_ISA_FULL_OUT_PROGINIT0_ID            |       83|        0

Terminal ID = 21

|Type                           |  Size|param id             |kernel id|region id
|:------------------------------|-----:|:--------------------|--------:|--------:
|struct ia_css_dvs_private_fe_l0|  6160|DVS_FE_L0_PROGINIT_ID|       33|        0

Terminal ID = 22

|Type                           |  Size|param id             |kernel id|region id
|:------------------------------|-----:|:--------------------|--------:|--------:
|struct ia_css_dvs_private_fe_l1|  4800|DVS_FE_L1_PROGINIT_ID|       34|        0

Terminal ID = 23

|Type                           |  Size|param id             |kernel id|region id
|:------------------------------|-----:|:--------------------|--------:|--------:
|struct ia_css_dvs_private_fe_l2|  3400|DVS_FE_L2_PROGINIT_ID|       35|        0



# Dynamic routing specification <a name="Dynamic-routing-specification"></a>

## Routing Bitmap Overview
| Order|Sub system<BR>(where the mux is located)|Sub system<BR>ID|                                     Mux id<BR>Description|Mux<BR>ID|Offset<BR>[bits]|Length<BR>ID|Description
|-----:|:---------------------------------------|---------------:|---------------------------------------------------------:|--------:|---------------:|-----------:|:----------------------------------------------------------------------------------------------------
|     0|IPU_DEVICE_GP_ISA_STATIC                |               1|         IPU_DEVICE_GP_ISA_STATIC_ISA_INPUT_CORR_DEMUX_SEL|        5|               0|           3|Input correction Demux:<BR>001 - to LSC,<BR>010 - to DPC,<BR>100 - to X2B
|     1|IPU_DEVICE_GP_ISA_STATIC                |               1|                      IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_SEL|        6|               3|           3|LSC Mux:<BR>001 - from Input correction,<BR>010 - from DPC,<BR>100 - from X2B
|     2|IPU_DEVICE_GP_ISA_STATIC                |               1|                    IPU_DEVICE_GP_ISA_STATIC_LSC_DEMUX_SEL|        7|               6|           3|LSC Demux:001 - to B2B,<BR>010 - to DPC,<BR>100 - to X2B
|     3|IPU_DEVICE_GP_ISA_STATIC                |               1|                      IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_SEL|       12|               9|           3|B2B Mux:<BR>001 - from LSC,<BR>010 - from DPC,<BR>100 - from X2B
|     4|IPU_DEVICE_GP_ISA_STATIC                |               1|           IPU_DEVICE_GP_ISA_STATIC_ISA_ORIG_OUT_DEMUX_SEL|        0|              12|           2|ISA orig out Demux:<BR>01 - to ISL.S2V,<BR>10 - to PSA
|     5|IPU_DEVICE_GP_ISA_STATIC                |               1|                      IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_SEL|        9|              14|           3|Select from LSC:<BR>001 - from LSC,<BR>010 - from Input correction,<BR>100 - from X2B
|     6|IPU_DEVICE_GP_ISA_STATIC                |               1|                    IPU_DEVICE_GP_ISA_STATIC_DPC_DEMUX_SEL|        8|              17|           3|Select to B2B:<BR>001 - to LSC,<BR>010 - to B2B,<BR>100 - to X2B
|     7|IPU_DEVICE_GP_ISA_STATIC                |               1|                      IPU_DEVICE_GP_ISA_STATIC_AWB_MUX_SEL|        2|              20|           2|Select to B2B:<BR>01 - from Input Correction,<BR>10 - from B2B
|     8|IPU_DEVICE_GP_ISA_STATIC                |               1|          IPU_DEVICE_GP_ISA_STATIC_AWBMUX_B2B_MUX_PORT_BLK|       22|              22|           2|Stat B2B AWB Mux port block:<BR>01 - UNBLOCK<BR>10 - BLOCK
|     9|IPU_DEVICE_GP_ISA_STATIC                |               1|       IPU_DEVICE_GP_ISA_STATIC_AWBMUX_INPUT_CORR_PORT_BLK|       19|              24|           2|Stat Input correction AWB Mux port block:<BR>01 - UNBLOCK<BR>10 - BLOCK
|    10|IPU_DEVICE_GP_ISA_STATIC                |               1|                       IPU_DEVICE_GP_ISA_STATIC_AF_MUX_SEL|        4|              26|           2|Select to B2B:<BR>001 - to LSC,<BR>010 - to DPC,<BR>100 - to X2B
|    11|IPU_DEVICE_GP_ISA_STATIC                |               1|           IPU_DEVICE_GP_ISA_STATIC_AFMUX_B2B_MUX_PORT_BLK|       24|              28|           2|Stat B2B AF Mux port block:<BR>01 - UNBLOCK<BR>10 - BLOCK
|    12|IPU_DEVICE_GP_ISA_STATIC                |               1|        IPU_DEVICE_GP_ISA_STATIC_AFMUX_INPUT_CORR_PORT_BLK|       21|              30|           2|Stat Input correction AF Mux port block:<BR>01 - UNBLOCK<BR>10 - BLOCK
|    13|IPU_DEVICE_GP_ISA_STATIC                |               1|                       IPU_DEVICE_GP_ISA_STATIC_AE_MUX_SEL|        3|              32|           2|Select to B2B:<BR>01 - from Input Correction,<BR>10 - from B2B
|    14|IPU_DEVICE_GP_ISA_STATIC                |               1|           IPU_DEVICE_GP_ISA_STATIC_AEMUX_B2B_MUX_PORT_BLK|       23|              34|           2|Stat B2B AE Mux port block:<BR>01 - UNBLOCK<BR>10 - BLOCK
|    15|IPU_DEVICE_GP_ISA_STATIC                |               1|        IPU_DEVICE_GP_ISA_STATIC_AEMUX_INPUT_CORR_PORT_BLK|       20|              36|           2|Stat Input correction AE Mux port block:<BR>01 - UNBLOCK<BR>10 - BLOCK
|    16|IPU_DEVICE_GP_ISA_STATIC                |               1|       IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_LSC_DEMUX_PORT_BLK|       37|              38|           2|X2B Mux LSC Demux port block
|    17|IPU_DEVICE_GP_ISA_STATIC                |               1|       IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_DPC_DEMUX_PORT_BLK|       38|              40|           2|X2B Mux DPC Demux port block
|    18|IPU_DEVICE_GP_ISA_STATIC                |               1|IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_INPUT_CORR_DEMUX_PORT_BLK|       39|              42|           2|X2B Mux Input Corr Demux port block
|    19|IPU_DEVICE_GP_ISA_STATIC                |               1|       IPU_DEVICE_GP_ISA_STATIC_ISA_SCALED_A_OUT_DEMUX_SEL|        1|              44|           2|01 - to ISL.S2V,<BR>10 - to PSA
|    20|IPU_DEVICE_GP_ISA_STATIC                |               1|                      IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_SEL|       10|              46|           3|001 - LSC,<BR>010 - X2B,<BR>100 - Input correction
|    21|IPU_DEVICE_GP_ISA_STATIC                |               1|                    IPU_DEVICE_GP_ISA_STATIC_X2B_DEMUX_SEL|       11|              49|           3|001 - to LSC,<BR>010 - to DPC,<BR>100 - to B2B
|    22|IPU_DEVICE_GP_ISA_STATIC                |               1|       IPU_DEVICE_GP_ISA_STATIC_SVE_RGBIR_BP_MUX_DEMUX_SEL|       13|              52|           2|01 - Through X2B SVE RGBIR,<BR>10 - Bypass
|    23|IPU_DEVICE_GP_ISA_STATIC                |               1|                 IPU_DEVICE_GP_ISA_STATIC_IR_DEPTH_MUX_SEL|       14|              54|           2|01 - X2B SVE RGBIR,<BR>10- X2B MD
|    24|IPU_DEVICE_GP_ISA_STATIC                |               1|         IPU_DEVICE_GP_ISA_STATIC_MAIN_INPUT_DOL_DEMUX_SEL|       16|              56|           2|01 - to DOL Mux,<BR>10 - to DOL
|    25|IPU_DEVICE_GP_ISA_STATIC                |               1|                      IPU_DEVICE_GP_ISA_STATIC_DOL_MUX_SEL|       17|              58|           2|01 - Main Input,<BR>10 - DOL
|    26|IPU_DEVICE_GP_ISA_STATIC                |               1|    IPU_DEVICE_GP_ISA_STATIC_MAIN_INPUT_DOL_DEMUX_PORT_BLK|       54|              60|           2|Main Input DOL Demux port block
|    27|IPU_DEVICE_GP_ISA_STATIC                |               1|                      IPU_DEVICE_GP_ISA_STATIC_PAF_SRC_SEL|       15|              62|           3|001 - External; <BR>010 - DPC extracted; <BR>100 - X2B extracted
|    28|IPU_DEVICE_GP_ISA_STATIC                |               1|              IPU_DEVICE_GP_ISA_STATIC_PAF_STREAM_SYNC_CFG|       25|              65|           4|PAF stream sync configuration
|    29|IPU_DEVICE_GP_ISA_STATIC                |               1|               IPU_DEVICE_GP_ISA_STATIC_PAF_GDDPC_PORT_BLK|       26|              69|           2|PAF Mux GDDPC port block
|    30|IPU_DEVICE_GP_ISA_STATIC                |               1|          IPU_DEVICE_GP_ISA_STATIC_PAF_ISA_STREAM_PORT_BLK|       27|              71|           2|PAF Mux Input ISA port block
|    31|IPU_DEVICE_GP_ISA_STATIC                |               1|                 IPU_DEVICE_GP_ISA_STATIC_PAF_X2B_PORT_BLK|       28|              73|           2|PAF Mux X2B port block
|    32|IPU_DEVICE_GP_ISA_STATIC                |               1|IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_INPUT_CORR_DEMUX_PORT_BLK|       31|              75|           2|LSC Mux Input Corr Demux port block
|    33|IPU_DEVICE_GP_ISA_STATIC                |               1|IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_INPUT_CORR_DEMUX_PORT_BLK|       32|              77|           2|DPC Mux Input Corr Demux port block
|    34|IPU_DEVICE_GP_ISA_STATIC                |               1|       IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_X2B_DEMUX_PORT_BLK|       36|              79|           2|LSC Mux X2B Demux port block
|    35|IPU_DEVICE_GP_ISA_STATIC                |               1|       IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_DPC_DEMUX_PORT_BLK|       35|              81|           2|DPC Mux LSC Demux port block
|    36|IPU_DEVICE_GP_ISA_STATIC                |               1|       IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_X2B_DEMUX_PORT_BLK|       34|              83|           2|DPC Mux X2B Demux port block
|    37|IPU_DEVICE_GP_ISA_STATIC                |               1|       IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_LSC_DEMUX_PORT_BLK|       40|              85|           2|B2B Mux LSC Demux port block
|    38|IPU_DEVICE_GP_ISA_STATIC                |               1|       IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_LSC_DEMUX_PORT_BLK|       33|              87|           2|DPC Mux LSC Demux port block
|    39|IPU_DEVICE_GP_ISA_STATIC                |               1|       IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_DPC_DEMUX_PORT_BLK|       42|              89|           2|B2B Mux DPC Demux port block
|    40|IPU_DEVICE_GP_ISA_STATIC                |               1|       IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_X2B_DEMUX_PORT_BLK|       41|              91|           2|B2B Mux X2B Demux port block
|    41|IPU_DEVICE_GP_PSA                       |               0|                           IPU_DEVICE_GP_PSA_3_VCSC_BP_MUX|        5|              93|           2|VSCS BP mux:<BR>01 – VCSC output is chosen, 10 – BNLM output is chosen
|    42|IPU_DEVICE_GP_PSA                       |               0|                       IPU_DEVICE_GP_PSA_2_STILLS_MODE_MUX|        1|              95|           2|Still mode mux:<BR>01 – to XNR, 10 – WB/DM
|    43|IPU_DEVICE_GP_PSA                       |               0|                      IPU_DEVICE_GP_PSA_3_VCSC_TO_GLTM_BLK|       10|              97|           2|VCSC pixel stream to GLTM block:<BR>01 – UNBLOCK,<BR>10 – BLOCK
|    44|IPU_DEVICE_GP_PSA                       |               0|                      IPU_DEVICE_GP_PSA_3_BNLM_TO_GLTM_BLK|       11|              99|           2|BNLM pixel stream to GLTM block:<BR>01 – UNBLOCK,<BR>10 – BLOCK
|    45|IPU_DEVICE_GP_PSA                       |               0|                       IPU_DEVICE_GP_LBFF_V2S_1_OUTPUT_MUX|        6|             101|           3|BNLM input mux:<BR>001 – V2S_1 output,<BR>010 – ISA downscaled stream,<BR>100 – ISA orig stream



ISA_LB still & video flows:
![ipu6_isa_lb_pg_routing_use_cases](images/ipu6_isa_lb_pg_routing_use_cases.png)


##  Routing use cases

The RBM is a set of feature/sensor/input/output configuration.
Each rule represents a certain feature/sensor/input/output selection (not a complete flow, the joint of the rules is the complete flow).

Select one of the following rules to setup the route to PSA:

Link to source
[isa_lb.manifest_private.hpp](../src/isa_lb.manifest_private.hpp)

```cpp
    /* Basic ISA video & still -> DDR */
	_rbm_manifest_cpp_class.add_rule({
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_ORIG_OUT_DEMUX_SEL)           , 0},
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_SCALED_A_OUT_DEMUX_SEL)       , 0},
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_LBFF_V2S_1_OUTPUT_MUX)       , 0},
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_PSA_3_VCSC_BP_MUX),      1 },
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_PSA_2_STILLS_MODE_MUX),  0 },
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_PSA_3_VCSC_TO_GLTM_BLK), 1 },
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_PSA_3_BNLM_TO_GLTM_BLK), 0 },
	});

	/* Basic still -> PSA still */
	_rbm_manifest_cpp_class.add_rule({
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_ORIG_OUT_DEMUX_SEL)           , 1},
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_SCALED_A_OUT_DEMUX_SEL)       , 0},
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_LBFF_V2S_1_OUTPUT_MUX)       , 2},
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_PSA_3_VCSC_BP_MUX),      0 },
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_PSA_2_STILLS_MODE_MUX),  1 },
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_PSA_3_VCSC_TO_GLTM_BLK), 0 },
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_PSA_3_BNLM_TO_GLTM_BLK), 1 },
	});

	/* Basic video -> PSA video */
	_rbm_manifest_cpp_class.add_rule({
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_ORIG_OUT_DEMUX_SEL)           , 0},
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_SCALED_A_OUT_DEMUX_SEL)       , 1},
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_LBFF_V2S_1_OUTPUT_MUX)       , 1},
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_PSA_3_VCSC_BP_MUX),      1 },
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_PSA_2_STILLS_MODE_MUX),  0 },
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_PSA_3_VCSC_TO_GLTM_BLK), 1 },
			{NVP(IPU_DEVICE_GP_PSA), NVP(IPU_DEVICE_GP_PSA_3_BNLM_TO_GLTM_BLK), 0 },
	});
	/* Non RGB-IR/SVE statistics */
	_rbm_manifest_cpp_class.add_rule({
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AWB_MUX_SEL)                      , 1},
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AWBMUX_B2B_MUX_PORT_BLK)          , 0},
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AWBMUX_INPUT_CORR_PORT_BLK)       , 1},
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AF_MUX_SEL)                       , 1},
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AFMUX_B2B_MUX_PORT_BLK)           , 0},
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AFMUX_INPUT_CORR_PORT_BLK)        , 1},
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AE_MUX_SEL)                       , 1},
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AEMUX_B2B_MUX_PORT_BLK)           , 0},
			{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AEMUX_INPUT_CORR_PORT_BLK)        , 1},
	});
	/* RGB-IR/SVE statistics */
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AWB_MUX_SEL)                      , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AWBMUX_B2B_MUX_PORT_BLK)          , 1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AWBMUX_INPUT_CORR_PORT_BLK)       , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AF_MUX_SEL)                       , 1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AFMUX_B2B_MUX_PORT_BLK)           , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AFMUX_INPUT_CORR_PORT_BLK)        , 1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AE_MUX_SEL)                       , 1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AEMUX_B2B_MUX_PORT_BLK)           , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AEMUX_INPUT_CORR_PORT_BLK)        , 1},
	});
Select one of the following rules to enable/disable DOL:
	/* DOL Disabled */
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_MAIN_INPUT_DOL_DEMUX_SEL),		0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DOL_MUX_SEL),			0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_MAIN_INPUT_DOL_DEMUX_PORT_BLK),	1},
	});

	/* DOL Enabled */
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_MAIN_INPUT_DOL_DEMUX_SEL),		1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DOL_MUX_SEL),			1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_MAIN_INPUT_DOL_DEMUX_PORT_BLK),	0},
	});

Select one of the following rules to setup the sensor type:
	/* BAYER Sensor. LSC->DPC->B2B */
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_INPUT_CORR_DEMUX_SEL),		0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_SEL),			0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_DEMUX_SEL),			1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_LSC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_SEL),			2},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_DEMUX_SEL),			2},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_SEL),			0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_DEMUX_SEL),			1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_SEL),			1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_SVE_RGBIR_BP_MUX_DEMUX_SEL),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_IR_DEPTH_MUX_SEL),			1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_DPC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_INPUT_CORR_DEMUX_PORT_BLK),1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_INPUT_CORR_DEMUX_PORT_BLK),0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_INPUT_CORR_DEMUX_PORT_BLK),1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_X2B_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_DPC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_X2B_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_LSC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_LSC_DEMUX_PORT_BLK),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_DPC_DEMUX_PORT_BLK),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_X2B_DEMUX_PORT_BLK),	1},
	});

	/* SVE/RGBIR/MD+SVE Sensor. DPC->MD->SVE/RGBIR->LSC->B2B */
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_INPUT_CORR_DEMUX_SEL),		1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_SEL),			2},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_DEMUX_SEL),			0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_LSC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_SEL),			1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_DEMUX_SEL),			0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_SEL),			1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_DEMUX_SEL),			2},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_SEL),			0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_SVE_RGBIR_BP_MUX_DEMUX_SEL),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_IR_DEPTH_MUX_SEL),			0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_DPC_DEMUX_PORT_BLK),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_INPUT_CORR_DEMUX_PORT_BLK),1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_INPUT_CORR_DEMUX_PORT_BLK),1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_INPUT_CORR_DEMUX_PORT_BLK),0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_X2B_DEMUX_PORT_BLK),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_DPC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_X2B_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_LSC_DEMUX_PORT_BLK),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_LSC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_DPC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_X2B_DEMUX_PORT_BLK),	1},
	});

	/* MD Sensor. LSC->MD->DPC->B2B */
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_INPUT_CORR_DEMUX_SEL),		0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_SEL),			0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_DEMUX_SEL),			2},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_LSC_DEMUX_PORT_BLK),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_SEL),			0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_DEMUX_SEL),			1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_SEL),			2},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_DEMUX_SEL),			1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_SEL),			1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_SVE_RGBIR_BP_MUX_DEMUX_SEL),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_IR_DEPTH_MUX_SEL),			1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_DPC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_X2B_MUX_INPUT_CORR_DEMUX_PORT_BLK),1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_INPUT_CORR_DEMUX_PORT_BLK),0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_INPUT_CORR_DEMUX_PORT_BLK),1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_X2B_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_DPC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_X2B_DEMUX_PORT_BLK),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_LSC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_LSC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_DPC_DEMUX_PORT_BLK),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_X2B_DEMUX_PORT_BLK),	1},
	});

Select one of the following rules to setup PAF mode:
	/* PAF_MD_INTERLEAVED */
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_SRC_SEL),			2},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_STREAM_SYNC_CFG),		1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_GDDPC_PORT_BLK),		1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_ISA_STREAM_PORT_BLK),		1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_X2B_PORT_BLK),			0},
	});

	/* PAF_T3_NON_INTERLEAVED */
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_SRC_SEL),			1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_STREAM_SYNC_CFG),		3},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_GDDPC_PORT_BLK),		0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_ISA_STREAM_PORT_BLK),		1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_X2B_PORT_BLK),			1},
	});

	/* PAF_T3_INTERLEAVED */
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_SRC_SEL),			1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_STREAM_SYNC_CFG),		1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_GDDPC_PORT_BLK),		0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_ISA_STREAM_PORT_BLK),		1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_X2B_PORT_BLK),			1},
	});

	/* PAF_T2_NON_INTERLEAVED */
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_SRC_SEL),			0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_STREAM_SYNC_CFG),		3},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_GDDPC_PORT_BLK),		1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_ISA_STREAM_PORT_BLK),		0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_X2B_PORT_BLK),			1},
	});

	/* PAF_T2_INTERLEAVED */
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_SRC_SEL),			0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_STREAM_SYNC_CFG),		1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_GDDPC_PORT_BLK),		1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_ISA_STREAM_PORT_BLK),		0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_X2B_PORT_BLK),			1},
	});

	/* PAF_DISABLED */
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_SRC_SEL),			0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_STREAM_SYNC_CFG),		0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_GDDPC_PORT_BLK),		1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_ISA_STREAM_PORT_BLK),		1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_PAF_X2B_PORT_BLK),			1},
	});


The following blockers can be blocked/unblocked according the pipe that you run:
Note: try to block unused path to avoid pipe back pressure when you run different pipes sequentially.
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_SIS_A_B2B_PORT_BLK),		0},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_SIS_A_B2B_PORT_BLK),		1},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_SIS_B_B2B_PORT_BLK),		0},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_SIS_B_B2B_PORT_BLK),		1},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_ORIG_B2B_PORT_BLK),		0},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_ORIG_B2B_PORT_BLK),		1},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_B2R_B2B_PORT_BLK),			0},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_B2R_B2B_PORT_BLK),			1},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_SCALED_A_OUT_R2I_PORT_BLK),	0},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_SCALED_A_OUT_R2I_PORT_BLK),	1},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_SCALED_B_OUT_R2I_PORT_BLK),	0},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_SCALED_B_OUT_R2I_PORT_BLK),	1},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_FULL_OUT_R2I_PORT_BLK),	0},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_FULL_OUT_R2I_PORT_BLK),	1},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_IR_DEPTH_OUT_X2B_PORT_BLK),	0},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_IR_DEPTH_OUT_X2B_PORT_BLK),	1},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_AEMUX_B2B_MUX_PORT_BLK),		0},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_AEMUX_B2B_MUX_PORT_BLK),		1},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_AFMUX_B2B_MUX_PORT_BLK),		0},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_AFMUX_B2B_MUX_PORT_BLK),		1},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_AWBMUX_B2B_MUX_PORT_BLK),		0},
	});

	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_AWBMUX_B2B_MUX_PORT_BLK),		1},
	});
```


# Compression

The PG supports compression of input and output frames. Compression is applied only on data that is read or written from/to DDR.

For the input terminal, compression is supported for the ISA for the following configurations:
Format: Bayer
Precision: 8 bits
Frame BPP: 8 bits
Planar BPE: 8 bits
Stride alignment: a multiple of 512 bytes.
Buffer height alignment: 1

Format: Bayer
Precision: 10 bits
Frame BPP: 10 bits
Planar BPE: 16 bits
Stride alignment: a multiple of 512 bytes.
Buffer height alignment: 1

Format: Bayer
Precision: 12 bits
Frame BPP: 12 bits
Planar BPE: 16 bits
Stride alignment: a multiple of 512 bytes.
Buffer height alignment: 1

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

Please note that (for the output terminal only) 10/12 bits pixles must be MSB-aligned, even though this is not implied by the frame format.
It is achieved by configuring the ESPA at the end of the LB pipe to shift the pixel bits.
If the pixels are not MSB-aligned, then DEC400 compresison will result in truncated pixel values.
Errors will be observed during decompression (before GDC), but not during compresison at the output of PSA.

In case compression is enabled in the terminal for a configuration that does not meet
the above constraints, the HW will not be configured to enable compression (system may hang).

In order to enable compression the following needs to be done:
-	The is_compressed field in the terminal descriptor of the terminal, should be set to 1
	in order to enable compression for this terminal (if supported) and to 0,
	in order to disable compression for this terminal.
-	The DEC400 compressor requires an additional buffer to store compression meta-data,
	that is referred to as Tile-Status (TS) buffer.

Such a buffer should be allocated for each image plane and should start in an address that is 4K-aligned
and be aligned to 4K size.
The ts_offsets field of the terminal should contain the offset between the TS buffer address and
the image base address (for each valid plane).
The TS buffer sizes and other parameters per plane can be obtained for firmware testing by calling
ia_css_psys_cmprs_mem_constraints inside nci_dec400_util.h (or this can be used as reference).

For the input terminal:
-	The image in DDR must be in a compressed form, if compression is enabled.
-	The TS buffers must contain valid information per plain (this TS information is generated by the ISYS,
	when compression is enabled there).

For the output terminal:
-	The image that will be written to DDR will be compressed, if compression is enabled.
-	The TS buffers will contain the Tile-Status information per plane.

During development phase, the VSI toolkit may be used in order to compress or decompress images and generate the TS data.
In addition to the toolkit command-line help, the firmware .haaf files contain a reference of the command that was used with the toolkit

## Tile Status Buffer Allocation

###   Tile Status Buffer Offsets

The first tile-status buffer should (not absolutely required, though) always be located just after the image buffer such that:
first_tile_status_offset = 4k_alignment(height * stride)
Each additional tile status buffer must follow the previous one at the next available page boundary.


###   Tile Status Buffer size

The hardware requires a minimum tile status memory buffer size, per plane, according to the following formula:

For the input terminal:
Format Bayer:
tile_size = 512 (bytes)
TILE_STATUS_BITS = 4

For the output terminal:
Format: YUV420:
Y-plane:
tile_size = 256 (bytes)
TILE_STATUS_BITS = 2
U/V-plane:
tile_size = 128 (bytes)
TILE_STATUS_BITS = 1

planar_tile_status_size = ciel_div((height * stride / tile_size) * TILE_STATUS_BITS), 8)
aligned_planar_tile_status_size = 4k_alignment(planar_tile_status_size)
Aligning the planar_tile_status_size is a simple way to guarantee the 4k alignment of the start of each following planar tile status buffer.
The aggregate tile status buffer size for all planes will then be the sum of the aligned_planar_tile_status_size for each plane.


#  KUP - kernel user properties definition

The Code that we are using in order to generate the KUP (for testing internally) can be found in:

[Gerrit link to bxt_sandbox/pg/ipu6_isa_lb/kupbingen/host.c](../kupbingen/host.c)


There are three types of structures used by this ISA_LB:

1. ia_css_kup_frag_seq_info_minimal - 8 Bytes (only one section).
   ```cpp
   uint32_t fragment_width;   /* In pixels */
   uint32_t fragment_height;  /* In pixels */
   ```

   -  This struct supplies the fragment resolution to all the ACC ACBs
      Each Kernel for first FF in ACC should have this struct
      (If the One or more kernels related to ACC is enabled in enabling kernel bitmap),<BR>
      **even for the bypass mode - KUP ia_css_kup_frag_seq_info_minimal
      for each kernel from this list should be supplied to the following kernels:**

      - ISA_LB_KERNEL_ID_FF_WBA_4PPC_FF
      - ISA_LB_KERNEL_ID_SIS_FF_A
      - ISA_LB_KERNEL_ID_SIS_FF_B
      - ISA_LB_KERNEL_ID_FF_PEXT_FF
      - ISA_LB_KERNEL_ID_FF_INL_FF
      - ISA_LB_KERNEL_ID_BNR_FF
      - ISA_LB_KERNEL_ID_FF_R2I_CCM_FF
      - ISA_LB_KERNEL_ID_FF_R2I_DS_A_FF
      - ISA_LB_KERNEL_ID_FF_R2I_DS_B_FF
      - ISA_LB_KERNEL_ID_BNLM_FF
      - ISA_LB_KERNEL_ID_FF_DOL_DOL_FF

2.  ia_css_kup_frag_seq_info – 48 Bytes (only one section).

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

   - This struct supply the info for the FF that has spatial parameters (LSC, AWB, AF, AE)
   - **KUP ia_css_kup_frag_seq_info for each kernel from this list should be supplied to the following kernels (When those kernels are in enabled – in enabling kernel bitmap):**
      - ISA_LB_KERNEL_ID_FF_AWB_STATISTICS_FF
      - ISA_LB_KERNEL_ID_FF_AF_STATISTICS_FF
      - ISA_LB_KERNEL_ID_FF_AE_STATISTICS_FF
      - KERNEL_ID_GAMMASTAR
      - KERNEL_ID_DVS_STATS_L0
      - KERNEL_ID_DVS_STATS_L1
      - KERNEL_ID_DVS_STATS_L2

- ia_css_kup_lsc_frag_seq_info - 52 Bytes (only one section).
   ```cpp
   uint32_t fragment_width;            /* In pixels */
   uint32_t fragment_height;           /* In pixels */
   int32_t fragment_start_x;           /* From pixel fragment to grid fragment. In pixels */
   int32_t fragment_start_y;           /* From pixel fragment to grid fragment. In pixels */
   uint32_t fragment_block_width;      /* In pixels */
   uint32_t fragment_block_height;     /* In pixels */
   uint32_t fragment_grid_width;       /* In number of block width */
   uint32_t fragment_grid_height;      /* In number of block height */
   uint32_t fragment_slice_width;      /* In number of block width */
   uint32_t fragment_slice_height;     /* In number of block height */
   uint32_t fragment_slice_count_x;    /* Number of slices x-axis */
   uint32_t fragment_slice_count_y;    /* Number of slices y-axis */
   uint32_t cfa_type;                  /* cfa type 0=1x1 1=2x2 2=4x4  */
   ```
  - This struct supply the info for the FF that has spatial parameters (LSC)
  - **KUP ia_css_kup_frag_seq_info for each kernel from this list should be supplied to the following kernels (When those kernels are in enabled â in enabling kernel bitmap):**
    - ISA_LB_KERNEL_ID_LSC_HDR_FF
   - Note: AE Used the full struct ia_css_kup_frag_seq_info, only fragment_width, fragment_height should have valid values, All other variables are don’t care.

3.  ia_css_dvs_y_bin_mode_t – 1 Byte (only one section)

    ```cpp
    uint8_t ia_css_dvs_y_bin_mode_t
    ```
     - Used exclusively for KERNEL_ID_DVS_DVS


## Routing use cases

#### Test ID: PSYSTB_ipu6_isa_lb_still_384x192
**description:** test stills bayer with resolution 384x192

**usecase:** stills

**sensor_type:** bayer

**ff_enabled:** gddpc_pext.global, gddpc_pext.dynamice, gddpc_pext.af, inl.lin, af_statistics.y_fr


|Inputs              |Active
|:-------------------|---:
|KERNEL_ID_GET_PAF   |<span style="color:red">No</span>
|KERNEL_ID_GET_MEDIUM|<span style="color:red">No</span>
|KERNEL_ID_GET_SHORT |<span style="color:red">No</span>
|KERNEL_ID_GET_HIGH  |<span style="color:green">Yes</span>

<br></br>

|Outputs                               |Active
|:-------------------------------------|---:
|KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT|<span style="color:red">No</span>
|KERNEL_ID_PUT                         |<span style="color:green">Yes</span>
|KERNEL_ID_SPT_PAF                     |<span style="color:red">No</span>
|KERNEL_ID_SPT_3A_STAT_AWB             |<span style="color:red">No</span>
|KERNEL_ID_SPT_3A_STAT_AF              |<span style="color:red">No</span>
|KERNEL_ID_PUT_IR_DEPTH                |<span style="color:red">No</span>
|KERNEL_ID_PUT_VIDEO_FULL              |<span style="color:red">No</span>
|KERNEL_ID_PUT_YUV_B                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_BAYER                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_SIS_B                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_SIS_A                   |<span style="color:red">No</span>

##### kernel_bitmask=0x04007800060408400CFB017FFE1FF8

<table id="keb">
  <tr>
	<th><div>KERNEL_ID_GET_PAF</div></th>
	<th><div>KERNEL_ID_GET_MEDIUM</div></th>
	<th><div>KERNEL_ID_GET_SHORT</div></th>
	<th><div>KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT</div></th>
	<th><div>KERNEL_ID_PUT</div></th>
	<th><div>KERNEL_ID_SPT_PAF</div></th>
	<th><div>KERNEL_ID_SPT_3A_STAT_AWB</div></th>
	<th><div>KERNEL_ID_SPT_3A_STAT_AF</div></th>
	<th><div>KERNEL_ID_PUT_IR_DEPTH</div></th>
	<th><div>KERNEL_ID_PUT_VIDEO_FULL</div></th>
	<th><div>KERNEL_ID_PUT_YUV_B</div></th>
	<th><div>KERNEL_ID_PUT_BAYER</div></th>
	<th><div>KERNEL_ID_PUT_SIS_B</div></th>
	<th><div>KERNEL_ID_PUT_SIS_A</div></th>
	<th><div>KERNEL_ID_LSC_GRID</div></th>
	<th><div>KERNEL_ID_BLC_GRID</div></th>
	<th><div>KERNEL_ID_GET_HIGH</div></th>
	<th><div>KERNEL_ID_PROGRAM_CONTROL_INIT</div></th>
	<th><div>KERNEL_ID_PROGRAM_INIT</div></th>
	<th><div>KERNEL_ID_CACHED_PARAMETER_IN</div></th>
	<th><div>KERNEL_ID_PAF</div></th>
	<th><div>KERNEL_ID_X2B_RGBIR</div></th>
	<th><div>KERNEL_ID_X2B_SVE</div></th>
	<th><div>KERNEL_ID_PIXEL_FORMATTER_MEDIUM</div></th>
	<th><div>KERNEL_ID_PIXEL_FORMATTER_SHORT</div></th>
	<th><div>KERNEL_ID_ICA_PCLN_HDR_MEDIUM</div></th>
	<th><div>KERNEL_ID_ICA_BLC_GLOBAL_MEDIUM</div></th>
	<th><div>KERNEL_ID_ICA_INL_MEDIUM</div></th>
	<th><div>KERNEL_ID_ICA_PCLN_HDR_SHORT</div></th>
	<th><div>KERNEL_ID_ICA_BLC_GLOBAL_SHORT</div></th>
	<th><div>KERNEL_ID_ICA_INL_SHORT</div></th>
	<th><div>KERNEL_ID_X2B_MD</div></th>
	<th><div>KERNEL_ID_DOL</div></th>
	<th><div>KERNEL_ID_PADDER_ISA_SCALED_B</div></th>
	<th><div>KERNEL_ID_PADDER_ISA_SCALED_A</div></th>
	<th><div>KERNEL_ID_PADDER_ISA_FULL</div></th>
	<th><div>KERNEL_ID_PADDER_ISA_ORIG</div></th>
	<th><div>KERNEL_ID_PIXEL_FORMATTER_HIGH</div></th>
	<th><div>KERNEL_ID_PIFCONV_SIS_B</div></th>
	<th><div>KERNEL_ID_PIFCONV_SIS_A</div></th>
	<th><div>KERNEL_ID_SIS_B</div></th>
	<th><div>KERNEL_ID_SIS_A</div></th>
	<th><div>KERNEL_ID_STRMCROP_SIS_B</div></th>
	<th><div>KERNEL_ID_STRMCROP_SIS_A</div></th>
	<th><div>KERNEL_ID_ESPA_B2B</div></th>
	<th><div>KERNEL_ID_ESPA_SIS_B</div></th>
	<th><div>KERNEL_ID_ESPA_SIS_A</div></th>
	<th><div>KERNEL_ID_ESPA_IR_DEPTH</div></th>
	<th><div>KERNEL_ID_ESPA_FULL_OUT</div></th>
	<th><div>KERNEL_ID_ESPA_SCALED_B</div></th>
	<th><div>KERNEL_ID_ESPA_SCALED_A</div></th>
	<th><div>KERNEL_ID_ESPA_ORIG_OUT</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_IR_DEPTH</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_FULL_OUT</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_SCALED_B</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_SCALED_A</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_ORIG</div></th>
	<th><div>KERNEL_ID_AF_STAT</div></th>
	<th><div>KERNEL_ID_AE_CCM_STAT</div></th>
	<th><div>KERNEL_ID_AE_STAT</div></th>
	<th><div>KERNEL_ID_AWB_STAT</div></th>
	<th><div>KERNEL_ID_R2I_DS_B</div></th>
	<th><div>KERNEL_ID_R2I_DS_A</div></th>
	<th><div>KERNEL_ID_R2I_SIE_GTM</div></th>
	<th><div>KERNEL_ID_R2I_SIE_USM</div></th>
	<th><div>KERNEL_ID_R2I_SIE_CSC</div></th>
	<th><div>KERNEL_ID_R2I_SIE_CCM</div></th>
	<th><div>KERNEL_ID_B2B_LCA</div></th>
	<th><div>KERNEL_ID_B2B_WBA</div></th>
	<th><div>KERNEL_ID_B2R_BNR</div></th>
	<th><div>KERNEL_ID_B2R_DEMOSAIC</div></th>
	<th><div>KERNEL_ID_GDDPC_PEXT_SAM</div></th>
	<th><div>KERNEL_ID_GDDPC_PEXT</div></th>
	<th><div>KERNEL_ID_GDDPC_PEXT_PEXT</div></th>
	<th><div>KERNEL_ID_LSC_HDR</div></th>
	<th><div>KERNEL_ID_PCLN_HDR</div></th>
	<th><div>KERNEL_ID_BLC_GRID_OB_FF</div></th>
	<th><div>KERNEL_ID_ICA_BLC_GLOBAL</div></th>
	<th><div>KERNEL_ID_ICA_INL</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_GAMMASTAR_GRID</div></th>
	<th><div>KERNEL_ID_DVS_STATS_L2</div></th>
	<th><div>KERNEL_ID_DVS_STATS_L1</div></th>
	<th><div>KERNEL_ID_DVS_STATS_L0</div></th>
	<th><div>KERNEL_ID_STREAM_CROP_PSA_H</div></th>
	<th><div>KERNEL_ID_ACM_GLIM</div></th>
	<th><div>KERNEL_ID_ESPA_V2S_PSA_1</div></th>
	<th><div>KERNEL_ID_ESPA</div></th>
	<th><div>KERNEL_ID_XNR_VLF_SE</div></th>
	<th><div>KERNEL_ID_XNR_VLF</div></th>
	<th><div>KERNEL_ID_XNR_LFE</div></th>
	<th><div>KERNEL_ID_XNR_LF_SE</div></th>
	<th><div>KERNEL_ID_XNR_LF</div></th>
	<th><div>KERNEL_ID_XNR_MF_SE</div></th>
	<th><div>KERNEL_ID_XNR_MF</div></th>
	<th><div>KERNEL_ID_XNR_HF_SE</div></th>
	<th><div>KERNEL_ID_XNR_HF</div></th>
	<th><div>KERNEL_ID_XNR_VHF</div></th>
	<th><div>KERNEL_ID_GLTM</div></th>
	<th><div>KERNEL_ID_VCSC</div></th>
	<th><div>KERNEL_ID_DVS_DVS</div></th>
	<th><div>KERNEL_ID_DVS_YBIN</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_YUV1_IEFD</div></th>
	<th><div>KERNEL_ID_YUV1_SPLITTER</div></th>
	<th><div>KERNEL_ID_GTC_GTM</div></th>
	<th><div>KERNEL_ID_GTC_CSC_CDS</div></th>
	<th><div>KERNEL_ID_GAMMASTAR</div></th>
	<th><div>KERNEL_ID_VCA_VCR2</div></th>
	<th><div>KERNEL_ID_ACM_ACM</div></th>
	<th><div>KERNEL_ID_ACM_CCM</div></th>
	<th><div>KERNEL_ID_DEMOSAIC_DEMOSAIC</div></th>
	<th><div>KERNEL_ID_RYNR_BNLM</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
  </tr>
  <tr>
	<td>0</td>			<!-- KERNEL_ID_GET_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_GET_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_GET_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT  -->
	<td>1</td>			<!-- KERNEL_ID_PUT  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_3A_STAT_AWB  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_3A_STAT_AF  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_IR_DEPTH  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_VIDEO_FULL  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_YUV_B  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_BAYER  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_SIS_A  -->
	<td>0</td>			<!-- KERNEL_ID_LSC_GRID  -->
	<td>0</td>			<!-- KERNEL_ID_BLC_GRID  -->
	<td>1</td>			<!-- KERNEL_ID_GET_HIGH  -->
	<td>1</td>			<!-- KERNEL_ID_PROGRAM_CONTROL_INIT  -->
	<td>1</td>			<!-- KERNEL_ID_PROGRAM_INIT  -->
	<td>1</td>			<!-- KERNEL_ID_CACHED_PARAMETER_IN  -->
	<td>0</td>			<!-- KERNEL_ID_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_X2B_RGBIR  -->
	<td>0</td>			<!-- KERNEL_ID_X2B_SVE  -->
	<td>0</td>			<!-- KERNEL_ID_PIXEL_FORMATTER_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_PIXEL_FORMATTER_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_PCLN_HDR_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_BLC_GLOBAL_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_INL_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_PCLN_HDR_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_BLC_GLOBAL_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_INL_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_X2B_MD  -->
	<td>0</td>			<!-- KERNEL_ID_DOL  -->
	<td>0</td>			<!-- KERNEL_ID_PADDER_ISA_SCALED_B  -->
	<td>0</td>			<!-- KERNEL_ID_PADDER_ISA_SCALED_A  -->
	<td>0</td>			<!-- KERNEL_ID_PADDER_ISA_FULL  -->
	<td>1</td>			<!-- KERNEL_ID_PADDER_ISA_ORIG  -->
	<td>1</td>			<!-- KERNEL_ID_PIXEL_FORMATTER_HIGH  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_SIS_A  -->
	<td>0</td>			<!-- KERNEL_ID_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_SIS_A  -->
	<td>0</td>			<!-- KERNEL_ID_STRMCROP_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_STRMCROP_SIS_A  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_B2B  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_SIS_A  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_IR_DEPTH  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_FULL_OUT  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_SCALED_B  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_SCALED_A  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_ORIG_OUT  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_ISA_IR_DEPTH  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_ISA_FULL_OUT  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_ISA_SCALED_B  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_ISA_SCALED_A  -->
	<td>1</td>			<!-- KERNEL_ID_PIFCONV_ISA_ORIG  -->
	<td>0</td>			<!-- KERNEL_ID_AF_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_AE_CCM_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_AE_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_AWB_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_DS_B  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_DS_A  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_SIE_GTM  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_SIE_USM  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_SIE_CSC  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_SIE_CCM  -->
	<td>1</td>			<!-- KERNEL_ID_B2B_LCA  -->
	<td>1</td>			<!-- KERNEL_ID_B2B_WBA  -->
	<td>0</td>			<!-- KERNEL_ID_B2R_BNR  -->
	<td>0</td>			<!-- KERNEL_ID_B2R_DEMOSAIC  -->
	<td>1</td>			<!-- KERNEL_ID_GDDPC_PEXT_SAM  -->
	<td>1</td>			<!-- KERNEL_ID_GDDPC_PEXT  -->
	<td>1</td>			<!-- KERNEL_ID_GDDPC_PEXT_PEXT  -->
	<td>1</td>			<!-- KERNEL_ID_LSC_HDR  -->
	<td>1</td>			<!-- KERNEL_ID_PCLN_HDR  -->
	<td>0</td>			<!-- KERNEL_ID_BLC_GRID_OB_FF  -->
	<td>1</td>			<!-- KERNEL_ID_ICA_BLC_GLOBAL  -->
	<td>1</td>			<!-- KERNEL_ID_ICA_INL  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_GAMMASTAR_GRID  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_STATS_L2  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_STATS_L1  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_STATS_L0  -->
	<td>1</td>			<!-- KERNEL_ID_STREAM_CROP_PSA_H  -->
	<td>0</td>			<!-- KERNEL_ID_ACM_GLIM  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_V2S_PSA_1  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_VLF_SE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_VLF  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_LFE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_LF_SE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_LF  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_MF_SE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_MF  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_HF_SE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_HF  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_VHF  -->
	<td>1</td>			<!-- KERNEL_ID_GLTM  -->
	<td>1</td>			<!-- KERNEL_ID_VCSC  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_DVS  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_YBIN  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>1</td>			<!-- KERNEL_ID_YUV1_IEFD  -->
	<td>1</td>			<!-- KERNEL_ID_YUV1_SPLITTER  -->
	<td>1</td>			<!-- KERNEL_ID_GTC_GTM  -->
	<td>1</td>			<!-- KERNEL_ID_GTC_CSC_CDS  -->
	<td>1</td>			<!-- KERNEL_ID_GAMMASTAR  -->
	<td>1</td>			<!-- KERNEL_ID_VCA_VCR2  -->
	<td>1</td>			<!-- KERNEL_ID_ACM_ACM  -->
	<td>1</td>			<!-- KERNEL_ID_ACM_CCM  -->
	<td>1</td>			<!-- KERNEL_ID_DEMOSAIC_DEMOSAIC  -->
	<td>1</td>			<!-- KERNEL_ID_RYNR_BNLM  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
  </tr>
</table>



##### routing_bitmap=0x9332D54D4265A91AA69A646489
<table id="rbm">
  <tr>
	<th><div>LBFF_V2S_1_OUTPUT_MUX</div></th>
	<th><div>PSA_3_BNLM_TO_GLTM_BLK</div></th>
	<th><div>PSA_3_VCSC_TO_GLTM_BLK</div></th>
	<th><div>PSA_2_STILLS_MODE_MUX</div></th>
	<th><div>PSA_3_VCSC_BP_MUX</div></th>
	<th><div>B2B_MUX_X2B_DEMUX_PORT_BLK</div></th>
	<th><div>B2B_MUX_DPC_DEMUX_PORT_BLK</div></th>
	<th><div>DPC_MUX_LSC_DEMUX_PORT_BLK</div></th>
	<th><div>B2B_MUX_LSC_DEMUX_PORT_BLK</div></th>
	<th><div>DPC_MUX_X2B_DEMUX_PORT_BLK</div></th>
	<th><div>LSC_MUX_DPC_DEMUX_PORT_BLK</div></th>
	<th><div>LSC_MUX_X2B_DEMUX_PORT_BLK</div></th>
	<th><div>DPC_MUX_INPUT_CORR_DEMUX_PORT_BLK</div></th>
	<th><div>LSC_MUX_INPUT_CORR_DEMUX_PORT_BLK</div></th>
	<th><div>PAF_X2B_PORT_BLK</div></th>
	<th><div>PAF_ISA_STREAM_PORT_BLK</div></th>
	<th><div>PAF_GDDPC_PORT_BLK</div></th>
	<th><div>PAF_STREAM_SYNC_CFG</div></th>
	<th><div>PAF_SRC_SEL</div></th>
	<th><div>MAIN_INPUT_DOL_DEMUX_PORT_BLK</div></th>
	<th><div>DOL_MUX_SEL</div></th>
	<th><div>MAIN_INPUT_DOL_DEMUX_SEL</div></th>
	<th><div>IR_DEPTH_MUX_SEL</div></th>
	<th><div>SVE_RGBIR_BP_MUX_DEMUX_SEL</div></th>
	<th><div>X2B_DEMUX_SEL</div></th>
	<th><div>X2B_MUX_SEL</div></th>
	<th><div>ISA_SCALED_A_OUT_DEMUX_SEL</div></th>
	<th><div>X2B_MUX_INPUT_CORR_DEMUX_PORT_BLK</div></th>
	<th><div>X2B_MUX_DPC_DEMUX_PORT_BLK</div></th>
	<th><div>X2B_MUX_LSC_DEMUX_PORT_BLK</div></th>
	<th><div>AEMUX_INPUT_CORR_PORT_BLK</div></th>
	<th><div>AEMUX_B2B_MUX_PORT_BLK</div></th>
	<th><div>AE_MUX_SEL</div></th>
	<th><div>AFMUX_INPUT_CORR_PORT_BLK</div></th>
	<th><div>AFMUX_B2B_MUX_PORT_BLK</div></th>
	<th><div>AF_MUX_SEL</div></th>
	<th><div>AWBMUX_INPUT_CORR_PORT_BLK</div></th>
	<th><div>AWBMUX_B2B_MUX_PORT_BLK</div></th>
	<th><div>AWB_MUX_SEL</div></th>
	<th><div>DPC_DEMUX_SEL</div></th>
	<th><div>DPC_MUX_SEL</div></th>
	<th><div>ISA_ORIG_OUT_DEMUX_SEL</div></th>
	<th><div>B2B_MUX_SEL</div></th>
	<th><div>LSC_DEMUX_SEL</div></th>
	<th><div>LSC_MUX_SEL</div></th>
	<th><div>ISA_INPUT_CORR_DEMUX_SEL</div></th>
  </tr>
  <tr>
	<td>100</td>			<!-- LBFF_V2S_1_OUTPUT_MUX  -->
	<td>10</td>			<!-- PSA_3_BNLM_TO_GLTM_BLK  -->
	<td>01</td>			<!-- PSA_3_VCSC_TO_GLTM_BLK  -->
	<td>10</td>			<!-- PSA_2_STILLS_MODE_MUX  -->
	<td>01</td>			<!-- PSA_3_VCSC_BP_MUX  -->
	<td>10</td>			<!-- B2B_MUX_X2B_DEMUX_PORT_BLK  -->
	<td>01</td>			<!-- B2B_MUX_DPC_DEMUX_PORT_BLK  -->
	<td>01</td>			<!-- DPC_MUX_LSC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- B2B_MUX_LSC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- DPC_MUX_X2B_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- LSC_MUX_DPC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- LSC_MUX_X2B_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- DPC_MUX_INPUT_CORR_DEMUX_PORT_BLK  -->
	<td>01</td>			<!-- LSC_MUX_INPUT_CORR_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- PAF_X2B_PORT_BLK  -->
	<td>10</td>			<!-- PAF_ISA_STREAM_PORT_BLK  -->
	<td>10</td>			<!-- PAF_GDDPC_PORT_BLK  -->
	<td>0001</td>			<!-- PAF_STREAM_SYNC_CFG  -->
	<td>001</td>			<!-- PAF_SRC_SEL  -->
	<td>10</td>			<!-- MAIN_INPUT_DOL_DEMUX_PORT_BLK  -->
	<td>01</td>			<!-- DOL_MUX_SEL  -->
	<td>01</td>			<!-- MAIN_INPUT_DOL_DEMUX_SEL  -->
	<td>10</td>			<!-- IR_DEPTH_MUX_SEL  -->
	<td>10</td>			<!-- SVE_RGBIR_BP_MUX_DEMUX_SEL  -->
	<td>100</td>			<!-- X2B_DEMUX_SEL  -->
	<td>100</td>			<!-- X2B_MUX_SEL  -->
	<td>01</td>			<!-- ISA_SCALED_A_OUT_DEMUX_SEL  -->
	<td>10</td>			<!-- X2B_MUX_INPUT_CORR_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- X2B_MUX_DPC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- X2B_MUX_LSC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- AEMUX_INPUT_CORR_PORT_BLK  -->
	<td>01</td>			<!-- AEMUX_B2B_MUX_PORT_BLK  -->
	<td>10</td>			<!-- AE_MUX_SEL  -->
	<td>10</td>			<!-- AFMUX_INPUT_CORR_PORT_BLK  -->
	<td>01</td>			<!-- AFMUX_B2B_MUX_PORT_BLK  -->
	<td>10</td>			<!-- AF_MUX_SEL  -->
	<td>10</td>			<!-- AWBMUX_INPUT_CORR_PORT_BLK  -->
	<td>01</td>			<!-- AWBMUX_B2B_MUX_PORT_BLK  -->
	<td>10</td>			<!-- AWB_MUX_SEL  -->
	<td>010</td>			<!-- DPC_DEMUX_SEL  -->
	<td>001</td>			<!-- DPC_MUX_SEL  -->
	<td>10</td>			<!-- ISA_ORIG_OUT_DEMUX_SEL  -->
	<td>010</td>			<!-- B2B_MUX_SEL  -->
	<td>010</td>			<!-- LSC_DEMUX_SEL  -->
	<td>001</td>			<!-- LSC_MUX_SEL  -->
	<td>001</td>			<!-- ISA_INPUT_CORR_DEMUX_SEL  -->
  </tr>
</table>

#### Test ID: PSYSTB_ipu6_isa_lb_still_1024x768_espa_O_P1_bypass_10bpp_GRBG_ate_dec_compress
**description:** Test compression of ISA input + PSA output.

**usecase:** stills

**compression:** (Format, Resolution/stride, bpp/bpe)
	Input:    BAYER,  1024x768/2048,     10/16.
	Output:   YUV420, 384x192/512,       8/8.


|Inputs              |Active
|:-------------------|---:
|KERNEL_ID_GET_PAF   |<span style="color:red">No</span>
|KERNEL_ID_GET_MEDIUM|<span style="color:red">No</span>
|KERNEL_ID_GET_SHORT |<span style="color:red">No</span>
|KERNEL_ID_GET_HIGH  |<span style="color:green">Yes</span>

<br></br>

|Outputs                               |Active
|:-------------------------------------|---:
|KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT|<span style="color:red">No</span>
|KERNEL_ID_PUT                         |<span style="color:green">Yes</span>
|KERNEL_ID_SPT_PAF                     |<span style="color:red">No</span>
|KERNEL_ID_SPT_3A_STAT_AWB             |<span style="color:red">No</span>
|KERNEL_ID_SPT_3A_STAT_AF              |<span style="color:red">No</span>
|KERNEL_ID_PUT_IR_DEPTH                |<span style="color:red">No</span>
|KERNEL_ID_PUT_VIDEO_FULL              |<span style="color:red">No</span>
|KERNEL_ID_PUT_YUV_B                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_BAYER                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_SIS_B                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_SIS_A                   |<span style="color:red">No</span>

##### kernel_bitmask=0x04017800060408400CFB117FFE1FF8

<table id="keb">
  <tr>
	<th><div>KERNEL_ID_GET_PAF</div></th>
	<th><div>KERNEL_ID_GET_MEDIUM</div></th>
	<th><div>KERNEL_ID_GET_SHORT</div></th>
	<th><div>KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT</div></th>
	<th><div>KERNEL_ID_PUT</div></th>
	<th><div>KERNEL_ID_SPT_PAF</div></th>
	<th><div>KERNEL_ID_SPT_3A_STAT_AWB</div></th>
	<th><div>KERNEL_ID_SPT_3A_STAT_AF</div></th>
	<th><div>KERNEL_ID_PUT_IR_DEPTH</div></th>
	<th><div>KERNEL_ID_PUT_VIDEO_FULL</div></th>
	<th><div>KERNEL_ID_PUT_YUV_B</div></th>
	<th><div>KERNEL_ID_PUT_BAYER</div></th>
	<th><div>KERNEL_ID_PUT_SIS_B</div></th>
	<th><div>KERNEL_ID_PUT_SIS_A</div></th>
	<th><div>KERNEL_ID_LSC_GRID</div></th>
	<th><div>KERNEL_ID_BLC_GRID</div></th>
	<th><div>KERNEL_ID_GET_HIGH</div></th>
	<th><div>KERNEL_ID_PROGRAM_CONTROL_INIT</div></th>
	<th><div>KERNEL_ID_PROGRAM_INIT</div></th>
	<th><div>KERNEL_ID_CACHED_PARAMETER_IN</div></th>
	<th><div>KERNEL_ID_PAF</div></th>
	<th><div>KERNEL_ID_X2B_RGBIR</div></th>
	<th><div>KERNEL_ID_X2B_SVE</div></th>
	<th><div>KERNEL_ID_PIXEL_FORMATTER_MEDIUM</div></th>
	<th><div>KERNEL_ID_PIXEL_FORMATTER_SHORT</div></th>
	<th><div>KERNEL_ID_ICA_PCLN_HDR_MEDIUM</div></th>
	<th><div>KERNEL_ID_ICA_BLC_GLOBAL_MEDIUM</div></th>
	<th><div>KERNEL_ID_ICA_INL_MEDIUM</div></th>
	<th><div>KERNEL_ID_ICA_PCLN_HDR_SHORT</div></th>
	<th><div>KERNEL_ID_ICA_BLC_GLOBAL_SHORT</div></th>
	<th><div>KERNEL_ID_ICA_INL_SHORT</div></th>
	<th><div>KERNEL_ID_X2B_MD</div></th>
	<th><div>KERNEL_ID_DOL</div></th>
	<th><div>KERNEL_ID_PADDER_ISA_SCALED_B</div></th>
	<th><div>KERNEL_ID_PADDER_ISA_SCALED_A</div></th>
	<th><div>KERNEL_ID_PADDER_ISA_FULL</div></th>
	<th><div>KERNEL_ID_PADDER_ISA_ORIG</div></th>
	<th><div>KERNEL_ID_PIXEL_FORMATTER_HIGH</div></th>
	<th><div>KERNEL_ID_PIFCONV_SIS_B</div></th>
	<th><div>KERNEL_ID_PIFCONV_SIS_A</div></th>
	<th><div>KERNEL_ID_SIS_B</div></th>
	<th><div>KERNEL_ID_SIS_A</div></th>
	<th><div>KERNEL_ID_STRMCROP_SIS_B</div></th>
	<th><div>KERNEL_ID_STRMCROP_SIS_A</div></th>
	<th><div>KERNEL_ID_ESPA_B2B</div></th>
	<th><div>KERNEL_ID_ESPA_SIS_B</div></th>
	<th><div>KERNEL_ID_ESPA_SIS_A</div></th>
	<th><div>KERNEL_ID_ESPA_IR_DEPTH</div></th>
	<th><div>KERNEL_ID_ESPA_FULL_OUT</div></th>
	<th><div>KERNEL_ID_ESPA_SCALED_B</div></th>
	<th><div>KERNEL_ID_ESPA_SCALED_A</div></th>
	<th><div>KERNEL_ID_ESPA_ORIG_OUT</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_IR_DEPTH</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_FULL_OUT</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_SCALED_B</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_SCALED_A</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_ORIG</div></th>
	<th><div>KERNEL_ID_AF_STAT</div></th>
	<th><div>KERNEL_ID_AE_CCM_STAT</div></th>
	<th><div>KERNEL_ID_AE_STAT</div></th>
	<th><div>KERNEL_ID_AWB_STAT</div></th>
	<th><div>KERNEL_ID_R2I_DS_B</div></th>
	<th><div>KERNEL_ID_R2I_DS_A</div></th>
	<th><div>KERNEL_ID_R2I_SIE_GTM</div></th>
	<th><div>KERNEL_ID_R2I_SIE_USM</div></th>
	<th><div>KERNEL_ID_R2I_SIE_CSC</div></th>
	<th><div>KERNEL_ID_R2I_SIE_CCM</div></th>
	<th><div>KERNEL_ID_B2B_LCA</div></th>
	<th><div>KERNEL_ID_B2B_WBA</div></th>
	<th><div>KERNEL_ID_B2R_BNR</div></th>
	<th><div>KERNEL_ID_B2R_DEMOSAIC</div></th>
	<th><div>KERNEL_ID_GDDPC_PEXT_SAM</div></th>
	<th><div>KERNEL_ID_GDDPC_PEXT</div></th>
	<th><div>KERNEL_ID_GDDPC_PEXT_PEXT</div></th>
	<th><div>KERNEL_ID_LSC_HDR</div></th>
	<th><div>KERNEL_ID_PCLN_HDR</div></th>
	<th><div>KERNEL_ID_BLC_GRID_OB_FF</div></th>
	<th><div>KERNEL_ID_ICA_BLC_GLOBAL</div></th>
	<th><div>KERNEL_ID_ICA_INL</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_GAMMASTAR_GRID</div></th>
	<th><div>KERNEL_ID_DVS_STATS_L2</div></th>
	<th><div>KERNEL_ID_DVS_STATS_L1</div></th>
	<th><div>KERNEL_ID_DVS_STATS_L0</div></th>
	<th><div>KERNEL_ID_STREAM_CROP_PSA_H</div></th>
	<th><div>KERNEL_ID_ACM_GLIM</div></th>
	<th><div>KERNEL_ID_ESPA_V2S_PSA_1</div></th>
	<th><div>KERNEL_ID_ESPA</div></th>
	<th><div>KERNEL_ID_XNR_VLF_SE</div></th>
	<th><div>KERNEL_ID_XNR_VLF</div></th>
	<th><div>KERNEL_ID_XNR_LFE</div></th>
	<th><div>KERNEL_ID_XNR_LF_SE</div></th>
	<th><div>KERNEL_ID_XNR_LF</div></th>
	<th><div>KERNEL_ID_XNR_MF_SE</div></th>
	<th><div>KERNEL_ID_XNR_MF</div></th>
	<th><div>KERNEL_ID_XNR_HF_SE</div></th>
	<th><div>KERNEL_ID_XNR_HF</div></th>
	<th><div>KERNEL_ID_XNR_VHF</div></th>
	<th><div>KERNEL_ID_GLTM</div></th>
	<th><div>KERNEL_ID_VCSC</div></th>
	<th><div>KERNEL_ID_DVS_DVS</div></th>
	<th><div>KERNEL_ID_DVS_YBIN</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_YUV1_IEFD</div></th>
	<th><div>KERNEL_ID_YUV1_SPLITTER</div></th>
	<th><div>KERNEL_ID_GTC_GTM</div></th>
	<th><div>KERNEL_ID_GTC_CSC_CDS</div></th>
	<th><div>KERNEL_ID_GAMMASTAR</div></th>
	<th><div>KERNEL_ID_VCA_VCR2</div></th>
	<th><div>KERNEL_ID_ACM_ACM</div></th>
	<th><div>KERNEL_ID_ACM_CCM</div></th>
	<th><div>KERNEL_ID_DEMOSAIC_DEMOSAIC</div></th>
	<th><div>KERNEL_ID_RYNR_BNLM</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
  </tr>
  <tr>
	<td>0</td>			<!-- KERNEL_ID_GET_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_GET_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_GET_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT  -->
	<td>1</td>			<!-- KERNEL_ID_PUT  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_3A_STAT_AWB  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_3A_STAT_AF  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_IR_DEPTH  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_VIDEO_FULL  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_YUV_B  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_BAYER  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_SIS_A  -->
	<td>1</td>			<!-- KERNEL_ID_LSC_GRID  -->
	<td>0</td>			<!-- KERNEL_ID_BLC_GRID  -->
	<td>1</td>			<!-- KERNEL_ID_GET_HIGH  -->
	<td>1</td>			<!-- KERNEL_ID_PROGRAM_CONTROL_INIT  -->
	<td>1</td>			<!-- KERNEL_ID_PROGRAM_INIT  -->
	<td>1</td>			<!-- KERNEL_ID_CACHED_PARAMETER_IN  -->
	<td>0</td>			<!-- KERNEL_ID_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_X2B_RGBIR  -->
	<td>0</td>			<!-- KERNEL_ID_X2B_SVE  -->
	<td>0</td>			<!-- KERNEL_ID_PIXEL_FORMATTER_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_PIXEL_FORMATTER_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_PCLN_HDR_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_BLC_GLOBAL_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_INL_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_PCLN_HDR_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_BLC_GLOBAL_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_INL_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_X2B_MD  -->
	<td>0</td>			<!-- KERNEL_ID_DOL  -->
	<td>0</td>			<!-- KERNEL_ID_PADDER_ISA_SCALED_B  -->
	<td>0</td>			<!-- KERNEL_ID_PADDER_ISA_SCALED_A  -->
	<td>0</td>			<!-- KERNEL_ID_PADDER_ISA_FULL  -->
	<td>1</td>			<!-- KERNEL_ID_PADDER_ISA_ORIG  -->
	<td>1</td>			<!-- KERNEL_ID_PIXEL_FORMATTER_HIGH  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_SIS_A  -->
	<td>0</td>			<!-- KERNEL_ID_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_SIS_A  -->
	<td>0</td>			<!-- KERNEL_ID_STRMCROP_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_STRMCROP_SIS_A  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_B2B  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_SIS_A  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_IR_DEPTH  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_FULL_OUT  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_SCALED_B  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_SCALED_A  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_ORIG_OUT  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_ISA_IR_DEPTH  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_ISA_FULL_OUT  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_ISA_SCALED_B  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_ISA_SCALED_A  -->
	<td>1</td>			<!-- KERNEL_ID_PIFCONV_ISA_ORIG  -->
	<td>0</td>			<!-- KERNEL_ID_AF_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_AE_CCM_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_AE_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_AWB_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_DS_B  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_DS_A  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_SIE_GTM  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_SIE_USM  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_SIE_CSC  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_SIE_CCM  -->
	<td>1</td>			<!-- KERNEL_ID_B2B_LCA  -->
	<td>1</td>			<!-- KERNEL_ID_B2B_WBA  -->
	<td>0</td>			<!-- KERNEL_ID_B2R_BNR  -->
	<td>0</td>			<!-- KERNEL_ID_B2R_DEMOSAIC  -->
	<td>1</td>			<!-- KERNEL_ID_GDDPC_PEXT_SAM  -->
	<td>1</td>			<!-- KERNEL_ID_GDDPC_PEXT  -->
	<td>1</td>			<!-- KERNEL_ID_GDDPC_PEXT_PEXT  -->
	<td>1</td>			<!-- KERNEL_ID_LSC_HDR  -->
	<td>1</td>			<!-- KERNEL_ID_PCLN_HDR  -->
	<td>0</td>			<!-- KERNEL_ID_BLC_GRID_OB_FF  -->
	<td>1</td>			<!-- KERNEL_ID_ICA_BLC_GLOBAL  -->
	<td>1</td>			<!-- KERNEL_ID_ICA_INL  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>1</td>			<!-- KERNEL_ID_GAMMASTAR_GRID  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_STATS_L2  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_STATS_L1  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_STATS_L0  -->
	<td>1</td>			<!-- KERNEL_ID_STREAM_CROP_PSA_H  -->
	<td>0</td>			<!-- KERNEL_ID_ACM_GLIM  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_V2S_PSA_1  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_VLF_SE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_VLF  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_LFE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_LF_SE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_LF  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_MF_SE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_MF  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_HF_SE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_HF  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_VHF  -->
	<td>1</td>			<!-- KERNEL_ID_GLTM  -->
	<td>1</td>			<!-- KERNEL_ID_VCSC  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_DVS  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_YBIN  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>1</td>			<!-- KERNEL_ID_YUV1_IEFD  -->
	<td>1</td>			<!-- KERNEL_ID_YUV1_SPLITTER  -->
	<td>1</td>			<!-- KERNEL_ID_GTC_GTM  -->
	<td>1</td>			<!-- KERNEL_ID_GTC_CSC_CDS  -->
	<td>1</td>			<!-- KERNEL_ID_GAMMASTAR  -->
	<td>1</td>			<!-- KERNEL_ID_VCA_VCR2  -->
	<td>1</td>			<!-- KERNEL_ID_ACM_ACM  -->
	<td>1</td>			<!-- KERNEL_ID_ACM_CCM  -->
	<td>1</td>			<!-- KERNEL_ID_DEMOSAIC_DEMOSAIC  -->
	<td>1</td>			<!-- KERNEL_ID_RYNR_BNLM  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
  </tr>
</table>



##### routing_bitmap=0x9332D54D4265A91AA69A646489
<table id="rbm">
  <tr>
	<th><div>LBFF_V2S_1_OUTPUT_MUX</div></th>
	<th><div>PSA_3_BNLM_TO_GLTM_BLK</div></th>
	<th><div>PSA_3_VCSC_TO_GLTM_BLK</div></th>
	<th><div>PSA_2_STILLS_MODE_MUX</div></th>
	<th><div>PSA_3_VCSC_BP_MUX</div></th>
	<th><div>B2B_MUX_X2B_DEMUX_PORT_BLK</div></th>
	<th><div>B2B_MUX_DPC_DEMUX_PORT_BLK</div></th>
	<th><div>DPC_MUX_LSC_DEMUX_PORT_BLK</div></th>
	<th><div>B2B_MUX_LSC_DEMUX_PORT_BLK</div></th>
	<th><div>DPC_MUX_X2B_DEMUX_PORT_BLK</div></th>
	<th><div>LSC_MUX_DPC_DEMUX_PORT_BLK</div></th>
	<th><div>LSC_MUX_X2B_DEMUX_PORT_BLK</div></th>
	<th><div>DPC_MUX_INPUT_CORR_DEMUX_PORT_BLK</div></th>
	<th><div>LSC_MUX_INPUT_CORR_DEMUX_PORT_BLK</div></th>
	<th><div>PAF_X2B_PORT_BLK</div></th>
	<th><div>PAF_ISA_STREAM_PORT_BLK</div></th>
	<th><div>PAF_GDDPC_PORT_BLK</div></th>
	<th><div>PAF_STREAM_SYNC_CFG</div></th>
	<th><div>PAF_SRC_SEL</div></th>
	<th><div>MAIN_INPUT_DOL_DEMUX_PORT_BLK</div></th>
	<th><div>DOL_MUX_SEL</div></th>
	<th><div>MAIN_INPUT_DOL_DEMUX_SEL</div></th>
	<th><div>IR_DEPTH_MUX_SEL</div></th>
	<th><div>SVE_RGBIR_BP_MUX_DEMUX_SEL</div></th>
	<th><div>X2B_DEMUX_SEL</div></th>
	<th><div>X2B_MUX_SEL</div></th>
	<th><div>ISA_SCALED_A_OUT_DEMUX_SEL</div></th>
	<th><div>X2B_MUX_INPUT_CORR_DEMUX_PORT_BLK</div></th>
	<th><div>X2B_MUX_DPC_DEMUX_PORT_BLK</div></th>
	<th><div>X2B_MUX_LSC_DEMUX_PORT_BLK</div></th>
	<th><div>AEMUX_INPUT_CORR_PORT_BLK</div></th>
	<th><div>AEMUX_B2B_MUX_PORT_BLK</div></th>
	<th><div>AE_MUX_SEL</div></th>
	<th><div>AFMUX_INPUT_CORR_PORT_BLK</div></th>
	<th><div>AFMUX_B2B_MUX_PORT_BLK</div></th>
	<th><div>AF_MUX_SEL</div></th>
	<th><div>AWBMUX_INPUT_CORR_PORT_BLK</div></th>
	<th><div>AWBMUX_B2B_MUX_PORT_BLK</div></th>
	<th><div>AWB_MUX_SEL</div></th>
	<th><div>DPC_DEMUX_SEL</div></th>
	<th><div>DPC_MUX_SEL</div></th>
	<th><div>ISA_ORIG_OUT_DEMUX_SEL</div></th>
	<th><div>B2B_MUX_SEL</div></th>
	<th><div>LSC_DEMUX_SEL</div></th>
	<th><div>LSC_MUX_SEL</div></th>
	<th><div>ISA_INPUT_CORR_DEMUX_SEL</div></th>
  </tr>
  <tr>
	<td>100</td>			<!-- LBFF_V2S_1_OUTPUT_MUX  -->
	<td>10</td>			<!-- PSA_3_BNLM_TO_GLTM_BLK  -->
	<td>01</td>			<!-- PSA_3_VCSC_TO_GLTM_BLK  -->
	<td>10</td>			<!-- PSA_2_STILLS_MODE_MUX  -->
	<td>01</td>			<!-- PSA_3_VCSC_BP_MUX  -->
	<td>10</td>			<!-- B2B_MUX_X2B_DEMUX_PORT_BLK  -->
	<td>01</td>			<!-- B2B_MUX_DPC_DEMUX_PORT_BLK  -->
	<td>01</td>			<!-- DPC_MUX_LSC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- B2B_MUX_LSC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- DPC_MUX_X2B_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- LSC_MUX_DPC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- LSC_MUX_X2B_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- DPC_MUX_INPUT_CORR_DEMUX_PORT_BLK  -->
	<td>01</td>			<!-- LSC_MUX_INPUT_CORR_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- PAF_X2B_PORT_BLK  -->
	<td>10</td>			<!-- PAF_ISA_STREAM_PORT_BLK  -->
	<td>10</td>			<!-- PAF_GDDPC_PORT_BLK  -->
	<td>0001</td>			<!-- PAF_STREAM_SYNC_CFG  -->
	<td>001</td>			<!-- PAF_SRC_SEL  -->
	<td>10</td>			<!-- MAIN_INPUT_DOL_DEMUX_PORT_BLK  -->
	<td>01</td>			<!-- DOL_MUX_SEL  -->
	<td>01</td>			<!-- MAIN_INPUT_DOL_DEMUX_SEL  -->
	<td>10</td>			<!-- IR_DEPTH_MUX_SEL  -->
	<td>10</td>			<!-- SVE_RGBIR_BP_MUX_DEMUX_SEL  -->
	<td>100</td>			<!-- X2B_DEMUX_SEL  -->
	<td>100</td>			<!-- X2B_MUX_SEL  -->
	<td>01</td>			<!-- ISA_SCALED_A_OUT_DEMUX_SEL  -->
	<td>10</td>			<!-- X2B_MUX_INPUT_CORR_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- X2B_MUX_DPC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- X2B_MUX_LSC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- AEMUX_INPUT_CORR_PORT_BLK  -->
	<td>01</td>			<!-- AEMUX_B2B_MUX_PORT_BLK  -->
	<td>10</td>			<!-- AE_MUX_SEL  -->
	<td>10</td>			<!-- AFMUX_INPUT_CORR_PORT_BLK  -->
	<td>01</td>			<!-- AFMUX_B2B_MUX_PORT_BLK  -->
	<td>10</td>			<!-- AF_MUX_SEL  -->
	<td>10</td>			<!-- AWBMUX_INPUT_CORR_PORT_BLK  -->
	<td>01</td>			<!-- AWBMUX_B2B_MUX_PORT_BLK  -->
	<td>10</td>			<!-- AWB_MUX_SEL  -->
	<td>010</td>			<!-- DPC_DEMUX_SEL  -->
	<td>001</td>			<!-- DPC_MUX_SEL  -->
	<td>10</td>			<!-- ISA_ORIG_OUT_DEMUX_SEL  -->
	<td>010</td>			<!-- B2B_MUX_SEL  -->
	<td>010</td>			<!-- LSC_DEMUX_SEL  -->
	<td>001</td>			<!-- LSC_MUX_SEL  -->
	<td>001</td>			<!-- ISA_INPUT_CORR_DEMUX_SEL  -->
  </tr>
</table>

#### Test ID: ipu6_isa_lb_still_1024x768_espa_O_P1_bypass_10bpp_GRBG_ate_in_out_compress_use_both_toolkit
**description:** Test compression of PSA output.

**usecase:** stills

**compression:** (Format, Resolution/stride, bpp/bpe)
	Input:    BAYER,  1024x768/2048,     10/16.
	Output:   YUV420, 384x192/512,       8/8.


|Inputs              |Active
|:-------------------|---:
|KERNEL_ID_GET_PAF   |<span style="color:red">No</span>
|KERNEL_ID_GET_MEDIUM|<span style="color:red">No</span>
|KERNEL_ID_GET_SHORT |<span style="color:red">No</span>
|KERNEL_ID_GET_HIGH  |<span style="color:green">Yes</span>

<br></br>

|Outputs                               |Active
|:-------------------------------------|---:
|KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT|<span style="color:red">No</span>
|KERNEL_ID_PUT                         |<span style="color:green">Yes</span>
|KERNEL_ID_SPT_PAF                     |<span style="color:red">No</span>
|KERNEL_ID_SPT_3A_STAT_AWB             |<span style="color:red">No</span>
|KERNEL_ID_SPT_3A_STAT_AF              |<span style="color:red">No</span>
|KERNEL_ID_PUT_IR_DEPTH                |<span style="color:red">No</span>
|KERNEL_ID_PUT_VIDEO_FULL              |<span style="color:red">No</span>
|KERNEL_ID_PUT_YUV_B                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_BAYER                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_SIS_B                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_SIS_A                   |<span style="color:red">No</span>

##### kernel_bitmask=0x04017800060408400CFB117FFE1FF8

<table id="keb">
  <tr>
	<th><div>KERNEL_ID_GET_PAF</div></th>
	<th><div>KERNEL_ID_GET_MEDIUM</div></th>
	<th><div>KERNEL_ID_GET_SHORT</div></th>
	<th><div>KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT</div></th>
	<th><div>KERNEL_ID_PUT</div></th>
	<th><div>KERNEL_ID_SPT_PAF</div></th>
	<th><div>KERNEL_ID_SPT_3A_STAT_AWB</div></th>
	<th><div>KERNEL_ID_SPT_3A_STAT_AF</div></th>
	<th><div>KERNEL_ID_PUT_IR_DEPTH</div></th>
	<th><div>KERNEL_ID_PUT_VIDEO_FULL</div></th>
	<th><div>KERNEL_ID_PUT_YUV_B</div></th>
	<th><div>KERNEL_ID_PUT_BAYER</div></th>
	<th><div>KERNEL_ID_PUT_SIS_B</div></th>
	<th><div>KERNEL_ID_PUT_SIS_A</div></th>
	<th><div>KERNEL_ID_LSC_GRID</div></th>
	<th><div>KERNEL_ID_BLC_GRID</div></th>
	<th><div>KERNEL_ID_GET_HIGH</div></th>
	<th><div>KERNEL_ID_PROGRAM_CONTROL_INIT</div></th>
	<th><div>KERNEL_ID_PROGRAM_INIT</div></th>
	<th><div>KERNEL_ID_CACHED_PARAMETER_IN</div></th>
	<th><div>KERNEL_ID_PAF</div></th>
	<th><div>KERNEL_ID_X2B_RGBIR</div></th>
	<th><div>KERNEL_ID_X2B_SVE</div></th>
	<th><div>KERNEL_ID_PIXEL_FORMATTER_MEDIUM</div></th>
	<th><div>KERNEL_ID_PIXEL_FORMATTER_SHORT</div></th>
	<th><div>KERNEL_ID_ICA_PCLN_HDR_MEDIUM</div></th>
	<th><div>KERNEL_ID_ICA_BLC_GLOBAL_MEDIUM</div></th>
	<th><div>KERNEL_ID_ICA_INL_MEDIUM</div></th>
	<th><div>KERNEL_ID_ICA_PCLN_HDR_SHORT</div></th>
	<th><div>KERNEL_ID_ICA_BLC_GLOBAL_SHORT</div></th>
	<th><div>KERNEL_ID_ICA_INL_SHORT</div></th>
	<th><div>KERNEL_ID_X2B_MD</div></th>
	<th><div>KERNEL_ID_DOL</div></th>
	<th><div>KERNEL_ID_PADDER_ISA_SCALED_B</div></th>
	<th><div>KERNEL_ID_PADDER_ISA_SCALED_A</div></th>
	<th><div>KERNEL_ID_PADDER_ISA_FULL</div></th>
	<th><div>KERNEL_ID_PADDER_ISA_ORIG</div></th>
	<th><div>KERNEL_ID_PIXEL_FORMATTER_HIGH</div></th>
	<th><div>KERNEL_ID_PIFCONV_SIS_B</div></th>
	<th><div>KERNEL_ID_PIFCONV_SIS_A</div></th>
	<th><div>KERNEL_ID_SIS_B</div></th>
	<th><div>KERNEL_ID_SIS_A</div></th>
	<th><div>KERNEL_ID_STRMCROP_SIS_B</div></th>
	<th><div>KERNEL_ID_STRMCROP_SIS_A</div></th>
	<th><div>KERNEL_ID_ESPA_B2B</div></th>
	<th><div>KERNEL_ID_ESPA_SIS_B</div></th>
	<th><div>KERNEL_ID_ESPA_SIS_A</div></th>
	<th><div>KERNEL_ID_ESPA_IR_DEPTH</div></th>
	<th><div>KERNEL_ID_ESPA_FULL_OUT</div></th>
	<th><div>KERNEL_ID_ESPA_SCALED_B</div></th>
	<th><div>KERNEL_ID_ESPA_SCALED_A</div></th>
	<th><div>KERNEL_ID_ESPA_ORIG_OUT</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_IR_DEPTH</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_FULL_OUT</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_SCALED_B</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_SCALED_A</div></th>
	<th><div>KERNEL_ID_PIFCONV_ISA_ORIG</div></th>
	<th><div>KERNEL_ID_AF_STAT</div></th>
	<th><div>KERNEL_ID_AE_CCM_STAT</div></th>
	<th><div>KERNEL_ID_AE_STAT</div></th>
	<th><div>KERNEL_ID_AWB_STAT</div></th>
	<th><div>KERNEL_ID_R2I_DS_B</div></th>
	<th><div>KERNEL_ID_R2I_DS_A</div></th>
	<th><div>KERNEL_ID_R2I_SIE_GTM</div></th>
	<th><div>KERNEL_ID_R2I_SIE_USM</div></th>
	<th><div>KERNEL_ID_R2I_SIE_CSC</div></th>
	<th><div>KERNEL_ID_R2I_SIE_CCM</div></th>
	<th><div>KERNEL_ID_B2B_LCA</div></th>
	<th><div>KERNEL_ID_B2B_WBA</div></th>
	<th><div>KERNEL_ID_B2R_BNR</div></th>
	<th><div>KERNEL_ID_B2R_DEMOSAIC</div></th>
	<th><div>KERNEL_ID_GDDPC_PEXT_SAM</div></th>
	<th><div>KERNEL_ID_GDDPC_PEXT</div></th>
	<th><div>KERNEL_ID_GDDPC_PEXT_PEXT</div></th>
	<th><div>KERNEL_ID_LSC_HDR</div></th>
	<th><div>KERNEL_ID_PCLN_HDR</div></th>
	<th><div>KERNEL_ID_BLC_GRID_OB_FF</div></th>
	<th><div>KERNEL_ID_ICA_BLC_GLOBAL</div></th>
	<th><div>KERNEL_ID_ICA_INL</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_GAMMASTAR_GRID</div></th>
	<th><div>KERNEL_ID_DVS_STATS_L2</div></th>
	<th><div>KERNEL_ID_DVS_STATS_L1</div></th>
	<th><div>KERNEL_ID_DVS_STATS_L0</div></th>
	<th><div>KERNEL_ID_STREAM_CROP_PSA_H</div></th>
	<th><div>KERNEL_ID_ACM_GLIM</div></th>
	<th><div>KERNEL_ID_ESPA_V2S_PSA_1</div></th>
	<th><div>KERNEL_ID_ESPA</div></th>
	<th><div>KERNEL_ID_XNR_VLF_SE</div></th>
	<th><div>KERNEL_ID_XNR_VLF</div></th>
	<th><div>KERNEL_ID_XNR_LFE</div></th>
	<th><div>KERNEL_ID_XNR_LF_SE</div></th>
	<th><div>KERNEL_ID_XNR_LF</div></th>
	<th><div>KERNEL_ID_XNR_MF_SE</div></th>
	<th><div>KERNEL_ID_XNR_MF</div></th>
	<th><div>KERNEL_ID_XNR_HF_SE</div></th>
	<th><div>KERNEL_ID_XNR_HF</div></th>
	<th><div>KERNEL_ID_XNR_VHF</div></th>
	<th><div>KERNEL_ID_GLTM</div></th>
	<th><div>KERNEL_ID_VCSC</div></th>
	<th><div>KERNEL_ID_DVS_DVS</div></th>
	<th><div>KERNEL_ID_DVS_YBIN</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_YUV1_IEFD</div></th>
	<th><div>KERNEL_ID_YUV1_SPLITTER</div></th>
	<th><div>KERNEL_ID_GTC_GTM</div></th>
	<th><div>KERNEL_ID_GTC_CSC_CDS</div></th>
	<th><div>KERNEL_ID_GAMMASTAR</div></th>
	<th><div>KERNEL_ID_VCA_VCR2</div></th>
	<th><div>KERNEL_ID_ACM_ACM</div></th>
	<th><div>KERNEL_ID_ACM_CCM</div></th>
	<th><div>KERNEL_ID_DEMOSAIC_DEMOSAIC</div></th>
	<th><div>KERNEL_ID_RYNR_BNLM</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
	<th><div>KERNEL_ID_SPARE</div></th>
  </tr>
  <tr>
	<td>0</td>			<!-- KERNEL_ID_GET_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_GET_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_GET_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT  -->
	<td>1</td>			<!-- KERNEL_ID_PUT  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_3A_STAT_AWB  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_3A_STAT_AF  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_IR_DEPTH  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_VIDEO_FULL  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_YUV_B  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_BAYER  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_SIS_A  -->
	<td>1</td>			<!-- KERNEL_ID_LSC_GRID  -->
	<td>0</td>			<!-- KERNEL_ID_BLC_GRID  -->
	<td>1</td>			<!-- KERNEL_ID_GET_HIGH  -->
	<td>1</td>			<!-- KERNEL_ID_PROGRAM_CONTROL_INIT  -->
	<td>1</td>			<!-- KERNEL_ID_PROGRAM_INIT  -->
	<td>1</td>			<!-- KERNEL_ID_CACHED_PARAMETER_IN  -->
	<td>0</td>			<!-- KERNEL_ID_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_X2B_RGBIR  -->
	<td>0</td>			<!-- KERNEL_ID_X2B_SVE  -->
	<td>0</td>			<!-- KERNEL_ID_PIXEL_FORMATTER_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_PIXEL_FORMATTER_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_PCLN_HDR_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_BLC_GLOBAL_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_INL_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_PCLN_HDR_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_BLC_GLOBAL_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_ICA_INL_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_X2B_MD  -->
	<td>0</td>			<!-- KERNEL_ID_DOL  -->
	<td>0</td>			<!-- KERNEL_ID_PADDER_ISA_SCALED_B  -->
	<td>0</td>			<!-- KERNEL_ID_PADDER_ISA_SCALED_A  -->
	<td>0</td>			<!-- KERNEL_ID_PADDER_ISA_FULL  -->
	<td>1</td>			<!-- KERNEL_ID_PADDER_ISA_ORIG  -->
	<td>1</td>			<!-- KERNEL_ID_PIXEL_FORMATTER_HIGH  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_SIS_A  -->
	<td>0</td>			<!-- KERNEL_ID_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_SIS_A  -->
	<td>0</td>			<!-- KERNEL_ID_STRMCROP_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_STRMCROP_SIS_A  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_B2B  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_SIS_A  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_IR_DEPTH  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_FULL_OUT  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_SCALED_B  -->
	<td>0</td>			<!-- KERNEL_ID_ESPA_SCALED_A  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_ORIG_OUT  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_ISA_IR_DEPTH  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_ISA_FULL_OUT  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_ISA_SCALED_B  -->
	<td>0</td>			<!-- KERNEL_ID_PIFCONV_ISA_SCALED_A  -->
	<td>1</td>			<!-- KERNEL_ID_PIFCONV_ISA_ORIG  -->
	<td>0</td>			<!-- KERNEL_ID_AF_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_AE_CCM_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_AE_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_AWB_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_DS_B  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_DS_A  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_SIE_GTM  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_SIE_USM  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_SIE_CSC  -->
	<td>0</td>			<!-- KERNEL_ID_R2I_SIE_CCM  -->
	<td>1</td>			<!-- KERNEL_ID_B2B_LCA  -->
	<td>1</td>			<!-- KERNEL_ID_B2B_WBA  -->
	<td>0</td>			<!-- KERNEL_ID_B2R_BNR  -->
	<td>0</td>			<!-- KERNEL_ID_B2R_DEMOSAIC  -->
	<td>1</td>			<!-- KERNEL_ID_GDDPC_PEXT_SAM  -->
	<td>1</td>			<!-- KERNEL_ID_GDDPC_PEXT  -->
	<td>1</td>			<!-- KERNEL_ID_GDDPC_PEXT_PEXT  -->
	<td>1</td>			<!-- KERNEL_ID_LSC_HDR  -->
	<td>1</td>			<!-- KERNEL_ID_PCLN_HDR  -->
	<td>0</td>			<!-- KERNEL_ID_BLC_GRID_OB_FF  -->
	<td>1</td>			<!-- KERNEL_ID_ICA_BLC_GLOBAL  -->
	<td>1</td>			<!-- KERNEL_ID_ICA_INL  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>1</td>			<!-- KERNEL_ID_GAMMASTAR_GRID  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_STATS_L2  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_STATS_L1  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_STATS_L0  -->
	<td>1</td>			<!-- KERNEL_ID_STREAM_CROP_PSA_H  -->
	<td>0</td>			<!-- KERNEL_ID_ACM_GLIM  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_V2S_PSA_1  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_VLF_SE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_VLF  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_LFE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_LF_SE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_LF  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_MF_SE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_MF  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_HF_SE  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_HF  -->
	<td>1</td>			<!-- KERNEL_ID_XNR_VHF  -->
	<td>1</td>			<!-- KERNEL_ID_GLTM  -->
	<td>1</td>			<!-- KERNEL_ID_VCSC  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_DVS  -->
	<td>0</td>			<!-- KERNEL_ID_DVS_YBIN  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>1</td>			<!-- KERNEL_ID_YUV1_IEFD  -->
	<td>1</td>			<!-- KERNEL_ID_YUV1_SPLITTER  -->
	<td>1</td>			<!-- KERNEL_ID_GTC_GTM  -->
	<td>1</td>			<!-- KERNEL_ID_GTC_CSC_CDS  -->
	<td>1</td>			<!-- KERNEL_ID_GAMMASTAR  -->
	<td>1</td>			<!-- KERNEL_ID_VCA_VCR2  -->
	<td>1</td>			<!-- KERNEL_ID_ACM_ACM  -->
	<td>1</td>			<!-- KERNEL_ID_ACM_CCM  -->
	<td>1</td>			<!-- KERNEL_ID_DEMOSAIC_DEMOSAIC  -->
	<td>1</td>			<!-- KERNEL_ID_RYNR_BNLM  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
	<td>0</td>			<!-- KERNEL_ID_SPARE  -->
  </tr>
</table>



##### routing_bitmap=0x9332D54D4265A91AA69A646489
<table id="rbm">
  <tr>
	<th><div>LBFF_V2S_1_OUTPUT_MUX</div></th>
	<th><div>PSA_3_BNLM_TO_GLTM_BLK</div></th>
	<th><div>PSA_3_VCSC_TO_GLTM_BLK</div></th>
	<th><div>PSA_2_STILLS_MODE_MUX</div></th>
	<th><div>PSA_3_VCSC_BP_MUX</div></th>
	<th><div>B2B_MUX_X2B_DEMUX_PORT_BLK</div></th>
	<th><div>B2B_MUX_DPC_DEMUX_PORT_BLK</div></th>
	<th><div>DPC_MUX_LSC_DEMUX_PORT_BLK</div></th>
	<th><div>B2B_MUX_LSC_DEMUX_PORT_BLK</div></th>
	<th><div>DPC_MUX_X2B_DEMUX_PORT_BLK</div></th>
	<th><div>LSC_MUX_DPC_DEMUX_PORT_BLK</div></th>
	<th><div>LSC_MUX_X2B_DEMUX_PORT_BLK</div></th>
	<th><div>DPC_MUX_INPUT_CORR_DEMUX_PORT_BLK</div></th>
	<th><div>LSC_MUX_INPUT_CORR_DEMUX_PORT_BLK</div></th>
	<th><div>PAF_X2B_PORT_BLK</div></th>
	<th><div>PAF_ISA_STREAM_PORT_BLK</div></th>
	<th><div>PAF_GDDPC_PORT_BLK</div></th>
	<th><div>PAF_STREAM_SYNC_CFG</div></th>
	<th><div>PAF_SRC_SEL</div></th>
	<th><div>MAIN_INPUT_DOL_DEMUX_PORT_BLK</div></th>
	<th><div>DOL_MUX_SEL</div></th>
	<th><div>MAIN_INPUT_DOL_DEMUX_SEL</div></th>
	<th><div>IR_DEPTH_MUX_SEL</div></th>
	<th><div>SVE_RGBIR_BP_MUX_DEMUX_SEL</div></th>
	<th><div>X2B_DEMUX_SEL</div></th>
	<th><div>X2B_MUX_SEL</div></th>
	<th><div>ISA_SCALED_A_OUT_DEMUX_SEL</div></th>
	<th><div>X2B_MUX_INPUT_CORR_DEMUX_PORT_BLK</div></th>
	<th><div>X2B_MUX_DPC_DEMUX_PORT_BLK</div></th>
	<th><div>X2B_MUX_LSC_DEMUX_PORT_BLK</div></th>
	<th><div>AEMUX_INPUT_CORR_PORT_BLK</div></th>
	<th><div>AEMUX_B2B_MUX_PORT_BLK</div></th>
	<th><div>AE_MUX_SEL</div></th>
	<th><div>AFMUX_INPUT_CORR_PORT_BLK</div></th>
	<th><div>AFMUX_B2B_MUX_PORT_BLK</div></th>
	<th><div>AF_MUX_SEL</div></th>
	<th><div>AWBMUX_INPUT_CORR_PORT_BLK</div></th>
	<th><div>AWBMUX_B2B_MUX_PORT_BLK</div></th>
	<th><div>AWB_MUX_SEL</div></th>
	<th><div>DPC_DEMUX_SEL</div></th>
	<th><div>DPC_MUX_SEL</div></th>
	<th><div>ISA_ORIG_OUT_DEMUX_SEL</div></th>
	<th><div>B2B_MUX_SEL</div></th>
	<th><div>LSC_DEMUX_SEL</div></th>
	<th><div>LSC_MUX_SEL</div></th>
	<th><div>ISA_INPUT_CORR_DEMUX_SEL</div></th>
  </tr>
  <tr>
	<td>100</td>			<!-- LBFF_V2S_1_OUTPUT_MUX  -->
	<td>10</td>			<!-- PSA_3_BNLM_TO_GLTM_BLK  -->
	<td>01</td>			<!-- PSA_3_VCSC_TO_GLTM_BLK  -->
	<td>10</td>			<!-- PSA_2_STILLS_MODE_MUX  -->
	<td>01</td>			<!-- PSA_3_VCSC_BP_MUX  -->
	<td>10</td>			<!-- B2B_MUX_X2B_DEMUX_PORT_BLK  -->
	<td>01</td>			<!-- B2B_MUX_DPC_DEMUX_PORT_BLK  -->
	<td>01</td>			<!-- DPC_MUX_LSC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- B2B_MUX_LSC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- DPC_MUX_X2B_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- LSC_MUX_DPC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- LSC_MUX_X2B_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- DPC_MUX_INPUT_CORR_DEMUX_PORT_BLK  -->
	<td>01</td>			<!-- LSC_MUX_INPUT_CORR_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- PAF_X2B_PORT_BLK  -->
	<td>10</td>			<!-- PAF_ISA_STREAM_PORT_BLK  -->
	<td>10</td>			<!-- PAF_GDDPC_PORT_BLK  -->
	<td>0001</td>			<!-- PAF_STREAM_SYNC_CFG  -->
	<td>001</td>			<!-- PAF_SRC_SEL  -->
	<td>10</td>			<!-- MAIN_INPUT_DOL_DEMUX_PORT_BLK  -->
	<td>01</td>			<!-- DOL_MUX_SEL  -->
	<td>01</td>			<!-- MAIN_INPUT_DOL_DEMUX_SEL  -->
	<td>10</td>			<!-- IR_DEPTH_MUX_SEL  -->
	<td>10</td>			<!-- SVE_RGBIR_BP_MUX_DEMUX_SEL  -->
	<td>100</td>			<!-- X2B_DEMUX_SEL  -->
	<td>100</td>			<!-- X2B_MUX_SEL  -->
	<td>01</td>			<!-- ISA_SCALED_A_OUT_DEMUX_SEL  -->
	<td>10</td>			<!-- X2B_MUX_INPUT_CORR_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- X2B_MUX_DPC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- X2B_MUX_LSC_DEMUX_PORT_BLK  -->
	<td>10</td>			<!-- AEMUX_INPUT_CORR_PORT_BLK  -->
	<td>01</td>			<!-- AEMUX_B2B_MUX_PORT_BLK  -->
	<td>10</td>			<!-- AE_MUX_SEL  -->
	<td>10</td>			<!-- AFMUX_INPUT_CORR_PORT_BLK  -->
	<td>01</td>			<!-- AFMUX_B2B_MUX_PORT_BLK  -->
	<td>10</td>			<!-- AF_MUX_SEL  -->
	<td>10</td>			<!-- AWBMUX_INPUT_CORR_PORT_BLK  -->
	<td>01</td>			<!-- AWBMUX_B2B_MUX_PORT_BLK  -->
	<td>10</td>			<!-- AWB_MUX_SEL  -->
	<td>010</td>			<!-- DPC_DEMUX_SEL  -->
	<td>001</td>			<!-- DPC_MUX_SEL  -->
	<td>10</td>			<!-- ISA_ORIG_OUT_DEMUX_SEL  -->
	<td>010</td>			<!-- B2B_MUX_SEL  -->
	<td>010</td>			<!-- LSC_DEMUX_SEL  -->
	<td>001</td>			<!-- LSC_MUX_SEL  -->
	<td>001</td>			<!-- ISA_INPUT_CORR_DEMUX_SEL  -->
  </tr>
</table>


<style>
#rbm th, #reb th, #keb th, #teb th
{
    background-color: white;
    color: black;
    text-align: center;
    vertical-align: top;
    height: 340px;              // This value need to match the text width
    padding-bottom: 3px;
    padding-left: 5px;
    padding-right: 5px;
}
#rbm div, #reb div, #keb div, #teb div
{
    text-align: center;
    vertical-align: middle;
    width: 20px;
    margin: 0px;
    padding: 0px;
    padding-left: 3px;
    padding-right: 3px;
    padding-top: 10px;
    white-space: nowrap;
    -moz-transform:rotate(+90deg);
    -moz-transform-origin: top right;
    -webkit-transform: rotate(+90deg);
    -webkit-transform-origin: top right;
    -o-transform: rotate(+90deg);
    -o-transform-origin:  top right;
    position:relative;
    top:30px;
};
</style>


