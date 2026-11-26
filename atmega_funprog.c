#define F_CPU            16000000
#define TIMER_MS_COUNTER 1

#include "atmegafun.h"

uint8_t in_buffer[268];
uint8_t out_buffer[268];

uint32_t transmission_timeout;

#define TIMEOUT_DELAY             1000

#define PIN_SWD                   PB0
#define PIN_SWC                   PB1

#define STATUS_LED                PB5

#ifdef STATUS_LED
#define STATUS_LED_ON_POLARITY    1
#endif

#define PIN_TARGETPOWER           D7
#define POWER_ON_POLARITY         1

#include "funprog_config.h"

#include "funprog_port.h"

#include "./ch32fun/minichlink/funprog/funprog_rvswdio.h"

#include "bitbang_rvswdio_atmega328.h"

#if CH5xx_SUPPORT
#include "./ch32fun/minichlink/funprog/funprog_ch5xx.h"
#endif

#include "./ch32fun/minichlink/funprog/funprog_logic.h"

int read_uart_with_timeout(uint8_t * c, uint32_t delay) {
	uint32_t t = millis() + delay;
	while (!(UCSR0A & (1<<RXC0))) {
		if (((int32_t)(millis() - t)) > 0) return -1;
	}

	*c = UDR0;
	return 0;
}

int main() {
	GPIO_ConfOut(PB5);
	millis_init();
	uart_init(UBRR_FROM_BAUD(115200));
	
	// while(1) {
	// 	// printf("hello\r\n");
	// 	funDigitalWrite(PB5, 1);
	// 	// Delay_Ms(100);
	// 	Delay_Us(100);
	// 	funDigitalWrite(PB5, 0);
	// 	// Delay_Ms(100);
	// 	Delay_Us(100);
	// }

	memset(in_buffer, 0, sizeof(in_buffer));
	memset(out_buffer, 0, sizeof(out_buffer));
	_putchar('!');
	_putchar((char)PROGRAMMER_TYPE);

	while(1) {
wait:
		in_buffer[0] = _getchar();
		// minichlink puts buffer size into first byte, since maximum buffer size is 256+8
		// we can't fit the maximum value into one byte. This is why we make minimum packet size
		// 8 byte and substract it plus 1 byte from the size. So if in_buffer[0] == 0, this means
		// that there we need to read 8 more bytes of data, and the final length of received buffer
		// will be 9 bytes (including first byte that contains this very value).
		uint16_t len = in_buffer[0] + 9;
		for (uint16_t i = 1; i < len; i++) {
			// in_buffer[i] = _getchar(); // This blocks until all bytes received
			if (read_uart_with_timeout(in_buffer+i, 5000)) {
				uart_change_baud(UBRR_FROM_BAUD(115200)); // In case baud rate was changed by request
				goto wait; // This allows falling back if host disconnected.
			}
			// Not sure if the fallback is needed, because this programmer gets reset every time
			// serial is opened anyway.
		}

		HandleCommandBuffer(in_buffer, len, out_buffer, sizeof(out_buffer)-1);
		_write(0, (char*)out_buffer, out_buffer[0]+1);
	}
}
