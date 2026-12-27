#include "clint_addr.h"

typedef unsigned long long u64;
typedef unsigned int u32;

#define UART_TX     (*(volatile unsigned char *)0x11304)
#define UART_STATUS (*(volatile unsigned char *)0x1130C)

#define GPIO_DIR    (*(volatile u32 *)0x40100)
#define GPIO_DATA   (*(volatile u32 *)0x40108)

#define MTIME       (*(volatile u64 *)MTIME_ADDR)

#define LED4        (1U << 16)

int putchar(int ch)
{
    while (UART_STATUS & 0x02);

    UART_TX = (unsigned char)ch;

    return ch;
}

void putstr(const char *s)
{
    while (*s)
        putchar(*s++);
}

void print_number(u64 value)
{
    char buffer[21];
    int index = 0;

    if (value == 0)
    {
        putchar('0');
        return;
    }

    while (value > 0)
    {
        buffer[index++] = '0' + (value % 10);
        value /= 10;
    }

    while (index > 0)
        putchar(buffer[--index]);
}

u64 read_timer(void)
{
    return MTIME;
}

int main(void)
{
    u64 start;
    u64 previous;
    u64 current;
    u64 deadline;
    u64 seconds = 0;

    u32 led = 0;

    GPIO_DATA = 0;
    GPIO_DIR = LED4;

    putstr("\r\n================================\r\n");
    putstr(" VAJRA CLINT TIMER DIAGNOSTICS\r\n");
    putstr(" H07 - HARDWARE TIMER TEST\r\n");
    putstr("================================\r\n");

    putstr("SYSTEM CLOCK : 50000000 Hz\r\n");
    putstr("PRESCALER    : 256\r\n");
    putstr("TIMER CLOCK  : 195312.5 Hz\r\n");
    putstr("TICK PERIOD  : 5.12 us\r\n");

    putstr("Reading MTIME...\r\n");

    start = read_timer();

    putstr("INITIAL MTIME = ");
    print_number(start);
    putstr("\r\n");

    u32 timeout = 1000000;

    while (read_timer() == start && timeout)
        timeout--;

    if (timeout == 0)
    {
        putstr("FAIL: MTIME NOT INCREMENTING\r\n");

        while (1);
    }

    putstr("PASS: MTIME INCREMENTING\r\n");
    putstr("Starting periodic test...\r\n\r\n");

    start = read_timer();
    previous = start;

    while (1)
    {
        seconds++;

        deadline = start + ((seconds * 390625ULL) / 2);

        do
        {
            current = read_timer();
        }
        while (current < deadline);

        led ^= 1;

        GPIO_DATA = led ? LED4 : 0;

        putstr("SEC = ");
        print_number(seconds);

        putstr(" | MTIME = ");
        print_number(current);

        putstr(" | DELTA = ");
        print_number(current - previous);

        putstr(" | LED = ");
        putstr(led ? "ON" : "OFF");

        putstr("\r\n");

        previous = current;
    }
}

void _init(void)
{
    main();

    while (1);
}
