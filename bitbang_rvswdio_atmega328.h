// Implementation of platform specific functions in funprog_rvswdio.h
// #include "funconfig.h"

#ifndef _BITBANG_RVSWDIO_ATMEGA328_H
#define _BITBANG_RVSWDIO_ATMEGA328_H

#include <avr/io.h>
#include <util/delay.h>
#include <util/delay_basic.h>
#include <string.h>

#define SWDIO_T1 2
#define SWDIO_T2 8
#define SWDIO_T3 4
// #define SWDIO_T4 6
// #define SWDIO_T5 12
// #define SWDIO_T6 15
#define SWD_T1 1
#define SWD_T2 2
#define SWD_T3 8
#define SWD_T4 4

#define Delay_Tiny_Inline(n) _delay_loop_1(n)

// Borrowed from Ardulink: https://gitlab.com/BlueSyncLine/arduino-ch32v003-swio/
// Timings.
// T = 1 / 8 MHz
// 0 = T-4T low, T-16T high
// 1 = 6T-64T low, T-16T high

// Note: bitwise ops take up 2 clock cycles (1T).
// nop are 1 cycle (0.5T).

static inline void Send1BitSWIO(struct SWIOState * state)
{
	GPIO_ConfOut(PIN_SWD);
	GPIO_Clear(PIN_SWD);
	__builtin_avr_delay_cycles(SWDIO_T1);
	GPIO_Set(PIN_SWD);
	__builtin_avr_delay_cycles(SWDIO_T1);
}

static inline void Send0BitSWIO(struct SWIOState * state)
{
	GPIO_ConfOut(PIN_SWD);
	GPIO_Clear(PIN_SWD);
	__builtin_avr_delay_cycles(SWDIO_T2);
	GPIO_Set(PIN_SWD);
	__builtin_avr_delay_cycles(SWDIO_T1);
}

static inline int ReadBitSWIO(struct SWIOState * state)
{
	GPIO_ConfOut(PIN_SWD);
	GPIO_Clear(PIN_SWD); // Precharge when the line is floating.
	GPIO_Set(PIN_SWD);
	GPIO_ConfIn(PIN_SWD);
	__builtin_avr_delay_cycles(SWDIO_T3);
	char r = PinOf(PIN_SWD);

	// Wait for the line to come back up if it's down.
	while (!funDigitalRead(PIN_SWD));

	return r & (1<<(PIN_SWD&0xf));
}

static void IssueBuffer(void) {
	_delay_us(1);
}

static void FinishBuffer(void)
{
}

////////////////////////////////////////////////////////////////
// For SWD
////////////////////////////////////////////////////////////////

static void SendBitRVSWD(struct SWIOState * state, int val)
{
	// Assume:
	// SWD is in indeterminate state.
	// SWC is HIGH
	GPIO_Clear(PIN_SWC);
	if(val)
	{
		GPIO_Set(PIN_SWD);
	}
	else
	{
		GPIO_Clear(PIN_SWD);
	}
	// funPinMode(PIN_SWD_MASK, GPIO_CFGLR_OUT_10Mhz_PP);
	GPIO_ConfOut(PIN_SWD);

	Delay_Tiny_Inline(state->t1coeff);
	GPIO_Set(PIN_SWC);
	Delay_Tiny_Inline(state->t1coeff);
}

static int ReadBitRVSWD(struct SWIOState * state)
{
	// funPinMode(PIN_SWD, GPIO_CFGLR_IN_FLOAT);
	GPIO_ConfIn(PIN_SWD);

	GPIO_Clear(PIN_SWC);
	Delay_Tiny_Inline(state->t1coeff);
	// int r = !!(funDigitalReadMask(PIN_SWD_MASK));
	int r = !!(funDigitalRead(PIN_SWD));
	GPIO_Set(PIN_SWC);
	Delay_Tiny_Inline(state->t1coeff);
	return r;
}

static void SWDStop(struct SWIOState * state)
{
	GPIO_Clear(PIN_SWC);
	__builtin_avr_delay_cycles(SWD_T4);
	GPIO_Clear(PIN_SWD);
	// funPinMode(PIN_SWD_MASK, GPIO_CFGLR_OUT_50Mhz_PP);
	GPIO_ConfOut(PIN_SWD);

	__builtin_avr_delay_cycles(SWD_T4);
	GPIO_Set(PIN_SWC);

	__builtin_avr_delay_cycles(SWD_T4);
	GPIO_Set(PIN_SWD);

	_delay_us(2); // Sometimes 2 is too short.
}

static void RVFinishRegop(struct SWIOState * state)
{
	ReadBitRVSWD(state); // ???
	ReadBitRVSWD(state); // ???
	ReadBitRVSWD(state); // ???
	SendBitRVSWD(state, 1); // 0 for register, 1 for value
	SendBitRVSWD(state, 0); // ??? Seems to have something to do with halting?

	SWDStop(state);
}

#if defined(OLD_SWD_SUPPORT) && OLD_SWD_SUPPORT
static void SWDWakeUP(struct SWIOState * state)
{
	__builtin_avr_delay_cycles(SWD_T4);
	for (int i = 0; i < 100; i++) {
		GPIO_Clear(PIN_SWC);
		__builtin_avr_delay_cycles(SWD_T4);
		__builtin_avr_delay_cycles(SWD_T4);
		// Delay_Tiny_Inline(2);
		GPIO_Set(PIN_SWC);
		__builtin_avr_delay_cycles(SWD_T4);
		// Delay_Tiny_Inline(1);
	}

	SWDStop(state);
}

static void SWDLongOP(struct SWIOState * state, uint8_t reg, uint32_t * value, uint8_t op)
{
	uint32_t mask;
	// Start
	GPIO_Clear(PIN_SWD);
	__builtin_avr_delay_cycles(SWD_T4);

	for(mask = 1<<6; mask; mask >>= 1)
	{
		int v = !!(reg & mask);
		SendBitRVSWD(state, v);
	}
	for(mask = 1UL<<31; mask; mask >>= 1)
	{
		int v = !!(*value & mask);
		SendBitRVSWD(state, v);
	}

	SendBitRVSWD(state, op&2);
	SendBitRVSWD(state, op&1);
	ReadBitRVSWD(state);

	for(int i = 0; i < 7; i++)
	{
		ReadBitRVSWD(state);
	}

	uint32_t rval = 0;
	for(int i = 0; i < 32; i++)
	{
		rval <<= 1;
		int r = ReadBitRVSWD(state);
		if(r == 1) rval |= 1;
	}

	ReadBitRVSWD(state);
	ReadBitRVSWD(state);

	if (op == 2) ReadBitRVSWD(state);
	else SendBitRVSWD(state, 1);

	SWDStop(state);

	if (op == 1) memcpy(value, &rval, 4);
}
#endif

void MCFWriteReg32(struct SWIOState * state, uint8_t command, uint32_t value)
{
	cli();
	if(state->opmode == 1)
	{
		Send1BitSWIO(state);
		uint32_t mask;
		for(mask = 1<<6; mask; mask >>= 1)
		{
			if(command & mask)
				Send1BitSWIO(state);
			else
				Send0BitSWIO(state);
		}
		Send1BitSWIO(state);
		for(mask = 1UL<<31; mask; mask >>= 1)
		{
			if(value & mask)
				Send1BitSWIO(state);
			else
				Send0BitSWIO(state);
		}

		IssueBuffer();
		FinishBuffer();
	}
	else if(state->opmode == 2)
	{
		uint32_t mask;
		GPIO_Clear(PIN_SWD);
		Delay_Tiny_Inline(SWD_T4);
		int parity = 1;
		for(mask = 1<<6; mask; mask >>= 1)
		{
			int v = !!(command & mask);
			parity ^= v;
			SendBitRVSWD(state, v);
		}
		SendBitRVSWD(state, 1); // Write = Set high
		SendBitRVSWD(state, parity);
		ReadBitRVSWD(state); // ???
		ReadBitRVSWD(state); // Seems only need to be set for first transaction (We are ignoring that though)
		ReadBitRVSWD(state); // ???
		SendBitRVSWD(state, 0); // 0 for register, 1 for value.
		SendBitRVSWD(state, 0); // ???  Seems to have something to do with halting.

		parity = 0;
		for(mask = 1UL<<31; mask; mask >>= 1)
		{
			int v = !!(value & mask);
			parity ^= v;
			SendBitRVSWD(state, v);
		}
		SendBitRVSWD(state, parity);
		RVFinishRegop(state);
	}
#if defined(OLD_SWD_SUPPORT) && OLD_SWD_SUPPORT
	else if(state->opmode == 3)
	{
		uint32_t data = value;
		SWDLongOP(state, command, &data, 2);
	}
#endif
	sei();
}

// returns 0 if no error, otherwise error.
int MCFReadReg32(struct SWIOState * state, uint8_t command, uint32_t * value)
{
	cli();
	if(state->opmode == 1)
	{
		Send1BitSWIO(state);
		uint32_t mask;
		for(mask = 1<<6; mask; mask >>= 1)
		{
			if(command & mask)
				Send1BitSWIO(state);
			else
				Send0BitSWIO(state);
		}
		Send0BitSWIO(state);
		uint32_t rv = 0;
		int i;
		for(i = 0; i < 32; i++)
		{
			rv = (rv << 1) | ReadBitSWIO(state);
		}
		ReadBitSWIO(state); // check bit.
		IssueBuffer();
		FinishBuffer();
		*value = rv;
		// memcpy(value, &rv, 4);
	}
	else if(state->opmode == 2)
	{
		int mask;
		GPIO_Clear(PIN_SWD);
		Delay_Tiny_Inline(SWD_T4);
		int parity = 0;
		for(mask = 1<<6; mask; mask >>= 1)
		{
			int v = !!(command & mask);
			parity ^= v;
			SendBitRVSWD(state, v);
		}
		SendBitRVSWD(state, 0); // Read = Set low
		SendBitRVSWD(state, parity);
		ReadBitRVSWD(state); // ???
		ReadBitRVSWD(state); // ???
		ReadBitRVSWD(state); // ???
		SendBitRVSWD(state, 0); // 0 for register, 1 for value
		SendBitRVSWD(state, 0); // ??? Seems to have something to do with halting?

		uint32_t rval = 0;
		int i;
		parity = 0;
		for(i = 0; i < 32; i++)
		{
			rval <<= 1;
			int r = ReadBitRVSWD(state);
			if(r == 1)
			{
				rval |= 1;
				parity ^= 1;
			}
			if(r == 2)
			{
				RVFinishRegop(state);
				return -1;
			}
		}
		*value = rval;
		// memcpy(value, &rval, 4);

		if(ReadBitRVSWD(state) != parity)
		{
			//BB_PRINTF_DEBUG("Parity Failed\n");
			RVFinishRegop(state);
			return -1;
		}
		RVFinishRegop(state);
	}
#if defined(OLD_SWD_SUPPORT) && OLD_SWD_SUPPORT
	else if(state->opmode == 3)
	{
		uint32_t reply = 0;
		SWDLongOP(state, command, &reply, 1);
		*value = reply;
	}
#endif
	sei();
	return 0;
}

void ConfigureIOForRVSWD(struct SWIOState * state)
{
	funDigitalWrite(PIN_SWC, 1);
	GPIO_ConfOut(PIN_SWC);
	funDigitalWrite(PIN_SWD, 1);
	GPIO_ConfOut(PIN_SWD);
}

void ConfigureIOForRVSWIO(struct SWIOState * state)
{
	// funDigitalWrite(PIN_SWD, 1);
	// GPIO_ConfOut(PIN_SWD);
}

static void SetProtocolSpeed(struct SWIOState * state, enum ProtocolSpeed speed)
{
	switch(speed)
	{
		case PROTOCOL_SPEED_DEFAULT:
			state->t1coeff = SWD_T1;
			break;

		case PROTOCOL_SPEED_MEDIUM:
			state->t1coeff = SWD_T2;
			break;

		case PROTOCOL_SPEED_LOW:
			state->t1coeff = SWD_T3;
			break;
	}
	state->protocol_speed = speed;
}

#endif
