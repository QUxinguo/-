#include "task_user.h"

// 声明全局 WiFi 凭证（在 main.c 中定义）
extern const char *WIFI_SSID;
extern const char *WIFI_PASSWORD;

// 传感器采集任务
void vSensorTask(void *pvParameters)
{

    for (;;)
    {
		//printf("Sensor task  running\r\n");
        SensorData_Update();   // 调用原有的传感器数据采集函数
		vTaskDelay(2000);
    }
}

// 显示刷新任务：每 50*20ms 更新一次显示（含按键翻页）
void vDisplayTask(void *pvParameters)
{
	Display_Init();
	RTC_Time_Init();
	//RTC_Set_DateTime(26,4,13,15,54,0,1); // 修改时间
    for (;;)
    {	
		//printf("Display task  running\r\n");
        Display_Update();      // 调用原有的显示更新函数（内部处理按键和数值刷新）
        vTaskDelay(50);

    }
}

// 报警任务：每 1000ms 检查一次报警状态并控制执行器
void vAlarmTask(void *pvParameters)
{
	Alarm_Init(); 
    for (;;)
    {
		//printf("Alarm task  running\r\n");
        Alarm_Process();
        vTaskDelay(1000);
    }
}

void vCloudTask(void *pvParameters)
{
    if (Cloud_Init(WIFI_SSID, WIFI_PASSWORD) != 0) {
        printf("Cloud init failed, task deleted.\r\n");
        vTaskDelete(NULL);
        return;
    }

    for (;;) 
	{	
        Cloud_Process();
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

// 门锁任务：系统启动时一次性运行，验证通过后删除自身
void vLockTask(void *pvParameters)
{
    // 阻塞等待开锁成功（内部使用了 delay_ms，但不会影响其他任务）
    Lock_CheckAndOpen();
	
	// 创建其他任务
    xTaskCreate(vSensorTask,   "Sensor", 512, NULL, 3, NULL);
    xTaskCreate(vAlarmTask,    "Alarm",  256, NULL, 3, NULL);
    xTaskCreate(vDisplayTask, "Display", 512, NULL, 1, NULL);
    xTaskCreate(vCloudTask,    "Cloud",  1024, NULL, 1, NULL);
	
    // 开锁成功后删除本任务
    vTaskDelete(NULL);
}
