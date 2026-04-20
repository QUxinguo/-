#include "adc.h"

void ADC_MQ2_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct;
    ADC_InitTypeDef ADC_InitStruct;

    // 1. 使能 GPIOA 和 ADC1 时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);

    // 2. 配置 PA2 为模拟输入
    GPIO_InitStruct.GPIO_Pin = MQ2_ADC_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AN;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(MQ2_ADC_PORT, &GPIO_InitStruct);

    // 3. 配置 ADC 参数
    ADC_InitStruct.ADC_Resolution 			= ADC_Resolution_12b;  // 12位分辨率
    ADC_InitStruct.ADC_ScanConvMode			= DISABLE;             // 单通道
    ADC_InitStruct.ADC_ContinuousConvMode 	= ENABLE;              // 连续转换
    ADC_InitStruct.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
    ADC_InitStruct.ADC_DataAlign 			= ADC_DataAlign_Right;    // 右对齐
    ADC_InitStruct.ADC_NbrOfConversion 		= 1;                      // 转换通道数
    ADC_Init(ADC1, &ADC_InitStruct);

    // 4. 配置 ADC 通道（规则组第1个）
    ADC_RegularChannelConfig(ADC1, MQ2_ADC_CHANNEL, 1, MQ2_ADC_SAMPLE_TIME);

	ADC_DMARequestAfterLastTransferCmd(ADC1, ENABLE); 
    // 5. 使能 DMA 请求（ADC 转换完成时触发 DMA）
    ADC_DMACmd(ADC1, ENABLE);

    // 6. 使能 ADC
    ADC_Cmd(ADC1, ENABLE);

	// 7. 启动软件触发（开始连续转换）
    ADC_SoftwareStartConv(ADC1);
}

void ADC_MQ135_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    ADC_InitTypeDef ADC_InitStruct;
    // 1. 使能 GPIO 和 ADC2 时钟 
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC2, ENABLE);
    // 2. 配置 PA1 为模拟输入
    GPIO_InitStruct.GPIO_Pin = MQ135_ADC_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AN;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(MQ135_ADC_PORT, &GPIO_InitStruct);
	// 3. 配置 ADC 参数
    ADC_InitStruct.ADC_Resolution 				= ADC_Resolution_12b;
    ADC_InitStruct.ADC_ScanConvMode 			= DISABLE;          // 单通道
    ADC_InitStruct.ADC_ContinuousConvMode 		= ENABLE;     // 连续转换
    ADC_InitStruct.ADC_ExternalTrigConvEdge 	= ADC_ExternalTrigConvEdge_None;
    ADC_InitStruct.ADC_DataAlign 				= ADC_DataAlign_Right;
    ADC_InitStruct.ADC_NbrOfConversion 			= 1;
    ADC_Init(ADC2, &ADC_InitStruct);

    // 4. 配置 ADC 通道（规则组第1个）
    ADC_RegularChannelConfig(ADC2, MQ135_ADC_CHANNEL, 1, MQ135_ADC_SAMPLE_TIME);

	ADC_DMARequestAfterLastTransferCmd(ADC2, ENABLE); 
    // 5. 使能 DMA 请求（ADC2 转换完成触发 DMA）
    ADC_DMACmd(ADC2, ENABLE);

    // 6. 使能 ADC2
    ADC_Cmd(ADC2, ENABLE);

    // 7. 启动软件转换
    ADC_SoftwareStartConv(ADC2);
}

