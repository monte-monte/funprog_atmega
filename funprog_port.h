#ifndef FUNPROG_PORT_H
#define FUNPROG_PORT_H

#if DEBUG_PRINT
#define FUN_PRINTF_DEBUG(format, args...) printf(format, ##args)
#else
#define FUN_PRINTF_DEBUG(format, args...)
#endif

#define STATUS_LED_ON funDigitalWrite(STATUS_LED, STATUS_LED_ON_POLARITY)
#define STATUS_LED_OFF funDigitalWrite(STATUS_LED, !STATUS_LED_ON_POLARITY)

#define POWER_SETUP do {GPIO_ConfOut(PIN_TARGETPOWER); \
                        funDigitalWrite(PIN_TARGETPOWER, POWER_ON_POLARITY);} while(0)

#define POWER_ON do {GPIO_ConfOut(PIN_TARGETPOWER); \
                     funDigitalWrite(PIN_TARGETPOWER, POWER_ON_POLARITY);} while(0)

#define POWER_OFF funDigitalWrite(PIN_TARGETPOWER, !POWER_ON_POLARITY)

#define DELAY_MS(n) Delay_Ms(n)
#define DELAY_US(n) Delay_Us(n)

#define IRAM

void VendorCommand(const char * buffer, int len)
{
  if (len < 6) return;

  if (buffer[0] == 'b' || buffer[0 == 'B'])
  {
    char buf[11];
    if (len > 11) len = 11;

    memcpy(buf, buffer+1, len-1);
    buf[10] = '\0';
    uint32_t new_baud = atol(buf);
    if (new_baud == 115200) {
      _putchar('?');
      _getchar();
      _putchar('!');
      while (!(UCSR0A & (1 << TXC0)));
      UBRR0L = 16;
      UCSR0A |= (1 << TXC0);
    } else if (new_baud == 500000) {
      _putchar('?');
      _getchar();
      _putchar('!');
      while (!(UCSR0A & (1<<TXC0)));
      UBRR0L = 3;
      UCSR0A |= (1 << TXC0);
    } else {
      _putchar('!');
    }
    
    // for (int i = 0; i < 3; i++) {
    //   funDigitalWrite(PB5, 1);
    //   _delay_ms(300);
    //   funDigitalWrite(PB5, 0);
    //   _delay_ms(300);
    // }
  }
}

#endif
