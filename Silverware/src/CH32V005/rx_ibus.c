#include "project.h"
#include <stdio.h>
#include "drv_time.h"
#include "defines.h"
#include "util.h"

#ifdef RX_IBUS

#define SERIAL_BAUDRATE 115200
#define IBUS_SYSTICK_TICKS_PER_US 6

extern float rx[4];
extern char aux[AUXNUMBER];
extern char lastaux[AUXNUMBER];
extern char auxchange[AUXNUMBER];
int failsafe = 1;
int rxmode = 0;
int rx_ready = 0;

#define RX_BUFF_SIZE 40
volatile uint8_t rx_buffer[RX_BUFF_SIZE];
volatile uint8_t rx_end = 0;
volatile uint16_t rx_time[RX_BUFF_SIZE];
volatile uint8_t frameLengthReceived = 0;
volatile int frameStatus = -1;
volatile uint8_t frameStart = 0;

unsigned long time_lastframe;
int rx_state = 0;
int bind_safety = 0;
uint8_t data[33];
int channels[16];
uint16_t CRCByte = 0;

int failsafe_ibus_failsafe = 0;
int failsafe_siglost = 0;
int failsafe_noframes = 0;

int stat_frames_second;

void USART1_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void USART1_IRQHandler(void)
{
	static uint32_t lastticks;
	uint32_t ticks = SysTick->CNT;
	uint32_t elapsedticks = ticks - lastticks;
	uint32_t elapsedus;

	lastticks = ticks;
	elapsedus = elapsedticks / IBUS_SYSTICK_TICKS_PER_US;
	if (elapsedus > 65535) elapsedus = 65535;

	rx_buffer[rx_end] = USART_ReceiveData(USART1);
	rx_time[rx_end] = (uint16_t)elapsedus;

	if (USART_GetFlagStatus(USART1, USART_FLAG_ORE)) {
		rx_time[rx_end] = 0xFFFE;
		USART_ClearFlag(USART1, USART_FLAG_ORE);
	}

	frameLengthReceived++;
	if (rx_buffer[rx_end] == 0x20 && rx_time[rx_end] > 21000) {
		frameStart = rx_end;
		frameLengthReceived = 1;
		frameStatus = 0;
	} else if (frameLengthReceived == 32 && frameStatus == 0) {
		frameStatus = 1;
	}

	rx_end++;
	rx_end %= RX_BUFF_SIZE;
}

void ibus_init(void)
{
	if (gettime() < 2000000) return;

	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOD | RCC_PB2Periph_USART1, ENABLE);

	GPIO_InitStructure.GPIO_Pin = SERIAL_RX_PIN;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(SERIAL_RX_PORT, &GPIO_InitStructure);

	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = SERIAL_BAUDRATE;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx;
	USART_Init(USART1, &USART_InitStructure);

	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
	USART_Cmd(USART1, ENABLE);

	NVIC_SetPriority(USART1_IRQn, 0);
	NVIC_EnableIRQ(USART1_IRQn);

	rxmode = !RXMODE_BIND;

	frameStatus = 0;
}

void rx_init(void)
{
}

void checkrx()
{
	if (frameStatus < 0) {
		ibus_init();
	}

	if (frameStatus == 1) {
		for (uint8_t counter = 0; counter < 32; counter++) {
			data[counter] = rx_buffer[(counter + frameStart) % RX_BUFF_SIZE];
		}

		CRCByte = 0xFFFF;
		for (int x = 0; x < 30; x++) {
			CRCByte = CRCByte - data[x];
		}

		if (CRCByte == (uint16_t)(data[30] + (data[31] << 8))) {
			channels[0] = data[2] + (data[3] << 8);
			channels[1] = data[4] + (data[5] << 8);
			channels[2] = data[6] + (data[7] << 8);
			channels[3] = data[8] + (data[9] << 8);
			channels[4] = data[10] + (data[11] << 8);
			channels[5] = data[12] + (data[13] << 8);
			channels[6] = data[14] + (data[15] << 8);
			channels[7] = data[16] + (data[17] << 8);
			channels[8] = data[18] + (data[19] << 8);
			channels[9] = data[20] + (data[21] << 8);
			channels[10] = data[22] + (data[23] << 8);
			channels[11] = data[24] + (data[25] << 8);
			channels[12] = data[26] + (data[27] << 8);
			channels[13] = data[28] + (data[29] << 8);

			if (rx_state == 0) {
				static int frame_count = 0;
				failsafe = 1;
				rxmode = RXMODE_BIND;
				if (channels[2] < 1100) frame_count++;
				if (frame_count > 130) {
					if (stat_frames_second > 30) {
						rx_state++;
						rxmode = !RXMODE_BIND;
					} else {
						frame_count = 0;
					}
				}
			}

			if (rx_state == 1) {
				channels[0] -= 1500;
				channels[1] -= 1500;
				channels[2] -= 1000;
				channels[3] -= 1500;

				rx[0] = channels[0];
				rx[1] = channels[1];
				rx[2] = channels[3];
				rx[3] = channels[2];

				for (int i = 0; i < 3; i++) {
					rx[i] *= 0.002f;
				}
				rx[3] *= 0.001f;

				if (rx[3] > 1) rx[3] = 1;
				if (rx[3] < 0) rx[3] = 0;

				if (aux[LEVELMODE]) {
					if (aux[RACEMODE] && !aux[HORIZON]) {
						if (ANGLE_EXPO_ROLL > 0.01) rx[0] = rcexpo(rx[0], ANGLE_EXPO_ROLL);
						if (ACRO_EXPO_PITCH > 0.01) rx[1] = rcexpo(rx[1], ACRO_EXPO_PITCH);
						if (ANGLE_EXPO_YAW > 0.01) rx[2] = rcexpo(rx[2], ANGLE_EXPO_YAW);
					} else if (aux[HORIZON]) {
						if (ANGLE_EXPO_ROLL > 0.01) rx[0] = rcexpo(rx[0], ANGLE_EXPO_ROLL);
						if (ACRO_EXPO_PITCH > 0.01) rx[1] = rcexpo(rx[1], ACRO_EXPO_PITCH);
						if (ANGLE_EXPO_YAW > 0.01) rx[2] = rcexpo(rx[2], ANGLE_EXPO_YAW);
					} else {
						if (ANGLE_EXPO_ROLL > 0.01) rx[0] = rcexpo(rx[0], ANGLE_EXPO_ROLL);
						if (ACRO_EXPO_PITCH > 0.01) rx[1] = rcexpo(rx[1], ACRO_EXPO_PITCH);
						if (ANGLE_EXPO_YAW > 0.01) rx[2] = rcexpo(rx[2], ANGLE_EXPO_YAW);
					}
				} else {
					if (ACRO_EXPO_ROLL > 0.01) rx[0] = rcexpo(rx[0], ACRO_EXPO_ROLL);
					if (ACRO_EXPO_PITCH > 0.01) rx[1] = rcexpo(rx[1], ACRO_EXPO_PITCH);
					if (ACRO_EXPO_YAW > 0.01) rx[2] = rcexpo(rx[2], ACRO_EXPO_YAW);
				}

				aux[CHAN_5] = (channels[4] > 1600) ? 1 : 0;
				aux[CHAN_6] = (channels[5] > 1600) ? 1 : 0;
				aux[CHAN_7] = (channels[6] > 1600) ? 1 : 0;
				aux[CHAN_8] = (channels[7] > 1600) ? 1 : 0;
				aux[CHAN_9] = (channels[8] > 1600) ? 1 : 0;
				aux[CHAN_10] = (channels[9] > 1600) ? 1 : 0;

				time_lastframe = gettime();
				if (bind_safety > 141) {
					rx_ready = 1;
					bind_safety = 142;
				}
			}

			static int fps = 0;
			static unsigned long secondtime = 0;

			if (gettime() - secondtime > 1000000) {
				stat_frames_second = fps;
				fps = 0;
				secondtime = gettime();
			}
			fps++;
			frameStatus = 3;
			bind_safety++;
		}
	}

	if (gettime() - time_lastframe > 1000000) {
		failsafe_noframes = 1;
	} else {
		failsafe_noframes = 0;
	}

	failsafe = failsafe_noframes || failsafe_siglost || failsafe_ibus_failsafe;
}

#endif
