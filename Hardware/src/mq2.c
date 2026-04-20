#include "mq2.h"

// 初始化 MQ-2（AO 模式，使用 ADC+DMA）
void MQ2_Init(void)
{
    DMA_MQ2_Init();        // 先初始化 DMA
    ADC_MQ2_Init();        // 再初始化 ADC（启动连续转换）
}

// 从 DMA 缓冲区读取最近 MQ2_READ_TIMES 次 ADC 平均值（替代原 MQ2_ADC_Read 的轮询）
static uint16_t MQ2_ReadADC_Avg(void)
{
    uint32_t sum = 0;
    for (uint8_t i = 0; i < MQ2_READ_TIMES; i++)
    {
        // 取缓冲区末尾的最新数据
        sum += MQ2_buffer[DMA_BUFFER_SIZE - 1 - i];
    }
    return (uint16_t)(sum / MQ2_READ_TIMES);
}

// 获取 ADC 平均值（对外接口，与原 MQ2_GetData 行为一致）
uint16_t MQ2_GetData(void)
{
    return MQ2_ReadADC_Avg();
}

// 获取 PPM
float MQ2_GetData_PPM(void)
{
    // 1. 读取 ADC 平均值
    uint16_t adc_val = MQ2_GetData();

    // 2. 计算电压（5V参考，12位ADC）
    float Vol = (float)adc_val * 5.0f / 4096.0f;

    // 3. 计算 RS（原始公式：RS = (5-Vol)/(Vol*0.5)，隐含 RL = 0.5kΩ）
    float RS = (5.0f - Vol) / (Vol * 0.5f);

    // 4. 固定 R0 = 6.64
    float R0 = 6.64f;

    // 5. 计算 ppm
    float ppm = powf(11.5428f * R0 / RS, 0.6549f);

    return ppm;
}


