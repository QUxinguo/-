#include "spi.h"

// SDA(CS):PB12   SCK:PB13   MOSI:PB15   MISO:PB14   RST:PB11
void SPI2_RC522_Init(void)
{
    // 1. 使能时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    GPIO_InitTypeDef GPIO_InitStruct;
    // 2. 配置 SPI 引脚 (SCK, MISO, MOSI) 为复用模式
    GPIO_InitStruct.GPIO_Pin   = GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_InitStruct.GPIO_Mode  = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd  = GPIO_PuPd_NOPULL;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStruct);
    // 3. 配置 CS (NSS) 为普通输出，初始高电平
    GPIO_InitStruct.GPIO_Pin   = GPIO_Pin_12;
    GPIO_InitStruct.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStruct);
    // 4. 配置 RST (PC4) 为输出，初始高电平
    GPIO_InitStruct.GPIO_Pin   = GPIO_Pin_11;
    GPIO_InitStruct.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStruct);
    GPIO_SetBits(GPIOB, GPIO_Pin_11);   // RST 默认高电平（不处于复位）
    // 5. 复用功能映射
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource13, GPIO_AF_SPI2);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource14, GPIO_AF_SPI2);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource15, GPIO_AF_SPI2);
    // 6. SPI 参数初始化
    SPI_InitTypeDef SPI_InitStruct;
    SPI_InitStruct.SPI_Mode               = SPI_Mode_Master;
    SPI_InitStruct.SPI_BaudRatePrescaler  = SPI_BaudRatePrescaler_8;  // 降低时钟，假设系统时钟 42MHz → 5.25MHz
    SPI_InitStruct.SPI_Direction          = SPI_Direction_2Lines_FullDuplex;
    SPI_InitStruct.SPI_CPOL               = SPI_CPOL_High;    // 空闲时钟高
    SPI_InitStruct.SPI_CPHA               = SPI_CPHA_2Edge;   // 第二个边沿采样 -> SPI 模式 3
    SPI_InitStruct.SPI_DataSize           = SPI_DataSize_8b;
    SPI_InitStruct.SPI_FirstBit           = SPI_FirstBit_MSB;
    SPI_InitStruct.SPI_NSS                = SPI_NSS_Soft;     // 软件 NSS
    SPI_InitStruct.SPI_CRCPolynomial      = 7;
    SPI_Init(SPI2, &SPI_InitStruct);
    // 7. 使能 SPI
    SPI_Cmd(SPI2, ENABLE);
    // 8. 可选：执行一次 RC522 硬件复位脉冲
    GPIO_ResetBits(GPIOB, GPIO_Pin_11);   // RST 拉低
    delay_ms(10);                        // 至少保持 100ns，这里延时 10ms 足够
    GPIO_SetBits(GPIOB, GPIO_Pin_11);     // RST 拉高
    delay_ms(50);                        // 等待 RC522 稳定
}

uint8_t SPI2_SendByte(uint8_t data)
{
    // 等待发送缓冲区空
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
    SPI_I2S_SendData(SPI2, data);
    // 等待接收缓冲区非空
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_RXNE) == RESET);
    return SPI_I2S_ReceiveData(SPI2);
}
