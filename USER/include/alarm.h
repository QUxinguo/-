#ifndef __ALARM_H
#define __ALARM_H

#include "stm32f4xx.h"
#include "sensor_data.h"   // 包含 g_sensorData 及阈值
#include "led.h"
#include "beep.h"
#include "fan.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdbool.h>

typedef enum {
    ALARM_NONE = 0,
    ALARM_LEVEL_1,
    ALARM_LEVEL_2,
    ALARM_LEVEL_3
} AlarmLevel;

// 初始化报警模块
void Alarm_Init(void);

// 处理报警：读取传感器数据，计算等级，更新全局变量，执行动作
// 建议周期性调用（例如每 200ms 或传感器数据更新后）
void Alarm_Process(void);


#endif

