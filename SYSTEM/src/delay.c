#include "delay.h"

#ifndef INC_FREERTOS_H
void delay_ms(uint32_t ms)
{
	SysTick->CTRL = 0;    		// 关闭系统定时器
	SysTick->LOAD = 21000-1; 	// 设置计数值,1s = 1000ms
	SysTick->VAL  = 0;     		// 清空计数器和标志位
	SysTick->CTRL = 0x01;    	// 使能定时器,168MHz/8=21MHz/s
	while(ms--)
		while ((SysTick->CTRL & 0x00010000)==0);// 等待计数标志被设置
}

void delay_us(uint32_t us)
{
	SysTick->CTRL = 0;    		// 关闭系统定时器
	SysTick->LOAD = 21-1; 		// 设置计数值,1ms = 1000us
	SysTick->VAL  = 0;     		// 清空计数器和标志位
	SysTick->CTRL = 0x01;    	// 使能定时器,168MHz/8=21MHz/s
	while(us--)
		while ((SysTick->CTRL & 0x00010000)==0);// 等待计数标志被设置
}

#else
//延时初始化
void delay_init(void)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM7, ENABLE);
	//初始化定时器6为ms级延时：84MHz/8400 = 10000Hz/s => 10 = 1ms
	TIM_TimeBaseInitStruct.TIM_Prescaler	= 8400-1;
	TIM_TimeBaseInitStruct.TIM_Period		= 10-1;

	TIM_TimeBaseInit(TIM6, &TIM_TimeBaseInitStruct);
	TIM_Cmd(TIM6,ENABLE);
	//初始化定时器7为us级延时：84MHz/42 = 2MHz/s => 1 = 1us
	TIM_TimeBaseInitStruct.TIM_Prescaler	= 42-1;
	TIM_TimeBaseInitStruct.TIM_Period		= 2-1;

	TIM_TimeBaseInit(TIM7, &TIM_TimeBaseInitStruct);
	TIM_Cmd(TIM7,ENABLE);
}

void delay_ms(uint32_t ms)
{
	while(ms--)
	{
		//等待技术标志产生
		while(TIM_GetFlagStatus(TIM6,TIM_FLAG_Update) != SET);
		TIM_ClearFlag(TIM6,TIM_FLAG_Update);
	}
}
void delay_us(uint32_t us)
{
	while(us--)
	{
		//等待技术标志产生
		while(TIM_GetFlagStatus(TIM7,TIM_FLAG_Update) != SET);
		TIM_ClearFlag(TIM7,TIM_FLAG_Update);
	}
}

#endif


//秒级别延时，精确到0.1s
void delay(float n)
{
	int s = (int)(n*10);
	while(s--)
		delay_ms(100);
}


