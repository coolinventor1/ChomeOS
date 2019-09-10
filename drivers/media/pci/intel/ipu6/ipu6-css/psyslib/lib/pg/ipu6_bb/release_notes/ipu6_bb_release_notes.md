# IPU6 BB

![ipu6_lb](images/ipu6_bb_pg_drawing.png)

The program group consists of the following four programs:
  1. GDC-MBR program: This program is composed of two HW accelerators: GDC and MBR-GDC.
     MBR-GDC is an active device that controls DMA_HBfrX to fetch input bounding box from DDR (Din0) to GDC RF, and triggers GDC to process each block.
     GDC processes the input pixels in GDC RF and stores the output in TNR 12bit VMEM.
  2. TNR-MBR program: This program is composed of two HW accelerators: TNR and MBR-TNR.
     TNR reads data from its input memory and writes to OFS 12-bit memory. The program needs input reference frame Din1 and input
     metadata through spatial terminal SPin0. Program produces output reference frame Dout4 and output metadata SPout0.
  3. OFA Main pin program: This program process the data in the OFS 12bit VMEM and write data back to DDR in D1 out terminal buffer through DMA.
  4. OFA Display pin program: This program process the data in the OFS 12bit VMEM and write data back to DDR in D2 out terminal buffer through DMA.
  5. OFA PP pin program: This program process the data in the OFS 12bit VMEM and write data back to DDR in D3 out terminal buffer through DMA.

The Program group has the following Terminals:
  1. Six Data Terminals, one for input, one for reference input, one for each output pin and one for reference output.
  2. Two spatial terminal – one for input reference metadata (recursive similarity) and one for output reference metadata (recursive similarity)
  3. One Cached Parameter Terminal, which contains the parameters for the GDC, TNR and OFS kernels.
  4. One Program Terminal which contains the parameters for TNR.
  5. One Program Control Init Terminal, which contains the parameters prepared by program control code by FW.



#  Manifest Specification

## Terminal specification for BB OFS PG

|TYPE                 |NAME        |FORMAT                               |BPE    |SIGNEDNESS     |
|-------------------- |----------- |-------------------------------------|-------|---------------|
|Input data           |Din0        |YUV420 planar                        |8/10/12|Unsigned       |
|Output data          |Dout0       |YUV420/YUV422 variants (with tiling) |8/10/12|Unsigned       |
|Output data          |Dout1       |YUV420/YUV422 variants (with tiling) |8/10/12|Unsigned       |
|Output data          |Dout2       |YUV420/YUV422 variants (No tiling)   |8/10/12|Unsigned       |
|Input reference data |Din1        |NV12/P010/P012 (Note1, Note3)        |8/10/12|Unsigned       |
|Output reference data|Dout4       |NV12/P012/P012 (Note1, Note3)        |8/10/12|Unsigned       |
|Spatial input        |SPin0       |Note2, Note3                         |NA     |NA             |
|Spatial output       |SPout0      |Note2, Note3                         |NA     |NA             |
|Cached parameters    |Cached      |NA                                   |NA     |NA             |
|Program control init |ProgCtrlInit|NA                                   |NA     |NA             |
|Program parameters   |Program     |NA                                   |NA     |NA             |

**Note1:** Reference output (Din1) and input (Dout4) will have same resolution as at TNR output (input to OFS).


**Note2:** Spatial terminal specification (reference metadata input and output)
  - Number of sections 1
  - Element size 2 bytes
  - Compute unit per element 1
  - Max compute units per slice Grid_width * Grid_height
    - Grid width  = TNR_out_width / 4; (Luma width subsampled by 4)
    - Grid height  = TNR_out_height / 4; (Luma height subsampled by 4)
  - Stride = Grid_width * element_size
  - Section_size = Stride * grid_height



       Note: Generated terminal info matches the manifest


|Class                        |Terminal                              |Terminal<BR>Id|Format Info
|:----------------------------|:-------------------------------------|:-------------|:-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
|data_terminal                |PG_BB_TERMINAL_ID_GET                 |0             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420<BR>]<BR>max_frame_dimension={4096, 4016}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>
|data_terminal                |PG_BB_TERMINAL_ID_MAIN_OUTPUT         |1             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420,<BR>IA_CSS_DATA_FORMAT_YV12,<BR>IA_CSS_DATA_FORMAT_YUV420_LINE,<BR>IA_CSS_DATA_FORMAT_NV12,<BR>IA_CSS_DATA_FORMAT_NV12_TILEY,<BR>IA_CSS_DATA_FORMAT_NV21,<BR>IA_CSS_DATA_FORMAT_YUYV,<BR>IA_CSS_DATA_FORMAT_NV16,<BR>IA_CSS_DATA_FORMAT_NV61,<BR>IA_CSS_DATA_FORMAT_P010,<BR>IA_CSS_DATA_FORMAT_P016,<BR>IA_CSS_DATA_FORMAT_P010_TILEY,<BR>IA_CSS_DATA_FORMAT_P016_TILEY,<BR>IA_CSS_DATA_FORMAT_P010_MSB,<BR>IA_CSS_DATA_FORMAT_P016_MSB,<BR>IA_CSS_DATA_FORMAT_P010_MSB_TILEY,<BR>IA_CSS_DATA_FORMAT_P016_MSB_TILEY<BR>]<BR>max_frame_dimension={4096, 4016}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YV12**<BR>12 bit YUV 420, Y, V, U 3-plane (8 bit per element)(TBD:Check)<BR>plane = Y<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YUV420_LINE**<BR>Bpp bit (NV12) YUV 420, Y, UV 2-plane derived 3-line, 2-Y, 1-UV (Bpp/1.5 bpe): M420 format<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12_TILEY**<BR>12 bit YUV 420, Intel proprietary tiled format, TileY<BR> bpp = 12<BR> bpe = **/**<BR>signed = yes<BR><BR>For:**IA_CSS_DATA_FORMAT_NV21**<BR>12 bit YUV 420, Y, VU 2-plane  (8 bit per element)<BR>plane = Y<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YUYV**<BR>16 bit YUV 422, YUYV 1-plane interleaved  (8 bit per element)<BR> bpp = 16<BR> bpe = **/**<BR>signed = yes<BR><BR>For:**IA_CSS_DATA_FORMAT_NV16**<BR>16 bit YUV 422, Y, UV 2-plane  (8 bit per element)<BR>plane = Y<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV61**<BR>16 bit YUV 422, Y, VU 2-plane  (8 bit per element)<BR>plane = Y<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR>plane = VU<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_P010**<BR>Y samples appear first in the memory. All Y samples are array of WORDs;<BR>even number of lines ;<BR>Surface stride can be larger than the width of Y plane.<BR>This array is followed immediately by chroma array.<BR>Chroma array is an array of WORDs, with interleaved U/V samples.<BR>If the interleaved U/V plane is addresses as an * array of DWORDs,<BR>the least significant word contains U sample. The stride of the<BR>interleaved U/V plane is equal to Y plane. 10 bit LSB-aligned data.<BR><BR>For:**IA_CSS_DATA_FORMAT_P016**<BR>P016/P012 Y samples appear first in the memory.<BR>All Y samples are array of WORDs;<BR>even number of lines ;<BR>Surface stride can be larger than the width of Y plane.<BR>This array is followed immediately by chroma array.<BR>Chroma array is an array of WORDs, with interleaved U/V samples.<BR>If the interleaved U/V plane is addresses as an * array of DWORDs,<BR>the least significant word contains U sample. The stride of the<BR>interleaved U/V plane is equal to Y plane. 12 bit LSB-aligned data.<BR><BR>For:**IA_CSS_DATA_FORMAT_P010_TILEY**<BR>TILEY representation of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_TILEY**<BR>TILEY representation of P016<BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB**<BR>MSB aligned version of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB**<BR>MSB aligned version of P016<BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB_TILEY**<BR>TILEY representation of P010 MSB aligned<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB_TILEY**<BR>TILEY representation of P016 MSB aligned<BR>
|data_terminal                |PG_BB_TERMINAL_ID_DISPLAY_OUTPUT      |2             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420,<BR>IA_CSS_DATA_FORMAT_YV12,<BR>IA_CSS_DATA_FORMAT_YUV420_LINE,<BR>IA_CSS_DATA_FORMAT_NV12,<BR>IA_CSS_DATA_FORMAT_NV12_TILEY,<BR>IA_CSS_DATA_FORMAT_NV21,<BR>IA_CSS_DATA_FORMAT_YUYV,<BR>IA_CSS_DATA_FORMAT_NV16,<BR>IA_CSS_DATA_FORMAT_NV61,<BR>IA_CSS_DATA_FORMAT_P010,<BR>IA_CSS_DATA_FORMAT_P016,<BR>IA_CSS_DATA_FORMAT_P010_TILEY,<BR>IA_CSS_DATA_FORMAT_P016_TILEY,<BR>IA_CSS_DATA_FORMAT_P010_MSB,<BR>IA_CSS_DATA_FORMAT_P016_MSB,<BR>IA_CSS_DATA_FORMAT_P010_MSB_TILEY,<BR>IA_CSS_DATA_FORMAT_P016_MSB_TILEY<BR>]<BR>max_frame_dimension={4096, 4016}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YV12**<BR>12 bit YUV 420, Y, V, U 3-plane (8 bit per element)(TBD:Check)<BR>plane = Y<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YUV420_LINE**<BR>Bpp bit (NV12) YUV 420, Y, UV 2-plane derived 3-line, 2-Y, 1-UV (Bpp/1.5 bpe): M420 format<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12_TILEY**<BR>12 bit YUV 420, Intel proprietary tiled format, TileY<BR> bpp = 12<BR> bpe = **/**<BR>signed = yes<BR><BR>For:**IA_CSS_DATA_FORMAT_NV21**<BR>12 bit YUV 420, Y, VU 2-plane  (8 bit per element)<BR>plane = Y<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YUYV**<BR>16 bit YUV 422, YUYV 1-plane interleaved  (8 bit per element)<BR> bpp = 16<BR> bpe = **/**<BR>signed = yes<BR><BR>For:**IA_CSS_DATA_FORMAT_NV16**<BR>16 bit YUV 422, Y, UV 2-plane  (8 bit per element)<BR>plane = Y<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV61**<BR>16 bit YUV 422, Y, VU 2-plane  (8 bit per element)<BR>plane = Y<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR>plane = VU<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_P010**<BR>Y samples appear first in the memory. All Y samples are array of WORDs;<BR>even number of lines ;<BR>Surface stride can be larger than the width of Y plane.<BR>This array is followed immediately by chroma array.<BR>Chroma array is an array of WORDs, with interleaved U/V samples.<BR>If the interleaved U/V plane is addresses as an * array of DWORDs,<BR>the least significant word contains U sample. The stride of the<BR>interleaved U/V plane is equal to Y plane. 10 bit LSB-aligned data.<BR><BR>For:**IA_CSS_DATA_FORMAT_P016**<BR>P016/P012 Y samples appear first in the memory.<BR>All Y samples are array of WORDs;<BR>even number of lines ;<BR>Surface stride can be larger than the width of Y plane.<BR>This array is followed immediately by chroma array.<BR>Chroma array is an array of WORDs, with interleaved U/V samples.<BR>If the interleaved U/V plane is addresses as an * array of DWORDs,<BR>the least significant word contains U sample. The stride of the<BR>interleaved U/V plane is equal to Y plane. 12 bit LSB-aligned data.<BR><BR>For:**IA_CSS_DATA_FORMAT_P010_TILEY**<BR>TILEY representation of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_TILEY**<BR>TILEY representation of P016<BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB**<BR>MSB aligned version of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB**<BR>MSB aligned version of P016<BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB_TILEY**<BR>TILEY representation of P010 MSB aligned<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB_TILEY**<BR>TILEY representation of P016 MSB aligned<BR>
|data_terminal                |PG_BB_TERMINAL_ID_PP_OUTPUT           |3             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420,<BR>IA_CSS_DATA_FORMAT_YV12,<BR>IA_CSS_DATA_FORMAT_YUV420_LINE,<BR>IA_CSS_DATA_FORMAT_NV12,<BR>IA_CSS_DATA_FORMAT_NV21,<BR>IA_CSS_DATA_FORMAT_P010,<BR>IA_CSS_DATA_FORMAT_P016,<BR>IA_CSS_DATA_FORMAT_P010_MSB,<BR>IA_CSS_DATA_FORMAT_P016_MSB<BR>]<BR>max_frame_dimension={1920, 1080}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YV12**<BR>12 bit YUV 420, Y, V, U 3-plane (8 bit per element)(TBD:Check)<BR>plane = Y<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YUV420_LINE**<BR>Bpp bit (NV12) YUV 420, Y, UV 2-plane derived 3-line, 2-Y, 1-UV (Bpp/1.5 bpe): M420 format<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV21**<BR>12 bit YUV 420, Y, VU 2-plane  (8 bit per element)<BR>plane = Y<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_P010**<BR>Y samples appear first in the memory. All Y samples are array of WORDs;<BR>even number of lines ;<BR>Surface stride can be larger than the width of Y plane.<BR>This array is followed immediately by chroma array.<BR>Chroma array is an array of WORDs, with interleaved U/V samples.<BR>If the interleaved U/V plane is addresses as an * array of DWORDs,<BR>the least significant word contains U sample. The stride of the<BR>interleaved U/V plane is equal to Y plane. 10 bit LSB-aligned data.<BR><BR>For:**IA_CSS_DATA_FORMAT_P016**<BR>P016/P012 Y samples appear first in the memory.<BR>All Y samples are array of WORDs;<BR>even number of lines ;<BR>Surface stride can be larger than the width of Y plane.<BR>This array is followed immediately by chroma array.<BR>Chroma array is an array of WORDs, with interleaved U/V samples.<BR>If the interleaved U/V plane is addresses as an * array of DWORDs,<BR>the least significant word contains U sample. The stride of the<BR>interleaved U/V plane is equal to Y plane. 12 bit LSB-aligned data.<BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB**<BR>MSB aligned version of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB**<BR>MSB aligned version of P016<BR>
|data_terminal                |PG_BB_TERMINAL_ID_TNR_REF_IN          |4             |formats = [<BR>IA_CSS_DATA_FORMAT_NV12,<BR>IA_CSS_DATA_FORMAT_P010_MSB,<BR>IA_CSS_DATA_FORMAT_P016_MSB<BR>]<BR>max_frame_dimension={4096, 2304}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB**<BR>MSB aligned version of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB**<BR>MSB aligned version of P016<BR>
|spatial_param_terminal       |PG_BB_TERMINAL_ID_TNR_RECSIM_IN       |5             |<BR>max_frame_dimension={1024, 576}<BR>min_frame_dimension={64, 32}<BR>max_fragment_dimension={1024, 576}<BR>min_fragment_dimension={64, 32}
|data_terminal                |PG_BB_TERMINAL_ID_TNR_REF_OUT         |6             |formats = [<BR>IA_CSS_DATA_FORMAT_NV12,<BR>IA_CSS_DATA_FORMAT_P010_MSB,<BR>IA_CSS_DATA_FORMAT_P016_MSB<BR>]<BR>max_frame_dimension={4096, 2304}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB**<BR>MSB aligned version of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB**<BR>MSB aligned version of P016<BR>
|spatial_param_terminal       |PG_BB_TERMINAL_ID_TNR_RECSIM_OUT      |7             |<BR>max_frame_dimension={1024, 576}<BR>min_frame_dimension={64, 32}<BR>max_fragment_dimension={1024, 576}<BR>min_fragment_dimension={64, 32}
|program_control_init_terminal|PG_BB_TERMINAL_ID_PROGRAM_CONTROL_INIT|8             | /
|param_terminal               |PG_BB_TERMINAL_ID_CACHED_PARAMETER_IN |9             | /
|program_terminal             |PG_BB_TERMINAL_ID_PROGRAM_INIT        |10            | /




# Identifiers within program group

The listings below show the identifiers for the kernels, terminals and programs.

##  Program Group Kernel ID's
The kernels enabled for each program group are specified in the program group manifest. The listings below show the identifiers for the kernels, terminals and programs.

|Order|Kernel                             |    Id
|----:|:----------------------------------|-----:
|    0|undefined                          |     0
|    1|PG_BB_KERNEL_ID_PIN_MAIN_OFS_OF0   |     1
|    2|PG_BB_KERNEL_ID_PIN_DISPLAY_OFS_OF1|     2
|    3|PG_BB_KERNEL_ID_PIN_PP_OFS_OF2     |     3
|    4|PG_BB_KERNEL_ID_TNR_MBR_KER        |     4
|    5|PG_BB_KERNEL_ID_GET                |     5
|    6|PG_BB_KERNEL_ID_MAIN_OUTPUT        |     6
|    7|PG_BB_KERNEL_ID_DISPLAY_OUTPUT     |     7
|    8|PG_BB_KERNEL_ID_PP_OUTPUT          |     8
|    9|PG_BB_KERNEL_ID_TNR_REF_IN         |     9
|   10|PG_BB_KERNEL_ID_TNR_RECSIM_IN      |    10
|   11|PG_BB_KERNEL_ID_TNR_REF_OUT        |    11
|   12|PG_BB_KERNEL_ID_TNR_RECSIM_OUT     |    12


##  Terminal ID's

|Order|Terminal                              |Terminal<BR>Id|Class
|----:|:-------------------------------------|-------------:|:----------------------------
|    0|PG_BB_TERMINAL_ID_GET                 |             0|data_terminal
|    1|PG_BB_TERMINAL_ID_MAIN_OUTPUT         |             1|data_terminal
|    2|PG_BB_TERMINAL_ID_DISPLAY_OUTPUT      |             2|data_terminal
|    3|PG_BB_TERMINAL_ID_PP_OUTPUT           |             3|data_terminal
|    4|PG_BB_TERMINAL_ID_TNR_REF_IN          |             4|data_terminal
|    5|PG_BB_TERMINAL_ID_TNR_RECSIM_IN       |             5|spatial_param_terminal
|    6|PG_BB_TERMINAL_ID_TNR_REF_OUT         |             6|data_terminal
|    7|PG_BB_TERMINAL_ID_TNR_RECSIM_OUT      |             7|spatial_param_terminal
|    8|PG_BB_TERMINAL_ID_PROGRAM_CONTROL_INIT|             8|program_control_init_terminal
|    9|PG_BB_TERMINAL_ID_CACHED_PARAMETER_IN |             9|param_terminal
|   10|PG_BB_TERMINAL_ID_PROGRAM_INIT        |            10|program_terminal



---------------------------------
# Parameter sections

## Parameter sections
### CACHED PARAMETER TERMINAL SECTIONS

Terminal ID = 9

|Type                                              |  Size|param id                                           |kernel id|region id
|:-------------------------------------------------|-----:|:--------------------------------------------------|--------:|--------:
|struct nci_gdc_homography                         |   684|GDC_MBR_GDC_MBR_KER_CACHEDIN0_ID                   |        0|        0
|struct nci_gdc_chan_cached                        |    12|GDC_MBR_GDC_MBR_KER_CACHEDIN1_ID                   |        0|        1
|struct nci_gdc_chan_cached                        |    12|GDC_MBR_GDC_MBR_KER_CACHEDIN2_ID                   |        0|        2
|struct nci_gdc_chan_cached                        |    12|GDC_MBR_GDC_MBR_KER_CACHEDIN3_ID                   |        0|        3
|struct nci_gdc_datapath_lut                       |  4096|GDC_MBR_GDC_MBR_KER_CACHEDIN4_ID                   |        0|        4
|struct nci_gdc_ldc_dewarping_lut                  |  1024|GDC_MBR_GDC_MBR_KER_CACHEDIN5_ID                   |        0|        5
|struct nci_gdc_wfov                               |   148|GDC_MBR_GDC_MBR_KER_CACHEDIN6_ID                   |        0|        6
|struct ofs_formatter_shared_section               |    20|PIN_MAIN_OFS_OF0_FORMATTER_SHARED_SECTION_ID       |        1|        0
|struct ofs_formatter_pin_config_section           |    20|PIN_MAIN_OFS_OF0_FORMATTER_PIN_CONFIG_SECTION_ID   |        1|        1
|struct ofs_formatter_pin_config_section           |    20|PIN_DISPLAY_OFS_OF1_FORMATTER_PIN_CONFIG_SECTION_ID|        2|        0
|struct ofs_scaler_private_lut                     |   256|PIN_DISPLAY_OFS_OF1_SCALER_PRIVATE_LUT_ID          |        2|        1
|struct ofs_formatter_pin_config_section           |    20|PIN_PP_OFS_OF2_FORMATTER_PIN_CONFIG_SECTION_ID     |        3|        0
|struct ofs_scaler_private_lut                     |   256|PIN_PP_OFS_OF2_SCALER_PRIVATE_LUT_ID               |        3|        1
|struct bb_ff_tnr_top_param_in_terminal_section_0_t|  2016|TNR_MBR_TNR_MBR_KER_CACHED0_ID                     |        4|        0
|struct bb_ff_tnr_top_param_in_terminal_section_1_t|    36|TNR_MBR_TNR_MBR_KER_CACHED1_ID                     |        4|        1
|struct bb_ff_tnr_top_param_in_terminal_section_2_t|   596|TNR_MBR_TNR_MBR_KER_CACHED2_ID                     |        4|        2
|struct bb_ff_tnr_top_param_in_terminal_section_3_t|   440|TNR_MBR_TNR_MBR_KER_CACHED3_ID                     |        4|        3



### CACHED PARAMETER OUT TERMINAL SECTIONS



### PROGRAM INIT TERMINAL SECTIONS

Terminal ID = 10

|Type                                             |  Size|param id                                         |kernel id|region id
|:------------------------------------------------|-----:|:------------------------------------------------|--------:|--------:
|struct ofs_scaler_private_mode_config            |    92|PIN_DISPLAY_OFS_OF1_SCALER_PRIVATE_MODE_CONFIG_ID|        2|        0
|struct ofs_scaler_private_mode_config            |    92|PIN_PP_OFS_OF2_SCALER_PRIVATE_MODE_CONFIG_ID     |        3|        0
|struct bb_ff_tnr_top_program_terminal_section_0_t|    24|TNR_MBR_TNR_MBR_KER_PROGINIT0_ID                 |        4|        0
|struct bb_ff_tnr_top_program_terminal_section_1_t|     8|TNR_MBR_TNR_MBR_KER_PROGINIT1_ID                 |        4|        1



# Compression

The PG supports compression of frames that are read or written from/to DDR, in the following cases:

For the input terminal, compression is supported for the GDC for the following configurations:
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


For the output terminals, compression is supported for the OFS for the following configurations:
Format: NV12-linear
Precision: 8 bits
Frame BPP: 12 bits
Planar BPE: 8 bits
Stride alignment: a multiple of 128 bytes.
Buffer height alignment: 2

Format: NV12-Tile-Y
Precision: 8 bits
Frame BPP: 12 bits
Planar BPE: 8 bits
Stride alignment: a multiple of 64 bytes.
Buffer height alignment: 8

Format: P010-MSB-TileY
Precision: 10 bits (MSB aligned)
Frame BPP: 15 bits
Planar BPE: 16 bits
Stride alignment: a multiple of 64 bytes.
Buffer height alignment: 8

Format: P016-MSB-TileY
Precision: 12 bits (MSB aligned)
Frame BPP: 18 bits
Planar BPE: 16 bits
Stride alignment: a multiple of 64 bytes.
Buffer height alignment: 8

Compression is only supported on the Main and Display pins (not supported on PP pin).

For the TNR, compression is supported for both input and output terminals.
In order for the compression to work, both terminals need to be configured as "compressed".
The following configurations are supported for both terminals:
Format: NV12-linear
Precision: 8 bits
Frame BPP: 12 bits
Planar BPE: 8 bits
Stride alignment: a multiple of 128 bytes.
Buffer height alignment: 4

Format: P010-MSB
Precision: 10 bits (MSB aligned)
Frame BPP: 15 bits
Planar BPE: 16 bits
Stride alignment: a multiple of 128 bytes.
Buffer height alignment: 4

Format: P016-MSB
Precision: 12 bits (MSB aligned)
Frame BPP: 18 bits
Planar BPE: 16 bits
Stride alignment: a multiple of 128 bytes.
Buffer height alignment: 4

Please note that for the GDC input terminal, 10/12 bits pixles must be MSB-aligned, even though this is not implied by the frame format.
If the pixels are not MSB-aligned, the DEC400 decompresison will not restore the original frame and thus OFS output will be corrupted.

In case compression is enabled in the terminal for a configuration that does not meet
the above constraints, the HW will not be configured to enable compression (system may hang).

Compression for TNR and OFS/P-010 format will be added in the future but are currently not supported.

In order to enable compression the following needs to be done:
-	The is_compressed field in the terminal descriptor of the terminal, should be set to 1
	in order to enable compression for this terminal (if supported) and to 0,
	in order to disable compression for this terminal (for TNR, both terminals should have the same configuration).
-	The DEC400 compressor requires an additional buffer to store compression meta-data,
	that is referred to as Tile-Status (TS) buffer.

Such a buffer should be allocated for each image plane and should start in an address that is 4K-aligned
and be aligned to 4K size.
The ts_offsets field of the terminal should contain the offset between the TS buffer address and
the image base address (for each valid plane).
The TS buffer sizes and other parameters per plane can be obtained for firmware testing by calling
ia_css_psys_cmprs_mem_constraints inside nci_dec400_util.h (or this can be used as reference).

For the input terminals:
-	The image in DDR must be in a compressed form, if compression is enabled.
-	The TS buffers must contain valid information per plain (this TS information is generated by the PSYS (PSA),
	when compression is enabled there).

For the output terminals:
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

For the input terminals:
Format: YUV420:
Y-plane:
tile_size = 256 (bytes)
TILE_STATUS_BITS = 2
U/V-plane:
tile_size = 128 (bytes)
TILE_STATUS_BITS = 1

For the output terminal:
Format: NV12-linear:
For both planes:
tile_size = 128 (bytes)
TILE_STATUS_BITS = 1

Format: NV12-TileY, P010-MSB-TileY, P016-MSB-TileY:
For both planes:
tile_size = 256 (bytes)
TILE_STATUS_BITS = 8

For TNR terminals (both input and output):
Format: NV12-linear, P010-MSB, P016-MSB:
Y-plane:
tile_size = 512 (bytes)
TILE_STATUS_BITS = 4
U/V-plane:
tile_size = 256 (bytes)
TILE_STATUS_BITS = 2

planar_tile_status_size = ciel_div((height * stride / tile_size) * TILE_STATUS_BITS), 8)
aligned_planar_tile_status_size = 4k_alignment(planar_tile_status_size)
Aligning the planar_tile_status_size is a simple way to guarantee the 4k alignment of the start of each following planar tile status buffer.
The aggregate tile status buffer size for all planes will then be the sum of the aligned_planar_tile_status_size for each plane.

## Kernel User Parameters

### PG_BB_KERNEL_ID_GDC_MBR_KER

```cpp
   struct ia_css_kup_gdc_mbr
   {
     uint32_t input_bpp;                    /* Bits per element at the input of GDC */
     uint32_t output_bpp;                   /* Bits per element at the output of GDC.  */
     uint32_t operation_0;                  /* 1st operation performed on input pixels.  */
     uint32_t operation_1;                  /* 2nd operation performed on input pixels. */
     uint32_t operation_2;                  /* 3rd operation performed on input pixels. */
     uint32_t processing_mode;              /* Specify whether it is Tetragon, LDC/Homography, or WFOV mode */
     uint32_t filter_padding;               /* Number of elements that the MBR adds based on GDC interpolation type */
     uint32_t erosion_level;                /* Maximum adaptiveness of GDC block size processing */
     uint32_t output_block_width_exp;       /* GDC output block width expressed as an exponent of 2. */
     uint32_t output_block_height_exp;      /* GDC output block height expressed as an exponent of 2. */
     uint32_t output_fragment_width;        /* Output fragment width of GDC (in elements - real dimension) */
     uint32_t output_fragment_height;       /* Output fragment height of GDC (in lines - real dimension) */
     uint32_t start_block_idx_x;            /* Horizontal index of the first block to be processed */
     uint32_t start_block_idx_y;            /* Vertical index of the first block to be processed */
   };

```


### PG_BB_KERNEL_ID_PIN_MAIN_OFS_OF0

```cpp
struct ia_css_kup_ofs
{
    uint32_t crop_top;            /* Cropper top pixel coordinate for main pin */
    uint32_t crop_left;           /* Cropper left pixel coordinate for main pin */
    uint32_t input_width;         /* Output formatter input width for main pin */
    uint32_t input_height;        /* Output formatter input height for main pin */
    uint32_t is_scaling;          /* Ignored for OF0 since this is main pin */
};
```


### PG_BB_KERNEL_ID_PIN_MAIN_OFS_OF1
```cpp
struct ia_css_kup_ofs
{
    uint32_t crop_top;             /* Cropper top pixel coordinate for display pin */
    uint32_t crop_left;            /* Cropper left pixel coordinate for display pin */
    uint32_t input_width;          /* Output formatter input width for display pin (After scaler) */
    uint32_t input_height;         /* Output formatter input height for display pin (After scaler) */
    uint32_t is_scaling;           /* =1 if scaling is enabled for display pin */
};
```


### PG_BB_KERNEL_ID_PIN_MAIN_OFS_OF2

```cpp
struct ia_css_kup_ofs
{
    uint32_t crop_top;             /* Cropper top pixel coordinate for post processing pin */
    uint32_t crop_left;            /* Cropper left pixel coordinate for post processing pin */
    uint32_t input_width;          /* Output formatter input width for post processing pin (After scaler) */
    uint32_t input_height;         /* Output formatter input height for post processing pin (After scaler) */
    uint32_t is_scaling;           /* =1 if scaling is enabled for post processing pin */
};
```


# Routing Info

## Routing Bitmap Overview
| Order|Sub system<BR>(where the mux is located)|Sub system<BR>ID|Mux id<BR>Description|Mux<BR>ID|Offset<BR>[bits]|Length<BR>ID|Description
|-----:|:---------------------------------------|---------------:|--------------------:|--------:|---------------:|-----------:|:----------


- <span style="color:red">**Note**: Not implemented yet.</span>



## Kernel Enable Bitmap (KEB)

FW supports the following uses case:

### TNR intra-frame operation with reference input and output terminals disabled.

This mode will be used in the still flow.

|Kernel ID                           | Enabled    |
|------------------------------------|------------|
|PG_BB_KERNEL_ID_GDC_MBR_KER         | 1          |
|PG_BB_KERNEL_ID_PIN_MAIN_OFS_OF0    | 1          |
|PG_BB_KERNEL_ID_PIN_DISPLAY_OFS_OF1 | 1          |
|PG_BB_KERNEL_ID_PIN_PP_OFS_OF2      | 1          |
|PG_BB_KERNEL_ID_TNR_MBR_KER         | 1          |
|PG_BB_KERNEL_ID_GET                 | 1          |
|PG_BB_KERNEL_ID_MAIN_OUTPUT         | 1          |
|PG_BB_KERNEL_ID_DISPLAY_OUTPUT      | 1          |
|PG_BB_KERNEL_ID_PP_OUTPUT           | 1          |
|PG_BB_KERNEL_ID_TNR_REF_IN,         | 0          |
|PG_BB_KERNEL_ID_TNR_RECSIM_IN,      | 0          |
|PG_BB_KERNEL_ID_TNR_REF_OUT,        | 0          |
|PG_BB_KERNEL_ID_TNR_RECSIM_OUT,     | 0          |
|PG_BB_KERNEL_ID_PROGRAM_CONTROL_INIT| 1          |

> **KEB = 0x21FF**

### TNR with reference input suppresed and reference output enabled.
This mode will be used for the first frame in the video flow.

|Kernel ID                           | Enabled    |
|------------------------------------|------------|
|PG_BB_KERNEL_ID_GDC_MBR_KER         | 1          |
|PG_BB_KERNEL_ID_PIN_MAIN_OFS_OF0    | 1          |
|PG_BB_KERNEL_ID_PIN_DISPLAY_OFS_OF1 | 1          |
|PG_BB_KERNEL_ID_PIN_PP_OFS_OF2      | 1          |
|PG_BB_KERNEL_ID_TNR_MBR_KER         | 1          |
|PG_BB_KERNEL_ID_GET                 | 1          |
|PG_BB_KERNEL_ID_MAIN_OUTPUT         | 1          |
|PG_BB_KERNEL_ID_DISPLAY_OUTPUT      | 1          |
|PG_BB_KERNEL_ID_PP_OUTPUT           | 1          |
|PG_BB_KERNEL_ID_TNR_REF_IN,         | 0          |
|PG_BB_KERNEL_ID_TNR_RECSIM_IN,      | 0          |
|PG_BB_KERNEL_ID_TNR_REF_OUT,        | 1          |
|PG_BB_KERNEL_ID_TNR_RECSIM_OUT,     | 1          |
|PG_BB_KERNEL_ID_PROGRAM_CONTROL_INIT| 1          |

> **KEB = 0x39FF**

### TNR temporal with both reference input and output enabled.
This is the normal mode for video flow.

|Kernel ID                           | Enabled    |
|------------------------------------|------------|
|PG_BB_KERNEL_ID_GDC_MBR_KER         | 1          |
|PG_BB_KERNEL_ID_PIN_MAIN_OFS_OF0    | 1          |
|PG_BB_KERNEL_ID_PIN_DISPLAY_OFS_OF1 | 1          |
|PG_BB_KERNEL_ID_PIN_PP_OFS_OF2      | 1          |
|PG_BB_KERNEL_ID_TNR_MBR_KER         | 1          |
|PG_BB_KERNEL_ID_GET                 | 1          |
|PG_BB_KERNEL_ID_MAIN_OUTPUT         | 1          |
|PG_BB_KERNEL_ID_DISPLAY_OUTPUT      | 1          |
|PG_BB_KERNEL_ID_PP_OUTPUT           | 1          |
|PG_BB_KERNEL_ID_TNR_REF_IN,         | 1          |
|PG_BB_KERNEL_ID_TNR_RECSIM_IN,      | 1          |
|PG_BB_KERNEL_ID_TNR_REF_OUT,        | 1          |
|PG_BB_KERNEL_ID_TNR_RECSIM_OUT,     | 1          |
|PG_BB_KERNEL_ID_PROGRAM_CONTROL_INIT| 1          |

> **KEB = 0x3FFF**

### TNR with suppressed reference output.
If the reference output is not required.

|Kernel ID                           | Enabled    |
|------------------------------------|------------|
|PG_BB_KERNEL_ID_GDC_MBR_KER         | 1          |
|PG_BB_KERNEL_ID_PIN_MAIN_OFS_OF0    | 1          |
|PG_BB_KERNEL_ID_PIN_DISPLAY_OFS_OF1 | 1          |
|PG_BB_KERNEL_ID_PIN_PP_OFS_OF2      | 1          |
|PG_BB_KERNEL_ID_TNR_MBR_KER         | 1          |
|PG_BB_KERNEL_ID_GET                 | 1          |
|PG_BB_KERNEL_ID_MAIN_OUTPUT         | 1          |
|PG_BB_KERNEL_ID_DISPLAY_OUTPUT      | 1          |
|PG_BB_KERNEL_ID_PP_OUTPUT           | 1          |
|PG_BB_KERNEL_ID_TNR_REF_IN,         | 1          |
|PG_BB_KERNEL_ID_TNR_RECSIM_IN,      | 1          |
|PG_BB_KERNEL_ID_TNR_REF_OUT,        | 0          |
|PG_BB_KERNEL_ID_TNR_RECSIM_OUT,     | 0          |
|PG_BB_KERNEL_ID_PROGRAM_CONTROL_INIT| 1          |

> **KEB = 0x17FF**

### Additionally indivitual OFS pin can be disabled by clearing the corresponding bits in the KEB.
For example, the following KEB can be used to disable the main and post processing pins.

|Kernel ID                           | Enabled    |
|------------------------------------|------------|
|PG_BB_KERNEL_ID_GDC_MBR_KER         | 1          |
|PG_BB_KERNEL_ID_PIN_MAIN_OFS_OF0    | 0          |
|PG_BB_KERNEL_ID_PIN_DISPLAY_OFS_OF1 | 1          |
|PG_BB_KERNEL_ID_PIN_PP_OFS_OF2      | 0          |
|PG_BB_KERNEL_ID_TNR_MBR_KER         | 1          |
|PG_BB_KERNEL_ID_GET                 | 1          |
|PG_BB_KERNEL_ID_MAIN_OUTPUT         | 0          |
|PG_BB_KERNEL_ID_DISPLAY_OUTPUT      | 1          |
|PG_BB_KERNEL_ID_PP_OUTPUT           | 0          |
|PG_BB_KERNEL_ID_TNR_REF_IN,         | 1          |
|PG_BB_KERNEL_ID_TNR_RECSIM_IN,      | 1          |
|PG_BB_KERNEL_ID_TNR_REF_OUT,        | 1          |
|PG_BB_KERNEL_ID_TNR_RECSIM_OUT,     | 1          |
|PG_BB_KERNEL_ID_PROGRAM_CONTROL_INIT| 1          |

> **KEB = 0x3EB5**


# Known Limitations

- Due to HW limitations, GDC output block size is fixed to 128x32.
- Supports only static disabalement of pins (by disabling the pin in KEB and the associated terminal)
- Due to a bug in GDC HSS model, WFOV feature is only supported on FPGA but not on Hive simulator

## Routing use cases

#### Test ID: PSYSTB_ipu6_bb_tnr_video_frame_0_640x480_dec_cmprs
**description:** Test 8bit TNR output compression (first frame).

**usecase:** video

**ff_enabled:** GDC, TNR, OFS

**compression:** (Format, Resolution/stride, bpp/bpe)
	Output:   NV12,   640x448/640,       8/8.


|Inputs       |Active
|:------------|---:
|KERNEL_ID_GET|<span style="color:green">Yes</span>

<br></br>

|Outputs                 |Active
|:-----------------------|---:
|KERNEL_ID_TNR_RECSIM_OUT|<span style="color:red">No</span>
|KERNEL_ID_TNR_REF_OUT   |<span style="color:red">No</span>
|KERNEL_ID_PP_OUTPUT     |<span style="color:green">Yes</span>
|KERNEL_ID_DISPLAY_OUTPUT|<span style="color:green">Yes</span>
|KERNEL_ID_MAIN_OUTPUT   |<span style="color:green">Yes</span>

##### kernel_bitmask=0x39FF

<table id="keb">
  <tr>
	<th><div>KERNEL_ID_PROGRAM_CONTROL_INIT</div></th>
	<th><div>KERNEL_ID_TNR_RECSIM_OUT</div></th>
	<th><div>KERNEL_ID_TNR_REF_OUT</div></th>
	<th><div>KERNEL_ID_TNR_RECSIM_IN</div></th>
	<th><div>KERNEL_ID_TNR_REF_IN</div></th>
	<th><div>KERNEL_ID_PP_OUTPUT</div></th>
	<th><div>KERNEL_ID_DISPLAY_OUTPUT</div></th>
	<th><div>KERNEL_ID_MAIN_OUTPUT</div></th>
	<th><div>KERNEL_ID_GET</div></th>
	<th><div>KERNEL_ID_TNR_MBR_KER</div></th>
	<th><div>KERNEL_ID_PIN_PP_OFS_OF2</div></th>
	<th><div>KERNEL_ID_PIN_DISPLAY_OFS_OF1</div></th>
	<th><div>KERNEL_ID_PIN_MAIN_OFS_OF0</div></th>
	<th><div>KERNEL_ID_GDC_MBR_KER</div></th>
  </tr>
  <tr>
	<td>1</td>			<!-- KERNEL_ID_PROGRAM_CONTROL_INIT  -->
	<td>0</td>			<!-- KERNEL_ID_TNR_RECSIM_OUT  -->
	<td>0</td>			<!-- KERNEL_ID_TNR_REF_OUT  -->
	<td>0</td>			<!-- KERNEL_ID_TNR_RECSIM_IN  -->
	<td>0</td>			<!-- KERNEL_ID_TNR_REF_IN  -->
	<td>1</td>			<!-- KERNEL_ID_PP_OUTPUT  -->
	<td>1</td>			<!-- KERNEL_ID_DISPLAY_OUTPUT  -->
	<td>1</td>			<!-- KERNEL_ID_MAIN_OUTPUT  -->
	<td>1</td>			<!-- KERNEL_ID_GET  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_MBR_KER  -->
	<td>1</td>			<!-- KERNEL_ID_PIN_PP_OFS_OF2  -->
	<td>1</td>			<!-- KERNEL_ID_PIN_DISPLAY_OFS_OF1  -->
	<td>1</td>			<!-- KERNEL_ID_PIN_MAIN_OFS_OF0  -->
	<td>1</td>			<!-- KERNEL_ID_GDC_MBR_KER  -->
  </tr>
</table>

#### Test ID: PSYSTB_ipu6_bb_tnr_video_frame_1_640x480_dec_cmprs
**description:** Test 8bit TNR input+output compression.

**usecase:** video

**ff_enabled:** GDC, TNR, OFS

**compression:** (Format, Resolution/stride, bpp/bpe)
	Input:    NV12,   640x448/640,       8/8.
	Output:   NV12,   640x448/640,       8/8.


|Inputs       |Active
|:------------|---:
|KERNEL_ID_GET|<span style="color:green">Yes</span>

<br></br>

|Outputs                 |Active
|:-----------------------|---:
|KERNEL_ID_TNR_RECSIM_OUT|<span style="color:green">Yes</span>
|KERNEL_ID_TNR_REF_OUT   |<span style="color:green">Yes</span>
|KERNEL_ID_PP_OUTPUT     |<span style="color:green">Yes</span>
|KERNEL_ID_DISPLAY_OUTPUT|<span style="color:green">Yes</span>
|KERNEL_ID_MAIN_OUTPUT   |<span style="color:green">Yes</span>

##### kernel_bitmask=0x3FFF

<table id="keb">
  <tr>
	<th><div>KERNEL_ID_PROGRAM_CONTROL_INIT</div></th>
	<th><div>KERNEL_ID_TNR_RECSIM_OUT</div></th>
	<th><div>KERNEL_ID_TNR_REF_OUT</div></th>
	<th><div>KERNEL_ID_TNR_RECSIM_IN</div></th>
	<th><div>KERNEL_ID_TNR_REF_IN</div></th>
	<th><div>KERNEL_ID_PP_OUTPUT</div></th>
	<th><div>KERNEL_ID_DISPLAY_OUTPUT</div></th>
	<th><div>KERNEL_ID_MAIN_OUTPUT</div></th>
	<th><div>KERNEL_ID_GET</div></th>
	<th><div>KERNEL_ID_TNR_MBR_KER</div></th>
	<th><div>KERNEL_ID_PIN_PP_OFS_OF2</div></th>
	<th><div>KERNEL_ID_PIN_DISPLAY_OFS_OF1</div></th>
	<th><div>KERNEL_ID_PIN_MAIN_OFS_OF0</div></th>
	<th><div>KERNEL_ID_GDC_MBR_KER</div></th>
  </tr>
  <tr>
	<td>1</td>			<!-- KERNEL_ID_PROGRAM_CONTROL_INIT  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_RECSIM_OUT  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_REF_OUT  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_RECSIM_IN  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_REF_IN  -->
	<td>1</td>			<!-- KERNEL_ID_PP_OUTPUT  -->
	<td>1</td>			<!-- KERNEL_ID_DISPLAY_OUTPUT  -->
	<td>1</td>			<!-- KERNEL_ID_MAIN_OUTPUT  -->
	<td>1</td>			<!-- KERNEL_ID_GET  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_MBR_KER  -->
	<td>1</td>			<!-- KERNEL_ID_PIN_PP_OFS_OF2  -->
	<td>1</td>			<!-- KERNEL_ID_PIN_DISPLAY_OFS_OF1  -->
	<td>1</td>			<!-- KERNEL_ID_PIN_MAIN_OFS_OF0  -->
	<td>1</td>			<!-- KERNEL_ID_GDC_MBR_KER  -->
  </tr>
</table>

#### Test ID: PSYSTB_ipu6_bb_tnr_video_10bit_640x480_dec_cmprs
**description:** Test TNR input+output 10bit compression.

**usecase:** video

**ff_enabled:** GDC, TNR, OFS

**compression:** (Format,   Resolution/stride, bpp/bpe)
	Input:    P010_MSB, 640x448/640,       10/16.
	Output:   P010_MSB, 640x448/640,       10/16.


|Inputs       |Active
|:------------|---:
|KERNEL_ID_GET|<span style="color:green">Yes</span>

<br></br>

|Outputs                 |Active
|:-----------------------|---:
|KERNEL_ID_TNR_RECSIM_OUT|<span style="color:green">Yes</span>
|KERNEL_ID_TNR_REF_OUT   |<span style="color:green">Yes</span>
|KERNEL_ID_PP_OUTPUT     |<span style="color:red">No</span>
|KERNEL_ID_DISPLAY_OUTPUT|<span style="color:red">No</span>
|KERNEL_ID_MAIN_OUTPUT   |<span style="color:green">Yes</span>

##### kernel_bitmask=0x3E73

<table id="keb">
  <tr>
	<th><div>KERNEL_ID_PROGRAM_CONTROL_INIT</div></th>
	<th><div>KERNEL_ID_TNR_RECSIM_OUT</div></th>
	<th><div>KERNEL_ID_TNR_REF_OUT</div></th>
	<th><div>KERNEL_ID_TNR_RECSIM_IN</div></th>
	<th><div>KERNEL_ID_TNR_REF_IN</div></th>
	<th><div>KERNEL_ID_PP_OUTPUT</div></th>
	<th><div>KERNEL_ID_DISPLAY_OUTPUT</div></th>
	<th><div>KERNEL_ID_MAIN_OUTPUT</div></th>
	<th><div>KERNEL_ID_GET</div></th>
	<th><div>KERNEL_ID_TNR_MBR_KER</div></th>
	<th><div>KERNEL_ID_PIN_PP_OFS_OF2</div></th>
	<th><div>KERNEL_ID_PIN_DISPLAY_OFS_OF1</div></th>
	<th><div>KERNEL_ID_PIN_MAIN_OFS_OF0</div></th>
	<th><div>KERNEL_ID_GDC_MBR_KER</div></th>
  </tr>
  <tr>
	<td>1</td>			<!-- KERNEL_ID_PROGRAM_CONTROL_INIT  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_RECSIM_OUT  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_REF_OUT  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_RECSIM_IN  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_REF_IN  -->
	<td>0</td>			<!-- KERNEL_ID_PP_OUTPUT  -->
	<td>0</td>			<!-- KERNEL_ID_DISPLAY_OUTPUT  -->
	<td>1</td>			<!-- KERNEL_ID_MAIN_OUTPUT  -->
	<td>1</td>			<!-- KERNEL_ID_GET  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_MBR_KER  -->
	<td>0</td>			<!-- KERNEL_ID_PIN_PP_OFS_OF2  -->
	<td>0</td>			<!-- KERNEL_ID_PIN_DISPLAY_OFS_OF1  -->
	<td>1</td>			<!-- KERNEL_ID_PIN_MAIN_OFS_OF0  -->
	<td>1</td>			<!-- KERNEL_ID_GDC_MBR_KER  -->
  </tr>
</table>

#### Test ID: PSYSTB_ipu6_bb_video_P010_TileY_MSB_640x480_dec_cmprs
**description:** Test video compressed output of P010-TileY-MSB frame from OFS main pin.

**usecase:** video

**ff_enabled:** GDC, TNR, OFS

**compression:** (Format,         Resolution/stride, bpp/bpe)
	Output:   P010_MSB_TILEY, 640x448/1280,      10/16.


|Inputs       |Active
|:------------|---:
|KERNEL_ID_GET|<span style="color:green">Yes</span>

<br></br>

|Outputs                 |Active
|:-----------------------|---:
|KERNEL_ID_TNR_RECSIM_OUT|<span style="color:green">Yes</span>
|KERNEL_ID_TNR_REF_OUT   |<span style="color:green">Yes</span>
|KERNEL_ID_PP_OUTPUT     |<span style="color:red">No</span>
|KERNEL_ID_DISPLAY_OUTPUT|<span style="color:red">No</span>
|KERNEL_ID_MAIN_OUTPUT   |<span style="color:green">Yes</span>

##### kernel_bitmask=0x3E73

<table id="keb">
  <tr>
	<th><div>KERNEL_ID_PROGRAM_CONTROL_INIT</div></th>
	<th><div>KERNEL_ID_TNR_RECSIM_OUT</div></th>
	<th><div>KERNEL_ID_TNR_REF_OUT</div></th>
	<th><div>KERNEL_ID_TNR_RECSIM_IN</div></th>
	<th><div>KERNEL_ID_TNR_REF_IN</div></th>
	<th><div>KERNEL_ID_PP_OUTPUT</div></th>
	<th><div>KERNEL_ID_DISPLAY_OUTPUT</div></th>
	<th><div>KERNEL_ID_MAIN_OUTPUT</div></th>
	<th><div>KERNEL_ID_GET</div></th>
	<th><div>KERNEL_ID_TNR_MBR_KER</div></th>
	<th><div>KERNEL_ID_PIN_PP_OFS_OF2</div></th>
	<th><div>KERNEL_ID_PIN_DISPLAY_OFS_OF1</div></th>
	<th><div>KERNEL_ID_PIN_MAIN_OFS_OF0</div></th>
	<th><div>KERNEL_ID_GDC_MBR_KER</div></th>
  </tr>
  <tr>
	<td>1</td>			<!-- KERNEL_ID_PROGRAM_CONTROL_INIT  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_RECSIM_OUT  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_REF_OUT  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_RECSIM_IN  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_REF_IN  -->
	<td>0</td>			<!-- KERNEL_ID_PP_OUTPUT  -->
	<td>0</td>			<!-- KERNEL_ID_DISPLAY_OUTPUT  -->
	<td>1</td>			<!-- KERNEL_ID_MAIN_OUTPUT  -->
	<td>1</td>			<!-- KERNEL_ID_GET  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_MBR_KER  -->
	<td>0</td>			<!-- KERNEL_ID_PIN_PP_OFS_OF2  -->
	<td>0</td>			<!-- KERNEL_ID_PIN_DISPLAY_OFS_OF1  -->
	<td>1</td>			<!-- KERNEL_ID_PIN_MAIN_OFS_OF0  -->
	<td>1</td>			<!-- KERNEL_ID_GDC_MBR_KER  -->
  </tr>
</table>

#### Test ID: PSYSTB_ipu6_bb_video_P012_TileY_MSB_640x480_dec_cmprs
**description:** Test video compressed output of P012-TileY-MSB frame from OFS main pin.

**usecase:** video

**ff_enabled:** GDC, TNR, OFS

**compression:** (Format,         Resolution/stride, bpp/bpe)
	Output:   P010_MSB_TILEY, 640x448/1280,      12/16.


|Inputs       |Active
|:------------|---:
|KERNEL_ID_GET|<span style="color:green">Yes</span>

<br></br>

|Outputs                 |Active
|:-----------------------|---:
|KERNEL_ID_TNR_RECSIM_OUT|<span style="color:green">Yes</span>
|KERNEL_ID_TNR_REF_OUT   |<span style="color:green">Yes</span>
|KERNEL_ID_PP_OUTPUT     |<span style="color:red">No</span>
|KERNEL_ID_DISPLAY_OUTPUT|<span style="color:red">No</span>
|KERNEL_ID_MAIN_OUTPUT   |<span style="color:green">Yes</span>

##### kernel_bitmask=0x3E73

<table id="keb">
  <tr>
	<th><div>KERNEL_ID_PROGRAM_CONTROL_INIT</div></th>
	<th><div>KERNEL_ID_TNR_RECSIM_OUT</div></th>
	<th><div>KERNEL_ID_TNR_REF_OUT</div></th>
	<th><div>KERNEL_ID_TNR_RECSIM_IN</div></th>
	<th><div>KERNEL_ID_TNR_REF_IN</div></th>
	<th><div>KERNEL_ID_PP_OUTPUT</div></th>
	<th><div>KERNEL_ID_DISPLAY_OUTPUT</div></th>
	<th><div>KERNEL_ID_MAIN_OUTPUT</div></th>
	<th><div>KERNEL_ID_GET</div></th>
	<th><div>KERNEL_ID_TNR_MBR_KER</div></th>
	<th><div>KERNEL_ID_PIN_PP_OFS_OF2</div></th>
	<th><div>KERNEL_ID_PIN_DISPLAY_OFS_OF1</div></th>
	<th><div>KERNEL_ID_PIN_MAIN_OFS_OF0</div></th>
	<th><div>KERNEL_ID_GDC_MBR_KER</div></th>
  </tr>
  <tr>
	<td>1</td>			<!-- KERNEL_ID_PROGRAM_CONTROL_INIT  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_RECSIM_OUT  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_REF_OUT  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_RECSIM_IN  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_REF_IN  -->
	<td>0</td>			<!-- KERNEL_ID_PP_OUTPUT  -->
	<td>0</td>			<!-- KERNEL_ID_DISPLAY_OUTPUT  -->
	<td>1</td>			<!-- KERNEL_ID_MAIN_OUTPUT  -->
	<td>1</td>			<!-- KERNEL_ID_GET  -->
	<td>1</td>			<!-- KERNEL_ID_TNR_MBR_KER  -->
	<td>0</td>			<!-- KERNEL_ID_PIN_PP_OFS_OF2  -->
	<td>0</td>			<!-- KERNEL_ID_PIN_DISPLAY_OFS_OF1  -->
	<td>1</td>			<!-- KERNEL_ID_PIN_MAIN_OFS_OF0  -->
	<td>1</td>			<!-- KERNEL_ID_GDC_MBR_KER  -->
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



