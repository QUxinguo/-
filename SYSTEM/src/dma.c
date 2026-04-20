#include "dma.h"

// MQ-2,DMA 缓冲区，存放 ADC 转换数据
volatile uint16_t MQ2_buffer[DMA_BUFFER_SIZE];
// MQ-135,DMA 缓冲区定义
volatile uint16_t MQ135_buffer[DMA_BUFFER_SIZE];

void DMA_MQ2_Init(void)
{
    DMA_InitTypeDef DMA_InitStruct;
    // 1. 使能 DMA2 时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);
    // 2. 配置 DMA
    DMA_DeInit(MQ2_DMA_STREAM);
    DMA_InitStruct.DMA_Channel = MQ2_DMA_CHANNEL;               // 通道0
    DMA_InitStruct.DMA_PeripheralBaseAddr = (uint32_t)&(ADC1->DR); // ADC1 数据寄存器地址
    DMA_InitStruct.DMA_Memory0BaseAddr = (uint32_t)MQ2_buffer;
    DMA_InitStruct.DMA_DIR = DMA_DIR_PeripheralToMemory;
    DMA_InitStruct.DMA_BufferSize = DMA_BUFFER_SIZE;
    DMA_InitStruct.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStruct.DMA_MemoryInc = DMA_MemoryInc_Enable;        // 内存地址递增
    DMA_InitStruct.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord; // 16位
    DMA_InitStruct.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    DMA_InitStruct.DMA_Mode = DMA_Mode_Circular;                // 循环模式
    DMA_InitStruct.DMA_Priority = DMA_Priority_High;
    DMA_InitStruct.DMA_FIFOMode = DMA_FIFOMode_Disable;
    DMA_InitStruct.DMA_FIFOThreshold = DMA_FIFOThreshold_HalfFull;
    DMA_InitStruct.DMA_MemoryBurst = DMA_MemoryBurst_Single;
    DMA_InitStruct.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
    DMA_Init(MQ2_DMA_STREAM, &DMA_InitStruct);

    // 3. 使能 DMA 流
    DMA_Cmd(MQ2_DMA_STREAM, ENABLE);
}

void DMA_MQ135_Init(void)
{
    DMA_InitTypeDef DMA_InitStruct;

    // 1. 使能 DMA2 时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);

    // 2. 配置 DMA
    DMA_DeInit(MQ135_DMA_STREAM);
    DMA_InitStruct.DMA_Channel = MQ135_DMA_CHANNEL;               // 通道1
    DMA_InitStruct.DMA_PeripheralBaseAddr = (uint32_t)&(ADC2->DR); // ADC2 数据寄存器
    DMA_InitStruct.DMA_Memory0BaseAddr = (uint32_t)MQ135_buffer;
    DMA_InitStruct.DMA_DIR = DMA_DIR_PeripheralToMemory;
    DMA_InitStruct.DMA_BufferSize = DMA_BUFFER_SIZE;
    DMA_InitStruct.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStruct.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStruct.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    DMA_InitStruct.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    DMA_InitStruct.DMA_Mode = DMA_Mode_Circular;                  // 循环模式
    DMA_InitStruct.DMA_Priority = DMA_Priority_High;
    DMA_InitStruct.DMA_FIFOMode = DMA_FIFOMode_Disable;
    DMA_InitStruct.DMA_FIFOThreshold = DMA_FIFOThreshold_HalfFull;
    DMA_InitStruct.DMA_MemoryBurst = DMA_MemoryBurst_Single;
    DMA_InitStruct.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
    DMA_Init(MQ135_DMA_STREAM, &DMA_InitStruct);

    // 3. 使能 DMA 流
    DMA_Cmd(MQ135_DMA_STREAM, ENABLE);
}

