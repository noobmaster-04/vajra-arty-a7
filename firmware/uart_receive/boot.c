#define UART_TX     (*(volatile unsigned char *)0x11304)
#define UART_RX     (*(volatile unsigned int  *)0x11308)
#define UART_STATUS (*(volatile unsigned char *)0x1130C)

#define GPIO_DIR    (*(volatile unsigned int *)0x40100)
#define GPIO_DATA   (*(volatile unsigned int *)0x40108)

#define TX_FULL      0x02
#define RX_NOT_EMPTY 0x04

#define LED_MASK     (0xFU << 16)

int putchar(int ch)
{
    while (UART_STATUS & TX_FULL);

    UART_TX = (unsigned char)ch;

    return ch;
}

void putstr(const char *s)
{
    while (*s)
        putchar(*s++);
}

unsigned char uart_receive(void)
{
    while (!(UART_STATUS & RX_NOT_EMPTY));

    return (unsigned char)(UART_RX & 0xFF);
}

void print_binary(unsigned int value)
{
    for (int i = 3; i >= 0; i--)
        putchar('0' + ((value >> i) & 1));
}

void print_hex_byte(unsigned char value)
{
    const char *hex = "0123456789ABCDEF";

    putchar(hex[value >> 4]);
    putchar(hex[value & 0x0F]);
}

void menu(void)
{
    putstr("\r\n============================\r\n");
    putstr(" VAJRA UART RX DIAGNOSTICS\r\n");
    putstr(" SHAKTI C-CLASS RV64\r\n");
    putstr("============================\r\n");
    putstr("0-F : Set LED pattern\r\n");
    putstr("S   : Read commanded state\r\n");
    putstr("H   : Help\r\n");
    putstr("============================\r\n");
}

int main(void)
{
    unsigned int led_state = 0;
    unsigned char ch;

    GPIO_DATA = 0;
    GPIO_DIR = LED_MASK;

    menu();

    putstr("VAJRA> ");

    while (1)
    {
        ch = uart_receive();

        if (ch == '\r' || ch == '\n')
            continue;

        putstr("RX = ");
        putchar(ch);

        putstr(" | ASCII = 0x");
        print_hex_byte(ch);
        putstr("\r\n");

        if (ch >= 'a' && ch <= 'z')
            ch = ch - 'a' + 'A';

        if (ch >= '0' && ch <= '9')
        {
            led_state = ch - '0';
        }
        else if (ch >= 'A' && ch <= 'F')
        {
            led_state = ch - 'A' + 10;
        }
        else if (ch == 'S')
        {
            putstr("LED STATE = ");
            print_binary(led_state);
            putstr("\r\nVAJRA> ");
            continue;
        }
        else if (ch == 'H')
        {
            menu();
            putstr("VAJRA> ");
            continue;
        }
        else
        {
            putstr("INVALID COMMAND\r\nVAJRA> ");
            continue;
        }

        GPIO_DATA = led_state << 16;

        putstr("LED OUTPUT = ");
        print_binary(led_state);
        putstr("\r\nVAJRA> ");
    }
}

void _init(void)
{
    main();

    while (1);
}
