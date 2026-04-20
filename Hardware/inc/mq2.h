#ifndef __MQ2_H
#define __MQ2_H

#include "stm32f4xx.h"
#include "dma.h"
#include "adc.h"
#include <stdint.h>
#include <math.h>

#define MQ2_READ_TIMES     10          // 采样次数

// 函数声明
void MQ2_Init(void);
uint16_t MQ2_GetData(void);
void MQ2_Calibrate_R0(void);
float MQ2_GetData_PPM(void);

#endif
