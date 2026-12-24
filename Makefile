CC      = gcc
CFLAGS  = -Wall -Wextra -O2 $(shell pkg-config --cflags libusb-1.0)
LDLIBS  = $(shell pkg-config --libs libusb-1.0)

usbinfo: src/usbinfo.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f usbinfo
