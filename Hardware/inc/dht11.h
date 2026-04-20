#ifndef __DHT11_H__
#define __DHT11_H__
//DATA:PC0
#include "stm32f4xx.h"
#include "sys.h"
#include "delay.h"

#define			DHT11_DATA_IN			PCin(0)
#define			DHT11_DATA_OUT			PCout(0)
#define			DHT11_Port				GPIOC
#define			DHT11_Pin				GPIO_Pin_0

void DHT11_OutputModeInit(void);
void DHT11_InputModeInit(void);
int DHT11_Start(void);
int8_t DHT11_RecvByte(void);
int DHT11_GetTempHumi(float *temp, float *humi);

#endif



