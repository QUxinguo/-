#include "i2c.h"

/*******************硬件IIC*******************/
void IIC_HardInit(void)
{
	I2C_InitTypeDef  I2C_InitStruct;
	GPIO_InitTypeDef GPIO_InitStruct;
	//使能时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB,ENABLE);
	//初始化GPIO为复用模式
	GPIO_InitStruct.GPIO_Pin	= GPIO_Pin_8|GPIO_Pin_9;
	GPIO_InitStruct.GPIO_Mode	= GPIO_Mode_AF;
	GPIO_InitStruct.GPIO_Speed	= GPIO_Fast_Speed;
	GPIO_InitStruct.GPIO_OType	= GPIO_OType_OD;//IIC引脚一定要为开漏输出
	GPIO_InitStruct.GPIO_PuPd	= GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOB,&GPIO_InitStruct);
	//选择GPIO复用功能
	GPIO_PinAFConfig(GPIOB,GPIO_PinSource8 ,GPIO_AF_I2C1);
	GPIO_PinAFConfig(GPIOB,GPIO_PinSource9 ,GPIO_AF_I2C1);
	//初始化IIC	
	I2C_InitStruct.I2C_ClockSpeed	= 100000;
	I2C_InitStruct.I2C_Mode			= I2C_Mode_I2C;
	I2C_InitStruct.I2C_DutyCycle	= I2C_DutyCycle_2;
	I2C_InitStruct.I2C_OwnAddress1	= 0;
	I2C_InitStruct.I2C_Ack			= I2C_Ack_Enable;
	I2C_InitStruct.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
	I2C_Init(I2C1,&I2C_InitStruct);
	//使能IIC
	I2C_Cmd(I2C1,ENABLE);
}

//开始信号
int IIC_HardStart(void)
{
	uint32_t TimeOut = 10000;
	I2C_GenerateSTART(I2C1,ENABLE);
	//等待EV5事件标志产生
	while(I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_MODE_SELECT) != SUCCESS)
	{
		delay_us(1);
		if(TimeOut-- == 0)
			return -1;
	}
	return 0;
}
//结束信号
void IIC_HardStop(void)
{
	I2C_GenerateSTOP(I2C1,ENABLE);
}
//发送地址
int IIC_HardSendAddr(uint8_t Addr)
{
	uint32_t TimeOut = 100000;
	//发送地址
	if((Addr&0x01) == 0)//如果当前操作为发送
	{
		I2C_Send7bitAddress(I2C1,Addr,I2C_Direction_Transmitter);
		//等待EV6事件标志产生
		while(I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) != SUCCESS)
		{
			delay_us(1);
			if(TimeOut-- == 0)
				return -1;
		}
		TimeOut = 10000;
		//等待EV8事件标志产生
		while(I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_BYTE_TRANSMITTING) != SUCCESS)
		{
			delay_us(1);
			if(TimeOut-- == 0)
				return -3;
		}
	}
	else//如果当前操作为接收
	{
		I2C_Send7bitAddress(I2C1,Addr,I2C_Direction_Receiver);
		//等待EV6事件标志产生
		while(I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED) != SUCCESS)
		{
			delay_us(1);
			if(TimeOut-- == 0)
				return -2;
		}
	}
	return 0;
}
//发送1字节数据
int IIC_HardSendByte(uint8_t byte)
{
	uint32_t TimeOut = 10000;
	I2C_SendData(I2C1,byte);
	//等待EV8事件标志产生
	while(I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_BYTE_TRANSMITTING) != SUCCESS)
	{
		delay_us(1);
		if(TimeOut-- == 0)
			return -1;
	}
	return 0;
}


//接收1字节数据
uint8_t IIC_HardRecvByte(void)
{
	uint32_t TimeOut = 10000;
	//先检测EV7是否产生
	while(I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_BYTE_RECEIVED) != SUCCESS)
	{
		delay_us(1);
		if(TimeOut-- == 0)
			return 0;
	}
	//再接收数据
	return I2C_ReceiveData(I2C1);
}
/*******************软件IIC*******************/
//软件IIC初始化
void IIC_SoftInit(void)
{
	GPIO_InitTypeDef GPIO_InitStruct;
	//使能时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB,ENABLE);
	//初始化GPIO为复用模式
	GPIO_InitStruct.GPIO_Pin	= GPIO_Pin_8|GPIO_Pin_9;
	GPIO_InitStruct.GPIO_Mode	= GPIO_Mode_OUT;
	GPIO_InitStruct.GPIO_Speed	= GPIO_Fast_Speed;
	GPIO_InitStruct.GPIO_OType	= GPIO_OType_OD;//IIC引脚一定要为开漏输出
	GPIO_InitStruct.GPIO_PuPd	= GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOB,&GPIO_InitStruct);
	//确保时钟线和数据线空闲状态为高电平
	IIC_SCL = 1;
	IIC_SDA_OUT = 1;
}
//数据线模式切换
void IIC_SDAModeChange(GPIOMode_TypeDef GPIO_Mode)
{
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Pin	= GPIO_Pin_9;
	GPIO_InitStruct.GPIO_Mode	= GPIO_Mode;
	GPIO_InitStruct.GPIO_Speed	= GPIO_Fast_Speed;
	GPIO_InitStruct.GPIO_OType	= GPIO_OType_OD;//IIC引脚一定要为开漏输出
	GPIO_InitStruct.GPIO_PuPd	= GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOB,&GPIO_InitStruct);
}

//发送开始信号
int IIC_SoftStart(void)
{
	//确保当前是输出模式
	IIC_SDAModeChange(GPIO_Mode_OUT);
	//确保数据线和时钟线为高电平
	IIC_SCL = 1;
	IIC_SDA_OUT = 1;
	//延时等待一会，避免上一次操作还没有结束
	delay_us(5);
	//然后趁着时钟线为高电平时，将数据线拉低，表示开始信号
	IIC_SDA_OUT = 0;
	//过一会再将时钟线也拉低，进入下一个脉冲周期
	delay_us(5);
	IIC_SCL = 0;
	//钳住时钟线
	delay_us(5);
	return 0;
}
//发送结束信号
void IIC_SoftStop(void)
{
	//确保当前为输出模式
	IIC_SDAModeChange(GPIO_Mode_OUT);
	//确保时钟线和数据线为低电平
	IIC_SCL = 0;
	IIC_SDA_OUT = 0;
	//持续一会，等待电平稳定
	delay_us(5);
	//然后先把时钟线拉高，开始准备结束信号了
	IIC_SCL = 1;
	delay_us(5);
	//然后趁着时钟线为高电平时将数据线拉高，模拟结束信号
	IIC_SDA_OUT = 1;
	//最后记得钳住时钟线
	delay_us(5);
}
//发送应答信号
void IIC_SoftSendACK(uint8_t ack)
{
	//确保当前为输出模式
	IIC_SDAModeChange(GPIO_Mode_OUT);
	//确保时钟线为低电平
	IIC_SCL = 0;
	delay_us(5);
	//根据参数决定是有应答还是无应答
	if(ack == 1)//如果为1就是无应答
		IIC_SDA_OUT = 1;
	if(ack == 0)//如果为0就是有应答
		IIC_SDA_OUT = 0;
	//延时一会等待对方接收应答信号
	delay_us(3);
	//对方要读取数据线，必须在时钟线为高电平状态下进行
	IIC_SCL = 1;
	//钳住时钟线
	delay_us(5);
}

//接收应答信号
uint8_t IIC_SoftRecvACK(void)
{
	uint8_t ack;
	//要确保当前为输入模式
	IIC_SDAModeChange(GPIO_Mode_IN);
	//由于我们只能在时钟线为高电平状态下读取数据
	IIC_SCL = 1;
	//所以先把时钟线拉高，确保数据可以读取
	delay_us(5);
	//判断数据线电平，看是否有应答
	if(IIC_SDA_IN == 0)//如果为低电平表示有应答
		ack = 0;
	else//否则就是无应答
		ack = 1;
	//做完后把时钟线拉低，钳住时钟线
	IIC_SCL = 0;
	delay_us(5);
	//结束时记得将应答信号返回
	return ack;
}

//发送数据
int IIC_SoftSendByte(uint8_t byte)
{
	uint8_t i;
	//确保当前为输出模式
	IIC_SDAModeChange(GPIO_Mode_OUT);
	//循环发送每一位数据，高位先出
	for(i = 0;i < 8;i++)
	{
		//把时钟线拉低，因为要在时钟线为低电平时修改数据
		IIC_SCL = 0;
		delay_us(5);
		//判断当前位是1还是0
		if((byte & 0x80>>i) != 0)
			IIC_SDA_OUT = 1;
		else
			IIC_SDA_OUT = 0;
		//把时钟线拉高，让对方可以读取数据
		IIC_SCL = 1;
		//延时一会，确保对方读取完毕
		delay_us(5);
	}
	//钳住时钟线
	IIC_SCL = 0;
	delay_us(5);
	//每发送8位数据，就要判断是否有应答信号
	if(IIC_SoftRecvACK() == 0)
		return 0;
	else
		return -1;
}

//接收数据
uint8_t IIC_SoftRecvByte(void)
{
	uint8_t i;
	uint8_t byte = 0x00;
	//要确保当前为输入模式
	IIC_SDAModeChange(GPIO_Mode_IN);
	//循环接收8位数据,高位先收
	for(i = 0;i < 8;i++)
	{
		//先把时钟线拉低，让对方可以发送数据
		IIC_SCL = 0;
		//延时一下让对方发送完毕
		delay_us(5);
		//接着把时钟线拉高来读取数据了
		IIC_SCL = 1;
		//等待电平稳定下来
		delay_us(2);
		//判断当前数据线的电平状态
		if(IIC_SDA_IN != 0)//如果是高电平
			byte |= 0x80>>i;//就被当前位置1
		//延时一会等待下一次发送
		delay_us(3);
	}
	//钳住时钟线
	IIC_SCL = 0;
	delay_us(5);
	return byte;
}

