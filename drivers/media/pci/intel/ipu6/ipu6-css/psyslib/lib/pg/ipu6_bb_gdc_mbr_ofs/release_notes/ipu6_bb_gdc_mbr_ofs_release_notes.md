# IPU6 BB GDC_MBR_OFS Program Group (ipu6_bb_gdc_mbr_ofs)

## Image Pipe

![ipu6_bb_gdc_mbr_ofs](images/ipu6_bb_gdc_mbr_ofs_pg_drawing.png)

The program group consists of the following four programs:

  1. OFA Main pin program: This program process the data in the OFS 8bit VMEM and write data back to DDR in D1 out terminal buffer through DMA.
  2. OFA Display pin program: This program process the data in the OFS 8bit VMEM and write data back to DDR in D2 out terminal buffer through DMA.
  3. OFA PP pin program: This program process the data in the OFS 8bit VMEM and write data back to DDR in D3 out terminal buffer through DMA.
  4. GDC-MBR program: This program is composed of two HW accelerators: GDC and MBR-GDC. MBR-GDC is an active device that controls DMA_HBfrX to fetch input bounding box from DDR to GDC RF, and triggers GDC to process each block. GDC processes the input pixels in GDC RF and stores the output in OFS 12bit VMEM.

The Program group has the following Terminals:

  1. Four Data Terminals, one for input and one for each output pin.
  2. One Cached Parameter Terminal, which contains the parameters for the GDC and OFS kernels.
  3. One Program Control Init Terminal, which contains the parameters prepared by program control code by FW.


# Manifest Specification

## Terminal specification for BB GDC_MBR_OFS PG

|TYPE                | NAME        | FORMAT                               | BPE   | SIGNEDNESS      |
|--------------------|-------------|--------------------------------------|-------|-----------------|
|Input data          | Din0        | YUV420 planar                        |8/10/12| Unsigned        |
|Output data         | Dout0       | YUV420/YUV422 variants (with tiling) |8/10/12| Unsigned        |
|Output data         | Dout1       | YUV420/YUV422 variants (with tiling) |8/10/12| Unsigned        |
|Output data         | Dout2       | YUV420/YUV422 variants (No tiling)   |8/10/12| Unsigned        |
|Cached parameters   | Cached      | NA                                   | NA    | NA              |
|Program control init| ProgCtrlInit| NA                                   | NA    | NA              |


       Note: Generated terminal info corresponds to the generated manifest


|Class                        |Terminal                                          |Terminal<BR>Id|Format Info
|:----------------------------|:-------------------------------------------------|:-------------|:-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
|data_terminal                |PG_BB_GDC_MBR_OFS_TERMINAL_ID_GET                 |0             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420<BR>]<BR>max_frame_dimension={4096, 2160}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>
|data_terminal                |PG_BB_GDC_MBR_OFS_TERMINAL_ID_MAIN_OUTPUT         |1             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420,<BR>IA_CSS_DATA_FORMAT_YV12,<BR>IA_CSS_DATA_FORMAT_YUV420_LINE,<BR>IA_CSS_DATA_FORMAT_NV12,<BR>IA_CSS_DATA_FORMAT_NV12_TILEY,<BR>IA_CSS_DATA_FORMAT_NV21,<BR>IA_CSS_DATA_FORMAT_YUYV,<BR>IA_CSS_DATA_FORMAT_NV16,<BR>IA_CSS_DATA_FORMAT_NV61,<BR>IA_CSS_DATA_FORMAT_P010,<BR>IA_CSS_DATA_FORMAT_P016,<BR>IA_CSS_DATA_FORMAT_P010_TILEY,<BR>IA_CSS_DATA_FORMAT_P016_TILEY,<BR>IA_CSS_DATA_FORMAT_P010_MSB,<BR>IA_CSS_DATA_FORMAT_P016_MSB,<BR>IA_CSS_DATA_FORMAT_P010_MSB_TILEY,<BR>IA_CSS_DATA_FORMAT_P016_MSB_TILEY<BR>]<BR>max_frame_dimension={4096, 2160}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YV12**<BR>12 bit YUV 420, Y, V, U 3-plane (8 bit per element)(TBD:Check)<BR>plane = Y<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YUV420_LINE**<BR>Bpp bit (NV12) YUV 420, Y, UV 2-plane derived 3-line, 2-Y, 1-UV (Bpp/1.5 bpe): M420 format<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12_TILEY**<BR>12 bit YUV 420, Intel proprietary tiled format, TileY<BR> bpp = 12<BR> bpe = **/**<BR>signed = yes<BR><BR>For:**IA_CSS_DATA_FORMAT_NV21**<BR>12 bit YUV 420, Y, VU 2-plane  (8 bit per element)<BR>plane = Y<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YUYV**<BR>16 bit YUV 422, YUYV 1-plane interleaved  (8 bit per element)<BR> bpp = 16<BR> bpe = **/**<BR>signed = yes<BR><BR>For:**IA_CSS_DATA_FORMAT_NV16**<BR>16 bit YUV 422, Y, UV 2-plane  (8 bit per element)<BR>plane = Y<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV61**<BR>16 bit YUV 422, Y, VU 2-plane  (8 bit per element)<BR>plane = Y<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR>plane = VU<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_P010**<BR>Y samples appear first in the memory. All Y samples are array of WORDs;<BR>even number of lines ;<BR>Surface stride can be larger than the width of Y plane.<BR>This array is followed immediately by chroma array.<BR>Chroma array is an array of WORDs, with interleaved U/V samples.<BR>If the interleaved U/V plane is addresses as an * array of DWORDs,<BR>the least significant word contains U sample. The stride of the<BR>interleaved U/V plane is equal to Y plane. 10 bit LSB-aligned data.<BR><BR>For:**IA_CSS_DATA_FORMAT_P016**<BR>P016/P012 Y samples appear first in the memory.<BR>All Y samples are array of WORDs;<BR>even number of lines ;<BR>Surface stride can be larger than the width of Y plane.<BR>This array is followed immediately by chroma array.<BR>Chroma array is an array of WORDs, with interleaved U/V samples.<BR>If the interleaved U/V plane is addresses as an * array of DWORDs,<BR>the least significant word contains U sample. The stride of the<BR>interleaved U/V plane is equal to Y plane. 12 bit LSB-aligned data.<BR><BR>For:**IA_CSS_DATA_FORMAT_P010_TILEY**<BR>TILEY representation of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_TILEY**<BR>TILEY representation of P016<BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB**<BR>MSB aligned version of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB**<BR>MSB aligned version of P016<BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB_TILEY**<BR>TILEY representation of P010 MSB aligned<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB_TILEY**<BR>TILEY representation of P016 MSB aligned<BR>
|data_terminal                |PG_BB_GDC_MBR_OFS_TERMINAL_ID_DISPLAY_OUTPUT      |2             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420,<BR>IA_CSS_DATA_FORMAT_YV12,<BR>IA_CSS_DATA_FORMAT_YUV420_LINE,<BR>IA_CSS_DATA_FORMAT_NV12,<BR>IA_CSS_DATA_FORMAT_NV12_TILEY,<BR>IA_CSS_DATA_FORMAT_NV21,<BR>IA_CSS_DATA_FORMAT_YUYV,<BR>IA_CSS_DATA_FORMAT_NV16,<BR>IA_CSS_DATA_FORMAT_NV61,<BR>IA_CSS_DATA_FORMAT_P010,<BR>IA_CSS_DATA_FORMAT_P016,<BR>IA_CSS_DATA_FORMAT_P010_TILEY,<BR>IA_CSS_DATA_FORMAT_P016_TILEY,<BR>IA_CSS_DATA_FORMAT_P010_MSB,<BR>IA_CSS_DATA_FORMAT_P016_MSB,<BR>IA_CSS_DATA_FORMAT_P010_MSB_TILEY,<BR>IA_CSS_DATA_FORMAT_P016_MSB_TILEY<BR>]<BR>max_frame_dimension={4096, 2160}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YV12**<BR>12 bit YUV 420, Y, V, U 3-plane (8 bit per element)(TBD:Check)<BR>plane = Y<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YUV420_LINE**<BR>Bpp bit (NV12) YUV 420, Y, UV 2-plane derived 3-line, 2-Y, 1-UV (Bpp/1.5 bpe): M420 format<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12_TILEY**<BR>12 bit YUV 420, Intel proprietary tiled format, TileY<BR> bpp = 12<BR> bpe = **/**<BR>signed = yes<BR><BR>For:**IA_CSS_DATA_FORMAT_NV21**<BR>12 bit YUV 420, Y, VU 2-plane  (8 bit per element)<BR>plane = Y<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YUYV**<BR>16 bit YUV 422, YUYV 1-plane interleaved  (8 bit per element)<BR> bpp = 16<BR> bpe = **/**<BR>signed = yes<BR><BR>For:**IA_CSS_DATA_FORMAT_NV16**<BR>16 bit YUV 422, Y, UV 2-plane  (8 bit per element)<BR>plane = Y<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV61**<BR>16 bit YUV 422, Y, VU 2-plane  (8 bit per element)<BR>plane = Y<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR>plane = VU<BR>{ bpp = 16; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_P010**<BR>Y samples appear first in the memory. All Y samples are array of WORDs;<BR>even number of lines ;<BR>Surface stride can be larger than the width of Y plane.<BR>This array is followed immediately by chroma array.<BR>Chroma array is an array of WORDs, with interleaved U/V samples.<BR>If the interleaved U/V plane is addresses as an * array of DWORDs,<BR>the least significant word contains U sample. The stride of the<BR>interleaved U/V plane is equal to Y plane. 10 bit LSB-aligned data.<BR><BR>For:**IA_CSS_DATA_FORMAT_P016**<BR>P016/P012 Y samples appear first in the memory.<BR>All Y samples are array of WORDs;<BR>even number of lines ;<BR>Surface stride can be larger than the width of Y plane.<BR>This array is followed immediately by chroma array.<BR>Chroma array is an array of WORDs, with interleaved U/V samples.<BR>If the interleaved U/V plane is addresses as an * array of DWORDs,<BR>the least significant word contains U sample. The stride of the<BR>interleaved U/V plane is equal to Y plane. 12 bit LSB-aligned data.<BR><BR>For:**IA_CSS_DATA_FORMAT_P010_TILEY**<BR>TILEY representation of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_TILEY**<BR>TILEY representation of P016<BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB**<BR>MSB aligned version of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB**<BR>MSB aligned version of P016<BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB_TILEY**<BR>TILEY representation of P010 MSB aligned<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB_TILEY**<BR>TILEY representation of P016 MSB aligned<BR>
|data_terminal                |PG_BB_GDC_MBR_OFS_TERMINAL_ID_PP_OUTPUT           |3             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420,<BR>IA_CSS_DATA_FORMAT_YV12,<BR>IA_CSS_DATA_FORMAT_YUV420_LINE,<BR>IA_CSS_DATA_FORMAT_NV12,<BR>IA_CSS_DATA_FORMAT_NV21,<BR>IA_CSS_DATA_FORMAT_P010,<BR>IA_CSS_DATA_FORMAT_P016,<BR>IA_CSS_DATA_FORMAT_P010_MSB,<BR>IA_CSS_DATA_FORMAT_P016_MSB<BR>]<BR>max_frame_dimension={1920, 1080}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YV12**<BR>12 bit YUV 420, Y, V, U 3-plane (8 bit per element)(TBD:Check)<BR>plane = Y<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_YUV420_LINE**<BR>Bpp bit (NV12) YUV 420, Y, UV 2-plane derived 3-line, 2-Y, 1-UV (Bpp/1.5 bpe): M420 format<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV12**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_NV21**<BR>12 bit YUV 420, Y, VU 2-plane  (8 bit per element)<BR>plane = Y<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR>plane = UV<BR>{ bpp = 12; bpe = **/**;signed = yes }<BR><BR><BR>For:**IA_CSS_DATA_FORMAT_P010**<BR>Y samples appear first in the memory. All Y samples are array of WORDs;<BR>even number of lines ;<BR>Surface stride can be larger than the width of Y plane.<BR>This array is followed immediately by chroma array.<BR>Chroma array is an array of WORDs, with interleaved U/V samples.<BR>If the interleaved U/V plane is addresses as an * array of DWORDs,<BR>the least significant word contains U sample. The stride of the<BR>interleaved U/V plane is equal to Y plane. 10 bit LSB-aligned data.<BR><BR>For:**IA_CSS_DATA_FORMAT_P016**<BR>P016/P012 Y samples appear first in the memory.<BR>All Y samples are array of WORDs;<BR>even number of lines ;<BR>Surface stride can be larger than the width of Y plane.<BR>This array is followed immediately by chroma array.<BR>Chroma array is an array of WORDs, with interleaved U/V samples.<BR>If the interleaved U/V plane is addresses as an * array of DWORDs,<BR>the least significant word contains U sample. The stride of the<BR>interleaved U/V plane is equal to Y plane. 12 bit LSB-aligned data.<BR><BR>For:**IA_CSS_DATA_FORMAT_P010_MSB**<BR>MSB aligned version of P010<BR><BR>For:**IA_CSS_DATA_FORMAT_P016_MSB**<BR>MSB aligned version of P016<BR>
|program_control_init_terminal|PG_BB_GDC_MBR_OFS_TERMINAL_ID_PROGRAM_CONTROL_INIT|4             | /
|param_terminal               |PG_BB_GDC_MBR_OFS_TERMINAL_ID_CACHED_PARAMETER_IN |5             | /
|program_terminal             |PG_BB_GDC_MBR_OFS_TERMINAL_ID_PROGRAM_INIT        |6             | /





# Identifiers within program group

##  Program Group Kernel ID's
The kernels enabled for each program group are specified in the program group manifest. The listings below show the identifiers for the kernels, terminals and programs.

|Order|Kernel                                         |    Id
|----:|:----------------------------------------------|-----:
|    0|undefined                                      |     0
|    1|PG_BB_GDC_MBR_OFS_KERNEL_ID_PIN_MAIN_OFS_OF0   |     1
|    2|PG_BB_GDC_MBR_OFS_KERNEL_ID_PIN_DISPLAY_OFS_OF1|     2
|    3|PG_BB_GDC_MBR_OFS_KERNEL_ID_PIN_PP_OFS_OF2     |     3
|    4|PG_BB_GDC_MBR_OFS_KERNEL_ID_GET                |     4
|    5|PG_BB_GDC_MBR_OFS_KERNEL_ID_MAIN_OUTPUT        |     5
|    6|PG_BB_GDC_MBR_OFS_KERNEL_ID_DISPLAY_OUTPUT     |     6
|    7|PG_BB_GDC_MBR_OFS_KERNEL_ID_PP_OUTPUT          |     7


##  Terminal ID's

|Order|Terminal                                          |Terminal<BR>Id|Class
|----:|:-------------------------------------------------|-------------:|:----------------------------
|    0|PG_BB_GDC_MBR_OFS_TERMINAL_ID_GET                 |             0|data_terminal
|    1|PG_BB_GDC_MBR_OFS_TERMINAL_ID_MAIN_OUTPUT         |             1|data_terminal
|    2|PG_BB_GDC_MBR_OFS_TERMINAL_ID_DISPLAY_OUTPUT      |             2|data_terminal
|    3|PG_BB_GDC_MBR_OFS_TERMINAL_ID_PP_OUTPUT           |             3|data_terminal
|    4|PG_BB_GDC_MBR_OFS_TERMINAL_ID_PROGRAM_CONTROL_INIT|             4|program_control_init_terminal
|    5|PG_BB_GDC_MBR_OFS_TERMINAL_ID_CACHED_PARAMETER_IN |             5|param_terminal
|    6|PG_BB_GDC_MBR_OFS_TERMINAL_ID_PROGRAM_INIT        |             6|program_terminal




### Program IDs

|Program                                         | ID      |
|------------------------------------------------|--------:|
|PG_BB_GDC_MBR_OFS_PROGRAM_ID_ACC_OFS_PIN_MAIN   | 0       |
|PG_BB_GDC_MBR_OFS_PROGRAM_ID_ACC_OFS_PIN_DISPLAY| 1       |
|PG_BB_GDC_MBR_OFS_PROGRAM_ID_ACC_OFS_PIN_PP     | 2       |
|PG_BB_GDC_MBR_OFS_PROGRAM_ID_ACC_GDC_MBR        | 3       |



## Parameter sections

This section describes the cached parameter sections of the program group.

## Parameter sections
### CACHED PARAMETER TERMINAL SECTIONS

Terminal ID = 5

|Type                                   |  Size|param id                                           |kernel id|region id
|:--------------------------------------|-----:|:--------------------------------------------------|--------:|--------:
|struct nci_gdc_homography              |   684|GDC_MBR_GDC_MBR_KER_CACHEDIN0_ID                   |        0|        0
|struct nci_gdc_chan_cached             |    12|GDC_MBR_GDC_MBR_KER_CACHEDIN1_ID                   |        0|        1
|struct nci_gdc_chan_cached             |    12|GDC_MBR_GDC_MBR_KER_CACHEDIN2_ID                   |        0|        2
|struct nci_gdc_chan_cached             |    12|GDC_MBR_GDC_MBR_KER_CACHEDIN3_ID                   |        0|        3
|struct nci_gdc_datapath_lut            |  4096|GDC_MBR_GDC_MBR_KER_CACHEDIN4_ID                   |        0|        4
|struct nci_gdc_ldc_dewarping_lut       |  1024|GDC_MBR_GDC_MBR_KER_CACHEDIN5_ID                   |        0|        5
|struct nci_gdc_wfov                    |   148|GDC_MBR_GDC_MBR_KER_CACHEDIN6_ID                   |        0|        6
|struct ofs_formatter_shared_section    |    20|PIN_MAIN_OFS_OF0_FORMATTER_SHARED_SECTION_ID       |        1|        0
|struct ofs_formatter_pin_config_section|    20|PIN_MAIN_OFS_OF0_FORMATTER_PIN_CONFIG_SECTION_ID   |        1|        1
|struct ofs_formatter_pin_config_section|    20|PIN_DISPLAY_OFS_OF1_FORMATTER_PIN_CONFIG_SECTION_ID|        2|        0
|struct ofs_scaler_private_lut          |   256|PIN_DISPLAY_OFS_OF1_SCALER_PRIVATE_LUT_ID          |        2|        1
|struct ofs_formatter_pin_config_section|    20|PIN_PP_OFS_OF2_FORMATTER_PIN_CONFIG_SECTION_ID     |        3|        0
|struct ofs_scaler_private_lut          |   256|PIN_PP_OFS_OF2_SCALER_PRIVATE_LUT_ID               |        3|        1



### CACHED PARAMETER OUT TERMINAL SECTIONS



### PROGRAM INIT TERMINAL SECTIONS

Terminal ID = 6

|Type                                 |  Size|param id                                         |kernel id|region id
|:------------------------------------|-----:|:------------------------------------------------|--------:|--------:
|struct ofs_scaler_private_mode_config|    92|PIN_DISPLAY_OFS_OF1_SCALER_PRIVATE_MODE_CONFIG_ID|        2|        0
|struct ofs_scaler_private_mode_config|    92|PIN_PP_OFS_OF2_SCALER_PRIVATE_MODE_CONFIG_ID     |        3|        0



# Known Limitations

- Due to HW limitations, GDC output block size is fixed to 128x32.
- Supports only static disabalement of pins (by disabling the pin in KEB and the associated terminal)
- Due to a bug in GDC HSS model, WFOV feature is only supported on FPGA but not on Hive simulator


