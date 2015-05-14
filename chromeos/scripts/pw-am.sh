#!/bin/sh
#
# Idea and implementation:  Koen Kooi
# Multiple patches support: Marcin Juszkiewicz
#
# This script will fetch an 'mbox' patch from patchwork and git am it
# usage: pw-am.sh <number>
# example: 'pw-am.sh 221' will get the patch from
#   https://patchwork.kernel.org/patch/221/

URL=https://patchwork.kernel.org/patch/

for patchnumber in $@;
do
	wget -nv ${URL}$patchnumber/mbox/ -O pw-am-$patchnumber.patch
	git am --3way -s pw-am-$patchnumber.patch
	rm pw-am-$patchnumber.patch
done
