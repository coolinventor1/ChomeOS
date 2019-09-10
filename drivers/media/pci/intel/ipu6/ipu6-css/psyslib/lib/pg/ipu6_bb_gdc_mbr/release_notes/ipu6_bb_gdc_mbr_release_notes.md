# Composition of the BB GDC MBR Program Group

## Image Pipe

![pg_image_not_available](images/pg_image_not_available.png)
![generated image](images/pg_bb_gdc_mbr.png)

    No text available?

# Manifest Specification

|Class                        |Terminal                                      |Terminal<BR>Id|Format Info
|:----------------------------|:---------------------------------------------|:-------------|:-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
|data_terminal                |PG_BB_GDC_MBR_TERMINAL_ID_GET                 |0             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420<BR>]<BR>max_frame_dimension={4096, 2160}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>
|data_terminal                |PG_BB_GDC_MBR_TERMINAL_ID_PUT                 |1             |formats = [<BR>IA_CSS_DATA_FORMAT_YUV420<BR>]<BR>max_frame_dimension={4096, 2160}<BR>min_frame_dimension={256, 128}<BR>max_fragment_dimension={0, 0}<BR>min_fragment_dimension={0, 0}<BR>For:**IA_CSS_DATA_FORMAT_YUV420**<BR>Bpp bit YUV 420, Y, U, V 3-plane (Bpp/1.5 bpe)<BR>plane = Y<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = U<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>plane = V<BR>{ bpp = **/**; bpe = **/**;signed = yes }<BR><BR>
|program_control_init_terminal|PG_BB_GDC_MBR_TERMINAL_ID_PROGRAM_CONTROL_INIT|2             | /
|param_terminal               |PG_BB_GDC_MBR_TERMINAL_ID_CACHED_PARAMETER_IN |3             | /




# Identifiers within program group

##  Program Group Kernel ID's
The kernels enabled for each program group are specified in the program group manifest. The listings below show the identifiers for the kernels, terminals and programs.

|Order|Kernel                     |    Id
|----:|:--------------------------|-----:
|    0|undefined                  |     0
|    1|PG_BB_GDC_MBR_KERNEL_ID_GET|     1
|    2|PG_BB_GDC_MBR_KERNEL_ID_PUT|     2

##  Terminal ID's

|Order|Terminal                                      |Terminal<BR>Id|Class
|----:|:---------------------------------------------|-------------:|:----------------------------
|    0|PG_BB_GDC_MBR_TERMINAL_ID_GET                 |             0|data_terminal
|    1|PG_BB_GDC_MBR_TERMINAL_ID_PUT                 |             1|data_terminal
|    2|PG_BB_GDC_MBR_TERMINAL_ID_PROGRAM_CONTROL_INIT|             2|program_control_init_terminal
|    3|PG_BB_GDC_MBR_TERMINAL_ID_CACHED_PARAMETER_IN |             3|param_terminal


!INCLUDE "generated/pg_bb_gdc_mbr.section_list.md


# Routing

## Routing Bitmap Overview
| Order|Sub system<BR>(where the mux is located)|Sub system<BR>ID|Mux id<BR>Description|Mux<BR>ID|Offset<BR>[bits]|Length<BR>ID|Description
|-----:|:---------------------------------------|---------------:|--------------------:|--------:|---------------:|-----------:|:----------

