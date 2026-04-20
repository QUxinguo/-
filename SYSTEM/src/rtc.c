#include "rtc.h"
#include "stm32f4xx.h"
#include <stdio.h>

// 备份寄存器标志（用于判断是否首次配置）
#define RTC_BKP_REGISTER   RTC_BKP_DR0
#define RTC_BKP_FLAG       0xA5A5

// 初始时间设定（可修改为你需要的值）
#define YEAR_INIT   26
#define MONTH_INIT   4
#define DAY_INIT    13
#define WEEK_INIT    0   // 0=星期一 需根据实际定义
#define HOUR_INIT   13
#define MIN_INIT    22
#define SEC_INIT     0

// BCD 转十进制
static uint8_t RTC_BCDToDec(uint8_t bcd)
{
    return ((bcd / 16) * 10 + (bcd % 16));
}

// 十进制转 BCD
static uint8_t RTC_DecToBCD(uint8_t dec)
{
    return (((dec / 10) << 4) | (dec % 10));
}

// 初始化 RTC（使用 LSE 外部晶振，掉电保持）
void RTC_Time_Init(void)
{
    RTC_InitTypeDef RTC_InitStruct;
    RTC_TimeTypeDef RTC_TimeStruct;
    RTC_DateTypeDef RTC_DateStruct;

    // 1. 使能电源时钟（RTC 属于后备域，必须开启 PWR 时钟）
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
    // 2. 解锁后备域访问（必须！否则无法配置 RTC/后备寄存器）
    PWR_BackupAccessCmd(ENABLE);

    // 3. 配置 LSE 时钟（32.768kHz 外部晶振，RTC 唯一高精度时钟源）
    if (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET)
    {
        RCC_LSEConfig(RCC_LSE_ON);          // 开启 LSE 晶振
        while (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET); // 等待晶振稳定
    }

    // 4. 选择 RTC 时钟源为 LSE，并使能 RTC 时钟
    RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
    RCC_RTCCLKCmd(ENABLE);

    // 5. 等待 RTC 同步（配置前必须同步）
    RTC_WaitForSynchro();

    // 6. RTC 基础配置：1Hz 秒计数（32768/(128*256)=1Hz）
    RTC_InitStruct.RTC_HourFormat = RTC_HourFormat_24;  // 24小时制
    RTC_InitStruct.RTC_AsynchPrediv = 0x7F;             // 异步预分频：128
    RTC_InitStruct.RTC_SynchPrediv = 0xFF;              // 同步预分频：256
    RTC_Init(&RTC_InitStruct);

    // 7. 关键：判断是否首次上电（后备寄存器无标记 → 首次上电，设置初始时间）
    if (RTC_ReadBackupRegister(RTC_BKP_REGISTER) != RTC_BKP_FLAG)
    {
        // 配置初始时间
        RTC_TimeStruct.RTC_Hours   = RTC_DecToBCD(HOUR_INIT);
        RTC_TimeStruct.RTC_Minutes = RTC_DecToBCD(MIN_INIT);
        RTC_TimeStruct.RTC_Seconds = RTC_DecToBCD(SEC_INIT);
        RTC_SetTime(RTC_Format_BCD, &RTC_TimeStruct);

        // 配置初始日期
        RTC_DateStruct.RTC_Year   = RTC_DecToBCD(YEAR_INIT);
        RTC_DateStruct.RTC_Month  = RTC_DecToBCD(MONTH_INIT);
        RTC_DateStruct.RTC_Date   = RTC_DecToBCD(DAY_INIT);
        RTC_DateStruct.RTC_WeekDay = WEEK_INIT;
        RTC_SetDate(RTC_Format_BCD, &RTC_DateStruct);

        // 写入标记到后备寄存器（掉电不丢失，后续上电不再重置时间）
        RTC_WriteBackupRegister(RTC_BKP_REGISTER, RTC_BKP_FLAG);
    }

    // 锁定后备域（可选，增强稳定性）
    PWR_BackupAccessCmd(DISABLE);
}

// 获取当前时间（返回结构体）
RTC_Time_Def RTC_Time_GetTime(void)
{
    RTC_TimeTypeDef RTC_TimeStruct;
    RTC_DateTypeDef RTC_DateStruct;
    RTC_Time_Def time;

    // 开启后备域访问
    PWR_BackupAccessCmd(ENABLE);
    // 读取时间和日期（BCD 格式）
    RTC_GetTime(RTC_Format_BCD, &RTC_TimeStruct);
    RTC_GetDate(RTC_Format_BCD, &RTC_DateStruct);
    PWR_BackupAccessCmd(DISABLE);

    // BCD 转十进制，存入结构体
    time.year  = RTC_BCDToDec(RTC_DateStruct.RTC_Year);
    time.month = RTC_BCDToDec(RTC_DateStruct.RTC_Month);
    time.day   = RTC_BCDToDec(RTC_DateStruct.RTC_Date);
    time.hour  = RTC_BCDToDec(RTC_TimeStruct.RTC_Hours);
    time.min   = RTC_BCDToDec(RTC_TimeStruct.RTC_Minutes);
    time.sec   = RTC_BCDToDec(RTC_TimeStruct.RTC_Seconds);
    time.week  = RTC_DateStruct.RTC_WeekDay;

    return time;
}

// 打印当前时间到串口（需要 printf 已重定向）
void RTC_PrintTime(void)
{
    RTC_Time_Def t = RTC_Time_GetTime();
    printf("Time: %02d:%02d:%02d  Date: 20%02d-%02d-%02d Week:%d\r\n",
           t.hour, t.min, t.sec,
           t.year, t.month, t.day,
           t.week);
}

void RTC_Set_DateTime(uint8_t year, uint8_t month, uint8_t day,
                      uint8_t hour, uint8_t min, uint8_t sec, uint8_t week)
{
    RTC_TimeTypeDef RTC_TimeStruct;
    RTC_DateTypeDef RTC_DateStruct;

    PWR_BackupAccessCmd(ENABLE);
    RTC_WaitForSynchro();

    // 设置时间
    RTC_TimeStruct.RTC_Hours   = RTC_DecToBCD(hour);
    RTC_TimeStruct.RTC_Minutes = RTC_DecToBCD(min);
    RTC_TimeStruct.RTC_Seconds = RTC_DecToBCD(sec);
    RTC_SetTime(RTC_Format_BCD, &RTC_TimeStruct);

    // 设置日期
    RTC_DateStruct.RTC_Year   = RTC_DecToBCD(year);
    RTC_DateStruct.RTC_Month  = RTC_DecToBCD(month);
    RTC_DateStruct.RTC_Date   = RTC_DecToBCD(day);
    RTC_DateStruct.RTC_WeekDay = week;
    RTC_SetDate(RTC_Format_BCD, &RTC_DateStruct);

    PWR_BackupAccessCmd(DISABLE);
}

void ProcessSerialCommand(char *cmd)
{
    int y,m,d,h,min,s,w;
    if (sscanf(cmd, "SETTIME %d,%d,%d,%d,%d,%d,%d", &y,&m,&d,&h,&min,&s,&w) == 7) {
        RTC_Set_DateTime(y, m, d, h, min, s, w);
        printf("Time set to %02d-%02d-%02d %02d:%02d:%02d\n", y,m,d,h,min,s);
    }
}
