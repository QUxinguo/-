#ifndef __DISPLAY_H
#define __DISPLAY_H

#include "oled.h"
#include "key.h"
#include "dht11.h"
#include "mq2.h"
#include "mq135.h"
#include "rtc.h"
#include "sensor_data.h"
#include <stdio.h>
#include <string.h>

// 按键定义（A=12, B=13）
#define KEY_A   12
#define KEY_B   13
#define PAGE_COUNT 3

void Display_Init(void);
void Display_Update(void);   // 主循环中周期性调用，处理按键和页面刷新

#endif

