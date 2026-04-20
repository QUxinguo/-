#ifndef __USART_H_
#define __USART_H_

#include "stm32f4xx.h"
#include "stdio.h"
#include "string.h"

void USART1_Init(uint32_t BaudRate);
void USART1_Send_String(char *str);
void USART1_Recv_String(char *str);

void USART2_Init(uint32_t baudrate);
void USART2_SendChar(uint8_t ch);
void USART2_SendString(const char *str);
void USART2_ClearRxBuffer(void);
uint16_t USART2_GetRxBuffer(char *buf, uint16_t max_len);

#endif

