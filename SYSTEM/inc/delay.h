#ifndef __DELAY_H__
#define __DELAY_H__

#include "main.h"

extern volatile uint32_t g_sys_tick;
#define GetTick()  g_sys_tick

void delay(float n);
void delay_init(void);
void delay_ms(uint32_t ms);
void delay_us(uint32_t us);

#endif

