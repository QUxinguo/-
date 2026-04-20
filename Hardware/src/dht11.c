#include "dht11.h"

void DHT11_OutputModeInit(void)
{
	GPIO_InitTypeDef GPIO_InitStruct;
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	GPIO_InitStruct.GPIO_Pin	= DHT11_Pin ;
	GPIO_InitStruct.GPIO_Mode	= GPIO_Mode_OUT;
	GPIO_InitStruct.GPIO_Speed	= GPIO_Fast_Speed;
	GPIO_InitStruct.GPIO_OType	= GPIO_OType_PP;
	GPIO_InitStruct.GPIO_PuPd	= GPIO_PuPd_UP;
	GPIO_Init(DHT11_Port,&GPIO_InitStruct);
	//总线一开始是高电平状态
	DHT11_DATA_OUT = 1;
	//延时等待电平稳定下来
	delay_ms(5);
}

void DHT11_InputModeInit(void)
{
	GPIO_InitTypeDef GPIO_InitStruct;
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	GPIO_InitStruct.GPIO_Pin	= DHT11_Pin ;
	GPIO_InitStruct.GPIO_Mode	= GPIO_Mode_IN;
	GPIO_InitStruct.GPIO_PuPd	= GPIO_PuPd_UP;
	GPIO_Init(DHT11_Port,&GPIO_InitStruct);
}

//模块启动
int DHT11_Start(void)
{
	uint32_t t = 0;
	//初始化引脚为输出模式
	DHT11_OutputModeInit();
	//主机将引脚电平拉低
	DHT11_DATA_OUT = 0;
	//持续18ms以上表示开始信号
	delay_ms(20);
	//接着引脚拉高，持续20-40us
	DHT11_DATA_OUT = 1;
	delay_us(30);
	//初始化引脚为输入模式
	DHT11_InputModeInit();
	//等待响应信号出现
	while(DHT11_DATA_IN == 1)
	{
		t++;
		delay_us(1);
		//如果太长时间没有出现响应信号，就返回错误
		if(t > 1000)
			return -1;
	}
	//判断响应信号是否正常
	t = 0;
	while(DHT11_DATA_IN == 0)
	{
		t++;
		delay_us(1);
		//如果响应信号持续时间太长，也返回错误
		if(t > 1000)
			return -2;
	}
	//度过响应信号结束后的高电平，准备接收数据了
	t = 0;
	while(DHT11_DATA_IN == 1)
	{
		t++;
		delay_us(1);
		//如果高电平持续时间太长也有问题
		if(t > 1000)
			return -3;
	}
	return 0;
}

int8_t DHT11_RecvByte(void)
{
	int8_t byte = 0;
	uint32_t t = 0;
	uint8_t i = 0;
	for(i = 0;i < 8;i++)
	{
		//先度过数据发送前的低电平时隙是否结束
		t = 0;
		while(DHT11_DATA_IN == 0)
		{
			t++;
			delay_us(1);
			//如果高电平持续时间太长也有问题
			if(t > 1000)
				return -4;
		}
		//判断高电平的持续时间
		delay_us(40);
		//如果40us过去了还是高电平，就只能是数据1了
		if(DHT11_DATA_IN == 1)
		{
			byte |= 0x01<<(7-i);
			//注意：如果是数据1，那么高电平还没有结束
			while(DHT11_DATA_IN == 1);
		}
	}
	return byte;
}

int DHT11_GetTempHumi(float *temp, float *humi)
{
	int8_t data[5];
	int ret = 0;
	uint8_t i;
	//启动模块
	ret = DHT11_Start();
	if(ret < 0)
		return ret;
	for(i = 0;i < 5;i++)
	{
		data[i] = DHT11_RecvByte();
		if(data[i] < 0)
			return data[i];
	}
	//校验数据是否正确
	if((data[0]+data[1]+data[2]+data[3]) != data[4])
		return -5;
	*humi   = (float)data[0] + (float)data[1] / 10.0f;
	*temp = (float)data[2] + (float)data[3] / 10.0f;
	return 0;
}

