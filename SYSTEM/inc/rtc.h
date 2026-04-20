#ifndef __RTC_H
#define __RTC_H

#include <stdint.h>

// 定义时间结构体（全局类型）
typedef struct
{
    uint8_t year;   // 年（后两位）
    uint8_t month;  // 月
    uint8_t day;    // 日
    uint8_t hour;   // 时
    uint8_t min;    // 分
    uint8_t sec;    // 秒
    uint8_t week;   // 周
} RTC_Time_Def;

// 初始化 RTC（首次配置时间，之后自动保持）
void RTC_Time_Init(void);

// 获取当前时间（返回结构体）
RTC_Time_Def RTC_Time_GetTime(void);

// 打印当前时间到串口（需要 printf 支持）
void RTC_PrintTime(void);
void ProcessSerialCommand(char *cmd);
void RTC_Set_DateTime(uint8_t year, uint8_t month, uint8_t day,
                      uint8_t hour, uint8_t min, uint8_t sec, uint8_t week);

#endif
