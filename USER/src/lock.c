#include "lock.h"

// 白名单卡片UID（4字节，最后一位校验位不使用）
static uint8_t whitelist[][5] = {
    {0xFD, 0xB4, 0x27, 0x07, 0x00},
    {0x79, 0x51, 0x10, 0x07, 0x00},
};

static char input_password[PASSWORD_LEN + 1];
static uint8_t input_len;
static uint8_t static_prompt_drawn = 0;   // 静态提示是否已绘制

// 清空输入缓冲区
static void ClearInput(void)
{
    memset(input_password, 0, sizeof(input_password));
    input_len = 0;
}

// 绘制静态提示（第一行），仅在首次调用时执行
static void DrawStaticPrompt(void)
{
    if (!static_prompt_drawn) {
        OLED_Clear();
        OLED_ShowCHinese(0, 0, 30);   // 请
        OLED_ShowCHinese(16, 0, 31);  // 输
        OLED_ShowCHinese(32, 0, 32);  // 入
        OLED_ShowCHinese(48, 0, 33);  // 密
        OLED_ShowCHinese(64, 0, 34);  // 码
        OLED_ShowString(80, 0, ":", 16);
        static_prompt_drawn = 1;
    }
}

// 仅更新第二行的星号（不清屏）
static void UpdateStarsOnly(void)
{
    u8 buf[20];
    memset((char *)buf, '*', input_len);
    buf[input_len] = '\0';
    // 清空第二行（覆盖6个字符宽度）
    OLED_ShowString(0, 2, "      ", 16);
    OLED_ShowString(0, 2, buf, 16);
}

// 显示输入界面（首次绘制静态，之后只更新星号）
static void DisplayInputPrompt(void)
{
    DrawStaticPrompt();      // 如果已绘制则不会重复清屏
    UpdateStarsOnly();
}

// 在第三行显示临时中文消息（4个汉字），延时后自动清除，可选择是否清空输入缓冲区
static void ShowTempChineseMsg(uint8_t idx1, uint8_t idx2, uint8_t idx3, uint8_t idx4, uint8_t clear_input)
{
    OLED_ShowCHinese(0, 4, idx1);
    OLED_ShowCHinese(16, 4, idx2);
    OLED_ShowCHinese(32, 4, idx3);
    OLED_ShowCHinese(48, 4, idx4);
    OLED_ShowString(64, 4, "!", 16);
    delay_ms(1000);
    // 清除第三行（覆盖12个字符宽度）
    OLED_ShowString(0, 4, "            ", 16);
    if (clear_input) ClearInput();
    // 恢复输入界面（静态提示已存在，只更新星号）
    UpdateStarsOnly();
}

// 密码正确（返回1，表示开锁成功）
static uint8_t ShowPasswordSuccess(void)
{
    ShowTempChineseMsg(33, 34, 17, 35, 0);  // 密 码 正 确
    return 1;
}

// 密码错误（不清除静态提示，仅显示错误后清空输入）
static void ShowPasswordError(void)
{
    OLED_ShowCHinese(0, 4, 33);
    OLED_ShowCHinese(16, 4, 34);
    OLED_ShowCHinese(32, 4, 36);
    OLED_ShowCHinese(48, 4, 37);
    OLED_ShowString(64, 4, "!", 16);
    delay_ms(1000);
    OLED_ShowString(0, 4, "            ", 16);
    ClearInput();
    UpdateStarsOnly();   // 清空星号
}

// 身份正确（刷卡成功）
static uint8_t ShowCardSuccess(void)
{
    ShowTempChineseMsg(38, 39, 17, 35, 0);  // 身 份 正 确
    return 1;
}

// 身份错误（不清空输入，只显示错误）
static void ShowCardDenied(void)
{
    OLED_ShowCHinese(0, 4, 38);
    OLED_ShowCHinese(16, 4, 39);
    OLED_ShowCHinese(32, 4, 36);
    OLED_ShowCHinese(48, 4, 37);
    OLED_ShowString(64, 4, "!", 16);
    delay_ms(1000);
    OLED_ShowString(0, 4, "            ", 16);
    // 不清空输入，恢复星号显示
    UpdateStarsOnly();
}

// 长度错误（清空输入）
static void LengthError(void)
{
    OLED_ShowCHinese(0, 4, 40);  // 长（需要字库支持）
    OLED_ShowCHinese(16, 4, 2);  // 度（索引2是“度”）
    OLED_ShowCHinese(32, 4, 36); // 错
    OLED_ShowCHinese(48, 4, 37); // 误
    OLED_ShowString(64, 4, "!", 16);
    delay_ms(1000);
    OLED_ShowString(0, 4, "            ", 16);
    ClearInput();
    UpdateStarsOnly();
}

// 检查密码
static uint8_t CheckPassword(void)
{
    return (strcmp(input_password, DEFAULT_PASSWORD) == 0);
}

// 检查卡片UID是否在白名单中
static uint8_t CheckCard(uint8_t *uid)
{
    for (uint8_t i = 0; i < WHITELIST_SIZE; i++) {
        if (memcmp(uid, whitelist[i], 4) == 0)
            return 1;
    }
    return 0;
}

// 处理按键输入
static uint8_t HandleKeypad(void)
{
    uint8_t key = Keypad_Scanf();
    if (key == 0) return 0;

    if (key <= 9) {   // 数字键0-9
        if (input_len < PASSWORD_LEN) {
            input_password[input_len++] = '0' + key;
            UpdateStarsOnly();      // 只更新星号行
        }
    } else if (key == 14) {        // 删除键
        if (input_len > 0) {
            input_len--;
            input_password[input_len] = '\0';
            UpdateStarsOnly();
        }
    } else if (key == 15) {        // 确认键
        if (input_len == PASSWORD_LEN) {
            if (CheckPassword()) {
                return ShowPasswordSuccess();   // 开锁成功
            } else {
                ShowPasswordError();
            }
        } else {
            LengthError();
        }
    }
    return 0;
}

// 处理刷卡
static uint8_t HandleCard(void)
{
    uint8_t uid[5];
    uint8_t status = MFRC522_Check(uid);
    if (status == MI_OK) {
        if (CheckCard(uid)) {
            return ShowCardSuccess();
        } else {
            ShowCardDenied();
        }
    }
    return 0;
}

// 初始化门锁模块
void Lock_Init(void)
{
    MFRC522_Init();
    ClearInput();
    static_prompt_drawn = 0;   // 确保首次调用时绘制静态提示
}

uint8_t Lock_CheckAndOpen(void)
{
    DisplayInputPrompt();       // 首次绘制静态提示和空星号
    while (1) {
        if (HandleKeypad()) {
            return 1;   // 开锁成功
        }
        if (HandleCard()) {
            return 1;   // 开锁成功
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}


