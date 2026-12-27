#define UART_TX     (*(volatile unsigned char *)0x11304)
#define UART_STATUS (*(volatile unsigned char *)0x1130C)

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
    for (volatile long i = 0; i < 1000000; i++);
}

int main(void)
{
    while (1)
    {
        putstr("HELLO VAJRA\r\n");
        delay();
    }
}

void _init(void)
{
    main();
    while (1);
}
