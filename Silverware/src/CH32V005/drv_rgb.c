#include "project.h"
#include "defines.h"

#if (RGB_LED_NUMBER > 0)

#ifndef SYS_CLOCK_FREQ_HZ
#define SYS_CLOCK_FREQ_HZ 48000000
#endif

#define RGB_BIT_TIME ((SYS_CLOCK_FREQ_HZ / 1000 / 800) - 1)
#define RGB_T0H_TIME ((uint16_t)(RGB_BIT_TIME * 0.30 + 0.05))
#define RGB_T1H_TIME ((uint16_t)(RGB_BIT_TIME * 0.60 + 0.05))

#define RGB_DMA_CHANNEL DMA1_Channel2
#define RGB_DMA_FLAGS (DMA1_FLAG_GL2 | DMA1_FLAG_TC2)

extern int rgb_led_value[];
volatile int rgb_dma_phase = 0;

static uint16_t rgb_dma_buffer[RGB_LED_NUMBER * 24];

void rgb_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	TIM_OCInitTypeDef TIM_OCInitStructure;
	DMA_InitTypeDef DMA_InitStructure;

	RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOD | RCC_PB2Periph_AFIO, ENABLE);
	RCC_PB1PeriphClockCmd(RCC_PB1Periph_TIM2, ENABLE);
	RCC_HBPeriphClockCmd(RCC_HBPeriph_DMA1, ENABLE);

	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = RGB_PIN;
	GPIO_Init(RGB_PORT, &GPIO_InitStructure);

	TIM_TimeBaseStructInit(&TIM_TimeBaseStructure);
	TIM_TimeBaseStructure.TIM_Period = RGB_BIT_TIME;
	TIM_TimeBaseStructure.TIM_Prescaler = 0;
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);
	TIM_ARRPreloadConfig(TIM2, DISABLE);

	TIM_OCStructInit(&TIM_OCInitStructure);
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
	TIM_OCInitStructure.TIM_Pulse = 0;
	TIM_OC2Init(TIM2, &TIM_OCInitStructure);
	TIM_OC2PreloadConfig(TIM2, TIM_OCPreload_Disable);

	TIM_Cmd(TIM2, ENABLE);

	DMA_DeInit(RGB_DMA_CHANNEL);
	DMA_StructInit(&DMA_InitStructure);
	DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&TIM2->CH2CVR;
	DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)rgb_dma_buffer;
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;
	DMA_InitStructure.DMA_BufferSize = RGB_LED_NUMBER * 24;
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
	DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;
	DMA_InitStructure.DMA_Priority = DMA_Priority_High;
	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
	DMA_Init(RGB_DMA_CHANNEL, &DMA_InitStructure);

	DMA_ITConfig(RGB_DMA_CHANNEL, DMA_IT_TC, ENABLE);
	NVIC_SetPriority(DMA1_Channel2_IRQn, 1);
	NVIC_EnableIRQ(DMA1_Channel2_IRQn);

	for (int i = 0; i < RGB_LED_NUMBER; i++)
		rgb_led_value[i] = 0;

	if (!rgb_dma_phase)
		rgb_dma_phase = 3;
}

static void rgb_dma_buffer_making(void)
{
	int j = 0;
	for (int n = 0; n < RGB_LED_NUMBER; n++) {
		for (int i = 23; i >= 0; i--) {
			rgb_dma_buffer[j++] = ((rgb_led_value[n] >> i) & 0x01) ? RGB_T1H_TIME : RGB_T0H_TIME;
		}
	}
}

static void rgb_dma_trigger(void)
{
	DMA_Cmd(RGB_DMA_CHANNEL, DISABLE);
	DMA_ClearFlag(RGB_DMA_FLAGS);

	RGB_DMA_CHANNEL->CNTR = RGB_LED_NUMBER * 24;
	RGB_DMA_CHANNEL->PADDR = (uint32_t)&TIM2->CH2CVR;
	RGB_DMA_CHANNEL->MADDR = (uint32_t)rgb_dma_buffer;

	TIM2->CH2CVR = rgb_dma_buffer[0];
	TIM2->INTFR = 0;
	TIM2->CNT = RGB_BIT_TIME;

	DMA_Cmd(RGB_DMA_CHANNEL, ENABLE);
	TIM_DMACmd(TIM2, TIM_DMA_Update, ENABLE);
}

void rgb_dma_start(void)
{
	if (rgb_dma_phase <= 1)
		return;

	if (rgb_dma_phase == 3) {
		rgb_dma_buffer_making();
		rgb_dma_phase = 2;
		return;
	}

	rgb_dma_phase = 1;
	rgb_dma_trigger();
}

void rgb_send(int data)
{
	(void)data;
	if (!rgb_dma_phase)
		rgb_dma_phase = 3;
}

void DMA1_Channel2_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void DMA1_Channel2_IRQHandler(void)
{
	if (DMA_GetITStatus(DMA1_IT_TC2) != RESET) {
		DMA_ClearITPendingBit(DMA1_IT_TC2);
	}

	DMA_Cmd(RGB_DMA_CHANNEL, DISABLE);
	TIM_DMACmd(TIM2, TIM_DMA_Update, DISABLE);
	TIM2->CH2CVR = 0;

	rgb_dma_phase = 0;
}

#else

void rgb_init(void) {}
void rgb_send(int data) { (void)data; }
void rgb_dma_start(void) {}

#endif
