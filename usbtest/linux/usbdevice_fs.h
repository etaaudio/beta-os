/* Lets eta-usb's usb_dac.c be built on FreeBSD unchanged: its two requests and its transfer list by the names it uses.
 * usbplay.c carries them out FreeBSD's way (dac_ioctl). Written from what usb_dac.c needs. SPDX-License-Identifier: MIT */
#ifndef USBDEVICE_FS_H
#define USBDEVICE_FS_H
#include <stdint.h>

#define USBDEVFS_CONTROL 1
#define USBDEVFS_SETINTERFACE 2
#define USBDEVFS_URB_TYPE_ISO 0
#define USBDEVFS_URB_ISO_ASAP 0

struct usbdevfs_ctrltransfer { uint8_t bRequestType, bRequest; uint16_t wValue, wIndex, wLength; uint32_t timeout; void *data; };
struct usbdevfs_setinterface { unsigned interface, altsetting; };
struct usbdevfs_iso_packet_desc { unsigned length, actual_length, status; };
struct usbdevfs_urb {
    int type;
    unsigned char endpoint;
    unsigned flags;
    void *buffer;
    int buffer_length, number_of_packets;
    void *usercontext;
    struct usbdevfs_iso_packet_desc iso_frame_desc[];
};
#endif
