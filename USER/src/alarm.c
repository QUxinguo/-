#include "alarm.h"

static AlarmLevel current_level = ALARM_NONE;

// 非阻塞闪烁控制结构
typedef struct {
    uint16_t on_time_ms;
    uint16_t off_time_ms;
    uint32_t next_toggle_time;
    bool state;
} BlinkCtrl;

static BlinkCtrl led1_ctrl = {0};
static BlinkCtrl led2_ctrl = {0};
static BlinkCtrl beep_ctrl = {0};

// 硬件控制函数（请根据实际修改）
static void Led1_On(void)  { Led1(ON); }
static void Led1_Off(void) { Led1(OFF); }
static void Led2_On(void)  { Led2(ON); }
static void Led2_Off(void) { Led2(OFF); }
static void Beep_On(void)  { Beep(ON); }
static void Beep_Off(void) { Beep(OFF); }
static void Fan_On(void)   { Fan(ON); }
static void Fan_Off(void)  { Fan(OFF); }

// 计算报警等级（读取全局传感器数据）
static AlarmLevel CalculateAlarmLevel(void)
{
    float smoke = g_sensorData.smoke_ppm;
    float air = g_sensorData.air_vol;
    float temp = g_sensorData.temperature;
    float temp_rate = g_sensorData.temp_rise_rate;  // 升温速率 (℃/min)

    // 三级紧急
    if (temp > g_sensorData.temp_threshold || (smoke > 2000.0f) ||
        (smoke > g_sensorData.smoke_severe_threshold && temp_rate > g_sensorData.temp_rise_threshold)) {
        return ALARM_LEVEL_3;
    }
    // 二级警报
    if (smoke > g_sensorData.smoke_severe_threshold ||
        air > g_sensorData.air_severe_threshold) {
        return ALARM_LEVEL_2;
    }
    // 一级预警
    if (smoke > g_sensorData.smoke_light_threshold ||
        air > g_sensorData.air_light_threshold) {
        return ALARM_LEVEL_1;
    }
    return ALARM_NONE;
}

// 根据等级设置闪烁参数（等级变化时调用）
static void SetBlinkParamsByLevel(AlarmLevel level)
{
    switch (level) 
	{
        case ALARM_LEVEL_1:
            led1_ctrl.on_time_ms = 400;   // 亮400ms灭400ms
            led1_ctrl.off_time_ms = 400;
            led2_ctrl.on_time_ms = 0;     // 灭
            led2_ctrl.off_time_ms = 0;
            beep_ctrl.on_time_ms = 0;     // 蜂鸣器不响
            beep_ctrl.off_time_ms = 0;
            break;
        case ALARM_LEVEL_2:
            led1_ctrl.on_time_ms = 200;   // 亮200ms灭200ms
            led1_ctrl.off_time_ms = 200;
            led2_ctrl.on_time_ms = 200;
            led2_ctrl.off_time_ms = 200;
            beep_ctrl.on_time_ms = 200;   // 响200ms停200ms
            beep_ctrl.off_time_ms = 200;
            break;
        case ALARM_LEVEL_3:
            led1_ctrl.on_time_ms = 1;     // 常亮
            led1_ctrl.off_time_ms = 0;
            led2_ctrl.on_time_ms = 1;     // 常亮
            led2_ctrl.off_time_ms = 0;
            beep_ctrl.on_time_ms = 1;     // 常响
            beep_ctrl.off_time_ms = 0;
            break;
        default:
            led1_ctrl.on_time_ms = 0;
            led1_ctrl.off_time_ms = 0;
            led2_ctrl.on_time_ms = 0;
            led2_ctrl.off_time_ms = 0;
            beep_ctrl.on_time_ms = 0;
            beep_ctrl.off_time_ms = 0;
            break;
    }
    // 重置状态机，强制立即更新
    led1_ctrl.state = false;
    led2_ctrl.state = false;
    beep_ctrl.state = false;
    led1_ctrl.next_toggle_time = 0;
    led2_ctrl.next_toggle_time = 0;
    beep_ctrl.next_toggle_time = 0;
}

static void UpdateActuator(BlinkCtrl *ctrl, void (*on_func)(void), void (*off_func)(void))
{
    if (ctrl->on_time_ms == 0 && ctrl->off_time_ms == 0) {
        // 常灭模式
        if (off_func) off_func();
        return;
    }
    if (ctrl->on_time_ms > 0 && ctrl->off_time_ms == 0) {
        // 常亮模式
        if (on_func) on_func();
        return;
    }

    uint32_t now = xTaskGetTickCount();
    uint32_t period = ctrl->on_time_ms + ctrl->off_time_ms; // 开启时间+关闭时间
    if (ctrl->next_toggle_time == 0) 
	{
        ctrl->next_toggle_time = now;
        ctrl->state = true;
        if (on_func) on_func();
        return;
    }

    uint32_t elapsed = (now - ctrl->next_toggle_time) % period;
    bool new_state = (elapsed < ctrl->on_time_ms);
    if (new_state != ctrl->state) 
	{
        ctrl->state = new_state;
        if (new_state) {
            if (on_func) on_func();
        } else {
            if (off_func) off_func();
        }
    }
}

static void ExecuteActions(void)
{
    // 1. 根据报警等级决定是否强制开启风扇
    uint8_t force_fan_on = (current_level == ALARM_LEVEL_3);

    // 2. 最终风扇状态：强制开启 或 云端手动设置
    uint8_t final_fan_state = force_fan_on || g_sensorData.fan_switch;

    if (final_fan_state) {
        Fan_On();
    } else {
        Fan_Off();
    }

    // 更新 LED 和蜂鸣器（保持不变）
    UpdateActuator(&led1_ctrl, Led1_On, Led1_Off);
    UpdateActuator(&led2_ctrl, Led2_On, Led2_Off);
    UpdateActuator(&beep_ctrl, Beep_On, Beep_Off);
}

// 初始化报警模块
void Alarm_Init(void)
{
    current_level = ALARM_NONE;
    SetBlinkParamsByLevel(ALARM_NONE);
    // 关闭所有执行器
    Led1_Off();
    Led2_Off();
    Beep_Off();
    Fan_Off();
}

// 处理报警：计算等级，更新全局变量，执行动作
void Alarm_Process(void)
{
    // 1. 计算报警等级
    AlarmLevel new_level = CalculateAlarmLevel();

    // 2. 如果等级变化，更新参数和全局结构体
    if (new_level != current_level) 
	{
        current_level = new_level;
        g_sensorData.alarm_level = (uint8_t)current_level;  // 更新全局结构体中的等级
        SetBlinkParamsByLevel(current_level);
    }
    // 3. 执行动作（非阻塞控制 LED、蜂鸣器、风扇）
    ExecuteActions();
}

