.. SPDX-License-Identifier: GPL-2.0

===============================
MediaTek AIE (AI Engine) Driver
===============================

:Author: Fish Wu <fish.wu@mediatek.com>
:Author: Bo Kong <bo.kong@mediatek.com>

Introduction
============

The MediaTek AIE (AI Engine) is a dedicated hardware accelerator for face
detection and facial analysis found in MediaTek SoCs such as the MT8188. It
resides within the Image Processing Engine (IPE) subsystem and is exposed to
userspace through a V4L2 memory-to-memory (M2M) interface backed by the
Media Controller Request API.

The driver is composed of two translation units:

``mtk_aie_53.c``
  Platform driver, V4L2 device registration, ioctl dispatch, power
  management, clock and interrupt handling.

``mtk_aie_drv.c``
  Hardware abstraction layer: DMA buffer management, firmware loading,
  configuration table setup, hardware execution, and result extraction.

``mtk_aie.h``
  Shared header containing register definitions, data structures, and
  function prototypes.

Supported Hardware
==================

.. flat-table::
   :header-rows: 1

   * - SoC
     - Compatible
     - HW Version
     - FLD Support
   * - MT8188
     - ``mediatek,mt8188-aie``
     - 3.1
     - Yes

The hardware variant (configuration table sizes, FLD availability) is
selected at probe time through the ``compatible`` string.  The MT8188
uses HW version 3.1 with FLD enabled.

Operation Modes
===============

The AIE hardware supports three mutually exclusive operating modes, selected
per frame through the ``V4L2_CID_MTK_AIE_PARAM`` control.

Face Detection (FDMODE)
-----------------------

Detects faces in an input image using a multi-scale pyramid convolutional
neural network executed entirely in hardware.

**Pipeline stages:**

1. **YUV-to-RGB conversion** -- Converts the input YUV image to the internal
   RGB format expected by the CNN.
2. **Resize (RS)** -- Generates an image pyramid at up to three scales
   (1x, 0.5x, 0.25x).
3. **FD network** -- Runs 87 convolution loops (29 per pyramid level) to
   produce region proposal network (RPN) anchors with bounding boxes and
   confidence scores.

**Output per detected face:**

- Bounding box coordinates (``anchor_x0``, ``anchor_y0``, ``anchor_x1``,
  ``anchor_y1``).
- Overall confidence score (``anchor_score``).
- ROP scores (Rotation Out-of-Plane) -- three values indicating front,
  right-profile, and left-profile likelihood.
- RIP scores (Rotation In-Plane) -- seven values representing different
  in-plane rotation angles.

The hardware can detect up to 1024 faces per frame across all pyramid
levels.

Attribute Detection (ATTRIBUTEMODE)
-----------------------------------

Analyzes a single cropped face region through a 26-loop attribute CNN to
estimate:

- **Gender** -- two-class output (male / female).
- **Age** -- regression output.
- **Ethnicity** -- four-class output.

The attribute network reuses the Y2R and RS stages of the FD pipeline but
with its own configuration tables and kernel weights. A circular buffer of
``MAX_ENQUE_FRAME_NUM`` (10) attribute requests is maintained internally so
that multiple faces from a single frame can be analyzed sequentially.

Facial Landmark Detection (FLDMODE)
-----------------------------------

Available on HW version 3.1 only (``fld_enable = 1``). Given bounding boxes
and pose information from a prior FDMODE run, the FLD unit locates 11 facial
landmarks per face using a binary-tree traversal algorithm.

**Landmarks:** eye corners, eyebrows, nose tip, mouth corners, and chin.

**Additional output per face:**

- RIP and ROP values refined by FLD.
- Detection confidence.
- Blink score.

FLD operates through a separate register set (``FLD_EN`` at offset 0x400)
and its own set of DMA buffers.  Up to 15 faces can be processed in a single
FLD invocation.

Multi-Scale Pyramid
===================

The FD network operates on a three-level image pyramid to detect faces at
different scales::

  Pyramid 2  (PYM2_START_LOOP = 0):   W/4 x H/4  -- large faces
  Pyramid 1  (PYM1_START_LOOP = 29):  W/2 x H/2  -- medium faces
  Pyramid 0  (PYM0_START_LOOP = 58):  W   x H    -- small faces

The ``number_of_pyramid`` parameter (1--3) in the per-frame control
determines how many levels are processed.  Each level runs 29 convolution
loops, so the total loop count for FD is ``29 * number_of_pyramid``.

Hardware Register Map
=====================

The AIE hardware is accessed through a single MMIO region.  Key register
groups:

.. flat-table::
   :header-rows: 1

   * - Offset
     - Register
     - Description
   * - 0x000
     - ``AIE_START_REG``
     - Trigger / reset control
   * - 0x004
     - ``AIE_ENABLE_REG``
     - Module enable (FD, RS, Y2R)
   * - 0x008
     - ``AIE_LOOP_REG``
     - Loop count and pyramid selection
   * - 0x00C
     - ``AIE_YUV2RGB_CON_BASE_ADR_REG``
     - Y2R config DMA base address
   * - 0x010
     - ``AIE_RS_CON_BASE_ADR_REG``
     - RS config DMA base address
   * - 0x014
     - ``AIE_FD_CON_BASE_ADR_REG``
     - FD config DMA base address
   * - 0x018
     - ``AIE_INT_EN_REG``
     - Interrupt enable
   * - 0x01C
     - ``AIE_INT_REG``
     - Interrupt status (read-clear)
   * - 0x08C
     - ``AIE_RESULT_0_REG``
     - FD result: total count and pyramid-0 count
   * - 0x090
     - ``AIE_RESULT_1_REG``
     - FD result: pyramid-1 and pyramid-2 counts
   * - 0x094
     - ``AIE_DMA_CTL_REG``
     - DMA control
   * - 0x14C--0x154
     - ``AIE_*_CON_BASE_ADR_MSB``
     - MSB address extension (HW 3.1)
   * - 0x400+
     - ``FLD_*``
     - FLD register block

V4L2 Interface
==============

Device Nodes
------------

When the driver probes successfully, two device nodes are created:

- ``/dev/videoX`` -- V4L2 M2M device.
- ``/dev/mediaX`` -- Media controller device (entity type
  ``MEDIA_ENT_F_PROC_VIDEO_STATISTICS``).

Device capabilities reported::

  V4L2_CAP_STREAMING | V4L2_CAP_VIDEO_OUTPUT_MPLANE | V4L2_CAP_META_CAPTURE

Pixel Formats
-------------

**OUTPUT queue** (input image):

- ``V4L2_PIX_FMT_NV16M`` -- Y/CbCr 4:2:2 (two planes)
- ``V4L2_PIX_FMT_NV61M`` -- Y/CrCb 4:2:2 (two planes)
- ``V4L2_PIX_FMT_YUYV``  -- YUYV 4:2:2
- ``V4L2_PIX_FMT_YVYU``  -- YVYU 4:2:2
- ``V4L2_PIX_FMT_UYVY``  -- UYVY 4:2:2
- ``V4L2_PIX_FMT_VYUY``  -- VYUY 4:2:2
- ``V4L2_PIX_FMT_GREY``  -- 8-bit greyscale
- ``V4L2_PIX_FMT_NV12M`` -- Y/CbCr 4:2:0 (two planes)
- ``V4L2_PIX_FMT_NV12``  -- Y/CbCr 4:2:0 (single plane)

**CAPTURE queue** (detection results):

- ``V4L2_META_FMT_MTFD_RESULT`` -- face detection result metadata.

Controls
--------

All controls use the extended control API (``VIDIOC_S_EXT_CTRLS``).

``V4L2_CID_MTK_AIE_INIT``
~~~~~~~~~~~~~~~~~~~~~~~~~~

One-time initialization control.  Must be set before the first
``VIDIOC_STREAMON`` on the OUTPUT queue.  The parameters provided here
(maximum image dimensions, pyramid size, feature threshold) are consumed
when streaming starts: the driver allocates DMA buffers and loads firmware
during the first ``VIDIOC_STREAMON`` on the OUTPUT queue.

Payload structure (``struct user_init``)::

  max_img_width       Maximum expected source image width
  max_img_height      Maximum expected source image height
  pyramid_width       Base pyramid width (up to max_img_width)
  pyramid_height      Base pyramid height (up to max_img_height)
  feature_threshold   RPN anchor confidence threshold (signed 16-bit)

``V4L2_CID_MTK_AIE_PARAM``
~~~~~~~~~~~~~~~~~~~~~~~~~~~

Per-frame parameter control.  Attached to a media request and applied
atomically with the corresponding input buffer.

Payload structure (``struct user_param``)::

  fd_mode               0 = FDMODE, 1 = ATTRIBUTEMODE, 2 = FLDMODE
  src_img_fmt           Image format index
  src_img_width         Source width in pixels
  src_img_height        Source height in pixels
  src_img_stride        Source stride in bytes
  pyramid_base_width    Pyramid width for this frame (0 = use init value)
  pyramid_base_height   Pyramid height for this frame (0 = use init value)
  number_of_pyramid     Number of pyramid levels (1--3)
  rotate_degree         Input rotation: 0, 90, 180, or 270
  en_roi                Enable region-of-interest cropping
  src_roi               ROI coordinates (x1, y1, x2, y2)
  en_padding            Enable border padding
  src_padding           Padding sizes (left, right, up, down)
  freq_level            DVFS frequency level hint
  fld_face_num          Number of faces for FLD (up to 15)
  fld_input[]           Per-face crop and pose for FLD

Request API Usage
-----------------

The driver requires the Media Controller Request API for per-frame control
delivery.

Typical sequence::

  1. Open /dev/videoX and /dev/mediaX
  2. Set format on OUTPUT and CAPTURE queues
  3. REQBUFS + MMAP for both queues
  4. VIDIOC_S_EXT_CTRLS with V4L2_CID_MTK_AIE_INIT
  5. VIDIOC_STREAMON on both queues
  6. Per frame:
     a. MEDIA_IOC_REQUEST_ALLOC
     b. VIDIOC_QBUF (OUTPUT) with request_fd
     c. VIDIOC_QBUF (CAPTURE) with request_fd
     d. VIDIOC_S_EXT_CTRLS (V4L2_CID_MTK_AIE_PARAM) with request_fd
     e. MEDIA_REQUEST_IOC_QUEUE
     f. poll / VIDIOC_DQBUF
     g. MEDIA_REQUEST_IOC_REINIT
  7. VIDIOC_STREAMOFF on both queues

Firmware
========

The AIE driver loads firmware binary files through the kernel's
``request_firmware()`` interface at initialization time (when
``V4L2_CID_MTK_AIE_INIT`` is applied).

Firmware files are expected under ``/lib/firmware/`` in the following
directory layout::

  aie_mp_fw31/                               (HW 3.1)
  +-- config/
  |   +-- aie_fd_fd_config.bin               FD network configuration
  |   +-- aie_fd_rs_config.bin               RS stage configuration
  |   +-- aie_fd_yuv2rgb_config.bin          Y2R stage configuration
  |   +-- aie_attr_fd_config.bin             Attribute network config
  |   +-- aie_attr_yuv2rgb_config.bin        Attribute Y2R config
  |   +-- aie_fld_blink_weight_forest14.bin  FLD blink weights
  |   +-- aie_fld_cv_forestNN_iom3.bin       FLD CV model (x14)
  |   +-- aie_fld_fp_forestNN_om45.bin       FLD FP model (x14)
  |   +-- aie_fld_leafnode_forestNN.bin      FLD leaf nodes (x14)
  |   +-- aie_fld_tree_forestNN_km02.bin     FLD tree KM02 (x14)
  |   +-- aie_fld_tree_forestNN_km13.bin     FLD tree KM13 (x14)
  +-- kernel/
      +-- aie_fd_kernel_bias_loopNN_M.bin    FD kernel weights
      +-- aie_attr_kernel_bias_loopNN_M.bin  Attribute kernel weights

For HW version 3.0, the folder is ``aie_mp_fw/`` with the same internal
structure.  FLD firmware files are only loaded when ``fld_enable`` is set
in the hardware variant data (HW 3.1).

DMA Buffer Architecture
=======================

The driver allocates all DMA buffers as DMA-coherent memory during
``aie_init()``.  The buffer categories are:

**Configuration buffers** (DRAM input to HW):

- ``fd_cfg_data`` -- FD network per-loop configuration tables.
- ``rs_cfg_data`` -- RS resize stage configuration.
- ``yuv2rgb_cfg_data`` -- Y2R conversion configuration.

**Output buffers** (HW writes results):

- ``rs_output_hw`` -- RS pyramid output images (3 pyramids x 3 color
  channels).
- ``fd_dma_hw`` -- FD network intermediate feature maps.
- ``fd_dma_result_hw`` -- FD final detection results.
- ``fd_kernel_hw`` -- Kernel weight RDMA buffers.
- ``fd_attr_dma_hw`` -- Attribute network intermediate and result buffers.

**FLD buffers** (HW version 3.1 only):

- ``fd_fld_step_data`` -- Per-step FLD model data (6 steps x 15 frames).
- ``fd_fld_out_hw`` -- FLD output landmark coordinates.

All buffers are freed during ``aie_uninit()`` when the OUTPUT queue is
stopped.

The hardware uses 34-bit DMA addressing (``DMA_BIT_MASK(34)``).  On HW
version 3.1, MSB address extension registers (``*_CON_BA_MSB``) are
programmed with the upper address bits.

Clock and Power Management
==========================

The driver manages four clocks through the ``clk_bulk`` API:

.. flat-table::
   :header-rows: 1

   * - Clock Name
     - Source
     - Description
   * - ``img-ipe``
     - imgsys
     - Image processing engine main clock
   * - ``ipe-fdvt``
     - ipesys
     - FDVT (face detection) clock
   * - ``ipe-top``
     - ipesys
     - IPE top-level clock
   * - ``ipe-smi-larb12``
     - ipesys
     - SMI LARB12 clock (memory interface)

Clocks are enabled in ``mtk_aie_runtime_resume()`` and disabled in
``mtk_aie_runtime_suspend()`` via ``pm_runtime`` callbacks.

The driver supports system suspend/resume and waits for any in-flight
hardware job to complete (with a 2-second timeout) before allowing
suspend.

Interrupt Handling
==================

The AIE hardware signals completion through a single level-triggered
interrupt.  The ISR (``mtk_aie_irq()``) performs two steps:

1. Call ``aie_irqhandle()`` which writes 0 to ``AIE_START_REG`` and
   read-clears the interrupt status from ``AIE_INT_REG``.
2. Schedule the result extraction workqueue (``queue_work()``).

The frame-done worker (``mtk_aie_frame_done_worker()``) then:

1. Reads hardware result registers (``AIE_RESULT_0_REG`` /
   ``AIE_RESULT_1_REG`` for FDMODE).
2. Calls the appropriate result extraction function
   (``aie_get_fd_result()``, ``aie_get_attr_result()``, or
   ``aie_get_fld_result()``).
3. Cancels the timeout delayed work (``cancel_delayed_work()``).
4. Completes the V4L2 M2M job via ``mtk_aie_hw_job_finish()``.

A delayed work item (``job_timeout_work``) is armed before each hardware
execution.  If the hardware does not respond within
``MTK_FD_HW_TIMEOUT_IN_MSEC`` (2000 ms), the timeout handler resets the
hardware and returns the buffer with ``VB2_BUF_STATE_ERROR``.

Device Tree Binding
===================

See Documentation/devicetree/bindings/media/mediatek,mt8188-aie.yaml
for the full binding specification.

Required properties:

- ``compatible``: ``"mediatek,mt8188-aie"``
- ``reg``: MMIO register region (4 KiB at 0x15310000 on MT8188).
- ``interrupts``: single GIC SPI interrupt.
- ``iommus``: four IOMMU port entries for FDVT read/write channels.
- ``power-domains``: IPE power domain.
- ``clocks`` / ``clock-names``: four clocks as listed above.

Example::

  aie@15310000 {
      compatible = "mediatek,mt8188-aie";
      reg = <0x15310000 0x1000>;
      interrupts = <GIC_SPI 787 IRQ_TYPE_LEVEL_HIGH 0>;
      iommus = <&vpp_iommu M4U_PORT_L12_FDVT_RDA_0>,
               <&vpp_iommu M4U_PORT_L12_FDVT_RDB_0>,
               <&vpp_iommu M4U_PORT_L12_FDVT_WRA_0>,
               <&vpp_iommu M4U_PORT_L12_FDVT_WRB_0>;
      power-domains = <&spm MT8188_POWER_DOMAIN_IPE>;
      clocks = <&imgsys CLK_IMGSYS_MAIN_IPE>,
               <&ipesys CLK_IPE_FDVT>,
               <&ipesys CLK_IPESYS_TOP>,
               <&ipesys CLK_IPE_SMI_LARB12>;
      clock-names = "img-ipe",
                    "ipe-fdvt",
                    "ipe-top",
                    "ipe-smi-larb12";
  };

Hardware Limitations
====================

- Maximum source image size: 4096 x 4096 pixels (V4L2 format limits);
  effective pyramid size is bounded by the ``max_img_width`` /
  ``max_img_height`` values provided at init.
- Maximum detectable faces: 1024 per frame.
- Maximum FLD faces per invocation: 15.
- Hardware timeout: 2000 ms.
- FLD requires a preceding FDMODE run to supply bounding boxes and pose.
- FD and FLD share DMA and SRAM resources and cannot run simultaneously.

Kconfig
=======

The driver is enabled by ``CONFIG_VIDEO_MTK_AIE`` and depends on:

- ``VIDEO_DEV``
- ``OF``

It selects:

- ``V4L2_MEM2MEM_DEV``
- ``VIDEOBUF2_DMA_CONTIG``
- ``MEDIA_CONTROLLER_REQUEST_API``

Build the driver as a module with ``CONFIG_VIDEO_MTK_AIE=m``; the resulting
module is named ``mtk-aie``.
