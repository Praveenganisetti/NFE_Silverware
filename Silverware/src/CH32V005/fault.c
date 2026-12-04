#include "project.h"
#include "defines.h"
#include "drv_time.h"
#include "drv_pwm.h"
#include "led.h"

void failloop(int val);

void NMI_Handler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void HardFault_Handler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

void NMI_Handler(void)
{
}

void HardFault_Handler(void)
{
	failloop(5);
}
