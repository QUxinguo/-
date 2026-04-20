#ifndef __ADC_H_
#define __ADC_H_

#include "stm32f4xx.h"
#include "mq2.h"
#include "mq135.h"
#include "dma.h"

// 引脚定义
#define MQ2_ADC_PORT        	GPIOA
#define MQ2_ADC_PIN        		GPIO_Pin_2
#define MQ2_ADC_CHANNEL     	ADC_Channel_2   // PA2 对应 ADC1_IN2
#define MQ2_ADC_SAMPLE_TIME   	ADC_SampleTime_56Cycles // 采样时间

#define MQ135_ADC_PORT        	GPIOA
#define MQ135_ADC_PIN        	GPIO_Pin_3
#define MQ135_ADC_CHANNEL     	ADC_Channel_3   // PA3 对应 ADC2_IN3
#define MQ135_ADC_SAMPLE_TIME   ADC_SampleTime_56Cycles // 采样时间

void ADC_MQ2_Init(void);
void ADC_MQ135_Init(void);

#endif
