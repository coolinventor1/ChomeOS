.. -*- coding: utf-8; mode: rst -*-

.. _v4l2-meta-fmt-mtfd-result:

*******************************
V4L2_META_FMT_MTFD_RESULT
*******************************

Mediatek Face Detection Meta Data


Description
===========

This format describes face detection metadata through metadata video nodes,
which is provided by the mediatek v4l2 face detection driver version 4.0.
That data includes multiple face candidate informations, such as
detected face numbers, axis positions, face type, face angle and so on.

The struct :c:type:`fd_face_result` structures define size for each of
the face candidates in a HW result formt.
The struct :c:type:`mtk_fd_hw_result` structure contains
array of struct :c:type:`fd_face_result` structures and
u16 :c:type:num_result describing the actual face candidates in it,

Each meta data contains the following fields:

struct fd_face_result {
    __u64 data[2];
};

struct mtk_fd_hw_result {
    struct fd_face_result results[MTK_FD_MAX_NUM_RESULT];
    __u16 num_result;
};

For the struct :c:type:`fd_face_result` structures, user can refer to
the following table for bit field details.

.. flat-table:: Mediatek Face Detection Metadata
    :header-rows:  1
    :stub-columns: 0
    :widths: 3 1 4

    * - bit length
      - name
      - Description

    * .. _MTK_FD_RESULT_FACE_ID_WIDTH:

      - 12
      - ``MTK_FD_RESULT_FACE_ID``
      - the face candidate id in this meta data.

    * .. MTK_FD_RESULT_RSV:

      - 1
      - ``MTK_FD_RESULT_RSV``
      - reserved.

    * .. MTK_FD_RESULT_X0_WIDTH:

      - 10
      - ``MTK_FD_RESULT_X0``
      - up-left x pos.

    * .. MTK_FD_RESULT_Y0_WIDTH:

      - 10
      - ``MTK_FD_RESULT_Y0``
      - up-left y pos.

    * .. MTK_FD_RESULT_X1_WIDTH:

      - 10
      - ``MTK_FD_RESULT_X1``
      - down-right x pos.

    * .. MTK_FD_RESULT_Y1_WIDTH:

      - 10
      - ``MTK_FD_RESULT_Y1``
      - down-right y pos.

    * .. MTK_FD_RESULT_FCV_WIDTH:

      - 18
      - ``MTK_FD_RESULT_FCV``
      - confidence value.

    * .. MTK_FD_RESULT_RIP_WIDTH:

      - 4
      - ``MTK_FD_RESULT_RIP``
      - in-plane rotate direction.

    * .. MTK_FD_RESULT_ROP_WIDTH:

      - 3
      - ``MTK_FD_RESULT_ROP``
      - out-plane rotate direction.

    * .. MTK_FD_RESULT_DET_WIDTH:

      - 5
      - ``MTK_FD_RESULT_DET``
      - face size index.

Here we assumes the fields to be defined as following:

#define MTK_FD_RESULT_FACE_ID_WIDTH         12
#define MTK_FD_RESULT_RSV_WIDTH             1
#define MTK_FD_RESULT_X0_WIDTH              10
#define MTK_FD_RESULT_Y0_WIDTH              10
#define MTK_FD_RESULT_X1_WIDTH              10
#define MTK_FD_RESULT_Y1_WIDTH              10
#define MTK_FD_RESULT_FCV_WIDTH             18
#define MTK_FD_RESULT_RIP_WIDTH             4
#define MTK_FD_RESULT_ROP_WIDTH             3
#define MTK_FD_RESULT_DET_WIDTH             5
