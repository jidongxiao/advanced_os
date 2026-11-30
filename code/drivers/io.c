#include <stdio.h>
#include <stdint.h>

int main(void)
{
    uint8_t value;

    // Read one byte from I/O port 0x60
    asm volatile (
        "inb $0x60, %0"
        : "=a"(value)
    );

    printf("Read value: 0x%02X\n", value);

    // Write one byte to I/O port 0x60
    value = 0xFF;

    asm volatile (
        "outb %0, $0x60"
        :
        : "a"(value)
    );

    return 0;
}
