#include "mq135.h"

// 初始化 MQ-135：先 DMA 后 ADC
void MQ135_Init(void)
{
    DMA_MQ135_Init();
    ADC_MQ135_Init();
}

// 从 DMA 缓冲区读取最新的 MQ135_READ_TIMES 个数据并取平均
uint16_t MQ135_ReadADC(void)
{
    uint32_t sum = 0;
    uint8_t i;
    for (i = 0; i < MQ135_READ_TIMES; i++)
    {
        sum += MQ135_buffer[DMA_BUFFER_SIZE - 1 - i];
    }
    return (uint16_t)(sum / MQ135_READ_TIMES);
}


// 获取 AO 引脚的实际电压（单位：V）—— 用于空气质量等级判断
float MQ135_GetVoltage(void)
{
    uint16_t adc_val = MQ135_ReadADC();
    // 5V 参考电压，ADC 范围 0~4095
    float voltage = (float)adc_val * 5.0f / 4096.0f;
    return voltage;
}
