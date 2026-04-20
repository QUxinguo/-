#ifndef __FAN_H_
#define __FAN_H_

//GPIO:PE6

#include "stm32f4xx.h"
#include "led.h"

#define		Fan_Pin		GPIO_Pin_6

#define		Fan(n)		n ? GPIO_ResetBits(GPIOE,Fan_Pin) : GPIO_SetBits(GPIOE,Fan_Pin)

void Fan_Init(void);

#endif



