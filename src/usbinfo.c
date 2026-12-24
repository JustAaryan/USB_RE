/*
 * usbinfo.c - read-only USB descriptor viewer
 *
 * Usage: ./usbinfo [VID PID]      (hex values, default: 06cb 00be)
 *
 * SAFETY RULE: this tool never calls libusb_claim_interface and never
 * performs any transfer. It only reads descriptors that the kernel has
 * already cached, so it sends nothing to the device and usually does not
 * need root. The serial number is deliberately never printed.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <libusb-1.0/libusb.h>

static const char *transfer_type(uint8_t attrs)
{
    switch (attrs & LIBUSB_TRANSFER_TYPE_MASK) {
    case LIBUSB_TRANSFER_TYPE_CONTROL:     return "Control";
    case LIBUSB_TRANSFER_TYPE_ISOCHRONOUS: return "Isochronous";
    case LIBUSB_TRANSFER_TYPE_BULK:        return "Bulk";
    case LIBUSB_TRANSFER_TYPE_INTERRUPT:   return "Interrupt";
    }
    return "Unknown";
}

static const char *speed_name(int speed)
{
    switch (speed) {
    case LIBUSB_SPEED_LOW:        return "Low Speed (1.5 Mbps)";
    case LIBUSB_SPEED_FULL:       return "Full Speed (12 Mbps)";
    case LIBUSB_SPEED_HIGH:       return "High Speed (480 Mbps)";
    case LIBUSB_SPEED_SUPER:      return "SuperSpeed (5 Gbps)";
    case LIBUSB_SPEED_SUPER_PLUS: return "SuperSpeed+ (10 Gbps)";
    }
    return "Unknown";
}

static void print_interface(const struct libusb_interface_descriptor *alt)
{
    printf("  Interface %u (alt %u): class %u, subclass %u, protocol %u, "
           "%u endpoint(s)\n",
           alt->bInterfaceNumber, alt->bAlternateSetting,
           alt->bInterfaceClass, alt->bInterfaceSubClass,
           alt->bInterfaceProtocol, alt->bNumEndpoints);

    for (int e = 0; e < alt->bNumEndpoints; e++) {
        const struct libusb_endpoint_descriptor *ep = &alt->endpoint[e];
        int is_in = (ep->bEndpointAddress & LIBUSB_ENDPOINT_IN) != 0;

        printf("    EP %u %-3s (0x%02x): %s, wMaxPacketSize %u, bInterval %u\n",
               ep->bEndpointAddress & LIBUSB_ENDPOINT_ADDRESS_MASK,
               is_in ? "IN" : "OUT", ep->bEndpointAddress,
               transfer_type(ep->bmAttributes),
               ep->wMaxPacketSize, ep->bInterval);
    }
}

static void print_device(libusb_device *dev,
                         const struct libusb_device_descriptor *d)
{
    printf("Found %04x:%04x\n", d->idVendor, d->idProduct);
    printf("  bcdUSB %x.%02x, speed: %s\n", d->bcdUSB >> 8, d->bcdUSB & 0xff,
           speed_name(libusb_get_device_speed(dev)));
    printf("  Device class %u, subclass %u, protocol %u\n",
           d->bDeviceClass, d->bDeviceSubClass, d->bDeviceProtocol);
    printf("  bMaxPacketSize0 %u (control endpoint)\n", d->bMaxPacketSize0);
    printf("  iManufacturer %u, iProduct %u, iSerial %u%s\n",
           d->iManufacturer, d->iProduct, d->iSerialNumber,
           d->iSerialNumber ? " (value REDACTED)" : "");
    printf("  Configurations: %u\n", d->bNumConfigurations);

    struct libusb_config_descriptor *cfg = NULL;
    int rc = libusb_get_active_config_descriptor(dev, &cfg);
    if (rc < 0) {
        fprintf(stderr, "  could not read config descriptor: %s\n",
                libusb_error_name(rc));
        return;
    }

    printf("  Configuration %u: %u interface(s), bmAttributes 0x%02x%s, "
           "MaxPower raw value %u (x2 mA at Full Speed = %u mA)\n",
           cfg->bConfigurationValue, cfg->bNumInterfaces, cfg->bmAttributes,
           (cfg->bmAttributes & 0x20) ? " (remote wakeup)" : "",
           cfg->MaxPower, cfg->MaxPower * 2);

    for (int i = 0; i < cfg->bNumInterfaces; i++)
        for (int a = 0; a < cfg->interface[i].num_altsetting; a++)
            print_interface(&cfg->interface[i].altsetting[a]);

    libusb_free_config_descriptor(cfg);
}

int main(int argc, char **argv)
{
    uint16_t want_vid = 0x06cb, want_pid = 0x00be;

    if (argc == 3) {
        want_vid = (uint16_t)strtoul(argv[1], NULL, 16);
        want_pid = (uint16_t)strtoul(argv[2], NULL, 16);
    } else if (argc != 1) {
        fprintf(stderr, "usage: %s [VID PID]  (hex)\n", argv[0]);
        return 2;
    }

    int rc = libusb_init(NULL);
    if (rc < 0) {
        fprintf(stderr, "libusb_init failed: %s\n", libusb_error_name(rc));
        return 1;
    }

    libusb_device **list = NULL;
    ssize_t count = libusb_get_device_list(NULL, &list);
    if (count < 0) {
        fprintf(stderr, "get_device_list failed: %s\n",
                libusb_error_name((int)count));
        libusb_exit(NULL);
        return 1;
    }

    printf("%zd USB device(s) on the system:\n", count);
    for (ssize_t i = 0; i < count; i++) {
        struct libusb_device_descriptor desc;
        if (libusb_get_device_descriptor(list[i], &desc) < 0)
            continue;
        printf("  %04x:%04x\n", desc.idVendor, desc.idProduct);
    }
    printf("\n");

    int found = 0;
    for (ssize_t i = 0; i < count; i++) {
        struct libusb_device_descriptor desc;
        if (libusb_get_device_descriptor(list[i], &desc) < 0)
            continue;
        if (desc.idVendor == want_vid && desc.idProduct == want_pid) {
            print_device(list[i], &desc);
            found = 1;
        }
    }

    if (!found)
        fprintf(stderr, "Device %04x:%04x not found\n", want_vid, want_pid);

    libusb_free_device_list(list, 1);
    libusb_exit(NULL);
    return found ? 0 : 1;
}
