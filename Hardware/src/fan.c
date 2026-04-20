#include "fan.h"

//∑Á…»≥ı ºªØ
void Fan_Init(void)
{
	GPIO_InitTypeDef Fan_InitStruct;
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	
	Fan_InitStruct.GPIO_Pin = GPIO_Pin_6;
	Fan_InitStruct.GPIO_Mode = GPIO_Mode_OUT;  
	Fan_InitStruct.GPIO_OType = GPIO_OType_PP;  
	Fan_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL; 
	Fan_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;  
	
	GPIO_Init(GPIOE, &Fan_InitStruct);
	GPIO_SetBits(GPIOE,GPIO_Pin_6);
}

