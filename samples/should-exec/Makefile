# SPDX-License-Identifier: BSD-3-Clause

userprogs-always-y := set-should-exec

userccflags += -I usr/include

.PHONY: all clean

all:
	$(MAKE) -C ../.. samples/should-exec/

clean:
	$(MAKE) -C ../.. M=samples/should-exec/ clean
