#ifndef __ESP8266_H
#define __ESP8266_H

#include "stm32f4xx.h"
#include "usart.h"
#include "delay.h"
#include <string.h>
#include <stdio.h>

// ========== 华为云 IoTDA 连接参数（请替换为你的实际值）==========
#define HW_CLOUD_CLIENT_ID   "69d78bf16b6c4d5f8d59fb65_STM32MCU_0_0_2026041108"
#define HW_CLOUD_USERNAME    "69d78bf16b6c4d5f8d59fb65_STM32MCU"
#define HW_CLOUD_PASSWORD    "fbc4ebb6075ef7e14d2bf3694b60065bd30f2ae4fca7d9a92cb3d87eb69bcf2e"  // 确保完整
#define HW_CLOUD_SERVER      "520603f566.iotda-device.cn-south-4.myhuaweicloud.com"
#define HW_CLOUD_PORT        1883
#define HW_CLOUD_DEVICE_ID   "69d78bf16b6c4d5f8d59fb65_STM32MCU"   // 用于 Topic

// ========== 基础功能函数 ==========
uint8_t ESP8266_Init(void);
uint8_t ESP8266_SendCmd(const char *cmd, const char *ack, uint32_t timeout_ms);
uint8_t ESP8266_ConnectWiFi(const char *ssid, const char *pwd);
void ESP8266_DisconnectWiFi(void);
uint8_t ESP8266_GetIP(char *ip_buf, uint16_t buf_len);
void ESP8266_SendString(const char *str);

// ========== 华为云 MQTT 功能函数 ==========
uint8_t ESP8266_MQTT_Connect(void);
void ESP8266_MQTT_Publish(const char *payload);
uint8_t ESP8266_MQTT_Subscribe(void);

#endif

