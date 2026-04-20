#include "sensor_data.h"

#define TEMP_BUFFER_SIZE 15   // 30秒 / 2秒 = 15个点
static float temp_buffer[TEMP_BUFFER_SIZE];
static uint32_t time_buffer[TEMP_BUFFER_SIZE];   // 存储每次采样的时间戳
static uint8_t temp_index = 0;
static uint8_t temp_buffer_filled = 0;

SensorData g_sensorData = {
    .temperature = 0.0f,
    .humidity = 0.0f,
    .smoke_ppm = 0.0f,
    .air_vol = 0.0f,
    .air_quality = AIR_QUALITY_NORMAL,
    .temp_threshold = 60.0f,
    .smoke_light_threshold = 500.0f,
	.smoke_severe_threshold = 1000.0f,   // 二级警报烟雾浓度阈值 (ppm)
    .air_light_threshold = 1.2f, // 轻度空气污染电压阈值 (V)
	.air_severe_threshold = 3.6f, // 重度空气污染电压阈值 (V)
    .armed_status = 1,    //布防
    .alarm_level = 0,	  //警报等级：0
    .fan_switch = false,
	.temp_rise_rate = 0.0f,
	.temp_rise_threshold = 5.0f  // 升温速率阈值
};

void Hard_Init(void)
{
	USART1_Init(115200);    // 调试串口    
	USART2_Init(115200);    // ESP8266 通信串口	
	delay_init();
	DHT11_Start();
	MQ135_Init();
	MQ2_Init();
	Fan_Init();
	Beep_Init();
	Led_Init();
	Keypad_Init();
	Lock_Init();
	OLED_Init();
}

void SensorData_Update(void)
{

    float temp = 0, humi = 0;
    uint32_t now = xTaskGetTickCount();
	
    // 1. 读取DHT11温湿度
    if (DHT11_GetTempHumi(&temp, &humi) == 0) 
	{
        g_sensorData.temperature = temp;
        g_sensorData.humidity = humi;
    } 
	else 
	{
        g_sensorData.temperature = g_sensorData.temperature;
		g_sensorData.humidity = g_sensorData.humidity;
	}
    
	// 2.计算升温速率
        // 存储温度和时间戳到环形缓冲区
    temp_buffer[temp_index] = temp;
    time_buffer[temp_index] = now;
    temp_index = (temp_index + 1) % TEMP_BUFFER_SIZE;
    if (temp_index == 0) temp_buffer_filled = 1;
    
    // 计算平均升温速率（仅当缓冲区填满后）
    if (temp_buffer_filled) 
	{
        uint8_t oldest_index = temp_index;  // 最旧元素的位置
        float temp_oldest = temp_buffer[oldest_index];
        uint32_t time_oldest = time_buffer[oldest_index];
        float temp_newest = temp;
        uint32_t time_newest = now;
        
        float dt_sec = (time_newest - time_oldest) / 1000.0f;   // 时间差（秒）
        if (dt_sec > 0) 
		{
            float rate = (temp_newest - temp_oldest) / dt_sec * 60.0f;   // ℃/min
            if (rate < 0) rate = 0;
            g_sensorData.temp_rise_rate = rate;
        } else {
            g_sensorData.temp_rise_rate = 0;
        }
    } else {
        g_sensorData.temp_rise_rate = 0;
    }
	
    // 3. 读取 MQ-2 烟雾浓度
    g_sensorData.smoke_ppm = MQ2_GetData_PPM(); 
 
    // 4. 读取 MQ-135 电压
    g_sensorData.air_vol = MQ135_GetVoltage();
    
    // 5. 根据电压更新空气质量等级
    if (g_sensorData.air_vol <= g_sensorData.air_light_threshold)
        g_sensorData.air_quality = AIR_QUALITY_NORMAL;
    else if (g_sensorData.air_vol > g_sensorData.air_light_threshold && g_sensorData.air_vol < g_sensorData.air_severe_threshold)
        g_sensorData.air_quality = AIR_QUALITY_LIGHT;
    else
        g_sensorData.air_quality = AIR_QUALITY_SEVERE;
    

    // 6. 阈值可以从 EEPROM 或全局变量读取（由云端下发后更新）
    // g_sensorData.temp_threshold = ...
    // g_sensorData.smoke_threshold = ...
    // g_sensorData.air_threshold = ...
}

