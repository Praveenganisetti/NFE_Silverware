#include "project.h"
#include <stdio.h>
#include "drv_time.h"
#include "defines.h"
#include "util.h"
#include "drv_fmc.h"

#if defined(RX_DSMX_2048) || defined(RX_DSM2_1024)

extern float rx[4];
extern char aux[AUXNUMBER];
extern char lastaux[AUXNUMBER];
extern char auxchange[AUXNUMBER];
extern float aux_analog[AUXNUMBER];
extern float lastaux_analog[AUXNUMBER];
extern char aux_analogchange[AUXNUMBER];
int failsafe = 0;
int rxmode = 0;
int rx_ready = 0;
int bind_safety = 0;
int rx_bind_enable = 0;

#define DSM_SCALE_PERCENT 150
#define SERIAL_BAUDRATE 115200
#define SPEK_FRAME_SIZE 16
#define SPEKTRUM_NEEDED_FRAME_INTERVAL 5000
#define SPEKTRUM_MAX_SUPPORTED_CHANNEL_COUNT 12

#define SYSTICK_TICKS_PER_US 6

#ifdef RX_DSMX_2048
#define CHANNEL_COUNT 10
#define BIND_PULSES 9
static uint8_t spek_chan_shift = 3;
static uint8_t spek_chan_mask = 0x07;
#endif

#ifdef RX_DSM2_1024
#define CHANNEL_COUNT 7
#define BIND_PULSES 3
static uint8_t spek_chan_shift = 2;
static uint8_t spek_chan_mask = 0x03;
#endif

static uint32_t channels[CHANNEL_COUNT];
static int rcFrameComplete = 0;
int framestarted = -1;
int rx_frame_pending;
int rx_frame_pending_last;
uint32_t flagged_time;
static volatile uint8_t spekFrame[SPEK_FRAME_SIZE];
float dsm2_scalefactor = (0.29354210f / DSM_SCALE_PERCENT);
float dsmx_scalefactor = (0.14662756f / DSM_SCALE_PERCENT);

static void dsm_delay_us(uint32_t us)
{
	uint32_t start = SysTick->CNT;
	uint32_t ticks = us * SYSTICK_TICKS_PER_US;
	while ((uint32_t)(SysTick->CNT - start) < ticks) {
	}
}

void USART1_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void USART1_IRQHandler(void)
{
	static uint8_t spekFramePosition = 0;
	static uint32_t lastticks;
	uint32_t ticks = SysTick->CNT;
	uint32_t spekTimeInterval = ticks - lastticks;
	lastticks = ticks;

	if (USART_GetFlagStatus(USART1, USART_FLAG_ORE)) {
		USART_ClearFlag(USART1, USART_FLAG_ORE);
		spekFramePosition = 0;
	}

	if (spekTimeInterval > (SPEKTRUM_NEEDED_FRAME_INTERVAL * SYSTICK_TICKS_PER_US)) {
		spekFramePosition = 0;
	}

	if (spekFramePosition < SPEK_FRAME_SIZE) {
		spekFrame[spekFramePosition++] = USART_ReceiveData(USART1);
		if (spekFramePosition < SPEK_FRAME_SIZE) {
			rcFrameComplete = 0;
		} else {
			rcFrameComplete = 1;
		}
	}
	spekFramePosition %= SPEK_FRAME_SIZE;
}

void spektrumFrameStatus(void)
{
	if (rcFrameComplete == 0) {
		rx_frame_pending = 1;
	} else {
		rcFrameComplete = 0;

		for (int b = 3; b < SPEK_FRAME_SIZE; b += 2) {
			const uint8_t spekChannel = 0x0F & (spekFrame[b - 1] >> spek_chan_shift);
			if (spekChannel < CHANNEL_COUNT && spekChannel < SPEKTRUM_MAX_SUPPORTED_CHANNEL_COUNT) {
				channels[spekChannel] = ((uint32_t)(spekFrame[b - 1] & spek_chan_mask) << 8) + spekFrame[b];
				framestarted = 1;
				rx_frame_pending = 0;
				bind_safety++;
			}
		}
	}
}

void dsm_init(void)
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

	framestarted = 0;
}

void rx_spektrum_bind(void)
{
#ifdef SERIAL_RX_SPEKBIND_RX_PIN
	rx_bind_enable = (int)fmc_read_float(56);
	if (rx_bind_enable == 0) {
		GPIO_InitTypeDef GPIO_InitStructure;
		GPIO_InitStructure.GPIO_Pin = SERIAL_RX_SPEKBIND_RX_PIN;
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
		GPIO_Init(SERIAL_RX_PORT, &GPIO_InitStructure);

		GPIO_SetBits(SERIAL_RX_PORT, SERIAL_RX_SPEKBIND_RX_PIN);
		dsm_delay_us(60000);

		for (uint8_t i = 0; i < BIND_PULSES; i++) {
			GPIO_ResetBits(SERIAL_RX_PORT, SERIAL_RX_SPEKBIND_RX_PIN);
			dsm_delay_us(120);
			GPIO_SetBits(SERIAL_RX_PORT, SERIAL_RX_SPEKBIND_RX_PIN);
			dsm_delay_us(120);
		}
	}
#endif
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Pin = SERIAL_RX_SPEKBIND_BINDTOOL_PIN;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_Init(SERIAL_RX_PORT, &GPIO_InitStructure);

	GPIO_SetBits(SERIAL_RX_PORT, SERIAL_RX_SPEKBIND_BINDTOOL_PIN);
	dsm_delay_us(60000);

	for (uint8_t i = 0; i < BIND_PULSES; i++) {
		GPIO_ResetBits(SERIAL_RX_PORT, SERIAL_RX_SPEKBIND_BINDTOOL_PIN);
		dsm_delay_us(120);
		GPIO_SetBits(SERIAL_RX_PORT, SERIAL_RX_SPEKBIND_BINDTOOL_PIN);
		dsm_delay_us(120);
	}
}

void rx_init(void)
{
}

void checkrx()
{
	if (framestarted < 0) {
		failsafe = 1;
		dsm_init();
		rxmode = !RXMODE_BIND;
	}

	if (framestarted == 0) {
		failsafe = 1;
	}

	rx_frame_pending_last = rx_frame_pending;
	spektrumFrameStatus();
	if (rx_frame_pending != rx_frame_pending_last) flagged_time = gettime();
	if (gettime() - flagged_time > FAILSAFETIME) framestarted = 0;

	if (framestarted == 1) {
		if ((bind_safety < 900) && (bind_safety > 0)) rxmode = RXMODE_BIND;

#ifdef RX_DSMX_2048
		rx[0] = (channels[1] - 1024.0f) * dsmx_scalefactor;
		rx[1] = (channels[2] - 1024.0f) * dsmx_scalefactor;
		rx[2] = (channels[3] - 1024.0f) * dsmx_scalefactor;
		rx[3] = ((channels[0] - 1024.0f) * dsmx_scalefactor * 0.5f) + 0.5f;

		if (rx[3] > 1) rx[3] = 1;
		if (rx[3] < 0) rx[3] = 0;
#endif

#ifdef RX_DSM2_1024
		rx[0] = (channels[1] - 512.0f) * dsm2_scalefactor;
		rx[1] = (channels[2] - 512.0f) * dsm2_scalefactor;
		rx[2] = (channels[3] - 512.0f) * dsm2_scalefactor;
		rx[3] = ((channels[0] - 512.0f) * dsm2_scalefactor * 0.5f) + 0.5f;

		if (rx[3] > 1) rx[3] = 1;
		if (rx[3] < 0) rx[3] = 0;
#endif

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

#ifdef RX_DSMX_2048
		aux[CHAN_5] = (channels[4] > 1100) ? 1 : 0;
		aux[CHAN_6] = (channels[5] > 1100) ? 1 : 0;
		aux[CHAN_7] = (channels[6] > 1100) ? 1 : 0;
		aux[CHAN_8] = (channels[7] > 1100) ? 1 : 0;
		aux[CHAN_9] = (channels[8] > 1100) ? 1 : 0;
		aux[CHAN_10] = (channels[9] > 1100) ? 1 : 0;
#endif

#ifdef RX_DSM2_1024
		aux[CHAN_5] = (channels[4] > 550) ? 1 : 0;
		aux[CHAN_6] = (channels[5] > 550) ? 1 : 0;
		aux[CHAN_7] = (channels[6] > 550) ? 1 : 0;
#endif

#ifdef USE_ANALOG_AUX
#ifdef RX_DSM2_1024
		aux_analog[CHAN_5] = (channels[4] - 512.0f) * dsm2_scalefactor;
		aux_analog[CHAN_6] = (channels[5] - 512.0f) * dsm2_scalefactor;
		aux_analog[CHAN_7] = (channels[6] - 512.0f) * dsm2_scalefactor;
#endif

#ifdef RX_DSMX_2048
		aux_analog[CHAN_5] = (channels[4] - 1024.0f) * dsmx_scalefactor;
		aux_analog[CHAN_6] = (channels[5] - 1024.0f) * dsmx_scalefactor;
		aux_analog[CHAN_7] = (channels[6] - 1024.0f) * dsmx_scalefactor;
		aux_analog[CHAN_8] = (channels[7] - 1024.0f) * dsmx_scalefactor;
		aux_analog[CHAN_9] = (channels[8] - 1024.0f) * dsmx_scalefactor;
		aux_analog[CHAN_10] = (channels[9] - 1024.0f) * dsmx_scalefactor;
#endif

		aux_analogchange[CHAN_5] = (aux_analog[CHAN_5] != lastaux_analog[CHAN_5]) ? 1 : 0;
		aux_analogchange[CHAN_6] = (aux_analog[CHAN_6] != lastaux_analog[CHAN_6]) ? 1 : 0;
		aux_analogchange[CHAN_7] = (aux_analog[CHAN_7] != lastaux_analog[CHAN_7]) ? 1 : 0;
#ifdef RX_DSMX_2048
		aux_analogchange[CHAN_8] = (aux_analog[CHAN_8] != lastaux_analog[CHAN_8]) ? 1 : 0;
		aux_analogchange[CHAN_9] = (aux_analog[CHAN_9] != lastaux_analog[CHAN_9]) ? 1 : 0;
		aux_analogchange[CHAN_10] = (aux_analog[CHAN_10] != lastaux_analog[CHAN_10]) ? 1 : 0;
#endif

		lastaux_analog[CHAN_5] = aux_analog[CHAN_5];
		lastaux_analog[CHAN_6] = aux_analog[CHAN_6];
		lastaux_analog[CHAN_7] = aux_analog[CHAN_7];
#ifdef RX_DSMX_2048
		lastaux_analog[CHAN_8] = aux_analog[CHAN_8];
		lastaux_analog[CHAN_9] = aux_analog[CHAN_9];
		lastaux_analog[CHAN_10] = aux_analog[CHAN_10];
#endif
#endif

		if (bind_safety > 900) {
			rx_ready = 1;
			failsafe = 0;
			rxmode = !RXMODE_BIND;
			bind_safety = 901;
		}
	}
}

#endif
