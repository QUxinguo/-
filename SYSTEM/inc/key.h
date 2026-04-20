#ifndef __KEY_H__
#define __KEY_H__
/*
行：1：PD15 		2：PD14  	3：PD13 	4：PD12
列：1：PD11 		2：PD10 	3：PD9 		4：PD8
*/
#include "stm32f4xx.h"
#include "delay.h"
#define		Key0_Pin		GPIO_Pin_4
#define  	Key1_Pin		GPIO_Pin_3
#define 	PRESS		Bit_RESET
#define 	RELEASE		Bit_SET
#define 	Key0		GPIO_ReadInputDataBit(GPIOE, Key0_Pin)
#define 	Key1		GPIO_ReadInputDataBit(GPIOE, Key1_Pin)

// 定义行引脚
#define ROW1_PIN   GPIO_Pin_15
#define ROW2_PIN   GPIO_Pin_14
#define ROW3_PIN   GPIO_Pin_13
#define ROW4_PIN   GPIO_Pin_12
#define ALL_ROW_PIN (ROW1_PIN | ROW2_PIN | ROW3_PIN | ROW4_PIN)
// 定义列引脚
#define COL1_PIN   GPIO_Pin_11
#define COL2_PIN   GPIO_Pin_10
#define COL3_PIN   GPIO_Pin_9
#define COL4_PIN   GPIO_Pin_8
#define ALL_COL_PIN (COL1_PIN | COL2_PIN | COL3_PIN | COL4_PIN)

uint8_t key_scanf(void);
// 初始化键盘 GPIO
void Keypad_Init(void);
// 扫描键盘，返回按键对应的数字（0-15），无按键返回 0xFF
uint8_t Keypad_Scanf(void);

#endif


