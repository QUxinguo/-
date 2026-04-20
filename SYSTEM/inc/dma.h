#ifndef __DMA_H
#define __DMA_H

#include "stm32f4xx.h"

// 这里使用 DMA2_Stream0，通道0（ADC1）
#define MQ2_DMA               DMA2
#define MQ2_DMA_STREAM        DMA2_Stream0 // 数据流
#define MQ2_DMA_CHANNEL       DMA_Channel_0 // 通道

// 使用 DMA2_Stream2，通道1（对应 ADC2）
#define MQ135_DMA               DMA2
#define MQ135_DMA_STREAM        DMA2_Stream2  
#define MQ135_DMA_CHANNEL       DMA_Channel_1

// DMA 缓冲区大小（存放 ADC 转换结果的数量）
#define DMA_BUFFER_SIZE       100   // 可自行修改

// 外部声明 DMA 缓冲区（在 dma.c 中定义）
extern volatile uint16_t MQ2_buffer[DMA_BUFFER_SIZE];
extern volatile uint16_t MQ135_buffer[DMA_BUFFER_SIZE];

// 函数声明
void DMA_MQ2_Init(void);
void DMA_MQ135_Init(void);

#endif





