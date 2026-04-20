#ifndef __CLOUD_H
#define __CLOUD_H

#include "stm32f4xx.h"

// 初始化云连接（WiFi + MQTT + 订阅）
int Cloud_Init(const char *ssid, const char *pwd);

// 云处理函数（需在任务循环中周期性调用，例如每 100ms）
void Cloud_Process(void);

// 获取当前 MQTT 连接状态
uint8_t Cloud_IsConnected(void);

#endif

