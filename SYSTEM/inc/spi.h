#ifndef __SPI_H_
#define __SPI_H_

#include "stm32f4xx.h"
#include "delay.h"

void SPI2_RC522_Init(void);
uint8_t SPI2_SendByte(uint8_t data);
	
#endif
