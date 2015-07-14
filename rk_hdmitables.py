#!/usr/bin/env python2
# Copyright (c) 2015 The Chromium OS Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import sys

# Things seem to magically change in the tables at these TMDS rates.
# Specifically looking at NO pixel repetition in the table:
#
#   0       - 44.9    - output divider is 0b11
#   49.5    - 90.0    - output divider is 0b10
#   94.5    - 182.75  - output divider is 0b01
#   185.625 -         - output divider is 0b00
#
# You can also notice that MPLL charge pump settings change at similar times.

RATE1 = 46000000
RATE2 = 92000000
RATE3 = 184000000


class HexInt(long):
  """An int that prints out as hex but is still just a number."""

  def __repr__(self):
    try:
      width = getattr(self, 'width')
    except AttributeError:
      width = 4
    return '%#0*x' % (2 * width + 2, self)

  def __str__(self):
    return repr(self)


def make_mpll(rate, depth, pixel_rep=0):
  assert pixel_rep == 0, "Untested with non-zero pixel rep and probably wrong"

  tmds = (rate * depth) / 8. * (pixel_rep + 1)

  if depth == 8:
    prep_div = 0
  elif depth == 10:
    prep_div = 1
  elif depth == 12:
    prep_div = 2
  elif depth == 16:
    prep_div = 3

  # Rates 340MHz and higher are HDMI 2.0
  # From tables, tmdsmhl_cntrl is 100% correlated with HDMI 1.4 vs 2.0
  if tmds < 340000000:
    opmode = 0 # HDMI 1.4
    tmdsmhl_cntrl = 0x0
  else:
    opmode = 1 # HDMI 2.0
    tmdsmhl_cntrl = 0x3

  # Keep the rate within the proper range with the output divider control
  if tmds < RATE1:
    n_cntrl       = 0x3  # output divider: 0b11
  elif tmds < RATE2:
    n_cntrl       = 0x2  # output divider: 0b10
  elif tmds < RATE3:
    n_cntrl       = 0x1  # output divider: 0b01
  else:
    n_cntrl       = 0x0  # output divider: 0b00

  # Need to make the dividers work out
  #
  # This could be done algorithmically, but let's not for now.  We show the
  # math to make this work out below as an assert.
  if n_cntrl == 0x3:
    if depth == 8:
      fbdiv2_cntrl  = 0x2  # feedback div1: / 2 (no +1)
      fbdiv1_cntrl  = 0x3  # feedback div2: / 4
      ref_cntrl     = 0x0  # input divider: / 1
    elif depth == 10:
      fbdiv2_cntrl  = 0x5  # feedback div1: / 5 (no +1)
      fbdiv1_cntrl  = 0x1  # feedback div2: / 2
      ref_cntrl     = 0x0  # input divider: / 1
    elif depth == 12:
      fbdiv2_cntrl  = 0x3  # feedback div1: / 3 (no +1)
      fbdiv1_cntrl  = 0x3  # feedback div2: / 4
      ref_cntrl     = 0x0  # input divider: / 1
    elif depth == 16:
      # Guess:
      fbdiv2_cntrl  = 0x4  # feedback div1: / 4 (no +1)
      fbdiv1_cntrl  = 0x3  # feedback div2: / 4
      ref_cntrl     = 0x0  # input divider: / 1

  elif n_cntrl == 0x2:
    if depth == 8:
      fbdiv2_cntrl  = 0x1  # feedback div1: / 1 (no +1)
      fbdiv1_cntrl  = 0x3  # feedback div2: / 4
      ref_cntrl     = 0x0  # input divider: / 1
    elif depth == 10:
      fbdiv2_cntrl  = 0x5  # feedback div1: / 5 (no +1)
      fbdiv1_cntrl  = 0x0  # feedback div2: / 1
      ref_cntrl     = 0x0  # input divider: / 1
    elif depth == 12:
      fbdiv2_cntrl  = 0x2  # feedback div1: / 2 (no +1)
      fbdiv1_cntrl  = 0x2  # feedback div2: / 3
      ref_cntrl     = 0x0  # input divider: / 1
    elif depth == 16:
      fbdiv2_cntrl  = 0x2  # feedback div1: / 2 (no +1)
      fbdiv1_cntrl  = 0x3  # feedback div2: / 4
      ref_cntrl     = 0x0  # input divider: / 1

  elif n_cntrl == 0x1:
    if depth == 8:
      fbdiv2_cntrl  = 0x1  # feedback div1: / 1 (no +1)
      fbdiv1_cntrl  = 0x1  # feedback div2: / 2
      ref_cntrl     = 0x0  # input divider: / 1
    elif depth == 10:
      fbdiv2_cntrl  = 0x5  # feedback div1: / 5 (no +1)
      fbdiv1_cntrl  = 0x0  # feedback div2: / 1
      ref_cntrl     = 0x1  # input divider: / 2
    elif depth == 12:
      fbdiv2_cntrl  = 0x1  # feedback div1: / 1 (no +1)
      fbdiv1_cntrl  = 0x2  # feedback div2: / 3
      ref_cntrl     = 0x0  # input divider: / 1
    elif depth == 16:
      fbdiv2_cntrl  = 0x1  # feedback div1: / 1 (no +1)
      fbdiv1_cntrl  = 0x3  # feedback div2: / 4
      ref_cntrl     = 0x0  # input divider: / 1

  elif n_cntrl == 0x0:
    if depth == 8:
      fbdiv2_cntrl  = 0x1  # feedback div1: / 1 (no +1)
      fbdiv1_cntrl  = 0x0  # feedback div2: / 1
      ref_cntrl     = 0x0  # input divider: / 1
    elif depth == 10:
      fbdiv2_cntrl  = 0x5  # feedback div1: / 5 (no +1)
      fbdiv1_cntrl  = 0x0  # feedback div2: / 1
      ref_cntrl     = 0x3  # input divider: / 4
    elif depth == 12:
      fbdiv2_cntrl  = 0x1  # feedback div1: / 1 (no +1)
      fbdiv1_cntrl  = 0x2  # feedback div2: / 3
      ref_cntrl     = 0x1  # input divider: / 2
    elif depth == 16:
      fbdiv2_cntrl  = 0x1  # feedback div1: / 1 (no +1)
      fbdiv1_cntrl  = 0x1  # feedback div2: / 2
      ref_cntrl     = 0x0  # input divider: / 1

  # Double check with math; this formula derived from the table.
  total_div = (fbdiv2_cntrl * (fbdiv1_cntrl + 1) * (1 << (3 - n_cntrl)) /
	       (ref_cntrl + 1))
  assert depth == total_div, \
	"Error with rate=%d, tmds=%d, depth=%d, n_cntrl=%d, pixel_rep=%d" % (
	  rate, tmds, depth, n_cntrl, pixel_rep)

  # Could be done by math, but this makes it more obvious I think...
  if n_cntrl == 3:
    gmp_cntrl = 0
  elif n_cntrl == 2:
    gmp_cntrl = 1
  elif n_cntrl == 1:
    gmp_cntrl = 2
  elif n_cntrl == 0:
    gmp_cntrl = 3

  return (HexInt((n_cntrl << 0) |
		 (ref_cntrl << 2) |
		 (fbdiv1_cntrl << 4) |
		 (fbdiv2_cntrl << 6) |
		 (opmode << 9) |
		 (tmdsmhl_cntrl << 11) |
		 (prep_div << 13)),
	  HexInt(gmp_cntrl))

def do_mpll_loop():
  mpll_cfg_table = {}
  last_mpll_cfg = None
  last_rate = None

  for rate in xrange(13500000, 600001000, 1000):
    for8bpp = make_mpll(rate, 8)
    for10bpp = make_mpll(rate, 10)
    for12bpp = make_mpll(rate, 12)

    mpll_cfg = (for8bpp, for10bpp, for12bpp)
    if (mpll_cfg != last_mpll_cfg) and (last_rate is not None):
      mpll_cfg_table[last_rate] = last_mpll_cfg

    last_rate = rate
    last_mpll_cfg = mpll_cfg

  mpll_cfg_table[last_rate] = last_mpll_cfg

  print "\t",
  for rate in sorted(mpll_cfg_table.keys()):
    print ("{\n"
	   "\t\t%d, {\n"
	   "\t\t\t{ %#06x, %#06x },\n"
	   "\t\t\t{ %#06x, %#06x },\n"
	   "\t\t\t{ %#06x, %#06x },\n"
	   "\t\t},\n"
	   "\t}, ") % (
	   rate,
	   mpll_cfg_table[rate][0][0], mpll_cfg_table[rate][0][1],
	   mpll_cfg_table[rate][1][0], mpll_cfg_table[rate][1][1],
	   mpll_cfg_table[rate][2][0], mpll_cfg_table[rate][2][1]),
  print

def make_cur_ctr(rate, depth, pixel_rep=0):
  assert pixel_rep == 0, "Untested with non-zero pixel rep and probably wrong"

  tmds = (rate * depth) / 8. * (pixel_rep + 1)

  if tmds < RATE1:
    return 0x18
  elif tmds < RATE2:
    return 0x28

  # I have no idea why the below is true, but it is the simplest rule I could
  # come up with that matched the tables...
  if depth == 8:
    if tmds < 348500000:
      return 0x38
    return 0x18
  elif depth == 16:
    if tmds < 576000000:
      return 0x38
    return 0x28
  else:
    return 0x38

def do_curr_ctrl_loop():
  cur_ctrl_table = {}
  last_cur_ctrl = None
  last_rate = None

  for rate in xrange(13500000, 600001000, 1000):
    for8bpp = make_cur_ctr(rate, 8)
    for10bpp = make_cur_ctr(rate, 10)
    for12bpp = make_cur_ctr(rate, 12)

    cur_ctrl = (for8bpp, for10bpp, for12bpp)
    if (cur_ctrl != last_cur_ctrl) and (last_rate is not None):
      cur_ctrl_table[last_rate] = last_cur_ctrl

    last_rate = rate
    last_cur_ctrl = cur_ctrl

  cur_ctrl_table[last_rate] = last_cur_ctrl

  print "\t",
  for rate in sorted(cur_ctrl_table.keys()):
    print ("{\n"
	   "\t\t%d, { %#06x, %#06x, %#06x },\n"
	   "\t}, ") % (
	   rate,
	   cur_ctrl_table[rate][0],
	   cur_ctrl_table[rate][1],
	   cur_ctrl_table[rate][2]),
  print


def do_phy_config_help():
  # From HDMI spec
  vph_rxterm = 3.3
  rxterm = 50

  # We could try different rates...
  rate = 148500000

  # I have no idea where these come from...
  symon = 1 # tx_symon
  traon = 0 # tx_traon
  trbon = 0 # tx_trbon

  if (symon, traon, trbon) == (0, 0, 0):
    assert False, "Not valid?"
  elif (symon, traon, trbon) == (1, 0, 0):
    preemph = 0.00
  elif (symon, traon, trbon) == (1, 0, 1):
    preemph = 0.08
  elif (symon, traon, trbon) == (1, 1, 0):
    preemph = 0.17
  elif (symon, traon, trbon) == (1, 1, 1):
    preemph = 0.25
  else:
    assert False, "Not valid"

  # Notes:
  # - swing needs to be between .4 and .6
  # - If <= 165MHz, vhi is (vph_rxterm + .01) thru (vph_rxterm - .01)
  # - If >  165MHz, vhi is (vph_rxterm + .01) thru (vph_rxterm - .2)
  # - If <= 165MHz, vlo is (vph_rxterm - .4)  thru (vph_rxterm - .6)
  # - If >  165MHz, vlo is (vph_rxterm - .4)  thru (vph_rxterm - .7)
  #
  # TODO: I'm not sure we can actually reach vhi of 3.3 +/- .01
  # TODO: How do we pick amongst all of these?

  if rate <= 165000000:
    v_hi_min = 3.19  # Should be (vph_rxterm - .01), but not possible?
    v_hi_max = (vph_rxterm + .01)
    v_lo_min = (vph_rxterm - .6)
    v_lo_max = (vph_rxterm - .4)
  else:
    v_hi_min = (vph_rxterm - .2)
    v_hi_max = (vph_rxterm + .01)
    v_lo_min = (vph_rxterm - .7)
    v_lo_max = (vph_rxterm - .4)

  for swing_mv in xrange(400, 601):
    v_swing = swing_mv / 1000.

    for rterm in (50, 57.14, 66.67, 80, 100, 133, 200):
      v_lo = (vph_rxterm -
	      v_swing / (1 - preemph) -
	      (v_swing * rxterm * (1 + preemph)) / (2 * rterm * (1 - preemph)))
      lvl = (.772 - (vph_rxterm - v_lo)) / 0.01405
      v_hi = v_lo + v_swing

      #if ((lvl > 0) and (.4 <= v_swing <= .6) and
	  #(v_hi_min <= v_hi <= v_hi_max) and
	  #(v_lo_min <= v_lo <= v_lo_max)):
      print "lvl = %4.1f, term=%3d, vlo = %.2f, vhi=%.2f, vswing = %.2f" % (
	lvl, rterm, v_lo, v_hi, v_swing)


def main():
  print "MPLL"
  do_mpll_loop()

  print "CURR CTRL"
  do_curr_ctrl_loop()

  print "PHY"
  do_phy_config_help()


if __name__ == '__main__':
  main(*sys.argv[1:])
