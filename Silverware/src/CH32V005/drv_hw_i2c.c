#include "project.h"
#include "drv_hw_i2c.h"
#include "defines.h"

#define HW_I2C_ADDRESS SOFTI2C_GYRO_ADDRESS
#define HW_I2C_TIMEOUT 50000u

#ifndef I2C_GPIO_PORT
#define I2C_GPIO_PORT GPIOC
#endif
#ifndef I2C_SDA_PIN
#define I2C_SDA_PIN GPIO_Pin_1
#endif
#ifndef I2C_SCL_PIN
#define I2C_SCL_PIN GPIO_Pin_2
#endif
#ifndef I2C_GPIO_CLK
#define I2C_GPIO_CLK RCC_PB2Periph_GPIOC
#endif

extern int liberror;

static int hw_i2c_wait_flag(uint32_t flag, FlagStatus state)
{
	unsigned int t = 0;
	while (I2C_GetFlagStatus(I2C1, flag) == state) {
		if (++t > HW_I2C_TIMEOUT) {
			liberror++;
			return 0;
		}
	}
	return 1;
}

static int hw_i2c_wait_event(uint32_t event)
{
	unsigned int t = 0;
	while (I2C_CheckEvent(I2C1, event) == NoREADY) {
		if (++t > HW_I2C_TIMEOUT) {
			liberror++;
			return 0;
		}
	}
	return 1;
}

static void hw_i2c_bus_recover(void)
{
	GPIO_InitTypeDef g;
	volatile unsigned int spin;
	int i;

	g.GPIO_Pin = I2C_SDA_PIN | I2C_SCL_PIN;
	g.GPIO_Speed = GPIO_Speed_30MHz;
	g.GPIO_Mode = GPIO_Mode_Out_OD;
	GPIO_Init(I2C_GPIO_PORT, &g);
	I2C_GPIO_PORT->BSHR = I2C_SDA_PIN | I2C_SCL_PIN;

	for (spin = 0; spin < 1200; spin++) {
	}

	if (GPIO_ReadInputDataBit(I2C_GPIO_PORT, I2C_SDA_PIN) == 0) {
		for (i = 0; i < 9; i++) {
			I2C_GPIO_PORT->BCR = I2C_SCL_PIN;
			for (spin = 0; spin < 600; spin++) {
			}
			I2C_GPIO_PORT->BSHR = I2C_SCL_PIN;
			for (spin = 0; spin < 600; spin++) {
			}
		}
		I2C_GPIO_PORT->BCR = I2C_SDA_PIN;
		for (spin = 0; spin < 600; spin++) {
		}
		I2C_GPIO_PORT->BCR = I2C_SCL_PIN;
		for (spin = 0; spin < 600; spin++) {
		}
		I2C_GPIO_PORT->BSHR = I2C_SCL_PIN;
		for (spin = 0; spin < 600; spin++) {
		}
		I2C_GPIO_PORT->BSHR = I2C_SDA_PIN;
		for (spin = 0; spin < 600; spin++) {
		}
	}

	I2C_GPIO_PORT->BSHR = I2C_SDA_PIN | I2C_SCL_PIN;
}

void hw_i2c_init(void)
{
	GPIO_InitTypeDef gpio;
	I2C_InitTypeDef init;

	RCC_PB2PeriphClockCmd(I2C_GPIO_CLK | RCC_PB2Periph_AFIO, ENABLE);
	RCC_PB1PeriphClockCmd(RCC_PB1Periph_I2C1, ENABLE);

	hw_i2c_bus_recover();

	gpio.GPIO_Pin = I2C_SDA_PIN | I2C_SCL_PIN;
	gpio.GPIO_Speed = GPIO_Speed_30MHz;
	gpio.GPIO_Mode = GPIO_Mode_AF_OD;
	GPIO_Init(I2C_GPIO_PORT, &gpio);

	init.I2C_ClockSpeed = 400000;
	init.I2C_Mode = I2C_Mode_I2C;
	init.I2C_DutyCycle = I2C_DutyCycle_16_9;
	init.I2C_OwnAddress1 = 0xAB;
	init.I2C_Ack = I2C_Ack_Enable;
	init.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
	I2C_Init(I2C1, &init);
	I2C_Cmd(I2C1, ENABLE);
}

static int hw_i2c_sendheader(int reg, int transmitter)
{
	if (!hw_i2c_wait_flag(I2C_FLAG_BUSY, SET)) {
		return 0;
	}

	I2C_GenerateSTART(I2C1, ENABLE);
	if (!hw_i2c_wait_event(I2C_EVENT_MASTER_MODE_SELECT)) {
		return 0;
	}

	if (transmitter) {
		I2C_Send7bitAddress(I2C1, HW_I2C_ADDRESS << 1, I2C_Direction_Transmitter);
		if (!hw_i2c_wait_event(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED)) {
			return 0;
		}
	} else {
		I2C_Send7bitAddress(I2C1, HW_I2C_ADDRESS << 1, I2C_Direction_Receiver);
		if (!hw_i2c_wait_event(I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED)) {
			return 0;
		}
	}

	I2C_SendData(I2C1, (uint8_t)reg);
	if (!hw_i2c_wait_event(I2C_EVENT_MASTER_BYTE_TRANSMITTING)) {
		return 0;
	}

	return 1;
}

void hw_i2c_writereg(int reg, int data)
{
	if (!hw_i2c_sendheader(reg, 1)) {
		I2C_GenerateSTOP(I2C1, ENABLE);
		return;
	}

	I2C_SendData(I2C1, (uint8_t)data);
	if (!hw_i2c_wait_event(I2C_EVENT_MASTER_BYTE_TRANSMITTED)) {
		I2C_GenerateSTOP(I2C1, ENABLE);
		return;
	}

	I2C_GenerateSTOP(I2C1, ENABLE);
}

int hw_i2c_readdata(int reg, int *data, int size)
{
	int i;

	if (size <= 0) {
		return 0;
	}

	if (!hw_i2c_sendheader(reg, 0)) {
		I2C_GenerateSTOP(I2C1, ENABLE);
		return 0;
	}

	I2C_GenerateSTART(I2C1, ENABLE);
	if (!hw_i2c_wait_event(I2C_EVENT_MASTER_MODE_SELECT)) {
		I2C_GenerateSTOP(I2C1, ENABLE);
		return 0;
	}

	I2C_Send7bitAddress(I2C1, HW_I2C_ADDRESS << 1, I2C_Direction_Receiver);
	if (!hw_i2c_wait_event(I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED)) {
		I2C_GenerateSTOP(I2C1, ENABLE);
		return 0;
	}

	for (i = 0; i < size; i++) {
		if (i == size - 1) {
			I2C_AcknowledgeConfig(I2C1, DISABLE);
			I2C_GenerateSTOP(I2C1, ENABLE);
		}
		if (!hw_i2c_wait_event(I2C_EVENT_MASTER_BYTE_RECEIVED)) {
			I2C_AcknowledgeConfig(I2C1, ENABLE);
			I2C_GenerateSTOP(I2C1, ENABLE);
			return 0;
		}
		data[i] = I2C_ReceiveData(I2C1);
	}

	I2C_AcknowledgeConfig(I2C1, ENABLE);
	return 1;
}

int hw_i2c_readreg(int reg)
{
	int data = 0;

	if (!hw_i2c_readdata(reg, &data, 1)) {
		return 255;
	}
	return data;
}
