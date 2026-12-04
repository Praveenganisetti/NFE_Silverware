#include "project.h"
#include "drv_gpio.h"
#include "defines.h"

void gpio_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA | RCC_PB2Periph_GPIOC | RCC_PB2Periph_GPIOD, ENABLE);

	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;

#if (LED_NUMBER > 0)
	GPIO_InitStructure.GPIO_Pin = LED1PIN;
	GPIO_Init(LED1PORT, &GPIO_InitStructure);
#endif
#if (LED_NUMBER > 1)
	GPIO_InitStructure.GPIO_Pin = LED2PIN;
	GPIO_Init(LED2PORT, &GPIO_InitStructure);
#endif
#if (LED_NUMBER > 2)
	GPIO_InitStructure.GPIO_Pin = LED3PIN;
	GPIO_Init(LED3PORT, &GPIO_InitStructure);
#endif
#if (LED_NUMBER > 3)
	GPIO_InitStructure.GPIO_Pin = LED4PIN;
	GPIO_Init(LED4PORT, &GPIO_InitStructure);
#endif

#if (AUX_LED_NUMBER > 0)
	GPIO_InitStructure.GPIO_Pin = AUX_LED1PIN;
	GPIO_Init(AUX_LED1PORT, &GPIO_InitStructure);
#endif
#if (AUX_LED_NUMBER > 1)
	GPIO_InitStructure.GPIO_Pin = AUX_LED2PIN;
	GPIO_Init(AUX_LED2PORT, &GPIO_InitStructure);
#endif
}

int gpio_init_buzzer(void)
{
#ifdef BUZZER_ENABLE
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Pin = BUZZER_PIN;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_Init(BUZZER_PIN_PORT, &GPIO_InitStructure);
	return 1;
#else
	return 0;
#endif
}

int gpio_init_fpv(void)
{
#ifdef FPV_ON
	extern int rxmode;
	if (rxmode == RXMODE_NORMAL)
	{
		GPIO_InitTypeDef GPIO_InitStructure;
		GPIO_InitStructure.GPIO_Pin = FPV_PIN;
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
		GPIO_Init(FPV_PORT, &GPIO_InitStructure);
		return 1;
	}
#endif
	return 0;
}
