# USB Fingerprint Sensor Analysis (Synaptics 06cb:00be)

A small, safety-first study of the USB interface of the fingerprint sensor in a
ThinkPad L13 Yoga running Fedora.

## Status

| Part | Status |
|---|---|
| Descriptor analysis | Done: see [docs/fingerprint_desc.txt](docs/fingerprint_desc.txt) |
| Read-only libusb tool | Done: see [src/usbinfo.c](src/usbinfo.c) |
| Traffic capture (usbmon/Wireshark) | Done, limited: control transfers only, no data-endpoint traffic without a driver |
| Protocol decoding | **Not possible with this data**: see [docs/protocol.md](docs/protocol.md) |

This is **not** a driver. The sensor uses a vendor-specific protocol that is
likely complex and possibly encrypted, so writing a driver was out of scope.
Passive captures showed only standard control transfers; the sensor sent
nothing on its data endpoints without a driver, so no protocol was decoded.
See `docs/protocol.md` for the evidence and limits.

## What was learned

- The device is a Full Speed USB 2.0 device with a vendor-specific class
  (255), so no standard class driver such as HID applies.
- It has one interface with three endpoints: a bulk OUT, a bulk IN (both 64
  bytes) and an interrupt IN (8 bytes, polled every 4 ms).
- The roles of those endpoints (commands, responses, events) are
  **hypotheses** until traffic is captured. The descriptors alone cannot
  prove them.

## Method

1. Read descriptors with `lsusb -v -d 06cb:00be` and interpret every field.
2. Reimplement the read with libusb and compare the output field by field
   against `lsusb`.
3. Keep evidence and hypotheses separate in all documents.

## Build and run the tool

Requires gcc, pkg-config and libusb development headers. On Fedora:

    sudo dnf install gcc pkgconf-pkg-config libusb1-devel

Then:

    make
    ./usbinfo                 # defaults to 06cb:00be
    ./usbinfo 8087 0026       # any other VID PID, in hex

The tool matches by VID:PID because USB addresses change between boots. It
lists all devices, then prints the descriptors and endpoints of the match.
## Example output from my device:
```bash
 make usbinfo
gcc -Wall -Wextra -O2 -I/usr/include/libusb-1.0 -o usbinfo src/usbinfo.c -lusb-1.0
❯ ./usbinfo
6 USB device(s) on the system:
  1d6b:0003
  056a:51f6
  06cb:00be
  13d3:56a6
  8087:0aaa
  1d6b:0002

Found 06cb:00be
  bcdUSB 2.00, speed: Full Speed (12 Mbps)
  Device class 255, subclass 16, protocol 255
  bMaxPacketSize0 8 (control endpoint)
  iManufacturer 0, iProduct 0, iSerial 1 (value REDACTED)
  Configurations: 1
  Configuration 1: 1 interface(s), bmAttributes 0xa0 (remote wakeup), MaxPower raw value 50 (x2 mA at Full Speed = 100 mA)
  Interface 0 (alt 0): class 255, subclass 0, protocol 0, 3 endpoint(s)
    EP 1 OUT (0x01): Bulk, wMaxPacketSize 64, bInterval 0
    EP 1 IN  (0x81): Bulk, wMaxPacketSize 64, bInterval 0
    EP 3 IN  (0x83): Interrupt, wMaxPacketSize 8, bInterval 4
❯ ./usbinfo 06cb 00be
6 USB device(s) on the system:
  1d6b:0003
  056a:51f6
  06cb:00be
  13d3:56a6
  8087:0aaa
  1d6b:0002

Found 06cb:00be
  bcdUSB 2.00, speed: Full Speed (12 Mbps)
  Device class 255, subclass 16, protocol 255
  bMaxPacketSize0 8 (control endpoint)
  iManufacturer 0, iProduct 0, iSerial 1 (value REDACTED)
  Configurations: 1
  Configuration 1: 1 interface(s), bmAttributes 0xa0 (remote wakeup), MaxPower raw value 50 (x2 mA at Full Speed = 100 mA)
  Interface 0 (alt 0): class 255, subclass 0, protocol 0, 3 endpoint(s)
    EP 1 OUT (0x01): Bulk, wMaxPacketSize 64, bInterval 0
    EP 1 IN  (0x81): Bulk, wMaxPacketSize 64, bInterval 0
    EP 3 IN  (0x83): Interrupt, wMaxPacketSize 8, bInterval 4
```
  
## Safety rules followed

- **Passive only.** The tool never claims an interface and never sends a
  transfer. It only reads descriptors the kernel already cached.
- **No replay, no guessed commands.** A wrong firmware-related command can
  permanently disable a sensor.
- **Serial number redacted.** The tool never prints it.
- **No raw captures published.** They may contain fingerprint data or other
  devices' traffic (`.gitignore` blocks them).
- **No vendor firmware or driver binaries are included.**

## Related work

[synaTudor](https://github.com/Popax21/synaTudor) is a community project that
runs the Windows Synaptics driver on Linux. I built it on Fedora system but did not
get it working (fprintd reported no devices) and did not investigate further.There are restrictions in userspace and huge security concerns which make communication to device impossible currently.
