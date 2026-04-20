#ifndef __TASK_USER_H
#define __TASK_USER_H

#include "main.h"

// 声明所有任务函数
void vSensorTask(void *pvParameters);
void vDisplayTask(void *pvParameters);
void vAlarmTask(void *pvParameters);
void vCloudTask(void *pvParameters);
void vLockTask(void *pvParameters);

#endif

