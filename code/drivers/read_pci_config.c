/*
 * Usage: run lspci to identify the device numbers, such as:
 *
 * 00:02.0 VGA compatible controller: VMware SVGA II Adapter
 *
 * Then compile and run the program like this:
 *
 * # gcc -Wall -o read_pci_config read_pci_config.c

 * # sudo ./read_pci_config 00:02.0
 */

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <endian.h>

static uint16_t read16(int fd, off_t offset)
{
    uint16_t value;

    if (pread(fd, &value, sizeof(value), offset) != sizeof(value)) {
        perror("pread");
        exit(EXIT_FAILURE);
    }

    return le16toh(value);
}

static uint32_t read32(int fd, off_t offset)
{
    uint32_t value;

    if (pread(fd, &value, sizeof(value), offset) != sizeof(value)) {
        perror("pread");
        exit(EXIT_FAILURE);
    }

    return le32toh(value);
}

int main(int argc, char *argv[])
{
    char path[256];
    int fd;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <BDF>\n", argv[0]);
        return EXIT_FAILURE;
    }

    snprintf(path, sizeof(path),
         "/sys/bus/pci/devices/0000:%s/config", argv[1]);

    fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror("open");
        return EXIT_FAILURE;
    }

    printf("PCI Device: %s\n\n", argv[1]);

    /* Standard PCI configuration header */

    printf("Vendor ID:    0x%04x\n", read16(fd, 0x00));
    printf("Device ID:    0x%04x\n", read16(fd, 0x02));

    printf("Command:      0x%04x\n", read16(fd, 0x04));
    printf("Status:       0x%04x\n", read16(fd, 0x06));

    printf("Revision ID:  0x%02x\n",
           (unsigned int)(read16(fd, 0x08) & 0xff));

    printf("Class Code:   0x%06x\n",
           (read32(fd, 0x08) >> 8) & 0xffffff);

    printf("Header Type:  0x%02x\n",
           (unsigned int)(read32(fd, 0x0c) >> 16) & 0xff);

    printf("\nBase Address Registers:\n");

    for (int i = 0; i < 6; i++) {
        printf("BAR%d:         0x%08x\n",
               i, read32(fd, 0x10 + i * 4));
    }

    close(fd);
    return EXIT_SUCCESS;
}
