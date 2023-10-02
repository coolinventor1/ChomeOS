# SPDX-License-Identifier: GPL-2.0
#
# Makefile for linux/drivers/platform/x86/intel/socwatch
# Intel Socwatch Drivers
#

intel_socwatch-y		:= sw_collector.o \
				   sw_counter_list.o \
				   sw_driver.o \
				   sw_file_ops.o \
				   sw_hardware_io.o \
				   sw_internal.o \
				   sw_mem.o \
				   sw_ops_provider.o \
				   sw_output_buffer.o \
				   sw_pci.o \
				   sw_pmt.o \
				   sw_reader.o \
				   sw_telem.o \
				   sw_trace_notifier_provider.o \
				   sw_tracepoint_handlers.o
obj-$(CONFIG_INTEL_SOCWATCH)	+= intel_socwatch.o
