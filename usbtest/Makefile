# On FreeBSD: make -C usbtest   SPDX-License-Identifier: MIT
.MAIN: usbplay
usbplay: usbplay.c ../eta-usb/usb_dac.c ../eta-usb/usb_dac.h linux/usbdevice_fs.h
	cc -O2 -g -Wall -Wextra -Werror -I. -Dioctl=dac_ioctl -c ../eta-usb/usb_dac.c -o usb_dac.o
	cc -O2 -g -Wall -Wextra -Werror -I. usbplay.c usb_dac.o -lm -o usbplay
