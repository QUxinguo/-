#ifndef __LED_H__
#define __LED_H__

#include "stm32f4xx.h"
#include "delay.h"
#include "sensor_data.h"

#define 	Led1_Pin 		GPIO_Pin_6
#define 	Led2_Pin		GPIO_Pin_7

#define 	ON			1
#define 	OFF			0

#define 	Led1(n) 	n ? GPIO_ResetBits(GPIOA,Led1_Pin) : GPIO_SetBits(GPIOA,Led1_Pin)
#define		Led2(n)	 	n ? GPIO_ResetBits(GPIOA,Led2_Pin) : GPIO_SetBits(GPIOA,Led2_Pin)

void Led_Init(void);

#endif

