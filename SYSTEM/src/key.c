#include "key.h"

// 按键映射表（与行列位置对应）
// 索引 = 行 * 4 + 列，其中行和列范围 0~3
static const uint8_t key_map[16] = {
    1, 2, 3, 12,
    4, 5, 6, 13,
    7, 8, 9, 14,
    10, 0, 11, 15
};

uint8_t key_scanf(void)
{
	while(1)
	{
		//判断哪个按键按下了
		if(Key0 == PRESS)
		{
			//只要按下不松开就卡在这里
			while(Key0 == PRESS);
			//松开后就算一次按压
			return 1;
		}
		if(Key1 == PRESS)
		{
			while(Key1 == PRESS);
			return 2;
		}
	}
}

void Keypad_Init(void)
{
	GPIO_InitTypeDef Key;
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	Key.GPIO_Pin = GPIO_Pin_3 | GPIO_Pin_4;
	Key.GPIO_Mode = GPIO_Mode_IN;  //输入模式
	Key.GPIO_PuPd = GPIO_PuPd_UP; 
	GPIO_Init(GPIOE, &Key);
	
    GPIO_InitTypeDef GPIO_InitStruct;
    // 使能 GPIOD 时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);
    // 配置行线为推挽输出，初始高电平
    GPIO_InitStruct.GPIO_Pin = ALL_ROW_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOD, &GPIO_InitStruct);
    GPIO_SetBits(GPIOD, ALL_ROW_PIN);   // 所有行初始高
    // 配置列线为上拉输入
    GPIO_InitStruct.GPIO_Pin = ALL_COL_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;   // 上拉
    GPIO_Init(GPIOD, &GPIO_InitStruct);
}

// 扫描函数：返回按键数字，0~15；无按键返回 0xFF
uint8_t Keypad_Scanf(void)
{
    uint16_t col_val;
    uint8_t row, col;

    // 逐行扫描
    for (row = 0; row < 4; row++) 
	{
        // 1. 先将所有行置高
        GPIO_SetBits(GPIOD, ALL_ROW_PIN);
        // 2. 将当前行拉低
        switch (row) 
		{
            case 0: GPIO_ResetBits(GPIOD, ROW1_PIN); break;
            case 1: GPIO_ResetBits(GPIOD, ROW2_PIN); break;
            case 2: GPIO_ResetBits(GPIOD, ROW3_PIN); break;
            case 3: GPIO_ResetBits(GPIOD, ROW4_PIN); break;
        }
        // 3. 等待电平稳定
        delay_us(10);

        // 4. 读取列状态（只关心低四位，因为列引脚在 PD8~11）
        col_val = GPIO_ReadInputData(GPIOD) & ALL_COL_PIN;
        // 5. 检查是否有按键按下（某列被拉低）
        if (col_val != ALL_COL_PIN) 
		{
            // 延时消抖
            vTaskDelay(20);   // 20ms
            // 再次确认（重新读取一次当前行状态）
            col_val = GPIO_ReadInputData(GPIOD) & ALL_COL_PIN;
            if (col_val != ALL_COL_PIN) 
			{
                // 确定是哪一列被拉低
                for (col = 0; col < 4; col++) 
				{
                    if ((col_val & (1 << (11 - col))) == 0) 
						break; // PD11对应位11，PD8对应位8
                }
                // 等待按键释放（可选，避免重复触发）
                while ((GPIO_ReadInputData(GPIOD) & ALL_COL_PIN) != ALL_COL_PIN);
                // 返回映射值
                return key_map[row * 4 + col];
            }
        }
    }
    return 0xFF;  // 无按键
}

