#include "project.h"
#include <stdint.h>
#include "drv_softi2c.h"
#include "defines.h"

static uint8_t sdaout;
static int sda;
static int scl;

#ifdef SOFTI2C_SPEED_SLOW1
static void delayraw(void)
{
	volatile uint8_t count = 1;
	while (count--) {}
}
#define _delay delayraw()
#else
#define _delay
#endif

static void setoutput(void)
{
	if (sdaout) return;
	uint32_t cfg = SOFTI2C_SDAPORT->CFGLR;
	uint32_t shift = (uint32_t)(__builtin_ctz(SOFTI2C_SDAPIN) * 4);
	cfg &= ~(0xFUL << shift);
	cfg |= (uint32_t)GPIO_Mode_Out_OD << shift;
	SOFTI2C_SDAPORT->CFGLR = cfg;
	sdaout = 1;
}

static void setinput(void)
{
	if (!sdaout) return;
	uint32_t cfg = SOFTI2C_SDAPORT->CFGLR;
	uint32_t shift = (uint32_t)(__builtin_ctz(SOFTI2C_SDAPIN) * 4);
	cfg &= ~(0xFUL << shift);
	cfg |= (uint32_t)GPIO_Mode_IPU << shift;
	SOFTI2C_SDAPORT->CFGLR = cfg;
	sdaout = 0;
}

static void sdalow(void)
{
	if (!sdaout) setoutput();
	SOFTI2C_SDAPORT->BCR = SOFTI2C_SDAPIN;
	_delay;
	sda = 0;
}

static void sdahigh(void)
{
	if (!sdaout) setoutput();
	SOFTI2C_SDAPORT->BSHR = SOFTI2C_SDAPIN;
	_delay;
	sda = 1;
}

static void scllow(void)
{
	SOFTI2C_SCLPORT->BCR = SOFTI2C_SCLPIN;
	_delay;
	scl = 0;
}

static void sclhigh(void)
{
	SOFTI2C_SCLPORT->BSHR = SOFTI2C_SCLPIN;
	_delay;
	scl = 1;
}

static void sclhighlow(void)
{
	SOFTI2C_SCLPORT->BSHR = SOFTI2C_SCLPIN;
	_delay;
	SOFTI2C_SCLPORT->BCR = SOFTI2C_SCLPIN;
	_delay;
	scl = 0;
}

static int _readsda(void)
{
	return (SOFTI2C_SDAPORT->INDR & SOFTI2C_SDAPIN) ? 1 : 0;
}

static void _sendstart(void)
{
	// bring SCL high, then pull SDA low while SCL is high
	if (!scl) sclhigh();
	sdalow();
}

static void _restart(void)
{
	if (!sda) sdahigh();
	sclhigh();
	sdalow();
}

static void _sendstop(void)
{
	// make sure SDA is low, raise SCL, then release SDA
	if (sda) {
		if (!scl) sdalow();
	}
	if (!scl) sclhigh();
	sdahigh();
}

static int _sendbyte(int value)
{
	int i;
	for (i = 7; i >= 0; i--) {
		if ((value >> i) & 1) sdahigh();
		else sdalow();
		sclhighlow();
	}
	sdahigh();
	setinput();
	sclhigh();
	{
		int ack = _readsda();
		scllow();
		setoutput();
		return ack;
	}
}

static int _readbyte(int ack)
{
	uint8_t data = 0;
	int i;
	sdahigh();
	setinput();
	for (i = 7; i >= 0; i--) {
		sclhigh();
		if (_readsda()) data |= (1 << i);
		scllow();
	}
	setoutput();
	if (ack) sdahigh();
	else sdalow();
	sclhigh();
	scllow();
	if (sda) sdalow();
	return data;
}

int softi2c_write(int device_address, int address, int value)
{
	_sendstart();
	_sendbyte((device_address << 1));
	_sendbyte(address);
	{
		uint8_t ack = _sendbyte(value);
		_sendstop();
		return ack;
	}
}

int softi2c_read(int device_address, int register_address)
{
	_sendstart();
	_sendbyte((device_address << 1));
	_sendbyte(register_address);
	_restart();
	_sendbyte((device_address << 1) + 1);
	{
		uint8_t x = _readbyte(1);
		_sendstop();
		return x;
	}
}

void softi2c_writedata(int device_address, int register_address, int *data, int size)
{
	int index = 0;
	_sendstart();
	_sendbyte(device_address << 1);
	_sendbyte(register_address);
	while (index < size) {
		_sendbyte(data[index]);
		index++;
	}
	_sendstop();
}

void softi2c_readdata(int device_address, int register_address, int *data, int size)
{
	int index = 0;
	_sendstart();
	_sendbyte(device_address << 1);
	_sendbyte(register_address);
	_restart();
	_sendbyte((device_address << 1) + 1);
	while (index < size - 1) {
		data[index] = _readbyte(0);
		index++;
	}
	data[index] = _readbyte(1);
	_sendstop();
}

void softi2c_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA | RCC_PB2Periph_GPIOC | RCC_PB2Periph_GPIOD, ENABLE);

	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
	GPIO_InitStructure.GPIO_Pin = SOFTI2C_SCLPIN;
	GPIO_Init(SOFTI2C_SCLPORT, &GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin = SOFTI2C_SDAPIN;
	GPIO_Init(SOFTI2C_SDAPORT, &GPIO_InitStructure);

	sdaout = 1;
	sdahigh();
	sclhigh();
}
