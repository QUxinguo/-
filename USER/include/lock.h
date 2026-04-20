#ifndef __LOCK_H
#define __LOCK_H

#include "stm32f4xx.h"
#include "key.h"
#include "rc522.h"
#include "oled.h"
#include "delay.h"
#include <string.h>
#include <stdio.h>

// 预设密码（6位数字字符串）
#define DEFAULT_PASSWORD "123456"
#define PASSWORD_LEN 6
#define WHITELIST_SIZE (sizeof(whitelist) / sizeof(whitelist[0]))

// 初始化门锁模块（设置默认密码、白名单等）
void Lock_Init(void);
uint8_t Lock_CheckAndOpen(void);

#endif

