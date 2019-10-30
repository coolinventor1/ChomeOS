# Composition of the ISL_PS with RBM Program Group

## Image Pipe

Overview of ipu6_isl_ps_RBM PG still pipe

![ipu6_isl_ps_rbm_pipe_drawing](images/ipu6_isl_ps_rbm_pipe_drawing.png)

The Program Group consists of multiple programs implementing fixed functions in ISL PS RBM.

The Program group has the following Terminals:
- Three inputs Data Terminals for input image data in **BAYER GRBG** format.
		ISL_PS_RBM_TERMINAL_ID_GET_HIGH,
		ISL_PS_RBM_TERMINAL_ID_GET_SHORT,
		ISL_PS_RBM_TERMINAL_ID_GET_MEDIUM,
- One Cached Parameter Terminal, which contains the parameters for the ISL PS RBM, fixed functions.
- One Program Terminal, which contains the parameters for subset of ISL PS RBM, fixed functions.
- One Control init Terminal.
- Seven Input output Terminal:
  - Stills - Output Data Terminal with **BAYER VECTORIZED/BAYER PLANAR** output format.
  - Video scaled A - Output Data Terminal with **YUV420/NV12/P010/P016** output format.
  - Video scaled B - Output Data Terminal with **YUV420/NV12/P010/P016** output format.
  - Video full - Output Data Terminal with **YUV420/NV12/P010/P016** output format.
  - SIS A - Output Data Terminal with **BAYER LINE INTERLEAVED** output format.
  - SIS B - Output Data Terminal with **BAYER LINE INTERLEAVED** output format.
  - IR DEPTH – Output Data Terminal with **IR** output format
- Three Input Spatial Parameter Terminals:
  - Terminal containing the coefficient grid for the LSC fixed function.
  - Terminal containing the coefficient grid for the BLC fixed function.

    <span style="color:red">**Note:** Not implemented yet.</span>

  - Terminal containing the coefficient grid for the GDDPC fixed function.

    <span style="color:red">**Note:** Not implemented yet.</span>

  - Two Output Spatial Parameter Terminals:
  - Terminal containing output for AF statistics.
  - Terminal containing output for AWB statistics.
- One Output Cached Parameter Out Terminals:
  - Terminal containing output for AE statistics.
		ISL_PS_RBM_TERMINAL_ID_CACHED_PARAMETER_OUT,


# Manifest Specification

## Terminal specification for ISL PS Bypass ISL_PS_RBM PG

|TYPE                   | NAME                | FORMAT                       | BPP                    | SIGNEDNESS           |
|---------------------- |-------------------- |----------------------------- |----------------------- |--------------------- |
|Input data             | Input_short         | BAYER GRBG                   | TBD                    | TBD                  |
|Input data             | Input_medium        | BAYER GRBG                   | TBD                    | TBD                  |
|Input data             | Input_long          | BAYER GRBG                   | TBD                    | TBD                  |
|Output data            | Stills              | BAYER VECTORIZED/BAYER PLANAR| TBD                    | TBD                  |
|Output data            | Video scaled A      | YUV420 PLANAR/NV12/P010/P016 | 8,10,16                | TBD                  |
|Output data            | Video scaled B      | YUV420 PLANAR/NV12/P010/P016 | 8,10,16                | TBD                  |
|Output data            | Video full          | YUV420 PLANAR/NV12/P010/P016 | 8,10,16                | TBD                  |
|Output data            | SIS A               | BAYER LINE INTERLEAVED       | TBD                    | TBD                  |
|Output data            | SIS b               | BAYER LINE INTERLEAVED       | TBD                    | TBD                  |
|Output data            | IR Depth            | IR                           | NA                     | TBD                  |
|Spatial input          | LSC SPT             | NA                           | NA                     | TBD                  |
|Spatial input          | BLC SPT             | NA                           | NA                     | TBD                  |
|Spatial input          | GDDPC SPT           | NA                           | NA                     | TBD                  |
|Spatial output         | AF                  | NA                           | NA                     | TBD                  |
|Spatial output         | AWB                 | NA                           | NA                     | TBD                  |
|Cached out parameters  | AE                  | NA                           | NA                     | TBD                  |
|Cached parameters      | Param               | NA                           | Cached parameters      | Param                |
|Program init parameters| Prog                | NA                           | Program init parameters| Prog                 |
|Program control init   | Program control init| NA                           | Program control init   | Program control init |



## Generated terminal overview

|Class                        |Terminal                                           |Terminal<BR>Id|Format Info
|:----------------------------|:--------------------------------------------------|:-------------|:------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
|param_terminal               |ISL_PS_RBM_TERMINAL_ID_CACHED_PARAMETER_IN         |0             | /
|program_terminal             |ISL_PS_RBM_TERMINAL_ID_PROGRAM_INIT                |1             | /
|program_control_init_terminal|ISL_PS_RBM_TERMINAL_ID_PROGRAM_CONTROL_INIT        |2             | /
|data_terminal                |ISL_PS_RBM_TERMINAL_ID_GET_HIGH                    |3             |formats = [<BR>IA_CSS_DATA_FORMAT_BAYER_GRBG,<BR>IA_CSS_DATA_FORMAT_IR<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_BAYER_GRBG**<BR>Bpp bit raw, [[Gr, R];[B, Gb]] 1-plane (Bpp == bpe)<BR> bpp = **/**<BR> bpe = **/**<BR>signed = yes<BR><BR>For:**IA_CSS_DATA_FORMAT_IR**<BR>Bpp bit raw, INFRA-RED (IR) 1-plane (Bpp == bpe)<BR> bpp = **/**<BR> bpe = **/**<BR>signed = yes<BR>
|spatial_param_terminal       |ISL_PS_RBM_TERMINAL_ID_BLC_GRID                    |4             |<BR>max_frame_dimension={64, 64}<BR>min_frame_dimension={8, 8}<BR>max_fragment_dimension={64, 64}<BR>min_fragment_dimension={8, 8}
|spatial_param_terminal       |ISL_PS_RBM_TERMINAL_ID_LSC_GRID                    |5             |<BR>max_frame_dimension={64, 64}<BR>min_frame_dimension={8, 8}<BR>max_fragment_dimension={64, 64}<BR>min_fragment_dimension={8, 8}
|data_terminal                |ISL_PS_RBM_TERMINAL_ID_PUT_BAYER                   |6             |formats = [<BR>IA_CSS_DATA_FORMAT_BAYER_VECTORIZED,<BR>IA_CSS_DATA_FORMAT_BAYER_PLANAR<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_BAYER_VECTORIZED**<BR>Gr R B Gb Gr R B Gb  in VECTORS (VCC IMAGE, ISP NWAY dependent)<BR> bpp = **/**<BR> bpe = **/**<BR>signed = yes<BR><BR>For:**IA_CSS_DATA_FORMAT_BAYER_PLANAR**<BR>/* Gr R B Gb 4-planes */<BR>plane = Gr<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = R<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = B<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = Gb<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>
|data_terminal                |ISL_PS_RBM_TERMINAL_ID_PUT_YUV_A                   |7             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420,<BR>IA_CSS_DATA_FORMAT_NV12,<BR>IA_CSS_DATA_FORMAT_P010_MSB,<BR>IA_CSS_DATA_FORMAT_P016_MSB<BR>]<BR>max_frame_dimension={5120, 7168}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB**<BR>MSB aligned version of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB**<BR>MSB aligned version of P016<BR>
|data_terminal                |ISL_PS_RBM_TERMINAL_ID_PUT_YUV_B                   |8             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420,<BR>IA_CSS_DATA_FORMAT_NV12,<BR>IA_CSS_DATA_FORMAT_P010_MSB,<BR>IA_CSS_DATA_FORMAT_P016_MSB<BR>]<BR>max_frame_dimension={5120, 7168}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB**<BR>MSB aligned version of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB**<BR>MSB aligned version of P016<BR>
|data_terminal                |ISL_PS_RBM_TERMINAL_ID_PUT_VIDEO_FULL              |9             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420,<BR>IA_CSS_DATA_FORMAT_NV12,<BR>IA_CSS_DATA_FORMAT_P010_MSB,<BR>IA_CSS_DATA_FORMAT_P016_MSB<BR>]<BR>max_frame_dimension={2560, 7168}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB**<BR>MSB aligned version of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB**<BR>MSB aligned version of P016<BR>
|data_terminal                |ISL_PS_RBM_TERMINAL_ID_PUT_IR_DEPTH                |10            |formats = [<BR>IA_CSS_DATA_FORMAT_IR<BR>]<BR>max_frame_dimension={7168, 6400}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_IR**<BR>Bpp bit raw, INFRA-RED (IR) 1-plane (Bpp == bpe)<BR> bpp = **/**<BR> bpe = **/**<BR>signed = yes<BR>
|data_terminal                |ISL_PS_RBM_TERMINAL_ID_PUT_SIS_A                   |11            |formats = [<BR>IA_CSS_DATA_FORMAT_BAYER_LINE_INTERLEAVED<BR>]<BR>max_frame_dimension={7168, 6400}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_BAYER_LINE_INTERLEAVED**<BR>Gr R B Gb Gr R B Gb  in PIXELS  (also called isys interleaved)<BR>
|data_terminal                |ISL_PS_RBM_TERMINAL_ID_PUT_SIS_B                   |12            |formats = [<BR>IA_CSS_DATA_FORMAT_BAYER_LINE_INTERLEAVED<BR>]<BR>max_frame_dimension={7168, 6400}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_BAYER_LINE_INTERLEAVED**<BR>Gr R B Gb Gr R B Gb  in PIXELS  (also called isys interleaved)<BR>
|spatial_param_terminal       |ISL_PS_RBM_TERMINAL_ID_SPT_3A_STAT_AF              |13            |<BR>max_frame_dimension={32, 32}<BR>min_frame_dimension={16, 16}<BR>max_fragment_dimension={32, 32}<BR>min_fragment_dimension={16, 16}
|spatial_param_terminal       |ISL_PS_RBM_TERMINAL_ID_SPT_3A_STAT_AWB             |14            |<BR>max_frame_dimension={80, 60}<BR>min_frame_dimension={16, 16}<BR>max_fragment_dimension={80, 60}<BR>min_fragment_dimension={16, 16}
|spatial_param_terminal       |ISL_PS_RBM_TERMINAL_ID_SPT_PAF                     |15            |<BR>max_frame_dimension={16, 12}<BR>min_frame_dimension={16, 12}<BR>max_fragment_dimension={16, 12}<BR>min_fragment_dimension={16, 12}
|param_terminal               |ISL_PS_RBM_TERMINAL_ID_CACHED_PARAMETER_OUT_AE_STAT|16            | /
|data_terminal                |ISL_PS_RBM_TERMINAL_ID_GET_SHORT                   |17            |formats = [<BR>IA_CSS_DATA_FORMAT_BAYER_GRBG<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_BAYER_GRBG**<BR>Bpp bit raw, [[Gr, R];[B, Gb]] 1-plane (Bpp == bpe)<BR> bpp = **/**<BR> bpe = **/**<BR>signed = yes<BR>
|data_terminal                |ISL_PS_RBM_TERMINAL_ID_GET_MEDIUM                  |18            |formats = [<BR>IA_CSS_DATA_FORMAT_BAYER_GRBG<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_BAYER_GRBG**<BR>Bpp bit raw, [[Gr, R];[B, Gb]] 1-plane (Bpp == bpe)<BR> bpp = **/**<BR> bpe = **/**<BR>signed = yes<BR>
|data_terminal                |ISL_PS_RBM_TERMINAL_ID_GET_PAF                     |19            |formats = [<BR>IA_CSS_DATA_FORMAT_PAF_NON_INTERLEAVED,<BR>IA_CSS_DATA_FORMAT_PAF_INTERLEAVED<BR>]<BR>max_frame_dimension={8192, 8192}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_PAF_NON_INTERLEAVED**<BR>consists of L and R PDAF pixel line pairs.<BR>If line n is L pixel line, n+1 will be R pixel line.<BR>Depending on mode - First line can be L or R pixel line and<BR>the line pair sequence can also alternate. 1-plane (Bpp == bpe)<BR><BR>For:**IA_CSS_DATA_FORMAT_PAF_INTERLEAVED**<BR>consists of L and R PDAF pixel pairs.<BR>Depending on mode - Pixel pairs can be LRLR.., RLRL.. and<BR>alternating between the above two as well. 1-plane (Bpp == bpe)<BR>




# Identifiers within program group

The kernels enabled for each program group are specified in the program group manifest.

The listings below show the identifiers for the kernels, terminals and programs:

##  Program Group Kernel ID's
The kernels enabled for each program group are specified in the program group manifest. The listings below show the identifiers for the kernels, terminals and programs.

|Order|Kernel                                                                 |    Id
|----:|:----------------------------------------------------------------------|-----:
|    0|undefined                                                              |     0
|    1|ISL_PS_RBM_KERNEL_ID_BLC_GLOBAL_FF                                     |     1
|    2|ISL_PS_RBM_KERNEL_ID_BLC_GRID_OB_FF                                    |     2
|    3|ISL_PS_RBM_KERNEL_ID_FF_PCLN_HDR_FF                                    |     3
|    4|ISL_PS_RBM_KERNEL_ID_LSC_HDR_FF                                        |     4
|    5|ISL_PS_RBM_KERNEL_ID_FF_GDDPC_PEXT_FF                                  |     5
|    6|ISL_PS_RBM_KERNEL_ID_FF_PEXT_FF                                        |     6
|    7|ISL_PS_RBM_KERNEL_ID_SAM_FF                                            |     7
|    8|ISL_PS_RBM_KERNEL_ID_ISA_DM_FF                                         |     8
|    9|ISL_PS_RBM_KERNEL_ID_BNR_FF                                            |     9
|   10|ISL_PS_RBM_KERNEL_ID_FF_WBA_4PPC_FF                                    |    10
|   11|ISL_PS_RBM_KERNEL_ID_FF_LCA_FF                                         |    11
|   12|ISL_PS_RBM_KERNEL_ID_FF_R2I_CCM_FF                                     |    12
|   13|ISL_PS_RBM_KERNEL_ID_FF_R2I_CSC_FF                                     |    13
|   14|ISL_PS_RBM_KERNEL_ID_FF_R2I_USM_FF                                     |    14
|   15|ISL_PS_RBM_KERNEL_ID_FF_R2I_GTM_FF                                     |    15
|   16|ISL_PS_RBM_KERNEL_ID_FF_R2I_DS_A_FF                                    |    16
|   17|ISL_PS_RBM_KERNEL_ID_FF_R2I_DS_B_FF                                    |    17
|   18|ISL_PS_RBM_KERNEL_ID_FF_AWB_STATISTICS_FF                              |    18
|   19|ISL_PS_RBM_KERNEL_ID_FF_AE_STATISTICS_FF                               |    19
|   20|ISL_PS_RBM_KERNEL_ID_FF_CCM_3A_FF                                      |    20
|   21|ISL_PS_RBM_KERNEL_ID_FF_AF_STATISTICS_FF                               |    21
|   22|ISL_PS_RBM_KERNEL_ID_ISA_ORIG_RES_OUT_STRMPIF_FF_ISA_ORIG              |    22
|   23|ISL_PS_RBM_KERNEL_ID_ISA_VIDEO_SCALED_A_RES_OUT_STRMPIF_FF_ISA_SCALED_A|    23
|   24|ISL_PS_RBM_KERNEL_ID_ISA_VIDEO_SCALED_B_RES_OUT_STRMPIF_FF_ISA_SCALED_B|    24
|   25|ISL_PS_RBM_KERNEL_ID_ISA_VIDEO_FULL_OUT_STRMPIF_FF_ISA_VIDEO_FULL_OUT  |    25
|   26|ISL_PS_RBM_KERNEL_ID_ISA_IR_DEPTH_OUT_PIF_IR_DEPTH                     |    26
|   27|ISL_PS_RBM_KERNEL_ID_ISA_ORIG_RES_OUT_ESPA_ISA_ORIG_OUT                |    27
|   28|ISL_PS_RBM_KERNEL_ID_ISA_VIDEO_SCALED_A_RES_OUT_ESPA_ISA_SCALED_A_OUT  |    28
|   29|ISL_PS_RBM_KERNEL_ID_ISA_VIDEO_SCALED_B_RES_OUT_ESPA_ISA_SCALED_B_OUT  |    29
|   30|ISL_PS_RBM_KERNEL_ID_ISA_VIDEO_FULL_OUT_ESPA_ISA_VIDEO_FULL_OUT        |    30
|   31|ISL_PS_RBM_KERNEL_ID_ISA_IR_DEPTH_OUT_ESPA_IR_DEPTH                    |    31
|   32|ISL_PS_RBM_KERNEL_ID_ISA_SIS_A_OUT_ESPA_SIS_A                          |    32
|   33|ISL_PS_RBM_KERNEL_ID_ISA_SIS_B_OUT_ESPA_SIS_B                          |    33
|   34|ISL_PS_RBM_KERNEL_ID_ESPA_B2B_OUT                                      |    34
|   35|ISL_PS_RBM_KERNEL_ID_ISA_SIS_A_OUT_STRMCROP_FF_SIS_A                   |    35
|   36|ISL_PS_RBM_KERNEL_ID_ISA_SIS_B_OUT_STRMCROP_FF_SIS_B                   |    36
|   37|ISL_PS_RBM_KERNEL_ID_SIS_FF_A                                          |    37
|   38|ISL_PS_RBM_KERNEL_ID_SIS_FF_B                                          |    38
|   39|ISL_PS_RBM_KERNEL_ID_ISA_SIS_A_OUT_STRMPIF_FF_SIS_A                    |    39
|   40|ISL_PS_RBM_KERNEL_ID_ISA_SIS_B_OUT_STRMPIF_FF_SIS_B                    |    40
|   41|ISL_PS_RBM_KERNEL_ID_PIXEL_FORMATTER_HIGH                              |    41
|   42|ISL_PS_RBM_KERNEL_ID_ISA_ORIG_RES_OUT_PADDER_ISA_ORIG_OUT              |    42
|   43|ISL_PS_RBM_KERNEL_ID_ISA_VIDEO_FULL_OUT_PADDER_ISA_FULL_OUT            |    43
|   44|ISL_PS_RBM_KERNEL_ID_ISA_VIDEO_SCALED_A_RES_OUT_PADDER_ISA_SCALED_A_OUT|    44
|   45|ISL_PS_RBM_KERNEL_ID_ISA_VIDEO_SCALED_B_RES_OUT_PADDER_ISA_SCALED_B_OUT|    45
|   46|ISL_PS_RBM_KERNEL_ID_FF_DOL_DOL_FF                                     |    46
|   47|ISL_PS_RBM_KERNEL_ID_FF_X2B_MD_FF                                      |    47
|   48|ISL_PS_RBM_KERNEL_ID_FF_INL_SHORT_FF                                   |    48
|   49|ISL_PS_RBM_KERNEL_ID_BLC_GLOBAL_SHORT_FF                               |    49
|   50|ISL_PS_RBM_KERNEL_ID_FF_PCLN_HDR_SHORT_FF                              |    50
|   51|ISL_PS_RBM_KERNEL_ID_FF_INL_MEDIUM_FF                                  |    51
|   52|ISL_PS_RBM_KERNEL_ID_BLC_GLOBAL_MEDIUM_FF                              |    52
|   53|ISL_PS_RBM_KERNEL_ID_FF_PCLN_HDR_MEDIUM_FF                             |    53
|   54|ISL_PS_RBM_KERNEL_ID_PIXEL_FORMATTER_SHORT                             |    54
|   55|ISL_PS_RBM_KERNEL_ID_PIXEL_FORMATTER_MEDIUM                            |    55
|   56|ISL_PS_RBM_KERNEL_ID_FF_X2B_SVE_FF                                     |    56
|   57|ISL_PS_RBM_KERNEL_ID_FF_X2B_RGBIR_FF                                   |    57
|   58|ISL_PS_RBM_KERNEL_ID_FF_PAF_FF                                         |    58
|   59|ISL_PS_RBM_KERNEL_ID_GET_HIGH                                          |    62
|   60|ISL_PS_RBM_KERNEL_ID_BLC_GRID                                          |    63
|   61|ISL_PS_RBM_KERNEL_ID_LSC_GRID                                          |    64
|   62|ISL_PS_RBM_KERNEL_ID_PUT_BAYER                                         |    65
|   63|ISL_PS_RBM_KERNEL_ID_PUT_YUV_A                                         |    66
|   64|ISL_PS_RBM_KERNEL_ID_PUT_YUV_B                                         |    67
|   65|ISL_PS_RBM_KERNEL_ID_PUT_VIDEO_FULL                                    |    68
|   66|ISL_PS_RBM_KERNEL_ID_PUT_IR_DEPTH                                      |    69
|   67|ISL_PS_RBM_KERNEL_ID_PUT_SIS_A                                         |    70
|   68|ISL_PS_RBM_KERNEL_ID_PUT_SIS_B                                         |    71
|   69|ISL_PS_RBM_KERNEL_ID_SPT_3A_STAT_AF                                    |    72
|   70|ISL_PS_RBM_KERNEL_ID_SPT_3A_STAT_AWB                                   |    73
|   71|ISL_PS_RBM_KERNEL_ID_SPT_PAF                                           |    74
|   72|ISL_PS_RBM_KERNEL_ID_GET_SHORT                                         |    76
|   73|ISL_PS_RBM_KERNEL_ID_GET_MEDIUM                                        |    77
|   74|ISL_PS_RBM_KERNEL_ID_GET_PAF                                           |    78


##  Terminal ID's

|Order|Terminal                                           |Terminal<BR>Id|Class
|----:|:--------------------------------------------------|-------------:|:----------------------------
|    0|ISL_PS_RBM_TERMINAL_ID_CACHED_PARAMETER_IN         |             0|param_terminal
|    1|ISL_PS_RBM_TERMINAL_ID_PROGRAM_INIT                |             1|program_terminal
|    2|ISL_PS_RBM_TERMINAL_ID_PROGRAM_CONTROL_INIT        |             2|program_control_init_terminal
|    3|ISL_PS_RBM_TERMINAL_ID_GET_HIGH                    |             3|data_terminal
|    4|ISL_PS_RBM_TERMINAL_ID_BLC_GRID                    |             4|spatial_param_terminal
|    5|ISL_PS_RBM_TERMINAL_ID_LSC_GRID                    |             5|spatial_param_terminal
|    6|ISL_PS_RBM_TERMINAL_ID_PUT_BAYER                   |             6|data_terminal
|    7|ISL_PS_RBM_TERMINAL_ID_PUT_YUV_A                   |             7|data_terminal
|    8|ISL_PS_RBM_TERMINAL_ID_PUT_YUV_B                   |             8|data_terminal
|    9|ISL_PS_RBM_TERMINAL_ID_PUT_VIDEO_FULL              |             9|data_terminal
|   10|ISL_PS_RBM_TERMINAL_ID_PUT_IR_DEPTH                |            10|data_terminal
|   11|ISL_PS_RBM_TERMINAL_ID_PUT_SIS_A                   |            11|data_terminal
|   12|ISL_PS_RBM_TERMINAL_ID_PUT_SIS_B                   |            12|data_terminal
|   13|ISL_PS_RBM_TERMINAL_ID_SPT_3A_STAT_AF              |            13|spatial_param_terminal
|   14|ISL_PS_RBM_TERMINAL_ID_SPT_3A_STAT_AWB             |            14|spatial_param_terminal
|   15|ISL_PS_RBM_TERMINAL_ID_SPT_PAF                     |            15|spatial_param_terminal
|   16|ISL_PS_RBM_TERMINAL_ID_CACHED_PARAMETER_OUT_AE_STAT|            16|param_terminal
|   17|ISL_PS_RBM_TERMINAL_ID_GET_SHORT                   |            17|data_terminal
|   18|ISL_PS_RBM_TERMINAL_ID_GET_MEDIUM                  |            18|data_terminal
|   19|ISL_PS_RBM_TERMINAL_ID_GET_PAF                     |            19|data_terminal




## Programs IDs

|Program                                                        |    Id |
|:------------------------------------------------------------- |------:|
|ISL_PS_RBM_PROGRAM_ID_ISL_PS_IN_PAF                            |    0  |
|ISL_PS_RBM_PROGRAM_ID_ISL_PS_IN_DOL_3_INPUTS                   |    1  |
|ISL_PS_RBM_PROGRAM_ID_ISL_PS_IN_DOL_2_INPUTS                   |    2  |
|ISL_PS_RBM_PROGRAM_ID_ISL_PS_IN                                |    3  |
|ISL_PS_RBM_PROGRAM_ID_ACC_AWB_STAT                             |    4  |
|ISL_PS_RBM_PROGRAM_ID_ACC_AF_STAT                              |    5  |
|ISL_PS_RBM_PROGRAM_ID_ACC_AE_STAT                              |    6  |
|ISL_PS_RBM_PROGRAM_ID_ACC_B2B                                  |    7  |
|ISL_PS_RBM_PROGRAM_ID_ACC_SIS_A                                |    8  |
|ISL_PS_RBM_PROGRAM_ID_ACC_SIS_B                                |    9  |
|ISL_PS_RBM_PROGRAM_ID_ACC_GDDPC_PEXT                           |    10 |
|ISL_PS_RBM_PROGRAM_ID_ACC_ICA                                  |    11 |
|ISL_PS_RBM_PROGRAM_ID_ACC_LSC                                  |    12 |
|ISL_PS_RBM_PROGRAM_ID_ACC_B2R,                                 |    13 |
|ISL_PS_RBM_PROGRAM_ID_ACC_R2I_SIE                              |    14 |
|ISL_PS_RBM_PROGRAM_ID_ACC_R2I_DS_A                             |    15 |
|ISL_PS_RBM_PROGRAM_ID_ACC_R2I_DS_B                             |    16 |
|ISL_PS_RBM_PROGRAM_ID_ACC_DOL                                  |    17 |
|ISL_PS_RBM_PROGRAM_ID_ACC_X2B_MD                               |    18 |
|ISL_PS_RBM_PROGRAM_ID_ACC_X2B_SVE_RGBIR                        |    19 |
|ISL_PS_RBM_PROGRAM_ID_ACC_PAF                                  |    20 |
|ISL_PS_RBM_PROGRAM_ID_ACC_ICA_SHORT                            |    21 |
|ISL_PS_RBM_PROGRAM_ID_ACC_ICA_MEDIUM                           |    22 |
|ISL_PS_RBM_PROGRAM_ID_ISL_PS_OUT_STILL_ORIG_RES                |    23 |
|ISL_PS_RBM_PROGRAM_ID_ISL_PS_OUT_VIDEO_SCALED_RES_A            |    24 |
|ISL_PS_RBM_PROGRAM_ID_ISL_PS_OUT_VIDEO_SCALED_RES_B            |    25 |
|ISL_PS_RBM_PROGRAM_ID_ISL_PS_OUT_SIS_SCALED_A                  |    26 |
|ISL_PS_RBM_PROGRAM_ID_ISL_PS_OUT_SIS_SCALED_B                  |    27 |
|ISL_PS_RBM_PROGRAM_ID_ISL_PS_OUT_VIDEO_FULL_RES                |    28 |
|ISL_PS_RBM_PROGRAM_ID_ISL_PS_OUT_IR_DEPTH                      |    29 |
|ISL_PS_RBM_PROGRAM_ID_ACC_LSC_SPT                              |    30 |
|ISL_PS_RBM_PROGRAM_ID_N                                        |    31 |


#  Parameter sections

Following tables show the sections of the cached parameter (in) and program init terminal of the program group.
## Parameter sections
### CACHED PARAMETER TERMINAL SECTIONS

Terminal ID = 0

|Type                                                |  Size|param id                                                  |kernel id|region id
|:---------------------------------------------------|-----:|:---------------------------------------------------------|--------:|--------:
|struct ia_css_pixel_formatter_parameter             |     4|PIXEL_FORMATTER_HIGH_PAR_ID                               |       41|        0
|struct ia_css_pixel_formatter_parameter             |     4|PIXEL_FORMATTER_SHORT_PAR_ID                              |       54|        0
|struct ia_css_pixel_formatter_parameter             |     4|PIXEL_FORMATTER_MEDIUM_PAR_ID                             |       55|        0
|struct ff_inl_param_in_terminal_section_0           |   520|ICA_ACC_FF_INL_FF_PAR0_ID                                 |        0|        0
|struct ia_css_gbl_pal_parameter0                    |     4|ICA_ACC_BLC_GLOBAL_FF_PAR0_ID                             |        1|        0
|struct ia_css_gbl_pal_parameter1                    |    32|ICA_ACC_BLC_GLOBAL_FF_PAR1_ID                             |        1|        1
|struct ia_css_gbl_pal_parameter0                    |     4|ICA_ACC_BLC_GRID_OB_FF_PAR0_ID                            |        2|        0
|struct ff_pcln_hdr_param_in_terminal_section_0      |  8564|ICA_ACC_FF_PCLN_HDR_FF_PAR0_ID                            |        3|        0
|struct ff_lsc_hdr_param_in_terminal_section_0       |   184|LSC_ACC_LSC_HDR_FF_PAR_ID                                 |        4|        0
|struct ff_gddpc_pext_param_in_terminal_section_0    |   880|GDDPC_ACC_FF_GDDPC_PEXT_FF_PAR0_ID                        |        5|        0
|struct ff_gddpc_pext_param_in_terminal_section_1    |    68|GDDPC_ACC_FF_GDDPC_PEXT_FF_PAR1_ID                        |        5|        1
|struct ff_gddpc_pext_param_in_terminal_section_2    |   132|GDDPC_ACC_FF_GDDPC_PEXT_FF_PAR2_ID                        |        5|        2
|struct ff_pext_param_in_terminal_section_0          |     4|GDDPC_ACC_FF_PEXT_FF_PAR0_ID                              |        6|        0
|struct ff_pext_param_in_terminal_section_1          |     8|GDDPC_ACC_FF_PEXT_FF_PAR1_ID                              |        6|        1
|struct ff_sam_param_in_terminal_section_0           |     4|GDDPC_ACC_SAM_FF_PAR0_ID                                  |        7|        0
|struct espa_param_in_terminal_section_0             |    56|B2B_ACC_ESPA_B2B_OUT_PAR0_ID                              |       34|        0
|struct ff_wba_4ppc_param_in_terminal_section_0      |    32|B2B_ACC_FF_WBA_4PPC_FF_PAR0_ID                            |       10|        0
|struct ff_lca_param_in_terminal_section_0           |    12|B2B_ACC_FF_LCA_FF_PAR0_ID                                 |       11|        0
|struct ff_lca_param_in_terminal_section_1           |   204|B2B_ACC_FF_LCA_FF_PAR1_ID                                 |       11|        1
|struct ff_lca_param_in_terminal_section_2           |  1296|B2B_ACC_FF_LCA_FF_PAR2_ID                                 |       11|        2
|struct ff_lca_param_in_terminal_section_3           |  1296|B2B_ACC_FF_LCA_FF_PAR3_ID                                 |       11|        3
|struct ff_lca_param_in_terminal_section_4           |  1296|B2B_ACC_FF_LCA_FF_PAR4_ID                                 |       11|        4
|struct ff_lca_param_in_terminal_section_5           |  1296|B2B_ACC_FF_LCA_FF_PAR5_ID                                 |       11|        5
|struct ff_b2r_bnr_param_in_terminal_section_0       |    40|B2R_ACC_BNR_FF_SEC0_ID                                    |        9|        0
|struct ff_b2r_bnr_param_in_terminal_section_1       |   132|B2R_ACC_BNR_FF_SEC1_ID                                    |        9|        1
|struct ia_css_isa_dm_parameter                      |    44|B2R_ACC_ISA_DM_FF_PAR_ID                                  |        8|        0
|struct ff_r2i_ccm_param_in_terminal_section_0       |    24|R2I_SIE_ACC_FF_R2I_CCM_FF_PAR_ID                          |       12|        0
|struct ff_r2i_gtm_param_in_terminal_section_0       |     4|R2I_SIE_ACC_FF_R2I_GTM_FF_PAR0_ID                         |       15|        0
|struct ff_r2i_gtm_param_in_terminal_section_1       |    32|R2I_SIE_ACC_FF_R2I_GTM_FF_PAR1_ID                         |       15|        1
|struct ff_r2i_gtm_param_in_terminal_section_2       |   772|R2I_SIE_ACC_FF_R2I_GTM_FF_PAR2_ID                         |       15|        2
|struct ff_r2i_gtm_param_in_terminal_section_3       |    12|R2I_SIE_ACC_FF_R2I_GTM_FF_PAR3_ID                         |       15|        3
|struct ff_r2i_gtm_param_in_terminal_section_4       |  1032|R2I_SIE_ACC_FF_R2I_GTM_FF_PAR4_ID                         |       15|        4
|struct ff_r2i_csc_param_in_terminal_section_0       |    56|R2I_SIE_ACC_FF_R2I_CSC_FF_PAR_ID                          |       13|        0
|struct ff_r2i_usm_param_in_terminal_section_0       |   300|R2I_SIE_ACC_FF_R2I_USM_FF_PAR_ID                          |       14|        0
|struct ff_sis_param_in_terminal_section_0           |     4|SIS_A_ACC_SIS_FF_A_PAR0_ID                                |       37|        0
|struct ff_sis_param_in_terminal_section_0           |     4|SIS_B_ACC_SIS_FF_B_PAR0_ID                                |       38|        0
|struct ff_r2i_ds_param_in_terminal_section_0        |     8|R2I_DS_A_ACC_FF_R2I_DS_A_FF_PAR0_ID                       |       16|        0
|struct ff_r2i_ds_param_in_terminal_section_1        |   520|R2I_DS_A_ACC_FF_R2I_DS_A_FF_PAR1_ID                       |       16|        1
|struct ff_r2i_ds_param_in_terminal_section_0        |     8|R2I_DS_B_ACC_FF_R2I_DS_B_FF_PAR0_ID                       |       17|        0
|struct ff_r2i_ds_param_in_terminal_section_1        |   520|R2I_DS_B_ACC_FF_R2I_DS_B_FF_PAR1_ID                       |       17|        1
|struct ff_af_statistics_param_in_terminal_section_0 |    56|AF_STAT_ACC_FF_AF_STATISTICS_FF_PAR0_ID                   |       21|        0
|struct ff_af_statistics_param_in_terminal_section_1 |    96|AF_STAT_ACC_FF_AF_STATISTICS_FF_PAR1_ID                   |       21|        1
|struct ff_ae_statistics_param_in_terminal_section_0 |    32|AE_STAT_ACC_FF_AE_STATISTICS_FF_PAR0_ID                   |       19|        0
|struct ff_ccm_3a_param_in_terminal_section_0        |    68|AE_STAT_ACC_FF_CCM_3A_FF_PAR_ID                           |       20|        0
|struct ff_awb_statistics_param_in_terminal_section_0|    48|AWB_STAT_ACC_FF_AWB_STATISTICS_FF_PAR_ID                  |       18|        0
|struct ff_paf_param_in_terminal_section_0           |    28|PAF_ACC_FF_PAF_FF_PAR0_ID                                 |       58|        0
|struct ff_paf_param_in_terminal_section_1           |     4|PAF_ACC_FF_PAF_FF_PAR1_ID                                 |       58|        1
|struct ff_paf_param_in_terminal_section_2           |   384|PAF_ACC_FF_PAF_FF_PAR2_ID                                 |       58|        2
|struct ff_dol_dol_param_in_terminal_section_0       |    52|DOL_ACC_FF_DOL_DOL_FF_PAR_ID                              |       46|        0
|struct ff_dol_dol_param_in_terminal_section_1       |   492|DOL_ACC_FF_DOL_DOL_FF_PAR1_ID                             |       46|        1
|struct ff_x2b_md_param_in_terminal_section_0        |    32|X2B_MD_ACC_FF_X2B_MD_FF_PAR0_ID                           |       47|        0
|struct ff_x2b_md_param_in_terminal_section_1        |     8|X2B_MD_ACC_FF_X2B_MD_FF_PAR1_ID                           |       47|        1
|struct ff_x2b_md_param_in_terminal_section_2        |    36|X2B_MD_ACC_FF_X2B_MD_FF_PAR2_ID                           |       47|        2
|struct ff_x2b_md_param_in_terminal_section_3        |     4|X2B_MD_ACC_FF_X2B_MD_FF_PAR3_ID                           |       47|        3
|struct ff_x2b_md_param_in_terminal_section_4        |   376|X2B_MD_ACC_FF_X2B_MD_FF_PAR4_ID                           |       47|        4
|struct ff_x2b_sve_param_in_terminal_section_0       |     4|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR0_ID                       |       56|        0
|struct ff_x2b_sve_param_in_terminal_section_1       |    72|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR1_ID                       |       56|        1
|struct ff_x2b_sve_param_in_terminal_section_2       |   212|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR2_ID                       |       56|        2
|struct ff_x2b_sve_param_in_terminal_section_3       |   504|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR3_ID                       |       56|        3
|struct ff_x2b_sve_param_in_terminal_section_4       |    72|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR4_ID                       |       56|        4
|struct ff_x2b_sve_param_in_terminal_section_5       |     8|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR5_ID                       |       56|        5
|struct ff_x2b_sve_param_in_terminal_section_6       |     4|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR6_ID                       |       56|        6
|struct ff_x2b_sve_param_in_terminal_section_7       |   388|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PAR7_ID                       |       56|        7
|struct ff_x2b_rgbir_param_in_terminal_section_0     |    28|SVE_RGBIR_ACC_FF_X2B_RGBIR_FF_PAR0_ID                     |       57|        0
|struct ff_x2b_rgbir_param_in_terminal_section_1     |   476|SVE_RGBIR_ACC_FF_X2B_RGBIR_FF_PAR1_ID                     |       57|        1
|struct ff_x2b_rgbir_param_in_terminal_section_2     |   712|SVE_RGBIR_ACC_FF_X2B_RGBIR_FF_PAR2_ID                     |       57|        2
|struct ff_x2b_rgbir_param_in_terminal_section_3     |    20|SVE_RGBIR_ACC_FF_X2B_RGBIR_FF_PAR3_ID                     |       57|        3
|struct ff_inl_param_in_terminal_section_0           |   520|ICA_SHORT_ACC_FF_INL_SHORT_FF_PAR0_ID                     |       48|        0
|struct ia_css_gbl_pal_parameter0                    |     4|ICA_SHORT_ACC_BLC_GLOBAL_SHORT_FF_PAR0_ID                 |       49|        0
|struct ia_css_gbl_pal_parameter1                    |    32|ICA_SHORT_ACC_BLC_GLOBAL_SHORT_FF_PAR1_ID                 |       49|        1
|struct ff_pcln_hdr_param_in_terminal_section_0      |  8564|ICA_SHORT_ACC_FF_PCLN_HDR_SHORT_FF_PAR0_ID                |       50|        0
|struct ff_inl_param_in_terminal_section_0           |   520|ICA_MEDIUM_ACC_FF_INL_MEDIUM_FF_PAR0_ID                   |       51|        0
|struct ia_css_gbl_pal_parameter0                    |     4|ICA_MEDIUM_ACC_BLC_GLOBAL_MEDIUM_FF_PAR0_ID               |       52|        0
|struct ia_css_gbl_pal_parameter1                    |    32|ICA_MEDIUM_ACC_BLC_GLOBAL_MEDIUM_FF_PAR1_ID               |       52|        1
|struct ff_pcln_hdr_param_in_terminal_section_0      |  8564|ICA_MEDIUM_ACC_FF_PCLN_HDR_MEDIUM_FF_PAR0_ID              |       53|        0
|struct espa_param_in_terminal_section_0             |    56|ISA_SIS_A_OUT_ESPA_SIS_A_PAR0_ID                          |       32|        0
|struct espa_param_in_terminal_section_0             |    56|ISA_SIS_B_OUT_ESPA_SIS_B_PAR0_ID                          |       33|        0
|struct espa_param_in_terminal_section_0             |    56|ISA_IR_DEPTH_OUT_ESPA_IR_DEPTH_PAR0_ID                    |       31|        0
|struct espa_param_in_terminal_section_0             |    56|ISA_ORIG_RES_OUT_ESPA_ISA_ORIG_OUT_PAR0_ID                |       27|        0
|struct ff_padder_param_in_terminal_section_0        |     4|ISA_ORIG_RES_OUT_PADDER_ISA_ORIG_OUT_PAR0_ID              |       42|        0
|struct espa_param_in_terminal_section_0             |    56|ISA_VIDEO_FULL_OUT_ESPA_ISA_VIDEO_FULL_OUT_PAR0_ID        |       30|        0
|struct ff_padder_param_in_terminal_section_0        |     4|ISA_VIDEO_FULL_OUT_PADDER_ISA_FULL_OUT_PAR0_ID            |       43|        0
|struct espa_param_in_terminal_section_0             |    56|ISA_VIDEO_SCALED_A_RES_OUT_ESPA_ISA_SCALED_A_OUT_PAR0_ID  |       28|        0
|struct ff_padder_param_in_terminal_section_0        |     4|ISA_VIDEO_SCALED_A_RES_OUT_PADDER_ISA_SCALED_A_OUT_PAR0_ID|       44|        0
|struct espa_param_in_terminal_section_0             |    56|ISA_VIDEO_SCALED_B_RES_OUT_ESPA_ISA_SCALED_B_OUT_PAR0_ID  |       29|        0
|struct ff_padder_param_in_terminal_section_0        |     4|ISA_VIDEO_SCALED_B_RES_OUT_PADDER_ISA_SCALED_B_OUT_PAR0_ID|       45|        0



### CACHED PARAMETER OUT TERMINAL SECTIONS

Terminal ID = 16

|Type                                              |  Size|param id                                  |kernel id|region id
|:-------------------------------------------------|-----:|:-----------------------------------------|--------:|--------:
|struct ia_css_ff_ae_statistics_hist_private_config|  8192|AE_STAT_ACC_FF_AE_STATISTICS_FF_PAR_OUT_ID|       19|        0



### PROGRAM INIT TERMINAL SECTIONS

Terminal ID = 1

|Type                                               |  Size|param id                                                       |kernel id|region id
|:--------------------------------------------------|-----:|:--------------------------------------------------------------|--------:|--------:
|struct ia_css_pixel_formatter_proginit             |     8|PIXEL_FORMATTER_HIGH_PROGINIT_ID                               |       41|        0
|struct ia_css_pixel_formatter_proginit             |     8|PIXEL_FORMATTER_SHORT_PROGINIT_ID                              |       54|        0
|struct ia_css_pixel_formatter_proginit             |     8|PIXEL_FORMATTER_MEDIUM_PROGINIT_ID                             |       55|        0
|struct ia_css_gbl_pal_proginit                     |     8|ICA_ACC_BLC_GRID_OB_FF_PROGINIT_ID                             |        2|        0
|struct ff_lsc_hdr_program_terminal_section_0       |     8|LSC_ACC_LSC_HDR_FF_PROGINIT_ID                                 |        4|        0
|struct ff_gddpc_pext_program_terminal_section_0    |   260|GDDPC_ACC_FF_GDDPC_PEXT_FF_PROGINIT0_ID                        |        5|        0
|struct ff_gddpc_pext_program_terminal_section_1    |     8|GDDPC_ACC_FF_GDDPC_PEXT_FF_PROGINIT1_ID                        |        5|        1
|struct ff_pext_program_terminal_section_0          |     4|GDDPC_ACC_FF_PEXT_FF_PROGINIT0_ID                              |        6|        0
|struct ff_lca_program_terminal_section_0           |     4|B2B_ACC_FF_LCA_FF_PROGINIT_PAR_ID                              |       11|        0
|struct ff_b2r_bnr_program_terminal_section_0       |     8|B2R_ACC_BNR_FF_PROGINIT_ID                                     |        9|        0
|struct ff_r2i_ds_program_terminal_section_0        |    16|R2I_DS_A_ACC_FF_R2I_DS_A_FF_PROGINIT0_ID                       |       16|        0
|struct ff_r2i_ds_program_terminal_section_0        |    16|R2I_DS_B_ACC_FF_R2I_DS_B_FF_PROGINIT0_ID                       |       17|        0
|struct ff_af_statistics_program_terminal_section_0 |    12|AF_STAT_ACC_FF_AF_STATISTICS_FF_PROGINIT_PAR_ID                |       21|        0
|struct ff_ae_statistics_program_terminal_section_0 |    12|AE_STAT_ACC_FF_AE_STATISTICS_FF_PROGINIT_PAR0_ID               |       19|        0
|struct ff_ae_statistics_program_terminal_section_1 |   384|AE_STAT_ACC_FF_AE_STATISTICS_FF_PROGINIT_PAR1_ID               |       19|        1
|struct ff_awb_statistics_program_terminal_section_0|    12|AWB_STAT_ACC_FF_AWB_STATISTICS_FF_PROGINIT_PAR_ID              |       18|        0
|struct ff_x2b_md_program_terminal_section_0        |     8|X2B_MD_ACC_FF_X2B_MD_FF_PROGINIT_PAR0_ID                       |       47|        0
|struct ff_x2b_md_program_terminal_section_1        |   512|X2B_MD_ACC_FF_X2B_MD_FF_PROGINIT_PAR1_ID                       |       47|        1
|struct ff_x2b_sve_program_terminal_section_0       |    32|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PROGINIT0_ID                       |       56|        0
|struct ff_x2b_sve_program_terminal_section_1       |    16|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PROGINIT1_ID                       |       56|        1
|struct ff_x2b_sve_program_terminal_section_2       |     8|SVE_RGBIR_ACC_FF_X2B_SVE_FF_PROGINIT2_ID                       |       56|        2
|struct ff_x2b_rgbir_program_terminal_section_0     |     8|SVE_RGBIR_ACC_FF_X2B_RGBIR_FF_PROGINIT_PAR0_ID                 |       57|        0
|struct ff_x2b_rgbir_program_terminal_section_1     |     4|SVE_RGBIR_ACC_FF_X2B_RGBIR_FF_PROGINIT_PAR1_ID                 |       57|        1
|struct StrmCrop_program_terminal_section_0         |    12|ISA_SIS_A_OUT_STRMCROP_FF_SIS_A_PROGINIT0_ID                   |       35|        0
|struct StrmCrop_program_terminal_section_1         |     4|ISA_SIS_A_OUT_STRMCROP_FF_SIS_A_PROGINIT1_ID                   |       35|        1
|struct strmPif_proginit0                           |    12|ISA_SIS_A_OUT_STRMPIF_FF_SIS_A_PROGINIT0_ID                    |       39|        0
|struct strmPif_proginit1                           |     4|ISA_SIS_A_OUT_STRMPIF_FF_SIS_A_PROGINIT1_ID                    |       39|        1
|struct StrmCrop_program_terminal_section_0         |    12|ISA_SIS_B_OUT_STRMCROP_FF_SIS_B_PROGINIT0_ID                   |       36|        0
|struct StrmCrop_program_terminal_section_1         |     4|ISA_SIS_B_OUT_STRMCROP_FF_SIS_B_PROGINIT1_ID                   |       36|        1
|struct strmPif_proginit0                           |    12|ISA_SIS_B_OUT_STRMPIF_FF_SIS_B_PROGINIT0_ID                    |       40|        0
|struct strmPif_proginit1                           |     4|ISA_SIS_B_OUT_STRMPIF_FF_SIS_B_PROGINIT1_ID                    |       40|        1
|struct pif_ir_depth_proginit0                      |    16|ISA_IR_DEPTH_OUT_PIF_IR_DEPTH_PROGINIT0_ID                     |       26|        0
|struct strmPif_proginit0                           |    12|ISA_ORIG_RES_OUT_STRMPIF_FF_ISA_ORIG_PROGINIT0_ID              |       22|        0
|struct strmPif_proginit1                           |     4|ISA_ORIG_RES_OUT_STRMPIF_FF_ISA_ORIG_PROGINIT1_ID              |       22|        1
|struct ff_padder_program_terminal_section_0        |     4|ISA_ORIG_RES_OUT_PADDER_ISA_ORIG_OUT_PROGINIT0_ID              |       42|        0
|struct strmPif_proginit0                           |    12|ISA_VIDEO_FULL_OUT_STRMPIF_FF_ISA_VIDEO_FULL_OUT_PROGINIT0_ID  |       25|        0
|struct strmPif_proginit1                           |     4|ISA_VIDEO_FULL_OUT_STRMPIF_FF_ISA_VIDEO_FULL_OUT_PROGINIT1_ID  |       25|        1
|struct ff_padder_program_terminal_section_0        |     4|ISA_VIDEO_FULL_OUT_PADDER_ISA_FULL_OUT_PROGINIT0_ID            |       43|        0
|struct strmPif_proginit0                           |    12|ISA_VIDEO_SCALED_A_RES_OUT_STRMPIF_FF_ISA_SCALED_A_PROGINIT0_ID|       23|        0
|struct strmPif_proginit1                           |     4|ISA_VIDEO_SCALED_A_RES_OUT_STRMPIF_FF_ISA_SCALED_A_PROGINIT1_ID|       23|        1
|struct ff_padder_program_terminal_section_0        |     4|ISA_VIDEO_SCALED_A_RES_OUT_PADDER_ISA_SCALED_A_OUT_PROGINIT0_ID|       44|        0
|struct strmPif_proginit0                           |    12|ISA_VIDEO_SCALED_B_RES_OUT_STRMPIF_FF_ISA_SCALED_B_PROGINIT0_ID|       24|        0
|struct strmPif_proginit1                           |     4|ISA_VIDEO_SCALED_B_RES_OUT_STRMPIF_FF_ISA_SCALED_B_PROGINIT1_ID|       24|        1
|struct ff_padder_program_terminal_section_0        |     4|ISA_VIDEO_SCALED_B_RES_OUT_PADDER_ISA_SCALED_B_OUT_PROGINIT0_ID|       45|        0



# KUP - kernel user properties definition

The Code that we using in order to generate the KUP (for testing internally) can be found in:
[Gerrit link to bxt_sandbox/pg/ipu6_isl_ps_rbm/kupbingen/host.c](../kupbingen/host.c)

There is two type of structures used by this ISL_PS_RBM:

- ia_css_kup_frag_seq_info_minimal - 8 Bytes (only one section).
   ```cpp
      uint32_t fragment_width; /* In pixels */
      uint32_t fragment_height; /* In pixels */
   ```
  - This struct supply the fragment resolution to all the ACC ACBs
  Each Kernel for first FF in ACC should have this struct (If the One or more kernels related to ACC is enabled in enabling kernel bitmap), even for the bypass mode - KUP ia_css_kup_frag_seq_info_minimal  for each kernel from this list should be supplied to the following kernels:
    - ISL_PS_RBM_KERNEL_ID_FF_WBA_4PPC_FF
    - ISL_PS_RBM_KERNEL_ID_SIS_FF_A
    - ISL_PS_RBM_KERNEL_ID_SIS_FF_B
    - ISL_PS_RBM_KERNEL_ID _FF_PEXT_FF
    - ISL_PS_RBM_KERNEL_ID _FF_INL_FF /* Used also for INL  short and medium */
    - ISL_PS_RBM_KERNEL_ID _BNR_FF
    - ISL_PS_RBM_KERNEL_ID _FF_R2I_CCM_FF
    - ISL_PS_RBM_KERNEL_ID _FF_R2I_DS_A_FF
    - ISL_PS_RBM_KERNEL_ID _FF_R2I_DS_B_FF
    - ISL_PS_RBM_KERNEL_ID_FF_DOL_DOL_FF
    - ISL_PS_RBM_KERNEL_ID_FF_AWB_STATISTICS_FF
    - ISL_PS_RBM_KERNEL_ID_FF_AE_STATISTICS_FF
    - ISL_PS_RBM_KERNEL_ID_FF_CCM_3A_FF
    - ISL_PS_RBM_KERNEL_ID_FF_AF_STATISTICS_FF
    - ISL_PS_RBM_KERNEL_ID_FF_X2B_MD_FF
    - ISL_PS_RBM_KERNEL_ID_FF_X2B_SVE_FF

- ia_css_kup_frag_seq_info – 48 Bytes (only one section).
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
   ```

  - This struct supply the info for the FF that has spatial parameters (LSC, AWB, AF, AE)
  - **KUP ia_css_kup_frag_seq_info for each kernel from this list should be supplied to the following kernels (When those kernels are in enabled – in enabling kernel bitmap):**
    - ISL_PS_RBM_KERNEL_ID_FF_AWB_STATISTICS_FF
    - ISL_PS_RBM_KERNEL_ID_FF_AF_STATISTICS_FF
    - ISL_PS_RBM_KERNEL_ID_FF_AE_STATISTICS_FF

  - Note: AE Used the full struct ia_css_kup_frag_seq_info, only fragment_width, fragment_height should have valid values, All other variables are don’t care.

- ia_css_kup_lsc_frag_seq_info â 52 Bytes (only one section).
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
    - ISL_PS_RBM_KERNEL_ID_LSC_HDR_FF
# Routing information

## Routing Bitmap Overview
| Order|Sub system<BR>(where the mux is located)|Sub system<BR>ID|                                     Mux id<BR>Description|Mux<BR>ID|Offset<BR>[bits]|Length<BR>ID|Description
|-----:|:---------------------------------------|---------------:|---------------------------------------------------------:|--------:|---------------:|-----------:|:------------------------------------------------------------------------------------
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


![ipu6_isl_ps_rbm_pipe_drawing](images/ipu6_isl_ps_rbm_routing.png)


The manifest hold set of rules. [isl_ps_rbm.manifest_private.hpp](../src/isl_ps_rbm.manifest_private.hpp)
Each rule represent a certain feature/sensor/output (not a complete flow).
The following drawing shows ISA IP possible data flows (taken from ISA HAS).

The RBM is a set of feature/sensor/output configuration.
Base rule hold all stream blocks which are set (1) in all data flows.

```cpp
	/* Basic with AWB statistics taken from B2B Mux. */
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_ORIG_OUT_DEMUX_SEL)      , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_SCALED_A_OUT_DEMUX_SEL)  , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AWB_MUX_SEL)                 , 1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AWBMUX_B2B_MUX_PORT_BLK)     , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AWBMUX_INPUT_CORR_PORT_BLK)  , 1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AF_MUX_SEL)                  , 1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AFMUX_B2B_MUX_PORT_BLK)      , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AFMUX_INPUT_CORR_PORT_BLK)   , 1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AE_MUX_SEL)                  , 1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AEMUX_B2B_MUX_PORT_BLK)      , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AEMUX_INPUT_CORR_PORT_BLK)   , 1},
	});

	/* Basic with AWB statistics taken from Input correction Mux. */
	_rbm_manifest_cpp_class.add_rule({
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_ORIG_OUT_DEMUX_SEL)      , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_ISA_SCALED_A_OUT_DEMUX_SEL)  , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AWB_MUX_SEL)                 , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AWBMUX_B2B_MUX_PORT_BLK)     , 1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AWBMUX_INPUT_CORR_PORT_BLK)  , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AF_MUX_SEL)                  , 1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AFMUX_B2B_MUX_PORT_BLK)      , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AFMUX_INPUT_CORR_PORT_BLK)   , 1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AE_MUX_SEL)                  , 1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AEMUX_B2B_MUX_PORT_BLK)      , 0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC), NVP(IPU_DEVICE_GP_ISA_STATIC_AEMUX_INPUT_CORR_PORT_BLK)   , 1},
	});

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
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_INPUT_CORR_DEMUX_PORT_BLK),0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_INPUT_CORR_DEMUX_PORT_BLK),1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_X2B_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_DPC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_X2B_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_LSC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_LSC_DEMUX_PORT_BLK),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_DPC_DEMUX_PORT_BLK),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_X2B_DEMUX_PORT_BLK),	1},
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
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_INPUT_CORR_DEMUX_PORT_BLK),1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_INPUT_CORR_DEMUX_PORT_BLK),0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_X2B_DEMUX_PORT_BLK),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_DPC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_X2B_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_LSC_DEMUX_PORT_BLK),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_LSC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_DPC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_X2B_DEMUX_PORT_BLK),	1},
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
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_INPUT_CORR_DEMUX_PORT_BLK),0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_INPUT_CORR_DEMUX_PORT_BLK),1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_X2B_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_LSC_MUX_DPC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_X2B_DEMUX_PORT_BLK),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_LSC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_DPC_MUX_LSC_DEMUX_PORT_BLK),	1},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_DPC_DEMUX_PORT_BLK),	0},
		{NVP(IPU_DEVICE_GP_ISA_STATIC),	NVP(IPU_DEVICE_GP_ISA_STATIC_B2B_MUX_X2B_DEMUX_PORT_BLK),	1},
	});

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
```


# Compression

The PG supports compression on input and compression is applied only on data that is read from DDR.
For the input terminal, compression is supported for the ISA only for the following configuration:
Format: Bayer
Bit depth: 8 bpp with 8 bpe, 10 & 12 bpp with 16 bpe
Stride alignment: the stride must be multiple of 512 bytes.
Buffer height alignment: 1

In case compression is enabled in the terminal for a configuration that does not meet the above constraints,
the HW will not be configured to enable compression.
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
by calling ia_css_psys_cmprs_mem_constraints inside [nci_dec400_util.h](../../../nci_dec400/util_interface/nci_dec400_util.h) (or this can be used as reference).
For the input terminal:
-	The image in DDR must be in a compressed form, if compression is enabled.
-	The TS buffers must contain valid information per plain (this TS information is generated by the ISYS, when compression is enabled there).
During development phase, the VSI toolkit may be used in order to compress or decompress images and generate the TS data.


## Tile Status Buffer Allocation

###   Tile Status Buffer Offsets

The first tile-status buffer should (not absolutely required, though) always be located just after the image buffer such that:

> first_tile_status_offset = 4k_alignment(height * stride)

Each additional tile status buffer must follow the previous one at the next available page boundary.


###   Tile Status Buffer size

The hardware requires a minimum tile status memory buffer size, per plane, according to the following formula:

Format Bayer:
> tile_size = 512 (bytes)

> TILE_STATUS_BITS = 4

> planar_tile_status_size = ciel_div((height * stride / tile_size) * TILE_STATUS_BITS), 8)

> aligned_planar_tile_status_size = 4k_alignment(planar_tile_status_size)

Aligning the planar_tile_status_size is a simple way to guarantee the 4k alignment of the start of each following planar tile status buffer.
The aggregate tile status buffer size for all planes will then be the sum of the aligned_planar_tile_status_size for each plane.



## Routing use cases

 - It is possible to turn statistics on and off using the 3 statistics blockers:
-  AEMUX_B2B_MUX_PORT_BLK – AE meta-data
-  AFMUX_B2B_MUX_PORT_BLK – AF meta-data
-  AWBMUX_B2B_MUX_PORT_BLK – AWB meta-data

  If you wish to turn each of those statistics on, place “10” in the relevant blocker and update **__the RBM__** accordingly.
  In the following examples, check the status of the above blockers to determine whether the statistics are turned on or off.
 - Routing Bit Map: The number of bits allocated for each component indicates the number of modes for that component. For example, a blocker that has 2 modes – on/off – will have 2 bits, with 01 being off (open) and 10 being on (closed).
 - Each kernel has 1 bit: 1 (on) / 0 (off). If the bit is set to 0, the Kernel’s configuration is not loaded at all (as opposed to having EN=0 in the configuration, in which case the configuration is loaded with EN being set to 0).

#### Test ID: PSYSTB_ipu6_isl_ps_rbm_1920x40_reduced_depth_10_in_16_input_dec_cmprs
**description:** Test ISA 10bit Bayer input compression.

**usecase:** stills

**compression:** (Format,     Resolution/stride, bpp/bpe)
	Input:    BAYER_GRBG, 1920x40/3840,      10/16.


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
|KERNEL_ID_SPT_PAF                     |<span style="color:red">No</span>
|KERNEL_ID_SPT_3A_STAT_AWB             |<span style="color:red">No</span>
|KERNEL_ID_SPT_3A_STAT_AF              |<span style="color:red">No</span>
|KERNEL_ID_PUT_SIS_B                   |<span style="color:green">Yes</span>
|KERNEL_ID_PUT_SIS_A                   |<span style="color:green">Yes</span>
|KERNEL_ID_PUT_IR_DEPTH                |<span style="color:red">No</span>
|KERNEL_ID_PUT_VIDEO_FULL              |<span style="color:red">No</span>
|KERNEL_ID_PUT_YUV_B                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_YUV_A                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_BAYER                   |<span style="color:green">Yes</span>

##### kernel_bitmask=0x00C2780007FF08400CFB

<table id="keb">
  <tr>
	<th><div>KERNEL_ID_GET_PAF</div></th>
	<th><div>KERNEL_ID_GET_MEDIUM</div></th>
	<th><div>KERNEL_ID_GET_SHORT</div></th>
	<th><div>KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT</div></th>
	<th><div>KERNEL_ID_SPT_PAF</div></th>
	<th><div>KERNEL_ID_SPT_3A_STAT_AWB</div></th>
	<th><div>KERNEL_ID_SPT_3A_STAT_AF</div></th>
	<th><div>KERNEL_ID_PUT_SIS_B</div></th>
	<th><div>KERNEL_ID_PUT_SIS_A</div></th>
	<th><div>KERNEL_ID_PUT_IR_DEPTH</div></th>
	<th><div>KERNEL_ID_PUT_VIDEO_FULL</div></th>
	<th><div>KERNEL_ID_PUT_YUV_B</div></th>
	<th><div>KERNEL_ID_PUT_YUV_A</div></th>
	<th><div>KERNEL_ID_PUT_BAYER</div></th>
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
  </tr>
  <tr>
	<td>0</td>			<!-- KERNEL_ID_GET_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_GET_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_GET_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_3A_STAT_AWB  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_3A_STAT_AF  -->
	<td>1</td>			<!-- KERNEL_ID_PUT_SIS_B  -->
	<td>1</td>			<!-- KERNEL_ID_PUT_SIS_A  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_IR_DEPTH  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_VIDEO_FULL  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_YUV_B  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_YUV_A  -->
	<td>1</td>			<!-- KERNEL_ID_PUT_BAYER  -->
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
	<td>1</td>			<!-- KERNEL_ID_PIFCONV_SIS_B  -->
	<td>1</td>			<!-- KERNEL_ID_PIFCONV_SIS_A  -->
	<td>1</td>			<!-- KERNEL_ID_SIS_B  -->
	<td>1</td>			<!-- KERNEL_ID_SIS_A  -->
	<td>1</td>			<!-- KERNEL_ID_STRMCROP_SIS_B  -->
	<td>1</td>			<!-- KERNEL_ID_STRMCROP_SIS_A  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_B2B  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_SIS_B  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_SIS_A  -->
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
  </tr>
</table>



##### routing_bitmap=0x12D54D4265A91AA69A645489
<table id="rbm">
  <tr>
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
	<td>01</td>			<!-- ISA_ORIG_OUT_DEMUX_SEL  -->
	<td>010</td>			<!-- B2B_MUX_SEL  -->
	<td>010</td>			<!-- LSC_DEMUX_SEL  -->
	<td>001</td>			<!-- LSC_MUX_SEL  -->
	<td>001</td>			<!-- ISA_INPUT_CORR_DEMUX_SEL  -->
  </tr>
</table>

#### Test ID: PSYSTB_ipu6_isl_ps_rbm_1920x40_reduced_depth_12_in_16_input_dec_cmprs
**description:** Test ISA 12bit Bayer input compression.

**usecase:** stills

**compression:** (Format,     Resolution/stride, bpp/bpe)
	Input:    BAYER_GRBG, 1920x40/3840,      12/16.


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
|KERNEL_ID_SPT_PAF                     |<span style="color:red">No</span>
|KERNEL_ID_SPT_3A_STAT_AWB             |<span style="color:red">No</span>
|KERNEL_ID_SPT_3A_STAT_AF              |<span style="color:red">No</span>
|KERNEL_ID_PUT_SIS_B                   |<span style="color:green">Yes</span>
|KERNEL_ID_PUT_SIS_A                   |<span style="color:green">Yes</span>
|KERNEL_ID_PUT_IR_DEPTH                |<span style="color:red">No</span>
|KERNEL_ID_PUT_VIDEO_FULL              |<span style="color:red">No</span>
|KERNEL_ID_PUT_YUV_B                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_YUV_A                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_BAYER                   |<span style="color:green">Yes</span>

##### kernel_bitmask=0x00C2780007FF08400CFB

<table id="keb">
  <tr>
	<th><div>KERNEL_ID_GET_PAF</div></th>
	<th><div>KERNEL_ID_GET_MEDIUM</div></th>
	<th><div>KERNEL_ID_GET_SHORT</div></th>
	<th><div>KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT</div></th>
	<th><div>KERNEL_ID_SPT_PAF</div></th>
	<th><div>KERNEL_ID_SPT_3A_STAT_AWB</div></th>
	<th><div>KERNEL_ID_SPT_3A_STAT_AF</div></th>
	<th><div>KERNEL_ID_PUT_SIS_B</div></th>
	<th><div>KERNEL_ID_PUT_SIS_A</div></th>
	<th><div>KERNEL_ID_PUT_IR_DEPTH</div></th>
	<th><div>KERNEL_ID_PUT_VIDEO_FULL</div></th>
	<th><div>KERNEL_ID_PUT_YUV_B</div></th>
	<th><div>KERNEL_ID_PUT_YUV_A</div></th>
	<th><div>KERNEL_ID_PUT_BAYER</div></th>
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
  </tr>
  <tr>
	<td>0</td>			<!-- KERNEL_ID_GET_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_GET_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_GET_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_3A_STAT_AWB  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_3A_STAT_AF  -->
	<td>1</td>			<!-- KERNEL_ID_PUT_SIS_B  -->
	<td>1</td>			<!-- KERNEL_ID_PUT_SIS_A  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_IR_DEPTH  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_VIDEO_FULL  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_YUV_B  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_YUV_A  -->
	<td>1</td>			<!-- KERNEL_ID_PUT_BAYER  -->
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
	<td>1</td>			<!-- KERNEL_ID_PIFCONV_SIS_B  -->
	<td>1</td>			<!-- KERNEL_ID_PIFCONV_SIS_A  -->
	<td>1</td>			<!-- KERNEL_ID_SIS_B  -->
	<td>1</td>			<!-- KERNEL_ID_SIS_A  -->
	<td>1</td>			<!-- KERNEL_ID_STRMCROP_SIS_B  -->
	<td>1</td>			<!-- KERNEL_ID_STRMCROP_SIS_A  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_B2B  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_SIS_B  -->
	<td>1</td>			<!-- KERNEL_ID_ESPA_SIS_A  -->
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
  </tr>
</table>



##### routing_bitmap=0x12D54D4265A91AA69A645489
<table id="rbm">
  <tr>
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
	<td>01</td>			<!-- ISA_ORIG_OUT_DEMUX_SEL  -->
	<td>010</td>			<!-- B2B_MUX_SEL  -->
	<td>010</td>			<!-- LSC_DEMUX_SEL  -->
	<td>001</td>			<!-- LSC_MUX_SEL  -->
	<td>001</td>			<!-- ISA_INPUT_CORR_DEMUX_SEL  -->
  </tr>
</table>

#### Test ID: PSYSTB_ipu6_isl_ps_rbm_384x192
**description:** test stills isl ps rbm with resolution 384x192

**usecase:** stills

**sensor_type:** bayer

**ff_enabled:** gddpc_pext.dynamic, lca.grid, lca.radial, r2i_csc.csc, pcln_hdr.Linearization2_0, pcln_hdr_short.Linearization2_0, pcln_hdr_medium.Linearization2_0, sis_a, sis_b, af_statistics.awb_fr, af_statistics.y_fr, ae_statistics.ae, awb_statistics.awb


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
|KERNEL_ID_SPT_PAF                     |<span style="color:red">No</span>
|KERNEL_ID_SPT_3A_STAT_AWB             |<span style="color:red">No</span>
|KERNEL_ID_SPT_3A_STAT_AF              |<span style="color:red">No</span>
|KERNEL_ID_PUT_SIS_B                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_SIS_A                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_IR_DEPTH                |<span style="color:red">No</span>
|KERNEL_ID_PUT_VIDEO_FULL              |<span style="color:red">No</span>
|KERNEL_ID_PUT_YUV_B                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_YUV_A                   |<span style="color:red">No</span>
|KERNEL_ID_PUT_BAYER                   |<span style="color:green">Yes</span>

##### kernel_bitmask=0x00027800060408400CFB

<table id="keb">
  <tr>
	<th><div>KERNEL_ID_GET_PAF</div></th>
	<th><div>KERNEL_ID_GET_MEDIUM</div></th>
	<th><div>KERNEL_ID_GET_SHORT</div></th>
	<th><div>KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT</div></th>
	<th><div>KERNEL_ID_SPT_PAF</div></th>
	<th><div>KERNEL_ID_SPT_3A_STAT_AWB</div></th>
	<th><div>KERNEL_ID_SPT_3A_STAT_AF</div></th>
	<th><div>KERNEL_ID_PUT_SIS_B</div></th>
	<th><div>KERNEL_ID_PUT_SIS_A</div></th>
	<th><div>KERNEL_ID_PUT_IR_DEPTH</div></th>
	<th><div>KERNEL_ID_PUT_VIDEO_FULL</div></th>
	<th><div>KERNEL_ID_PUT_YUV_B</div></th>
	<th><div>KERNEL_ID_PUT_YUV_A</div></th>
	<th><div>KERNEL_ID_PUT_BAYER</div></th>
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
  </tr>
  <tr>
	<td>0</td>			<!-- KERNEL_ID_GET_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_GET_MEDIUM  -->
	<td>0</td>			<!-- KERNEL_ID_GET_SHORT  -->
	<td>0</td>			<!-- KERNEL_ID_CACHED_PARAMETER_OUT_AE_STAT  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_PAF  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_3A_STAT_AWB  -->
	<td>0</td>			<!-- KERNEL_ID_SPT_3A_STAT_AF  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_SIS_B  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_SIS_A  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_IR_DEPTH  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_VIDEO_FULL  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_YUV_B  -->
	<td>0</td>			<!-- KERNEL_ID_PUT_YUV_A  -->
	<td>1</td>			<!-- KERNEL_ID_PUT_BAYER  -->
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
  </tr>
</table>



##### routing_bitmap=0x12D54D4265A91AA69A645489
<table id="rbm">
  <tr>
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
	<td>01</td>			<!-- ISA_ORIG_OUT_DEMUX_SEL  -->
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




