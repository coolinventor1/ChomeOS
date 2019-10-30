![Intel](images/InteLogo.jpg)
# IPU6 Firmware
## IPU6 Program Group Description
-------------------------------------------------------
Rev. 0.1

<span style="color:red">Intel Confidential</span>

-------------------------------------------------------

# Table Of Content
- [About this document](#about-this-document)
- [Introduction](#introduction)
- [Available Program groups](#available-program-groups)
- [Package specification](#package-specification)
- [P2P package specification](#p2p-package-specification)
- [Changes](#changes)
- [FW release change history](#FW release-change-history)
- [Impact on users](#impact-on-users)
- [Release Notes per PG](#Release notes-per-pg)
- [Known limitations](#known-limitations)
- [Overview of Tests](#overview-of-tests)

# About this document

## Scope

This document is intended for all the users of firmware. The intended audience includes, but not limited to:
- SW team,
- FW validation team.


## References

Wiki page tracking FPGA / SDK releases: [link to "Releases for IPU6"](https://wiki.ith.intel.com/display/ICGglob/Releases+for+IPU6)

## Introduction

This document describe all the Program Groups (PG) implemented and delivered for IPU6V1. The rationale to have single release notes for all PGs is to have a central document which other teams can refer to.

This document contains for each Program Group the following:
- The composition of the Program Group,
   - Available kernels and corresponding kernel IDs,
   - Available terminals and corresponding terminal IDs,
- Available parameter terminals and its specifications.
- Data terminals in the program group and their content.
- The specification for each entry in the parameter terminal and which values are required to obtain a certain feature.
- Configuration information of muxes to configure routing [Routing BitMap].


## Available Program groups

Currently release notes contain information for the following Program Groups:

|?    | ?                                                     |
|----:| ------------------------------------------------------|
|4    | B2B_ACC_FF_LCA_FF_PROGINIT_PAR_ID                     |
|8    | B2R_ACC_BNR_FF_PROGINIT_ID                            |
|12   | AF_STAT_ACC_FF_AF_STATISTICS_FF_PROGINIT_PAR_ID       |
|384  | AE_STAT_ACC_FF_AE_STATISTICS_FF_PROGINIT_PAR0_ID      |
|12   | AE_STAT_ACC_FF_AE_STATISTICS_FF_PROGINIT_PAR1_ID      |
|12   | AWB_STAT_ACC_FF_AWB_STATISTICS_FF_PROGINIT_PAR_ID     |
|12   | RYNR_ACC_BNLM_FF_PROGINIT_ID                          |
|4    | DM_ACC_DM_FF_PROGINIT_ID                              |


## Package specification

./PO_program_group/cpd.bin contains:

|#    |PG                  | PG ID  |
|----:|------------------- |--------|
|1    |ipu6_lb_video       | 182    |
|2    |ipu6_lb             | 183    |
|3    |ipu6_bb_ofs         | 188    |
|4    |ipu6_isl_ps         | 184    |
|5    |ipu6_isl_ps_rbm     | 185    |
|6    |ipu6_isa_lb         | 187    |
|7    |ipu6_bb_gdc_mbr_ofs | 196    |
|8    |ipu6_bb             | 189    |
|9    |server_build        | /      |
|10   |isys_server         | /      |
|11   |bootloader          | /      |


## P2P package specification
The P2P package contain the source code to build pg control init source for:

|#    | PG               |
|----:|------------------|
|1    | LB PSA VIDEO PG. |
|2    | LB ISA PG        |
|3    | LB ISA_LB PG     |
|4    | BB OFS PG        |
|5    | BB GDC_MBR_OFS PG|
|6    | BB PG            |


# Changes


## Changes from IPU5 to IPU6 in LB_PS PSA

1. RYNR SPLITTER and COLLECTOR have been removed as VCUD is no longer used in the RYNR block.
2. No WB Apply in LB_PS.
3. Support of NV12 and P010 (10-bit packed format) by Str2Vec at the end of LB PS <BR>
    <span style="color:red">**Note:** Not implemented.</span>


4. Support for YUV420 by Vec2Str_1 at start of LB_PS.


## Changes from IPU5 to IPU6 in ISL_PS

1. Isa pipe structure changed, adding options to go through acc’s in different orders,
   therefore mux configuration has changed.

   <span style="color:red">**Note:** Supported Only in RBM PG’s.</span>

2. ACC’s in the PG have changed both in implementation and order. New order is:

   “INPUT_CORR”->”LSC”->”DPC ”->”B2B”->”SIS”

3. Output video format was change from YUV420 vectorized to YUV420 PLANAR.
4. Added additional sis output.
5. Additional output for video scaled_a, scaled_b and FULL.


## Changes from ipu6_lb_video to ipu6_lb
- RBM support introduced


## FW release change history
| SDK    | Change                                |
|------- |---------------------------------------|
|0.8a.1  | - BB PG added                         |
|0.7b.1  | - BB GDC - OFS PG added               |
|        | - New interface for GDDPC, ISL_PS     |
|        | - Added ESPA part of B2B, ISL_PS      |
|0.7a    | - ISA_LB PG added                     |
|        | - Added Linearization_2_0             |
|        | - Added Padder                        |
|        | - Change R2I_DS interface             |
|0.6.4   | - BB OFS PG added,                    |
|        | - New Interface for XNR, LB - PSA     |
|0.6.3   | - New interface for GTM for LB - PSA  |
|0.4     | - LB PSA Bypass PG added              |




## Impact on users

|SDK   |Impacted PG                               |Change                                                     |Impact
|------|----------------------------------------- |---------------------------------------------------------- |--------------------------------------------------------------------
|0.8a.1|BB PG                                     |PG Added                                                   |[SW] P2P needs to be added.<BR>[FW Validation] New test vectors needed.
|0.7b.1|BB GDC - OFS PG<BR>                       |PG Added                                                   |[SW] P2P needs to be added.<BR>[FW Validation] New test vectors needed.
|0.7b  |ISYS related change<BR>ISL_PS<BR>ISA_LB PG|-Added ESPA B2B<BR>-GDDPC                                  |[SW] P2P needs to be added.<BR>[FW Validation] New test vectors needed.<BR>[SW] Driver should set the DRV_ACCESS_PORT registers for the port(s) they are using, before programming devices of that port (e.g. mipi_gen, csi_fe etc.)
|0.7a  |LB – PSA<BR>ISL_PS                        |XNR 5.2 integrated<BR>Padder<BR>Linearization_2_0<BR>B2I_DS|[SW] Section information changed. P2P needs to be updated<BR>[FW Validation] New test vectors needed.
|0.6.4 |BB OFS PG                                 |PG Added                                                   |[SW] P2P support should be added<BR>[FW Validation] New test vectors needed.
|0.6.3 |LB - PSA                                  |GTM bypass address changed                                 |[SW] Section information changed. P2P needs to be updated<BR>[FW Validation] New test vectors needed.
|0.4   | LB PSA                                   |PG Added                                                   |[SW] P2P support should be added<BR>[FW Validation] New test vectors needed.




# Release Notes per PG

- [ipu6_lb_video](../../../pg/ipu6_lb_video/release_notes/ipu6_lb_video_release_notes.md)
- [ipu6_lb](../../../pg/ipu6_lb/release_notes/ipu6_lb_release_notes.md)
- [ipu6_isa_lb](../../../pg/ipu6_isa_lb/release_notes/ipu6_isa_lb_release_notes.md)
- [ipu6_isl_ps_rbm](../../../pg/ipu6_isl_ps_rbm/release_notes/ipu6_isl_ps_rbm_release_notes.md)
- [ipu6_bb](../../../pg/ipu6_bb/release_notes/ipu6_bb_release_notes.md)
- [ipu6_bb_ofs](../../../pg/ipu6_bb_ofs/release_notes/ipu6_bb_ofs_release_notes.md)
- [ipu6_bb_gdc_mbr_ofs](../../../pg/ipu6_bb_gdc_mbr_ofs/release_notes/ipu6_bb_gdc_mbr_ofs_release_notes.md)


----------------------------------------------------------------------
# Overview of Tests
Table give an overview on which tests have been executed on this Program Group.
Typically a much bigger set of tests are executed than listed here, dough this
list is showing a key subset of tests to be in place (and part of Smoke Testing
that is always kept running).


## LB – PS

|Test         | Feature                        | Input           | Output                | Targets                 | Remarks        |
|------------ |------------------------------- |---------------- |---------------------- |------------------------ |----------------|
|1            | YYUVYY input,<BR>YUV420 output | YYUVYY: 640x480 | YUV (YUV420: 640x480  | FW Simulation<BR>FPGA   | FF in bypass   |



## LB – ISA_LB

|Test   | Feature                       | Input                  | Output                | Targets               | Remarks             |
|-------|-------------------------------|----------------------- |---------------------- |---------------------- |---------------------|
|1      | Bayer input,<BR>YUV420 output | Bayer GRBG:<BR>384x192 | YUV (YUV420): 384x192 | FW Simulation<BR>FPGA | Still FFs in bypass |
|2      | Bayer input<BR>YUV420 output  | Bayer GRBG:<BR>384x192 | YUV (YUV420): 384x192 | FW Simulation<BR>FPGA | Video FFs in bypass |



## BB OFS

|Test    | Feature                                                   | Input                 | Output              | Targets                 | Remarks     |
|--------|-----------------------------------------------------------|---------------------- |---------------------|------------------------ |-------------|
|1       | YUV420 input,<BR>NV12 output<BR>no scaling<BR>no cropping | YUV (YUV420): 640x480 | YUV (NV12): 640x480 | FW Simulation           | OFA 3 pins  |



## BB GDC_MBR_OFS

|Test  | Feature                                                                               | Input                   | Output              | Targets       | Remarks                                  |
|------|-------------------------------------------------------------------------------------- |------------------------ |---------------------|-------------- |------------------------------------------|
|1     | YUV420 input,<BR>NV12 output<BR>OFA 3 pins<BR>no scaling in OFA<BR>no cropping in OFA | YUV420: 640x480 (8-bit) | NV12: 640x480       | FW Simulation | PAL parameters: homography_basic         |
|2     | YUV420 input,<BR>NV12 output<BR>OFA 3 pins<BR>no scaling in OFA<BR>no cropping in OFA | YUV420: 704x492 (8-bit) | YUV (NV12): 768x512 | FW Simulation | Images + PAL parameters: homography_basic|



## BB

|Test   | Feature                                                                                                                                     | Input                   | Output        | Targets       | Remarks                                                                                                                                                                      |
|-------|-------------------------------------------------------------------------------------------------------------------------------------------- |------------------------ |---------------|---------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
|1      | YUV420 input,<BR>NV12 output<BR>OFA 3 pins<BR>No scaling in OFA<BR>No cropping in OFA<BR>TNR input/output reference frame write suppressed. | YUV420: 640x512 (8-bit) | NV12: 640x480 | FW Simulation | Custom test vector:<BR>GDC parameters from homography basic TV<BR>TNR and OFS parameters from tnr_video TV (first frame) with OFS output changed to NV12 instead of YUV420.  |



## BB LB – PS RBM
Table give an overview on which tests have been executed on this Program Group.

|Test         | Feature                        | Input           | Output                | Targets                 | Remarks        |
|-------------|--------------------------------|---------------- |---------------------- |------------------------ |----------------|
|1            | YYUVYY input,<BR>YUV420 output | YYUVYY: 640x480 | YUV (YUV420): 640x480 | FW Simulation<BR>FPGA   | FF in bypass   |
|2            | YYUVYY input,<BR>YUV420 output | YYUVYY: 4096x40 | YUV (YUV420): 4096x40 | FW Simulation<BR>FPGA   | FF in bypass   |
|3            | YYUVYY input,<BR>YUV420 output | YYUVYY: 704x492 | YUV (YUV420): 704x492 | FW Simulation<BR>FPGA   | FF in bypass   |
|4            | BAYER input,<BR>BAYER output   | BAYER: 704x492  | BAYER: 704x492        | FW Simulation<BR>FPGA   | FF in bypass   |

