#include "beep.h"

void Beep_Init(void)
{
	GPIO_InitTypeDef Beep;
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	
	Beep.GPIO_Pin = GPIO_Pin_2;
	Beep.GPIO_Mode = GPIO_Mode_OUT;  
	Beep.GPIO_OType = GPIO_OType_PP;  
	Beep.GPIO_PuPd = GPIO_PuPd_NOPULL; 
	Beep.GPIO_Speed = GPIO_Speed_100MHz;  
	
	GPIO_Init(GPIOE, &Beep);
	GPIO_SetBits(GPIOE,GPIO_Pin_2);
}

void Beep_Warning(uint8_t n)
{
	int i;
	for(i = 0;i< n;i++)
	{
		Beep(ON);
		delay_ms(500);
		Beep(OFF);
		delay_ms(500);
	}
}
