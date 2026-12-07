#include "project.h"
#include <stdio.h>
#include "drv_serial.h"
#include "defines.h"

#if defined(SERIAL_ENABLE) && (defined(RX_SBUS) || defined(RX_IBUS) || defined(RX_CRSF) || \
	defined(RX_DSMX_2048) || defined(RX_DSM2_1024))
#error "SERIAL_ENABLE shares USART1/UART pads with the selected serial RX driver"
#endif

#define SERIAL_BUFFER_SIZE 64
#define SERIAL_BAUDRATE 115200

#ifdef SERIAL_ENABLE

static volatile uint8_t buffer[SERIAL_BUFFER_SIZE];
static volatile uint8_t buffer_start = 0;
static volatile uint8_t buffer_end = 0;
static volatile uint8_t serial_ready = 0;

void USART1_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void USART1_IRQHandler(void)
{
	if (USART_GetITStatus(USART1, USART_IT_TXE) != RESET) {
		if (buffer_start != buffer_end) {
			USART_SendData(USART1, buffer[buffer_start]);
			buffer_start++;
			buffer_start %= SERIAL_BUFFER_SIZE;
		} else {
			USART_ITConfig(USART1, USART_IT_TXE, DISABLE);
		}
	}
}

void serial_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOD | RCC_PB2Periph_USART1 | RCC_PB2Periph_AFIO, ENABLE);

	GPIO_PinRemapConfig(GPIO_PartialRemap1_USART1, ENABLE);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_Init(GPIOD, &GPIO_InitStructure);

	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = SERIAL_BAUDRATE;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Tx;
	USART_Init(USART1, &USART_InitStructure);

	USART_Cmd(USART1, ENABLE);

	NVIC_SetPriority(USART1_IRQn, 0);
	NVIC_EnableIRQ(USART1_IRQn);

	serial_ready = 1;
}

int fputc(int ch, FILE *f)
{
	(void)f;
	buffer_add(ch);
	return ch;
}

void buffer_add(int val)
{
	uint8_t next;

	if (!serial_ready) {
		return;
	}

	next = (buffer_end + 1) % SERIAL_BUFFER_SIZE;
	if (next == buffer_start) {
		return;
	}

	buffer[buffer_end] = (uint8_t)val;
	buffer_end = next;

	USART_ITConfig(USART1, USART_IT_TXE, ENABLE);
}

#else

void serial_init(void)
{
}

#endif
