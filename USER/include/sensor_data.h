#ifndef __SENSOR_DATA_H_
#define __SENSOR_DATA_H_
 
#include "stm32f4xx.h"
#include "dht11.h"
#include "mq2.h"
#include "mq135.h"
#include "oled.h"
#include "key.h"
#include "sensor_data.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>


// 定义空气质量枚举，与平台保持一致
typedef enum {
    AIR_QUALITY_NORMAL = 0,   // 正常
    AIR_QUALITY_LIGHT = 1,    // 轻度
    AIR_QUALITY_SEVERE = 2    // 严重
}air;

typedef struct {
    float temperature;          // 温度 (℃)
    float humidity;             // 湿度 (%)
    float smoke_ppm;         	// 烟雾浓度 (ppm)
    float air_vol;          	// 有害气体电压 (V)
    air air_quality;       		// 空气质量等级 "正常"/"轻度"/"严重"
    float temp_threshold;       // 温度阈值 (℃)
    float smoke_light_threshold;   	// 一级警报烟雾浓度阈值 (ppm)
	float smoke_severe_threshold;   // 二级警报烟雾浓度阈值 (ppm)
    float air_light_threshold; // 轻度空气污染电压阈值 (V)
	float air_severe_threshold; // 重度空气污染电压阈值 (V)
    uint8_t armed_status;       // 布防状态 (1:布防, 0:撤防)
    uint8_t alarm_level;        // 报警等级 (0/1/2/3)
	bool fan_switch;			// 风扇开关（true/false）
	float temp_rise_rate;			// 升温速率
	float temp_rise_threshold;  // 升温速率阈值
} SensorData;

extern SensorData g_sensorData; // 全局数据

void Hard_Init(void);
void SensorData_Update(void);   // 统一采集所有传感器并更新结构体

#endif
 
