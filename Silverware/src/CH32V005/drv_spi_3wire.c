#include "drv_time.h"
#include "project.h"
#include "drv_spi.h"
#include "binary.h"
#include "defines.h"

#ifdef SOFTSPI_3WIRE

static int mosi_out;

static void set_pin_mode(GPIO_TypeDef *port, uint16_t pin, GPIOMode_TypeDef mode)
{
	uint32_t cfg = port->CFGLR;
	uint32_t shift = (uint32_t)(__builtin_ctz(pin) * 4);
	cfg &= ~(0xFUL << shift);
	cfg |= (uint32_t)mode << shift;
	port->CFGLR = cfg;
}

void spi_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA | RCC_PB2Periph_GPIOC | RCC_PB2Periph_GPIOD, ENABLE);

	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = SPI_CLK_PIN;
	GPIO_Init(SPI_CLK_PORT, &GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin = SPI_SS_PIN;
	GPIO_Init(SPI_SS_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = SPI_MOSI_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_Init(SPI_MOSI_PORT, &GPIO_InitStructure);

	mosi_out = 0;
	spi_csoff();
}

void mosi_input(void)
{
	if (mosi_out) {
		mosi_out = 0;
		set_pin_mode(SPI_MOSI_PORT, SPI_MOSI_PIN, GPIO_Mode_IPU);
	}
}

void mosi_output(void)
{
	if (!mosi_out) {
		mosi_out = 1;
		set_pin_mode(SPI_MOSI_PORT, SPI_MOSI_PIN, GPIO_Mode_Out_PP);
	}
}

#define MOSIHIGH (SPI_MOSI_PORT->BSHR = SPI_MOSI_PIN)
#define MOSILOW  (SPI_MOSI_PORT->BCR = SPI_MOSI_PIN)
#define SCKHIGH  (SPI_CLK_PORT->BSHR = SPI_CLK_PIN)
#define SCKLOW   (SPI_CLK_PORT->BCR = SPI_CLK_PIN)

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
	int i;
	mosi_output();
	for (i = 7; i >= 0; i--) {
		if ((data >> i) & 1) MOSIHIGH;
		else MOSILOW;
		SCKHIGH;
		SCKLOW;
	}
}

int spi_recvbyte(void)
{
	int recv = 0;
	int i;
	for (i = 7; i >= 0; i--) {
		SCKHIGH;
		recv = recv << 1;
		if (SPI_MOSI_PORT->INDR & SPI_MOSI_PIN) recv |= 1;
		SCKLOW;
	}
	return recv;
}

#endif
