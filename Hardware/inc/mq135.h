#ifndef __MQ135_H
#define __MQ135_H

#include "stm32f4xx.h"
#include "dma.h"
#include "adc.h"

// 采样平均次数（与 MQ-2 类似）
#define MQ135_READ_TIMES        10

// 外部调用函数
void MQ135_Init(void);
uint16_t MQ135_ReadADC(void);
float MQ135_GetVoltage(void);

#endif
