# Protocol Notes: Synaptics 06cb:00be

## Summary

Two short passive captures were taken with usbmon (dumpcap on `usbmon1`,
analysed with tshark). **No traffic was observed on the sensor's bulk or
interrupt endpoints, so none of the sensor's own protocol was decoded.** The
only traffic seen was standard control transfers on endpoint 0.

## Method

- `sudo modprobe usbmon`, then `dumpcap -i usbmon1 -a duration:N -w /tmp/file.pcapng`
- Filtered to the sensor with `usb.device_address == <N>`. The address changes
  between boots, so it was re-read with `lsusb -d 06cb:00be` before each analysis.
- Raw captures are not published. They record the whole bus.

## Captures

| Capture | Duration | Action | Sensor packets | Endpoints seen |
|---|---|---|---|---|
| s0_check | 15 s | Idle, plus one `lsusb -v` run to prove the pipeline | 22 | 0x80 (control) only |
| s2_touch | 30 s | One finger, three touches of about 2 s | 8 | 0x80 (control) only |

## Evidence (observed)

1. Control transfers decoded from the setup packets:
   - GET_STATUS (bRequest 0), 2-byte answer.
   - GET_DESCRIPTOR (bRequest 6) for the device (18 bytes) and configuration
     (9 bytes, then the full 39 bytes). These sizes match
     [descriptors.md](descriptors.md), including `wTotalLength` = 39.
   - GET_DESCRIPTOR for types 0x06 and 0x0a returned 0 bytes. Per the USB 2.0
     spec these are the device qualifier and (I believe) debug descriptors;
     the completion status was not checked.
2. No packets on EP1 OUT (0x01), EP1 IN (0x81) or EP3 IN (0x83) in either
   capture, including during the three touches.

## Interpretation (not proven)

- usbmon records only requests that host software submits. The sensor's
  interrupt endpoint (EP3 IN) is polled only when a driver asks to read it. So
  the silence most likely means no software was talking to the sensor. It does
  **not** show that the sensor failed to detect the touches.
- The endpoint-role hypotheses (EP1 OUT commands, EP1 IN responses, EP3 IN
  events) remain **untested**.
- The origin of the later control requests (and whether the extra descriptor
  requests came from `lsusb -v`) was not verified. A capture with no `lsusb`
  running would settle it.

## Limitations

- One capture per scenario, 15 s and 30 s. Touch times were not logged but i did count the number of times i touched the sensors for how many intervals which came out to be 5 touches in 15 secs resting finger for 2 seconds on the hardware.
- To my knowledge no working sensor driver was attached (the synaTudor attempt,The synaTudor doesnot work given the restictions in userspace )
  
- The "same finger x5" and "different finger" scenarios were not run: with no
  data endpoint traffic there was nothing to compare.

## Not decoded

Message framing, header bytes, command set, and whether payloads are
encrypted are all unknown.

## How to continue

Traffic on the data endpoints needs software that actually talks to the sensor
(for example the vendor driver on Windows captured with USBPcap, or a working
Linux driver). Rules for any future work: passive capture only, never replay
or guess commands, never publish raw captures.
