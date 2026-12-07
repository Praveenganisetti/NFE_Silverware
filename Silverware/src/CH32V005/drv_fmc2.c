#include "project.h"
#include "drv_fmc2.h"
#include "ch32v00X_flash.h"

// Emulated accel-calibration storage for the CH32V005.
//
// The STM32 stores the two accel-cal bytes in option bytes and validates each
// byte with its one's complement. The CH32V005 has no equivalent user option
// bytes, so we reserve a dedicated 256 byte flash page and store the same
// data/complement pairs there. The main flash config block (drv_fmc1.c) lives
// in the last 1KB at 0x08007C00 and is left untouched.
//
// Layout of the page:  [0]=data0 [1]=~data0 [2]=data1 [3]=~data1, rest 0xFF.

#define FLASH2_ADDR 0x08007800UL
#define FLASH2_SIZE 256

static uint8_t flash2_accel[2] = {127, 127};
static uint32_t flash2_page[FLASH2_SIZE / 4];

static void flash2_load(void)
{
	static int loaded;
	if (loaded) return;

	const volatile uint8_t *p = (const volatile uint8_t *)FLASH2_ADDR;
	flash2_accel[0] = (p[0] == (uint8_t)~p[1]) ? p[0] : 127;
	flash2_accel[1] = (p[2] == (uint8_t)~p[3]) ? p[2] : 127;
	loaded = 1;
}

// Writes both accel-cal bytes (0..254, 127 = centre) to flash.
int flash2_fmc_write(int data1, int data2)
{
	uint8_t d0 = (uint8_t)(data1 & 0xFF);
	uint8_t d1 = (uint8_t)(data2 & 0xFF);
	uint32_t i;

	flash2_accel[0] = d0;
	flash2_accel[1] = d1;

	for (i = 0; i < FLASH2_SIZE / 4; i++) {
		flash2_page[i] = 0xFFFFFFFFUL;
	}
	((uint8_t *)flash2_page)[0] = d0;
	((uint8_t *)flash2_page)[1] = (uint8_t)~d0;
	((uint8_t *)flash2_page)[2] = d1;
	((uint8_t *)flash2_page)[3] = (uint8_t)~d1;

	FLASH_Unlock();
	if (FLASH_ROM_ERASE(FLASH2_ADDR, FLASH2_SIZE) != FLASH_COMPLETE) {
		FLASH_Lock();
		return 1;
	}
	if (FLASH_ROM_WRITE(FLASH2_ADDR, flash2_page, FLASH2_SIZE) != FLASH_COMPLETE) {
		FLASH_Lock();
		return 1;
	}
	FLASH_Lock();

	return 0;
}

// On the CH32 the argument selects which calibration axis (0 or 1) to read;
// the value itself comes from the emulated page, defaulting to 127 (centre).
int flash2_readdata(unsigned int data)
{
	flash2_load();
	return (data == 1) ? flash2_accel[1] : flash2_accel[0];
}
