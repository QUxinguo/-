#include "usart.h"

static volatile uint8_t rx_buffer[256];
static volatile uint16_t rx_index = 0;

int fputc(int c, FILE *stream)
{
	USART_SendData(USART1,c);
	while(USART_GetFlagStatus(USART1,USART_FLAG_TXE) != SET);
	return c;
}

int fgetc(FILE *stream)
{
	while(USART_GetFlagStatus(USART1,USART_FLAG_RXNE) != SET);
	return USART_ReceiveData(USART1);
}

void USART1_Init(uint32_t BaudRate)
{
	GPIO_InitTypeDef GPIO_InitStruct;
	USART_InitTypeDef USART_InitStruct;
	//使能时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	//初始化GPIO为复用模式
	GPIO_InitStruct.GPIO_Pin	= GPIO_Pin_9 | GPIO_Pin_10;
	GPIO_InitStruct.GPIO_Mode	= GPIO_Mode_AF;
	GPIO_InitStruct.GPIO_Speed	= GPIO_Fast_Speed;
	GPIO_InitStruct.GPIO_OType	= GPIO_OType_PP;
	GPIO_InitStruct.GPIO_PuPd	= GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	//选择GPIO引脚的复用对象
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource9 ,GPIO_AF_USART1);
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource10,GPIO_AF_USART1);
	//初始化USART
	USART_InitStruct.USART_BaudRate		= BaudRate;
	USART_InitStruct.USART_WordLength	= USART_WordLength_8b;
	USART_InitStruct.USART_StopBits		= USART_StopBits_1;
	USART_InitStruct.USART_Parity		= USART_Parity_No;
	USART_InitStruct.USART_Mode			= USART_Mode_Rx | USART_Mode_Tx;
	USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_Init(USART1,&USART_InitStruct);
	//使能USART
	USART_Cmd(USART1,ENABLE);
}


void USART1_Send_String(char *str)
{
    //判断字符串内容是否到头了
    while(*str)
    {
        //发送一个字符，并让str指向下一个字符
        USART_SendData(USART1,*str++);
        //等待发送完毕的标志产生
        while(USART_GetFlagStatus(USART1,USART_FLAG_TXE) != SET);
    }
}

void USART1_Recv_String(char *str)
{
    uint8_t i = 0;
    while(1)
    {
		while(USART_GetFlagStatus(USART1,USART_FLAG_RXNE) != SET);
		str[i] = USART_ReceiveData(USART1);
		if(str[i] == '\n')
			break;
		else
			i++;
    }
	str[i+1] = '\0';
}

// 初始化 USART2 (PD5 TX, PD6 RX) 用于 ESP8266 通信
void USART2_Init(uint32_t baudrate)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;

    // 1. 使能时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);

    // 2. 配置 PD5 (TX) 为复用推挽输出
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_5;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOD, &GPIO_InitStruct);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource5, GPIO_AF_USART2);

    // 3. 配置 PD6 (RX) 为复用浮空输入（或上拉）
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;  // 也可使用上拉
    GPIO_Init(GPIOD, &GPIO_InitStruct);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource6, GPIO_AF_USART2);

    // 4. 配置 USART2 参数
    USART_InitStruct.USART_BaudRate = baudrate;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART2, &USART_InitStruct);

    // 5. 使能接收中断（非阻塞接收）
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);
    NVIC_EnableIRQ(USART2_IRQn);

    // 6. 使能 USART2
    USART_Cmd(USART2, ENABLE);
}

// 发送单个字符（阻塞）
void USART2_SendChar(uint8_t ch)
{
    while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
    USART_SendData(USART2, ch);
}

// 发送字符串（阻塞，不自动加换行）
void USART2_SendString(const char *str)
{
    while (*str) {
        USART2_SendChar((uint8_t)*str++);
    }
}

// 非阻塞获取接收到的数据（需要主循环定期调用）
// 返回值：拷贝到 buf 中的字节数，调用后清空内部缓冲区
uint16_t USART2_GetRxBuffer(char *buf, uint16_t max_len)
{
    uint16_t len = 0;
    // 关中断保护
    __disable_irq();
    if (rx_index > 0) {
        len = (rx_index < max_len) ? rx_index : max_len - 1;
        memcpy(buf, (char*)rx_buffer, len);
        buf[len] = '\0';
        rx_index = 0;
        memset((char*)rx_buffer, 0, sizeof(rx_buffer));
    }
    __enable_irq();
    return len;
}

// 中断服务函数
void USART2_IRQHandler(void)
{
    if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)
    {
        uint8_t ch = USART_ReceiveData(USART2);
        if (rx_index < sizeof(rx_buffer) - 1) {
            rx_buffer[rx_index++] = ch;
        }
        USART_ClearITPendingBit(USART2, USART_IT_RXNE);
    }
}
void USART2_ClearRxBuffer(void)
{
    __disable_irq();
    rx_index = 0;
    memset((char*)rx_buffer, 0, sizeof(rx_buffer));
    __enable_irq();
}



