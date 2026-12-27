#define UART_TX     (*(volatile unsigned char *)0x11304)
#define UART_STATUS (*(volatile unsigned char *)0x1130C)

#define GPIO_DIR (*(volatile unsigned int *)0x40100)
#define GPIO_OUT (*(volatile unsigned int *)0x40108)

#define LED_MASK  (0xFU << 16)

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

void delay(void)
{
    for (volatile unsigned long i = 0;
         i < 2000000;
         i++);
}

void display_count(unsigned int count)
{
    putstr("COUNT = ");

    if (count >= 10)
    {
        putchar('1');
        putchar('0' + count - 10);
    }
    else
    {
        putchar('0' + count);
    }

    putstr(" | LED = ");

    for (int i = 3; i >= 0; i--)
        putchar('0' + ((count >> i) & 1));

    putstr("\r\n");
}

int main(void)
{
    unsigned int count = 0;

    putstr("\r\nVAJRA GPIO TEST\r\n");

    GPIO_OUT &= ~LED_MASK;
    GPIO_DIR |= LED_MASK;

    while (1)
    {
        GPIO_OUT = (GPIO_OUT & ~LED_MASK)
                 | ((count & 0xF) << 16);

        display_count(count);

        delay();

        count = (count + 1) & 0xF;
    }
}

void _init(void)
{
    main();

    while (1);
}
