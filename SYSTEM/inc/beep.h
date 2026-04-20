#ifndef __BEEP_H__
#define __BEEP_H__

//GPIO:PE2

#include "stm32f4xx.h"
#include "led.h"
#include "delay.h"

#define		Beep_Pin		GPIO_Pin_2

#define		Beep(n)		n ? GPIO_ResetBits(GPIOE,Beep_Pin) : GPIO_SetBits(GPIOE,Beep_Pin)

void Beep_Init(void);
void Beep_Warning(uint8_t n);
	
#endif

