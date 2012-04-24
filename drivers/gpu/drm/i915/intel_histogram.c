/*
 * Copyright 2012 The Chromium OS Authors.
 * All Rights Reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sub license, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice (including the
 * next paragraph) shall be included in all copies or substantial portions
 * of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR
 * ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 */



#include "drmP.h"
#include "drm.h"
#include "i915_drm.h"
#include "i915_drv.h"
#include "i915_trace.h"
#include "intel_drv.h"

/* gamma 2.2 */

static unsigned gamma_curve[256] =
{
0
,82
,113
,136
,155
,171
,186
,200
,212
,224
,235
,245
,255
,264
,274
,282
,291
,299
,307
,314
,322
,329
,336
,343
,349
,356
,362
,369
,375
,381
,387
,393
,398
,404
,409
,415
,420
,425
,431
,436
,441
,446
,451
,455
,460
,465
,470
,474
,479
,483
,488
,492
,497
,501
,505
,509
,514
,518
,522
,526
,530
,534
,538
,542
,546
,550
,553
,557
,561
,565
,568
,572
,576
,579
,583
,587
,590
,594
,597
,601
,604
,607
,611
,614
,618
,621
,624
,627
,631
,634
,637
,640
,644
,647
,650
,653
,656
,659
,662
,665
,668
,672
,675
,678
,680
,683
,686
,689
,692
,695
,698
,701
,704
,707
,709
,712
,715
,718
,721
,723
,726
,729
,732
,734
,737
,740
,743
,745
,748
,751
,753
,756
,758
,761
,764
,766
,769
,771
,774
,776
,779
,781
,784
,786
,789
,791
,794
,796
,799
,801
,804
,806
,809
,811
,813
,816
,818
,821
,823
,825
,828
,830
,832
,835
,837
,839
,842
,844
,846
,849
,851
,853
,855
,858
,860
,862
,864
,867
,869
,871
,873
,875
,878
,880
,882
,884
,886
,888
,891
,893
,895
,897
,899
,901
,903
,906
,908
,910
,912
,914
,916
,918
,920
,922
,924
,926
,928
,930
,933
,935
,937
,939
,941
,943
,945
,947
,949
,951
,953
,955
,957
,959
,961
,963
,964
,966
,968
,970
,972
,974
,976
,978
,980
,982
,984
,986
,988
,990
,991
,993
,995
,997
,999
,1001
,1003
,1005
,1006
,1008
,1010
,1012
,1014
,1016
,1018
,1019
,1021
,1023
};

#define NUM_BINS 32
#define MAX_BACKLIGHT 4882

#define BLM_HIST_CTL			0x48260
#define  ENH_HIST_ENABLE		(1<<31)
#define  ENH_MODIF_TBL_ENABLE		(1<<30)
#define  ENH_PIPE_A_SELECT		(0<<29)
#define  ENH_PIPE_B_SELECT		(1<<29)
#define  HIST_MODE_YUV			(0<<24)
#define  HIST_MODE_HSV			(1<<24)
#define  ENH_MODE_DIRECT		(0<<13)
#define  ENH_MODE_ADDITIVE		(1<<13)
#define  ENH_MODE_MULTIPLICATIVE	(2<<13)
#define  BIN_REGISTER_SET		(1<<11)

#define BLM_HIST_ENH			0x48264

#define BLM_HIST_GUARD_BAND		0x48268
#define  BLM_HIST_INTR_ENABLE		(1<<31)
#define  BLM_HIST_EVENT_STATUS		(1<<30)
#define  BLM_HIST_INTR_DELAY_MASK	(0xFF<<22)
#define  BLM_HIST_INTR_DELAY_SHIFT	22

/*
 * A quick note about the histogram functionality implementation:
 * If we let it run at will, it will generate a lot of interrupts which tends
 * to wake the CPU and waste power. This is a bad idea for a power saving
 * feature. Instead, we couple it to the vblank interrupt since that means we
 * drew something. This means that we do not react to non-pageflipped GL
 * updates, or updates to the front buffer, and also adds a little bit of
 * extra latency. But it is an acceptable tradeoff to make.
 */

void intel_histogram(struct drm_device* dev, int pipe)
{
	drm_i915_private_t *dev_priv = dev->dev_private;
	int level[NUM_BINS];
	int sum = 0;
	int ratio, i, delta, multiplier;
	int tail_sum = 0;
	static int previous_ratio = 255;

	/* Make sure we ack the previous IRQ. Even though we do not get those
	 * IRQs (see above explanation), we must still ack them otherwise
	 * the histogram data doesn't get updated any more.
	 */
	I915_WRITE(BLM_HIST_GUARD_BAND, BLM_HIST_INTR_ENABLE |
					BLM_HIST_EVENT_STATUS |
					(4 << BLM_HIST_INTR_DELAY_SHIFT));

	for(i = 0;i < NUM_BINS;i++)
	{
		I915_WRITE(BLM_HIST_CTL, ENH_HIST_ENABLE |
					 ENH_MODIF_TBL_ENABLE |
					 (pipe * ENH_PIPE_B_SELECT) |
					 HIST_MODE_YUV |
					 ENH_MODE_ADDITIVE |
					 i);
		level[i] = I915_READ(BLM_HIST_ENH);
		sum += level[i];
	}

	i = 255;
	while((i >= 0) && (tail_sum < sum/200))
	{
		tail_sum += level[i/8] / 8;
		i--;
	}

	ratio = i;
	if (ratio<50) ratio = 50;

	delta = abs(ratio - previous_ratio)/2;
	if (delta<1) delta=1;

	if (ratio > previous_ratio)
		previous_ratio += delta;
	if (ratio < previous_ratio)
		previous_ratio -= delta;

	multiplier = gamma_curve[previous_ratio];
	for(i = 0;i < NUM_BINS;i++)
	{
		int base_value = i * 8 * 4;
		int correction_level = base_value - base_value * multiplier / 1023;
		I915_WRITE(BLM_HIST_CTL, ENH_HIST_ENABLE |
					 ENH_MODIF_TBL_ENABLE |
					 (pipe * ENH_PIPE_B_SELECT) |
					 HIST_MODE_YUV |
					 ENH_MODE_ADDITIVE |
					 BIN_REGISTER_SET |
					 i);
		I915_WRITE(BLM_HIST_ENH, correction_level);
	}

	{
		int new_backlight = (MAX_BACKLIGHT-1) * previous_ratio / 255;
		I915_WRITE(BLC_PWM_CPU_CTL, new_backlight);
	}
}

void intel_set_histogram(struct drm_device* dev, int pipe)
{
	/* Fill this up */
}

