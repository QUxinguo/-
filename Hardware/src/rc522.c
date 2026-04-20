/**
  ******************************************************************************
  * @file    rc522.h
  * @brief   RC522 driver for STM32F407 (Standard Peripheral Library)
  *          SPI2: PB13(SCK), PB14(MISO), PB15(MOSI), PB12(CS)
  *          RST: directly tied to 3.3V (PB11)
  ******************************************************************************
  */

#include "stm32f4xx.h"
#include "rc522.h"

// ==================== RC522 底层寄存器操作 ====================

/**
  * @brief  向 RC522 写入寄存器
  * @param  addr: 寄存器地址 (原始地址, 函数内会转换格式)
  * @param  val:  写入值
  */
void MFRC522_WriteRegister(uint8_t addr, uint8_t val)
{
    addr = (addr << 1) & 0x7E;   // 写模式地址格式
    cs_reset();
    SPI2_SendByte(addr);
    SPI2_SendByte(val);
    cs_set();
}

/**
  * @brief  读取 RC522 寄存器
  * @param  addr: 寄存器地址 (原始地址)
  * @retval 寄存器值
  */
uint8_t MFRC522_ReadRegister(uint8_t addr)
{
    uint8_t val;
    addr = ((addr << 1) & 0x7E) | 0x80;   // 读模式地址格式
    cs_reset();
    SPI2_SendByte(addr);
    val = SPI2_SendByte(0x00);
    cs_set();
    return val;
}

/**
  * @brief  设置寄存器位掩码 (OR)
  */
void MFRC522_SetBitMask(uint8_t reg, uint8_t mask)
{
    MFRC522_WriteRegister(reg, MFRC522_ReadRegister(reg) | mask);
}

/**
  * @brief  清除寄存器位掩码 (AND NOT)
  */
void MFRC522_ClearBitMask(uint8_t reg, uint8_t mask)
{
    MFRC522_WriteRegister(reg, MFRC522_ReadRegister(reg) & (~mask));
}

// ==================== RC522 核心功能函数 ====================

/**
  * @brief  RC522 复位
  */
void MFRC522_Reset(void)
{
    MFRC522_WriteRegister(MFRC522_REG_COMMAND, PCD_RESETPHASE);
}

/**
  * @brief  开启天线
  */
void MFRC522_AntennaOn(void)
{
    uint8_t temp = MFRC522_ReadRegister(MFRC522_REG_TX_CONTROL);
    if (!(temp & 0x03))
        MFRC522_SetBitMask(MFRC522_REG_TX_CONTROL, 0x03);
}

/**
  * @brief  关闭天线
  */
void MFRC522_AntennaOff(void)
{
    MFRC522_ClearBitMask(MFRC522_REG_TX_CONTROL, 0x03);
}

/**
  * @brief  RC522 初始化
  */
void MFRC522_Init(void)
{
	SPI2_RC522_Init();
    MFRC522_Reset();
    MFRC522_WriteRegister(MFRC522_REG_T_MODE, 0x8D);
    MFRC522_WriteRegister(MFRC522_REG_T_PRESCALER, 0x3E);
    MFRC522_WriteRegister(MFRC522_REG_T_RELOAD_L, 30);
    MFRC522_WriteRegister(MFRC522_REG_T_RELOAD_H, 0);
    MFRC522_WriteRegister(MFRC522_REG_RF_CFG, 0x7F);     // 48dB gain
    MFRC522_WriteRegister(MFRC522_REG_RX_THRESHOLD, 0x84);
    MFRC522_WriteRegister(MFRC522_REG_TX_AUTO, 0x40);
    MFRC522_WriteRegister(MFRC522_REG_MODE, 0x3D);
    MFRC522_AntennaOn();
}

/**
  * @brief  发送命令并接收数据 (核心)
  * @param  command: PCD_* 命令
  * @param  sendData: 发送数据指针
  * @param  sendLen:  发送长度
  * @param  backData: 接收数据缓冲区
  * @param  backLen:  接收数据长度(位)指针
  * @retval MI_OK / MI_NOTAGERR / MI_ERR
  */
uint8_t MFRC522_ToCard(uint8_t command, uint8_t *sendData, uint8_t sendLen,
                       uint8_t *backData, uint16_t *backLen)
{
    uint8_t status = MI_ERR;
    uint8_t irqEn = 0x00;
    uint8_t waitIRq = 0x00;
    uint8_t n, lastBits;
    uint16_t i;

    switch (command)
    {
        case PCD_AUTHENT:
            irqEn = 0x12;
            waitIRq = 0x10;
            break;
        case PCD_TRANSCEIVE:
            irqEn = 0x77;
            waitIRq = 0x30;
            break;
        default:
            break;
    }

    MFRC522_WriteRegister(MFRC522_REG_COMM_IE_N, irqEn | 0x80);
    MFRC522_ClearBitMask(MFRC522_REG_COMM_IRQ, 0x80);
    MFRC522_SetBitMask(MFRC522_REG_FIFO_LEVEL, 0x80);
    MFRC522_WriteRegister(MFRC522_REG_COMMAND, PCD_IDLE);

    // 写数据到 FIFO
    for (i = 0; i < sendLen; i++)
        MFRC522_WriteRegister(MFRC522_REG_FIFO_DATA, sendData[i]);

    // 执行命令
    MFRC522_WriteRegister(MFRC522_REG_COMMAND, command);
    if (command == PCD_TRANSCEIVE)
        MFRC522_SetBitMask(MFRC522_REG_BIT_FRAMING, 0x80);

    // 等待完成
    i = 2000;
    do {
        n = MFRC522_ReadRegister(MFRC522_REG_COMM_IRQ);
        i--;
    } while ((i != 0) && !(n & 0x01) && !(n & waitIRq));

    MFRC522_ClearBitMask(MFRC522_REG_BIT_FRAMING, 0x80);

    if (i != 0)
    {
        if (!(MFRC522_ReadRegister(MFRC522_REG_ERROR) & 0x1B))
        {
            status = MI_OK;
            if (n & irqEn & 0x01)
                status = MI_NOTAGERR;
            if (command == PCD_TRANSCEIVE)
            {
                n = MFRC522_ReadRegister(MFRC522_REG_FIFO_LEVEL);
                lastBits = MFRC522_ReadRegister(MFRC522_REG_CONTROL) & 0x07;
                if (lastBits)
                    *backLen = (n - 1) * 8 + lastBits;
                else
                    *backLen = n * 8;
                if (n == 0) n = 1;
                if (n > MFRC522_MAX_LEN) n = MFRC522_MAX_LEN;
                for (i = 0; i < n; i++)
                    backData[i] = MFRC522_ReadRegister(MFRC522_REG_FIFO_DATA);
            }
        }
        else status = MI_ERR;
    }
    return status;
}

/**
  * @brief  寻卡
  * @param  reqMode: 0x26 (未休眠) 或 0x52 (所有)
  * @param  TagType: 返回卡类型 (2字节)
  * @retval MI_OK / MI_ERR
  */
uint8_t MFRC522_Request(uint8_t reqMode, uint8_t *TagType)
{
    uint8_t status;
    uint16_t backBits;

    MFRC522_WriteRegister(MFRC522_REG_BIT_FRAMING, 0x07);
    TagType[0] = reqMode;
    status = MFRC522_ToCard(PCD_TRANSCEIVE, TagType, 1, TagType, &backBits);
    if ((status != MI_OK) || (backBits != 0x10))
        status = MI_ERR;
    return status;
}

/**
  * @brief  防冲撞，获取卡片序列号
  * @param  serNum: 返回4字节UID (需保证至少5字节空间)
  * @retval MI_OK / MI_ERR
  */
uint8_t MFRC522_Anticoll(uint8_t *serNum)
{
    uint8_t status;
    uint8_t i, serNumCheck = 0;
    uint16_t unLen;

    MFRC522_WriteRegister(MFRC522_REG_BIT_FRAMING, 0x00);
    serNum[0] = PICC_ANTICOLL;
    serNum[1] = 0x20;
    status = MFRC522_ToCard(PCD_TRANSCEIVE, serNum, 2, serNum, &unLen);
    if (status == MI_OK)
    {
        for (i = 0; i < 4; i++)
            serNumCheck ^= serNum[i];
        if (serNumCheck != serNum[i])
            status = MI_ERR;
    }
    return status;
}

/**
  * @brief  计算 CRC
  */
void MFRC522_CalculateCRC(uint8_t *pIndata, uint8_t len, uint8_t *pOutData)
{
    uint8_t i, n;
    MFRC522_ClearBitMask(MFRC522_REG_DIV_IRQ, 0x04);
    MFRC522_SetBitMask(MFRC522_REG_FIFO_LEVEL, 0x80);
    for (i = 0; i < len; i++)
        MFRC522_WriteRegister(MFRC522_REG_FIFO_DATA, pIndata[i]);
    MFRC522_WriteRegister(MFRC522_REG_COMMAND, PCD_CALCCRC);
    i = 0xFF;
    do {
        n = MFRC522_ReadRegister(MFRC522_REG_DIV_IRQ);
        i--;
    } while ((i != 0) && !(n & 0x04));
    pOutData[0] = MFRC522_ReadRegister(MFRC522_REG_CRC_RESULT_L);
    pOutData[1] = MFRC522_ReadRegister(MFRC522_REG_CRC_RESULT_M);
}

/**
  * @brief  选卡
  * @param  serNum: 卡片UID (4字节)
  * @retval 卡片容量字节 (通常为 0x08 或 0x18) 或 0 表示失败
  */
uint8_t MFRC522_SelectTag(uint8_t *serNum)
{
    uint8_t i, status, size;
    uint16_t recvBits;
    uint8_t buffer[9];

    buffer[0] = PICC_SElECTTAG;
    buffer[1] = 0x70;
    for (i = 0; i < 5; i++)
        buffer[i + 2] = serNum[i];
    MFRC522_CalculateCRC(buffer, 7, &buffer[7]);
    status = MFRC522_ToCard(PCD_TRANSCEIVE, buffer, 9, buffer, &recvBits);
    if ((status == MI_OK) && (recvBits == 0x18))
        size = buffer[0];
    else
        size = 0;
    return size;
}

/**
  * @brief  验证密钥
  * @param  authMode: 0x60 (A) 或 0x61 (B)
  * @param  BlockAddr: 块地址
  * @param  Sectorkey: 6字节密钥
  * @param  serNum:    4字节UID
  * @retval MI_OK / MI_ERR
  */
uint8_t MFRC522_Auth(uint8_t authMode, uint8_t BlockAddr, uint8_t *Sectorkey, uint8_t *serNum)
{
    uint8_t status;
    uint16_t recvBits;
    uint8_t i, buff[12];

    buff[0] = authMode;
    buff[1] = BlockAddr;
    for (i = 0; i < 6; i++)
        buff[i + 2] = Sectorkey[i];
    for (i = 0; i < 4; i++)
        buff[i + 8] = serNum[i];
    status = MFRC522_ToCard(PCD_AUTHENT, buff, 12, buff, &recvBits);
    if ((status != MI_OK) || (!(MFRC522_ReadRegister(MFRC522_REG_STATUS2) & 0x08)))
        status = MI_ERR;
    return status;
}

/**
  * @brief  读块 (16字节)
  * @param  blockAddr: 块地址
  * @param  recvData:  接收数据缓冲区 (至少16字节)
  * @retval MI_OK / MI_ERR
  */
uint8_t MFRC522_Read(uint8_t blockAddr, uint8_t *recvData)
{
    uint8_t status;
    uint16_t unLen;

    recvData[0] = PICC_READ;
    recvData[1] = blockAddr;
    MFRC522_CalculateCRC(recvData, 2, &recvData[2]);
    status = MFRC522_ToCard(PCD_TRANSCEIVE, recvData, 4, recvData, &unLen);
    if ((status != MI_OK) || (unLen != 0x90))
        status = MI_ERR;
    return status;
}

/**
  * @brief  写块 (16字节)
  * @param  blockAddr: 块地址
  * @param  writeData: 要写入的16字节数据
  * @retval MI_OK / MI_ERR
  */
uint8_t MFRC522_Write(uint8_t blockAddr, uint8_t *writeData)
{
    uint8_t status;
    uint16_t recvBits;
    uint8_t i, buff[18];

    buff[0] = PICC_WRITE;
    buff[1] = blockAddr;
    MFRC522_CalculateCRC(buff, 2, &buff[2]);
    status = MFRC522_ToCard(PCD_TRANSCEIVE, buff, 4, buff, &recvBits);
    if ((status != MI_OK) || (recvBits != 4) || ((buff[0] & 0x0F) != 0x0A))
        status = MI_ERR;

    if (status == MI_OK)
    {
        for (i = 0; i < 16; i++)
            buff[i] = writeData[i];
        MFRC522_CalculateCRC(buff, 16, &buff[16]);
        status = MFRC522_ToCard(PCD_TRANSCEIVE, buff, 18, buff, &recvBits);
        if ((status != MI_OK) || (recvBits != 4) || ((buff[0] & 0x0F) != 0x0A))
            status = MI_ERR;
    }
    return status;
}

/**
  * @brief  让卡片进入休眠
  */
void MFRC522_Halt(void)
{
    uint16_t unLen;
    uint8_t buff[4];
    buff[0] = PICC_HALT;
    buff[1] = 0;
    MFRC522_CalculateCRC(buff, 2, &buff[2]);
    MFRC522_ToCard(PCD_TRANSCEIVE, buff, 4, buff, &unLen);
}

/**
  * @brief  检查卡片并获取UID (简化函数)
  * @param  id: 返回5字节 (4字节UID + 1字节校验)
  * @retval MI_OK / MI_ERR
  */
uint8_t MFRC522_Check(uint8_t *id)
{
    uint8_t status;
    status = MFRC522_Request(PICC_REQIDL, id);
    if (status == MI_OK)
        status = MFRC522_Anticoll(id);
    MFRC522_Halt();
    return status;
}

/**
  * @brief  比较两个UID是否相同 (5字节)
  */
uint8_t MFRC522_Compare(uint8_t *CardID, uint8_t *CompareID)
{
    uint8_t i;
    for (i = 0; i < 5; i++)
        if (CardID[i] != CompareID[i])
            return MI_ERR;
    return MI_OK;
}




