#include "main.h"

// 全局 WiFi 凭证
const char *WIFI_SSID = "Xiaomi_5451";
const char *WIFI_PASSWORD = "123456789";

// 队列和信号量句柄（全局，供其他模块使用）
QueueHandle_t xSensorDataQueue;
QueueHandle_t xCloudCmdQueue;
SemaphoreHandle_t xSerialSemaphore;

TaskHandle_t xDisplayTaskHandle = NULL;

int main(void)
{
    Hard_Init();   // 硬件初始化

    // 创建队列
    xSensorDataQueue = xQueueCreate(5, sizeof(SensorData));
    xCloudCmdQueue = xQueueCreate(5, 128);  // 假设指令字符串长度最多128
    xSerialSemaphore = xSemaphoreCreateBinary();

    xTaskCreate(vLockTask,     "Lock",   512, NULL, 1, NULL);
    vTaskStartScheduler();

    while(1);
}




