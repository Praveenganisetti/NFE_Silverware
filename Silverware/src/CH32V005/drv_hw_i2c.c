#include "project.h"
void hw_i2c_init(void) {}
void hw_i2c_writereg(int reg, int data) { (void)reg; (void)data; }
int hw_i2c_readdata(int reg, int *data, int size) { (void)reg; (void)data; (void)size; return 0; }
int hw_i2c_readreg(int reg) { (void)reg; return 255; }
