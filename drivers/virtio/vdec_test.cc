/*
 * Test program for virtio_vdec
 *
 * This program is only for development.
 * DO NOT merge the patch with this file.
 *
 * Build command for kevin:
 * (chroot)$ armv7a-cros-linux-gnueabi-clang++ -static vdec_test.cc -o vdec_test.out
 */

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/stat.h>

#include <linux/videodev2.h>

int main(int argc, char *argv[]) {
  const char* path = "/dev/video0";
  if (argc == 2) {
    path = argv[1];
  }

  int fd = open(path, O_RDWR);
  if (fd < 0) {
    printf("Failed to open %s\n", argv[1]);
    exit(1);
  }

  struct v4l2_capability caps;
  memset(&caps, 0, sizeof(caps));
  int ret = ioctl(fd, VIDIOC_QUERYCAP, &caps);
  if (ret < 0) {
    printf("Error: %d", ret);
    exit(1);
  }
  printf("OK: cap\n");
  printf("capabilities: 0x%08x\n", caps.device_caps);


  struct v4l2_frmsizeenum frm;
  memset(&frm, 0, sizeof(frm));
  frm.index = 0;
  frm.pixel_format = (unsigned int)'V' | 'P' << 8 | '8' << 16 | 'F'<< 24;
  ret = ioctl(fd, VIDIOC_ENUM_FRAMESIZES, &frm);
  if (ret < 0) {
    printf("Failed to enum_framesizes\n");
    exit(1);
  }

  assert(frm.type == V4L2_FRMSIZE_TYPE_STEPWISE);

  printf("min-w:  %u\n", frm.stepwise.min_width);
  printf("max-w:  %u\n", frm.stepwise.max_width);
  printf("step-w: %u\n", frm.stepwise.step_width);

  printf("min-h:  %u\n", frm.stepwise.min_height);
  printf("max-h:  %u\n", frm.stepwise.max_height);
  printf("step-h: %u\n", frm.stepwise.step_height);

  printf("OK: frm\n");
}
