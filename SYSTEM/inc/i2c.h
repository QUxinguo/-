#ifndef __IIC_H__
#define	__IIC_H__

#include "stm32f4xx.h"
#include "delay.h"
#include "sys.h"

#define			IIC_SCL				PBout(8)
#define			IIC_SDA_OUT			PBout(9)
#define			IIC_SDA_IN			PBin(9)

void IIC_HardInit(void);
int IIC_HardStart(void);
void IIC_HardStop(void);
int IIC_HardSendAddr(uint8_t Addr);
int IIC_HardSendByte(uint8_t byte);
uint8_t IIC_HardRecvByte(void);


void IIC_SoftInit(void);
void IIC_SDAModeChange(GPIOMode_TypeDef GPIO_Mode);
int IIC_SoftStart(void);
void IIC_SoftStop(void);
void IIC_SoftSendACK(uint8_t ack);
uint8_t IIC_SoftRecvACK(void);
int IIC_SoftSendByte(uint8_t byte);
uint8_t IIC_SoftRecvByte(void);


#endif

