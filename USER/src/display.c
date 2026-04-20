#include "display.h"

static uint8_t current_page = 0;   // 0:时间, 1:温湿度, 2:气体信息, 3:阈值与布防

// 获取按键（矩阵键盘已有消抖，直接获取即可）
static uint8_t GetKey(void)
{
    return Keypad_Scanf();
}

// ========== 页面0：温湿度 ==========
static void Page0_InitStatic(void)
{
    OLED_Clear();
    // 温度
    OLED_ShowCHinese(0, 2, 1);   // 温
    OLED_ShowCHinese(16, 2, 2);  // 度
    OLED_ShowString(32, 2, ":", 16);
    OLED_ShowCHinese(106, 2, 0);  // ℃
    // 湿度
    OLED_ShowCHinese(0, 4, 3);   // 湿
    OLED_ShowCHinese(16, 4, 4);  // 度
    OLED_ShowString(32, 4, ":", 16);
    OLED_ShowString(98, 4, "%RH", 16);
    // 布防状态标签
    OLED_ShowCHinese(0, 6, 25);  // 状
    OLED_ShowCHinese(16, 6, 26); // 态
    OLED_ShowString(32, 6, ":", 16);
}

static void Page0_UpdateValues(void)
{
    u8 buf[20];
    // 温度数值
    OLED_ShowString(48, 2, "      ", 16);
    sprintf((char *)buf, "%.1f", g_sensorData.temperature);
    OLED_ShowString(48, 2, buf, 16);
    // 湿度数值
    OLED_ShowString(48, 4, "      ", 16);
    sprintf((char *)buf, "%.1f", g_sensorData.humidity);
    OLED_ShowString(48, 4, buf, 16);
    // 布防状态数值
    OLED_ShowString(48, 6, "      ", 16);
    if (g_sensorData.armed_status) {
        OLED_ShowCHinese(48, 6, 23); // 布
        OLED_ShowCHinese(64, 6, 24); // 防
    } else {
        OLED_ShowCHinese(48, 6, 27); // 撤
        OLED_ShowCHinese(64, 6, 24); // 防
    }
	
	// 在右上角显示时间（使用6x8字体）
    RTC_Time_Def now = RTC_Time_GetTime();
	sprintf((char *)buf, "%02d:%02d:%02d",now.hour, now.min, now.sec);
    // 清除原来的时间区域（假设宽度约8个字符）
    OLED_ShowString(0, 0, "        ", 8);
    OLED_ShowString(0, 0, buf, 8);
	sprintf((char *)buf, "20%02d-%02d-%02d-week%d", now.year, now.month, now.day, now.week);
    // 清除原来的时间区域（假设宽度约8个字符）
    OLED_ShowString(0, 1, "        ", 8);
    OLED_ShowString(0, 1, buf, 8);
}

// ========== 页面1：气体信息 ==========
static void Page1_InitStatic(void)
{
    OLED_Clear();
    // 烟雾浓度
    OLED_ShowCHinese(0, 0, 5);   // 烟
    OLED_ShowCHinese(16, 0, 6);  // 雾
    OLED_ShowString(32, 0, ":", 16);
    OLED_ShowString(102, 0, "ppm", 16);
    // 有害气体电压
    OLED_ShowCHinese(0, 2, 9);   // 有
    OLED_ShowCHinese(16, 2, 10); // 害
    OLED_ShowCHinese(32, 2, 11); // 气
    OLED_ShowCHinese(48, 2, 12); // 体
    OLED_ShowString(64, 2, ":", 16);
    OLED_ShowString(120, 2, "V", 16);
    // 空气质量等级
    OLED_ShowCHinese(0, 4, 13);  // 空
    OLED_ShowCHinese(16, 4, 14); // 气
    OLED_ShowCHinese(32, 4, 15); // 质
    OLED_ShowCHinese(48, 4, 16); // 量
    OLED_ShowString(64, 4, ":", 16);
}

static void Page1_UpdateValues(void)
{
    u8 buf[20];
    // 烟雾浓度
    OLED_ShowString(48, 0, "     ", 16);
    sprintf((char *)buf, "%.1f", g_sensorData.smoke_ppm);
    OLED_ShowString(48, 0, buf, 16);
    // 有害气体电压
    OLED_ShowString(80, 2, "     ", 16);
    sprintf((char *)buf, "%.1f", g_sensorData.air_vol);
    OLED_ShowString(80, 2, buf, 16);
    // 空气质量等级
    OLED_ShowString(80, 4, "      ", 16);
    switch(g_sensorData.air_quality) {
        case AIR_QUALITY_NORMAL:
            OLED_ShowCHinese(80, 4, 17); // 正
            OLED_ShowCHinese(96, 4, 18); // 常
            break;
        case AIR_QUALITY_LIGHT:
            OLED_ShowCHinese(80, 4, 19); // 轻
            OLED_ShowCHinese(96, 4, 20); // 度
            break;
        case AIR_QUALITY_SEVERE:
            OLED_ShowCHinese(80, 4, 21); // 严
            OLED_ShowCHinese(96, 4, 22); // 重
            break;
    }
}

// ========== 页面2：阈值（英文标签）==========
static void Page2_InitStatic(void)
{
    OLED_Clear();
    // 温度阈值行
    OLED_ShowString(0, 0, "T_Thr:", 16);
    OLED_ShowCHinese(112, 0, 0);  // ℃
    // 烟雾浓度阈值行
    OLED_ShowString(0, 2, "S_Thr:", 16);
    OLED_ShowString(102, 2, "ppm", 16);
    // 轻度污染电压阈值行
    OLED_ShowString(0, 4, "Air_light:", 16);
    OLED_ShowString(120, 4, "V", 16);
	// 重度污染电压阈值行
    OLED_ShowString(0, 6, "Air_severe:", 16);
    OLED_ShowString(120, 6, "V", 16);
}

static void Page2_UpdateValues(void)
{
    u8 buf[20];
    // 温度阈值
    OLED_ShowString(48, 0, "     ", 16);
    sprintf((char *)buf, "%.1f", g_sensorData.temp_threshold);
    OLED_ShowString(48, 0, buf, 16);
    // 烟雾阈值
    OLED_ShowString(48, 2, "     ", 16);
    sprintf((char *)buf, "%.1f", g_sensorData.smoke_light_threshold);
    OLED_ShowString(48, 2, buf, 16);
    // 轻度污染电压阈值
    OLED_ShowString(88, 4, "   ", 16);
    sprintf((char *)buf, "%.1f", g_sensorData.air_light_threshold);
	OLED_ShowString(88, 4, buf, 16);
	// 重度污染电压阈值
    OLED_ShowString(88, 6, "   ", 16);
    sprintf((char *)buf, "%.1f", g_sensorData.air_severe_threshold);
    OLED_ShowString(88, 6, buf, 16);
}

// ========== 页面切换与刷新逻辑 ==========
static void SwitchToPage(uint8_t page)
{
    current_page = page;
    switch(current_page) {
        case 0: Page0_InitStatic(); break;
        case 1: Page1_InitStatic(); break;
        case 2: Page2_InitStatic(); break;
        default: current_page = 0; Page0_InitStatic(); break;
    }
    // 切换后立即更新数值
    switch(current_page) {
        case 0: Page0_UpdateValues(); break;
        case 1: Page1_UpdateValues(); break;
        case 2: Page2_UpdateValues(); break;
    }
}

static void UpdateCurrentPageValues(void)
{
    switch(current_page) {
        case 0: Page0_UpdateValues(); break;
        case 1: Page1_UpdateValues(); break;
        case 2: Page2_UpdateValues(); break;
    }
}

static void HandlePageSwitch(void)
{
    uint8_t key = GetKey();
    if (key == KEY_A) {
        if (current_page > 0) SwitchToPage(current_page - 1);
        else SwitchToPage(PAGE_COUNT - 1);
    }
    else if (key == KEY_B) {
        if (current_page < PAGE_COUNT - 1) SwitchToPage(current_page + 1);
        else SwitchToPage(0);
    }
}

void Display_Init(void)
{
    OLED_Init();
    SwitchToPage(0);
}

void Display_Update(void)
{
    static uint8_t refresh_counter = 0;
    HandlePageSwitch();
    refresh_counter++;
    if (refresh_counter >= 20)   
    {
        refresh_counter = 0;
        UpdateCurrentPageValues();
    }
}

