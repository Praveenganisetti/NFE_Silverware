#include "project.h"
#include "drv_fmc.h"
#include "ch32v00X_flash.h"

// last 1KB of 32KB flash
#define FLASH_ADDR 0x08007C00UL
#define FLASH_SIZE 1024
#define FLASH_WORDS (FLASH_SIZE / 4)

static uint32_t flash_buf[FLASH_WORDS];
static int flash_loaded;
static int flash_dirty;

static void flash_buf_load(void)
{
	uint32_t i;
	volatile uint32_t *src = (volatile uint32_t *)FLASH_ADDR;
	if (flash_loaded) return;
	for (i = 0; i < FLASH_WORDS; i++) flash_buf[i] = src[i];
	flash_loaded = 1;
	flash_dirty = 0;
}

void fmc_unlock(void)
{
	flash_buf_load();
}

void fmc_lock(void)
{
	if (flash_dirty) {
		FLASH_Unlock();
		FLASH_ROM_ERASE(FLASH_ADDR, FLASH_SIZE);
		FLASH_ROM_WRITE(FLASH_ADDR, flash_buf, FLASH_SIZE);
		FLASH_Lock();
		flash_dirty = 0;
	}
}

void writeword(unsigned long address, unsigned long value)
{
	flash_buf_load();
	if (address < FLASH_WORDS) {
		flash_buf[address] = (uint32_t)value;
		flash_dirty = 1;
	}
}

unsigned long fmc_read(unsigned long address)
{
	flash_buf_load();
	if (address < FLASH_WORDS) return flash_buf[address];
	return 0xFFFFFFFF;
}

int fmc_erase(void)
{
	uint32_t i;
	flash_buf_load();
	for (i = 0; i < FLASH_WORDS; i++) flash_buf[i] = 0xFFFFFFFF;
	flash_dirty = 1;
	return 0;
}

void fmc_write_float(unsigned long address, float float_to_write)
{
	union { float f; uint32_t u; } v;
	v.f = float_to_write;
	writeword(address, v.u);
}

float fmc_read_float(unsigned long address)
{
	union { uint32_t u; float f; } v;
	v.u = (uint32_t)fmc_read(address);
	return v.f;
}
