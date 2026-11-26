#ifndef ATMEGAFUN_H
#define ATMEGAFUN_H

#include <util/delay.h>
#include <avr/io.h>
#include <util/atomic.h>

#include <stdint.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#undef PB0
#define PB0 0
#undef PB1
#define PB1 1
#undef PB2
#define PB2 2
#undef PB3
#define PB3 3
#undef PB4
#define PB4 4
#undef PB5
#define PB5 5
#undef PB6
#define PB6 6
#undef PB7
#define PB7 7
#undef PC0
#define PC0 10
#undef PC1
#define PC1 11
#undef PC2
#define PC2 12
#undef PC3
#define PC3 13
#undef PC4
#define PC4 14
#undef PC5
#define PC5 15
#undef PC6
#define PC6 16
#undef PC7
#define PC7 17
#undef PD0
#define PD0 20
#undef PD1
#define PD1 21
#undef PD2
#define PD2 22
#undef PD3
#define PD3 23
#undef PD4
#define PD4 24
#undef PD5
#define PD5 25
#undef PD6
#define PD6 26
#undef PD7
#define PD7 27

#define D0 PD0
#define D1 PD1
#define D2 PD2
#define D3 PD3
#define D4 PD4
#define D5 PD5
#define D6 PD6
#define D7 PD7
#define D8 PB0
#define D9 PB1
#define D10 PB2
#define D11 PB3
#define D12 PB4
#define D13 PB5
#define A0 PC0
#define A1 PC1
#define A2 PC2
#define A3 PC3
#define A4 PC4 
#define A5 PC5
#define A6 PC6
#define A7 PC7

#define PinOf( pin )                _SFR_IO8(0x03 + 0x3 * ((pin)>>4))
#define DDROf( pin )                _SFR_IO8(0x04 + 0x3 * ((pin)>>4))
#define PortOf( pin )               _SFR_IO8(0x05 + 0x3 * ((pin)>>4))

#define GPIO_Set(pin)               (PortOf(pin) |= (1<<(pin&0xf)))
#define GPIO_Clear(pin)             (PortOf(pin) &= ~(1<<(pin&0xf)))
#define GPIO_Toggle(pin)            (PinOf(pin) |= (1<<(pin&0xf)))
#define GPIO_ConfOut(pin)           (DDROf(pin) |= (1<<(pin&0xf)))
#define GPIO_ConfIn(pin)            (DDROf(pin) &= ~(1<<(pin&0xf)))
#define funDigitalRead(pin)         (PinOf(pin)&(1<<pin&0xf))
#define funDigitalWrite(pin, value) do{ if((value)==1){GPIO_Set(pin);} else if((value)==0){GPIO_Clear(pin);} }while(0)

#define DELAY_US_TIME               ((F_CPU)/1000000/4) /*The built-in _delay_loop_2 takes ~4 clocks per tick*/
#define DELAY_MS_TIME               ((F_CPU)/1000)

#define DELAY_MSEC_COUNT(n)         (DELAY_MS_TIME * n)
#define DELAY_SEC_COUNT(n)          (DELAY_MS_TIME * 1000 * n)

#define Ticks_from_Us(n)            ((n) * DELAY_US_TIME)
#define Ticks_from_Ms(n)            ((n) * DELAY_MS_TIME)

void DelaySysTick(uint32_t n);

#define Delay_Us(n)                 DelaySysTick(((n) * DELAY_US_TIME) - DELAY_US_TIME) /*Account for small error*/

#if defined(TIMER_MS_COUNTER) && TIMER_MS_COUNTER==1
void millis_init();
uint32_t millis();
void DelayMsTick(uint32_t n);
#define Delay_Ms(n)                 DelayMsTick(n)
#else
#define Delay_Ms(n)                 DelaySysTick((n) * DELAY_MS_TIME)
#endif

#define UBRR_FROM_BAUD(n)           (((F_CPU)/(8*n))-1)

int _putchar(char c);
uint8_t _getchar();
int printf(const char* format, ...);
int __puts_uart(char *s, int len, void *buf);
int _write(int fd, const char *buf, int size);
void uart_change_baud(uint16_t ubrr);
void uart_init(uint16_t ubrr);

#endif
