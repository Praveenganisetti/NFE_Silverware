#include "project.h"
#include "drv_spi.h"
#include "defines.h"

// SPI backends:
//  - SOFTSPI_3WIRE -> drv_spi_3wire.c
//  - SOFTSPI_NONE  -> common/drv_spi_none.c (serial RX builds)
//  - SOFTSPI_4WIRE -> this file (full-duplex bit-bang)
//  - HARDSPI_3WIRE -> this file (SPI1 BIDIMODE half-duplex on PC6)

#ifdef HARDSPI_3WIRE

static int mosi_out;

static void spi_hw_wait_txe(void)
{
	while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_TXE) == RESET) {
	}
}

static void spi_hw_wait_rxne(void)
{
	while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_RXNE) == RESET) {
	}
}

static void spi_hw_wait_not_busy(void)
{
	while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_BSY) == SET) {
	}
}

void spi_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	SPI_InitTypeDef SPI_InitStructure;

	RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA | RCC_PB2Periph_GPIOB |
	                      RCC_PB2Periph_GPIOC | RCC_PB2Periph_GPIOD |
	                      RCC_PB2Periph_SPI1 | RCC_PB2Periph_AFIO, ENABLE);

	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = SPI_SS_PIN;
	GPIO_Init(SPI_SS_PORT, &GPIO_InitStructure);
	spi_csoff();

	/* SCK and 1-wire DATA (MOSI) are both alternate-function push-pull.
	 * In BIDIMODE the SPI peripheral tri-states DATA while BIDIOE=0. */
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = SPI_CLK_PIN;
	GPIO_Init(SPI_CLK_PORT, &GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin = SPI_MOSI_PIN;
	GPIO_Init(SPI_MOSI_PORT, &GPIO_InitStructure);
	mosi_out = 0;

	SPI_I2S_DeInit(SPI1);
	SPI_InitStructure.SPI_Direction = SPI_Direction_1Line_Rx;
	SPI_InitStructure.SPI_Mode = SPI_Mode_Master;
	SPI_InitStructure.SPI_DataSize = SPI_DataSize_8b;
	SPI_InitStructure.SPI_CPOL = SPI_CPOL_Low;
	SPI_InitStructure.SPI_CPHA = SPI_CPHA_1Edge;
	SPI_InitStructure.SPI_NSS = SPI_NSS_Soft;
	SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_16;
	SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB;
	SPI_InitStructure.SPI_CRCPolynomial = 7;
	SPI_Init(SPI1, &SPI_InitStructure);
	SPI_NSSInternalSoftwareConfig(SPI1, SPI_NSSInternalSoft_Set);
	SPI_Cmd(SPI1, ENABLE);
}

void mosi_input(void)
{
	if (mosi_out) {
		spi_hw_wait_not_busy();
		SPI_Cmd(SPI1, DISABLE);
		SPI_BiDirectionalLineConfig(SPI1, SPI_Direction_Rx);
		SPI_Cmd(SPI1, ENABLE);
		mosi_out = 0;
	}
}

void mosi_output(void)
{
	if (!mosi_out) {
		spi_hw_wait_not_busy();
		SPI_Cmd(SPI1, DISABLE);
		SPI_BiDirectionalLineConfig(SPI1, SPI_Direction_Tx);
		SPI_Cmd(SPI1, ENABLE);
		mosi_out = 1;
	}
}

void spi_cson(void)
{
	SPI_SS_PORT->BCR = SPI_SS_PIN;
}

void spi_csoff(void)
{
	spi_hw_wait_not_busy();
	SPI_SS_PORT->BSHR = SPI_SS_PIN;
}

void spi_sendbyte(int data)
{
	mosi_output();
	spi_hw_wait_txe();
	SPI_I2S_SendData(SPI1, (uint16_t)(data & 0xff));
	spi_hw_wait_not_busy();
}

int spi_recvbyte(void)
{
	uint8_t v;
	mosi_input();
	/* Master must write a dummy byte to generate the SCK burst in BIDIMODE Rx. */
	spi_hw_wait_txe();
	SPI_I2S_SendData(SPI1, 0xff);
	spi_hw_wait_rxne();
	v = (uint8_t)SPI_I2S_ReceiveData(SPI1);
	return (int)v;
}

int spi_sendrecvbyte(int data)
{
	(void)data;
	return spi_recvbyte();
}

int spi_sendzerorecvbyte(void)
{
	return spi_recvbyte();
}

#elif defined(SOFTSPI_4WIRE)

void spi_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA | RCC_PB2Periph_GPIOB |
	                      RCC_PB2Periph_GPIOC | RCC_PB2Periph_GPIOD, ENABLE);

	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = SPI_MOSI_PIN;
	GPIO_Init(SPI_MOSI_PORT, &GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin = SPI_CLK_PIN;
	GPIO_Init(SPI_CLK_PORT, &GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin = SPI_SS_PIN;
	GPIO_Init(SPI_SS_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_InitStructure.GPIO_Pin = SPI_MISO_PIN;
	GPIO_Init(SPI_MISO_PORT, &GPIO_InitStructure);

	spi_csoff();
}

#define MOSIHIGH (SPI_MOSI_PORT->BSHR = SPI_MOSI_PIN)
#define MOSILOW  (SPI_MOSI_PORT->BCR = SPI_MOSI_PIN)
#define SCKHIGH  (SPI_CLK_PORT->BSHR = SPI_CLK_PIN)
#define SCKLOW   (SPI_CLK_PORT->BCR = SPI_CLK_PIN)
#define READMISO (SPI_MISO_PORT->INDR & SPI_MISO_PIN)

void spi_cson(void)
{
	SPI_SS_PORT->BCR = SPI_SS_PIN;
}

void spi_csoff(void)
{
	SPI_SS_PORT->BSHR = SPI_SS_PIN;
}

void spi_sendbyte(int data)
{
	for (int i = 7; i >= 0; i--) {
		if ((data >> i) & 1) MOSIHIGH;
		else MOSILOW;
		SCKHIGH;
		SCKLOW;
	}
}

int spi_sendrecvbyte(int data)
{
	int recv = 0;
	for (int i = 7; i >= 0; i--) {
		recv = recv << 1;
		if (data & (1 << 7)) MOSIHIGH;
		else MOSILOW;
		data = data << 1;
		SCKHIGH;
		if (READMISO) recv = recv | 1;
		SCKLOW;
	}
	return recv;
}

int spi_sendzerorecvbyte(void)
{
	int recv = 0;
	MOSILOW;
	for (int i = 7; i >= 0; i--) {
		recv = recv << 1;
		SCKHIGH;
		if (READMISO) recv = recv | 1;
		SCKLOW;
	}
	return recv;
}

#endif
