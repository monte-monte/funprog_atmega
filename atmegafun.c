#include "atmegafun.h"

volatile uint32_t millis_counter;

ISR(TIMER0_COMPA_vect) {
	millis_counter++;
}

void millis_init() {
	// Configure Timer0 for CTC mode (WGM01 = 1)
	TCCR0A = (1 << WGM01);
	
	// Set prescaler to 64 (CS01 = 1, CS00 = 1)
	TCCR0B = (1 << CS01) | (1 << CS00);
	
	// Set compare match register for 1ms ticks:
	// (16,000,000 Hz / (64 * 1000 Hz)) - 1 = 249
	OCR0A = ((F_CPU / 1000) / 64) - 1;
	
	// Enable Timer0 Compare Match A interrupt
	TIMSK0 = (1 << OCIE0A);

  millis_counter = 0;
}

uint32_t millis() {
	uint32_t m;
	
	ATOMIC_BLOCK(ATOMIC_FORCEON) {
    m = millis_counter;
	}
	return m;
}

// 0.5% slower than target delay
void DelayMsTick(uint32_t n) {
  uint32_t targend;
  ATOMIC_BLOCK(ATOMIC_FORCEON) {
   targend = millis_counter + n;
  }
	while(((int32_t)(millis_counter - targend)) < 0); // probably unsafe in terms of interrupt messing up value at some point
}

void DelaySysTick(uint32_t n) {
  while(n > 65535) {
    _delay_loop_2(65535);
    n -=  65535;
  }
  _delay_loop_2((uint16_t)n);
}

extern int mini_vpprintf(int (*puts)(char* s, int len, void* buf), void* buf, const char *fmt, va_list va);

int __puts_uart(char *s, int len, void *buf) {
	return _write( 0, s, len );
}

int printf(const char* format, ...) {
	va_list args;
	va_start( args, format );
	int ret_status = mini_vpprintf(__puts_uart, 0, format, args);
	va_end( args );
	return ret_status;
}

int _putchar(char c) {
	// Wait for the UART to become ready.
	while (!(UCSR0A & (1<<UDRE0)));
	UDR0 = c;

	return 0;
}

uint8_t _getchar() {
	// Wait for a character.
	while (!(UCSR0A & (1<<RXC0)));

	return UDR0;
}

int _write(int fd, const char *buf, int size) {
	(void)fd;
	for (int i = 0; i < size; i++) {
		while (!(UCSR0A & (1<<UDRE0)));
		UDR0 = *buf++;
	}

	return size;
}

void uart_change_baud(uint16_t ubrr) {
  while (!(UCSR0A & (1<<TXC0)));
  UBRR0H = (ubrr>>8) & 0xf;
	UBRR0L = ubrr&0xff;
}

void uart_init(uint16_t ubrr) {
	// Enable 2X clock.
	UCSR0A |= (1<<U2X0);

	// Set the baud rate divider.
  // Use UBRR_FROM_BAUD macro
	// For example 16M / 8 / (16 + 1) = 117647 bps (2% error)
  UBRR0H = (ubrr>>8) & 0xf;
	UBRR0L = ubrr&0xff;

	// Enable TX.
	UCSR0B |= (1<<TXEN0) | (1<<RXEN0);
}
