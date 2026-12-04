#include "project.h"
#include "drv_spi.h"
#include "defines.h"
#ifndef SOFTSPI_3WIRE
void spi_init(void) {}
void spi_cson(void) {}
void spi_csoff(void) {}
void spi_sendbyte(int x) { (void)x; }
int spi_sendrecvbyte(int x) { (void)x; return 255; }
int spi_sendzerorecvbyte(void) { return 255; }
#endif
