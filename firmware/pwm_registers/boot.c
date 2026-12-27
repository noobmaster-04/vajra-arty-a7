#include "clint_addr.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;

#define UART_TX     (*(volatile u8 *)0x11304)
#define UART_STATUS (*(volatile u8 *)0x1130C)

#define GPIO_DIR    (*(volatile u32 *)0x40100)
#define GPIO_DATA   (*(volatile u32 *)0x40108)

#define MTIME       (*(volatile u64 *)MTIME_ADDR)

#define PWM_PERIOD  (*(volatile u16 *)0x30000)
#define PWM_DUTY    (*(volatile u16 *)0x30004)
#define PWM_CTRL    (*(volatile u8  *)0x30008)
#define PWM_DIV     (*(volatile u16 *)0x3000C)

#define LED4 (1U << 16)
#define LED5 (1U << 17)

int putchar(int ch)
{
    while (UART_STATUS & 0x02);
    UART_TX = (u8)ch;
    return ch;
}

void putstr(const char *s)
{
    while (*s)
        putchar(*s++);
}

void hex64(u64 value)
{
    putstr("0x");

    for (int i = 60; i >= 0; i -= 4)
    {
        u8 n = (value >> i) & 15;
        putchar(n < 10 ? '0' + n : 'A' + n - 10);
    }
}

u32 check(const char *name, u32 expected, u32 actual)
{
    putstr(name);

    putstr(" EXPECTED=");
    hex64(expected);

    putstr(" READ=");
    hex64(actual);

    if (expected == actual)
    {
        putstr(" PASS\r\n");
        return 0;
    }

    putstr(" FAIL\r\n");
    return 1;
}

int main(void)
{
    u32 errors = 0;

    GPIO_DATA = 0;
    GPIO_DIR = LED4 | LED5;

    putstr("\r\n==============================\r\n");
    putstr(" VAJRA PWM DIAGNOSTICS\r\n");
    putstr(" H08-A REGISTER TEST\r\n");
    putstr("==============================\r\n");

    putstr("Accessing PWM0...\r\n");

    PWM_CTRL = 0x00;
    errors += check("DISABLE", 0x00, PWM_CTRL);

    PWM_PERIOD = 50000;
    errors += check("PERIOD ", 50000, PWM_PERIOD);

    PWM_DIV = 1;
    errors += check("DIVISOR", 1, PWM_DIV);

    PWM_DUTY = 12500;
    errors += check("DUTY25 ", 12500, PWM_DUTY);

    PWM_DUTY = 25000;
    errors += check("DUTY50 ", 25000, PWM_DUTY);

    PWM_DUTY = 37500;
    errors += check("DUTY75 ", 37500, PWM_DUTY);

    PWM_DUTY = 25000;

    PWM_CTRL = 0x16;
    errors += check("ENABLE ", 0x16, PWM_CTRL);

    PWM_CTRL = 0x00;
    errors += check("STOP   ", 0x00, PWM_CTRL);

    if (errors == 0)
    {
        putstr("\r\nPASS: PWM REGISTER TEST\r\n");
        GPIO_DATA = LED4;
    }
    else
    {
        putstr("\r\nFAIL: PWM REGISTER TEST\r\n");
        GPIO_DATA = LED5;
    }

    putstr("\r\nCLINT HEX DIAGNOSTICS\r\n");

    u64 previous = MTIME;
    u64 deadline = previous;
    u64 count = 0;

    while (1)
    {
        count++;

        deadline += (count & 1) ? 195312ULL : 195313ULL;

        u64 current;

        do
        {
            current = MTIME;
        }
        while (current < deadline);

        putstr("COUNT=");
        hex64(count);

        putstr(" MTIME=");
        hex64(current);

        putstr(" DELTA=");
        hex64(current - previous);

        putstr("\r\n");

        previous = current;
    }
}

void _init(void)
{
    main();
    while (1);
}
