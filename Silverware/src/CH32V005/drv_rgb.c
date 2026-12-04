#include "project.h"
#include "drv_spi.h"
#include "defines.h"

#if (RGB_LED_NUMBER > 0)
void rgb_init(void) {}
void rgb_send(int data) { (void)data; }
#else
void rgb_init(void) {}
void rgb_send(int data) { (void)data; }
#endif
