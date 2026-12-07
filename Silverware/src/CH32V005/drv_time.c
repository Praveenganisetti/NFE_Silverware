#include "project.h"
#include "drv_time.h"
#include "defines.h"

void failloop(int val);

static unsigned long lastticks;
static unsigned long globalticks;

#ifndef SYS_CLOCK_FREQ_HZ
#define SYS_CLOCK_FREQ_HZ 48000000
#endif

// SysTick runs from HCLK/8 (STCLK=0). With the fixed 48MHz clock that is 6MHz;
// dividing the counter delta by TICKS_PER_US gives a 1MHz (1us) timebase.
#define SYSTICK_TICK_HZ (SYS_CLOCK_FREQ_HZ / 8)
#define TICKS_PER_US    (SYSTICK_TICK_HZ / 1000000)

void time_init(void)
{
	SysTick->CTLR = 0;
	SysTick->CNT = 0;
	SysTick->CMP = 0xFFFFFFFF;
	SysTick->SR = 0;
	SysTick->CTLR = 0x09;
	lastticks = 0;
	globalticks = 0;
}

unsigned long time_update(void)
{
	unsigned long ticks = SysTick->CNT;
	unsigned long elapsedticks;
	unsigned long quotient;
	static unsigned long remainder = 0;

	elapsedticks = (ticks - lastticks) & 0xFFFFFFFF;
	lastticks = ticks;
	elapsedticks += remainder;

	quotient = elapsedticks / TICKS_PER_US;
	remainder = elapsedticks - quotient * TICKS_PER_US;
	globalticks += quotient;

	return globalticks;
}

unsigned long gettime(void)
{
	return time_update();
}

void delay(uint32_t data)
{
	volatile uint32_t count = data * 5;
	while (count--) {
	}
}

void SysTick_Handler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void SysTick_Handler(void)
{
}
