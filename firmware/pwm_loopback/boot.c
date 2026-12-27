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


#define PINMUX (*(volatile u32 *)0x41510)
#define INPUT4 (1U << 4)

#define TIMEOUT 50000ULL

static inline void barrier(void)
{
    __asm__ volatile("fence iorw, iorw" ::: "memory");
}

void decimal(u32 value)
{
    u32 divisor = 1000000000U;
    u32 started = 0;

    while (divisor)
    {
        u32 digit = value / divisor;
        value %= divisor;

        if (digit || started || divisor == 1)
        {
            putchar('0' + digit);
            started = 1;
        }

        divisor /= 10;
    }
}

u32 input_level(void)
{
    return (GPIO_DATA & INPUT4) ? 1 : 0;
}

void delay_ticks(u64 ticks)
{
    u64 start = MTIME;

    while ((MTIME - start) < ticks);
}

int wait_level(u32 level)
{
    u64 start = MTIME;

    while (input_level() != level)
    {
        if ((MTIME - start) > TIMEOUT)
            return 0;
    }

    return 1;
}

void pwm_stop(void)
{
    PWM_CTRL = 0x80;
    barrier();
    PWM_CTRL = 0x00;
    barrier();
}

void pwm_config(u16 period, u16 duty, u16 divisor)
{
    PWM_CTRL = 0x80;
    barrier();

    PWM_PERIOD = period;
    PWM_DUTY = duty;
    PWM_DIV = divisor;

    barrier();

    PWM_CTRL = 0x16;
    barrier();
}

u32 difference(u32 a, u32 b)
{
    return a > b ? a - b : b - a;
}

int test_pwm(u16 period, u16 duty, u16 divisor,
             u32 target_hz, u32 target_duty)
{
    u64 rise1, fall, rise2;
    u64 high_sum = 0;
    u64 period_sum = 0;

    putstr("\r\n----------------------------\r\n");

    putstr("TARGET HZ   = ");
    decimal(target_hz);

    putstr("\r\nTARGET DUTY = ");
    decimal(target_duty);
    putstr("%\r\n");

    pwm_config(period, duty, divisor);

    delay_ticks(5000);

    if (!wait_level(0) || !wait_level(1))
        goto timeout;

    rise1 = MTIME;

    for (u32 i = 0; i < 20; i++)
    {
        if (!wait_level(0))
            goto timeout;

        fall = MTIME;

        if (!wait_level(1))
            goto timeout;

        rise2 = MTIME;

        high_sum += fall - rise1;
        period_sum += rise2 - rise1;

        rise1 = rise2;
    }

    pwm_stop();

    if (!period_sum || high_sum > period_sum)
    {
        putstr("FAIL: INVALID MEASUREMENT\r\n");
        return 1;
    }

    u32 measured_hz =
        (390625ULL * 20 + period_sum) /
        (2ULL * period_sum);

    u32 measured_duty =
        (high_sum * 100ULL + period_sum / 2) /
        period_sum;

    u32 period_us =
        (period_sum * 512ULL + 1000) / 2000;

    u32 high_us =
        (high_sum * 512ULL + 1000) / 2000;

    u32 low_us =
        ((period_sum - high_sum) * 512ULL + 1000) / 2000;

    putstr("MEASURED HZ = ");
    decimal(measured_hz);

    putstr("\r\nDUTY        = ");
    decimal(measured_duty);

    putstr("%\r\nPERIOD US   = ");
    decimal(period_us);

    putstr("\r\nHIGH US     = ");
    decimal(high_us);

    putstr("\r\nLOW US      = ");
    decimal(low_us);

    putstr("\r\nRAW TICKS   = ");
    hex64(period_sum);

    putstr("\r\n");

    if (difference(measured_hz, target_hz)
            <= target_hz / 20 &&
        difference(measured_duty, target_duty) <= 5)
    {
        putstr("RESULT: PASS\r\n");
        return 0;
    }

    putstr("RESULT: FAIL - OUT OF RANGE\r\n");
    return 1;

timeout:

    pwm_stop();

    putstr("FAIL: EDGE TIMEOUT\r\n");
    putstr("CHECK IO3 TO IO4 JUMPER\r\n");

    return 1;
}

int main(void)
{
    u32 errors;

    GPIO_DATA = 0;

    GPIO_DIR = LED4 | LED5;

    barrier();

    putstr("\r\n================================\r\n");
    putstr(" VAJRA PWM LOOPBACK DIAGNOSTICS\r\n");
    putstr(" H08-B HARDWARE VERIFICATION\r\n");
    putstr("================================\r\n");

    if (GPIO_DIR & INPUT4)
    {
        putstr("FAIL: IO4 DIRECTION\r\n");
        while (1);
    }

    putstr("GPIO4 INPUT CONFIGURED\r\n");

    pwm_stop();

    PINMUX = (PINMUX & ~0xC0U) | 0x80U;

    barrier();

    putstr("PINMUX = ");
    hex64(PINMUX);
    putstr("\r\n");

    if ((PINMUX & 0xC0U) != 0x80U)
    {
        putstr("FAIL: PINMUX CONFIGURATION\r\n");
        while (1);
    }

    putstr("PINMUX CONFIGURATION PASS\r\n");
    putstr("PWM0 OUTPUT : IO3\r\n");
    putstr("GPIO INPUT  : IO4\r\n");

    while (1)
    {
        errors = 0;
        GPIO_DATA = 0;

        putstr("\r\nBEGIN PWM TESTS\r\n");

        errors += test_pwm(50000,12500,5,100,25);

        errors += test_pwm(50000,25000,5,100,50);

        errors += test_pwm(50000,37500,5,100,75);

        errors += test_pwm(25000,12500,2,500,50);

        errors += test_pwm(50000,25000,1,1000,50);

        putstr("\r\nTEST 06: PWM DISABLE\r\n");

        pwm_stop();

        delay_ticks(100);

        u64 start = MTIME;
        u32 unexpected_high = 0;

        while ((MTIME - start) < 19532ULL)
        {
            if (input_level())
                unexpected_high = 1;
        }

        if (unexpected_high)
        {
            putstr("FAIL: OUTPUT HIGH WHILE DISABLED\r\n");
            errors++;
        }
        else
        {
            putstr("PASS: OUTPUT REMAINS LOW\r\n");
        }

        putstr("\r\n================================\r\n");

        if (errors == 0)
        {
            putstr("PASS: ALL PWM TESTS\r\n");

            GPIO_DATA = LED4;
        }
        else
        {
            putstr("FAILED TESTS = ");
            decimal(errors);
            putstr("\r\n");

            GPIO_DATA = LED5;
        }

        putstr("================================\r\n");

        delay_ticks(390625ULL);
    }
}

void _init(void)
{
    main();

    while (1);
}
