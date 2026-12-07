#include "project.h"

// CH32V005 runs at a fixed 48MHz (HSI x2); overclocking to 64MHz is not
// possible on this part. SystemInit() already selects the 48MHz clock before
// main() runs, so there is nothing to do here. The symbol is kept so the
// common startup path builds if ENABLE_OVERCLOCK is ever defined.
void clk_init(void)
{
}
