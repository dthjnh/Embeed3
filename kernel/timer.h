#pragma once
#include "../uart/uart0.h"
#include "gpio.h"

#define CLOCKHZ 1000000

struct  timer_regs {
    reg32 control_status;
    reg32 counter_lo;
    reg32 counter_hi;
    reg32 compare[4];
};

#define REGS_TIMER ((volatile struct timer_regs *)(MMIO_BASE + 0x00003000))