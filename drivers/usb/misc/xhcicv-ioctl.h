/* SPDX-License-Identifier: (GPL-2.0+) */
/*
 * XHCI Compliance Driver - IOCTLs and structure defines
 *
 * Copyright (C) 2026 USB-IF
 * Author: USB-IF <admin@usb.org>
 */

#ifndef _XHCICV_IOCTL_H
#define _XHCICV_IOCTL_H

//#include <sys/ioctl.h>

struct xhcicv_64bit_register {
    uint32_t   reg_sel;
    uint32_t   reg_offset;
    uint64_t   reg_value;
} __attribute__((__packed__));

struct xhcicv_32bit_register {
    uint32_t   reg_sel;
    uint32_t   reg_offset;
    uint32_t   reg_value;
} __attribute__((__packed__));

struct xhcicv_allocate_buffer {
    void        *buf_handle;
    void        *virt_addr;
    uint64_t    phy_addr;
    uint32_t    length;
    uint32_t    alignment;
} __attribute__((__packed__));

struct xhcicv_read_write_buffer {
    void        *buf_handle;
    uint32_t    offset;
    uint32_t    length;
    void    *data;
} __attribute__((__packed__));

struct xhcicv_event_trb {
    uint16_t interrupter;
    uint32_t timeout;
    uint32_t trb_raw[4];
} __attribute__((__packed__));

struct xhcicv_wait_for_interrupt {
    uint32_t timeout_ms;
    uint32_t interrupter;
} __attribute__((__packed__));

/*
 * Extended controller Info
 */
struct xhcicv_hc_info_ext {
    /*
     * These are for PCIe devices - Currently Not used
     */
    uint16_t    vendor_id;
    uint16_t    device_id;
    uint8_t     revision_id;

    /*
     * XHCI Capability Register -> InterfaceVersionNumber
     */
    uint16_t    interface_version;
} __attribute__((__packed__));

#endif /* _XHCICV_IOCTL_H */
