/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */

#ifndef __UAPI_MTK_FD_V4L2_CONTROLS_H__
#define __UAPI_MTK_FD_V4L2_CONTROLS_H__

#include <linux/v4l2-controls.h>

/* Control the user defined image widths and heights
 * to be scaled and performed face detection in FD HW.
 * MTK FD support up to 14 user defined image sizes to perform face detection.
 */
#define V4L2_CID_MTK_FD_SCALE_IMG_WIDTH		(V4L2_CID_USER_MTK_FD_BASE + 0x01)
#define V4L2_CID_MTK_FD_SCALE_IMG_HEIGHT	(V4L2_CID_USER_MTK_FD_BASE + 0x02)

/* Control the numbers of user defined image sizes.
 * The default value is 0 which means user is not going
 * to define the specific image sizes.
 */
#define V4L2_CID_MTK_FD_SCALE_IMG_NUM		(V4L2_CID_USER_MTK_FD_BASE + 0x03)

/* Control the Face Pose to be detected.
 * Here describe the value as following:
 * {0, detect the front face with rotation from 0 to 270 degrees},
 * {1, detect the front face with rotation from 0 to 240 and 300 degrees},
 * {2, detect the front face with rotation from 0 to 240 and 330 degrees},
 * {3, detect the front face with rotation from 0 to 240 and left side face}.
 */
#define V4L2_CID_MTK_FD_DETECT_POSE		(V4L2_CID_USER_MTK_FD_BASE + 0x04)
#define V4L2_CID_MTK_FD_DETECT_SPEEDUP		(V4L2_CID_USER_MTK_FD_BASE + 0x05)
#define V4L2_CID_MTK_FD_EXTRA_MODEL		(V4L2_CID_USER_MTK_FD_BASE + 0x06)

/* We reserve 16 controls for this driver. */
#define V4L2_CID_MTK_FD_MAX			16
#endif /* __UAPI_MTK_FD_V4L2_CONTROLS_H__ */
