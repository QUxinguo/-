#include "esp8266.h"

//**************************基础功能实现：接收指令、连接WIFI、获取IP地址*******
// 发送字符串（自动加 \r\n）
void ESP8266_SendString(const char *str)
{
    USART2_SendString(str);
    USART2_SendString("\r\n");
}

static uint8_t ESP8266_WaitResponse(const char *ack, uint32_t timeout_ms)
{
    char rx_buf[512];
    uint16_t total_len = 0;
    uint32_t start = xTaskGetTickCount();
    
    while ((xTaskGetTickCount() - start) < pdMS_TO_TICKS(timeout_ms)) {
        char temp[128];
        uint16_t len = USART2_GetRxBuffer(temp, sizeof(temp));
        if (len > 0) {
            // 将新数据追加到 rx_buf
            if (total_len + len < sizeof(rx_buf) - 1) {
                memcpy(rx_buf + total_len, temp, len);
                total_len += len;
                rx_buf[total_len] = '\0';
            } else {
                // 缓冲区满，清空（防止溢出）
                total_len = 0;
                memset(rx_buf, 0, sizeof(rx_buf));
                continue;
            }
            
            // 检查是否遇到 busy
            if (strstr(rx_buf, "busy") != NULL) {
                // 遇到 busy，等待模块空闲
                vTaskDelay(pdMS_TO_TICKS(500));
                // 清空缓冲区，准备重新接收响应
                total_len = 0;
                memset(rx_buf, 0, sizeof(rx_buf));
                continue;
            }
            
            // 检查是否收到期待的响应
            if (strstr(rx_buf, ack) != NULL) {
                return 1;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));   // 适度延时，避免忙等
    }
    return 0;
}

// 发送 AT 指令并等待指定响应
uint8_t ESP8266_SendCmd(const char *cmd, const char *ack, uint32_t timeout_ms)
{
    for (int retry = 0; retry < 3; retry++) {
        USART2_ClearRxBuffer();
        ESP8266_SendString(cmd);
        if (ESP8266_WaitResponse(ack, timeout_ms)) {
            vTaskDelay(pdMS_TO_TICKS(100));  // 成功后短延时
            return 1;
        }
        printf("Cmd failed, retry %d\r\n", retry+1);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
    return 0;
}

// 初始化 ESP8266
uint8_t ESP8266_Init(void)
{
    if (!ESP8266_SendCmd("AT", "OK", 2000)) return 0;
    if (!ESP8266_SendCmd("ATE0", "OK", 1000)) return 0;   // 关闭回显
    if (!ESP8266_SendCmd("AT+CWMODE=1", "OK", 1000)) return 0; // Station 模式
    return 1;
}

// 连接 WiFi
uint8_t ESP8266_ConnectWiFi(const char *ssid, const char *pwd)
{
    char cmd[128];
    sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"", ssid, pwd);
    return ESP8266_SendCmd(cmd, "GOT IP", 15000);
}

// 断开 WiFi
void ESP8266_DisconnectWiFi(void)
{
    ESP8266_SendCmd("AT+CWQAP", "OK", 1000);
}

// 获取 IP 地址（解析 +CIFSR 响应）
uint8_t ESP8266_GetIP(char *ip_buf, uint16_t buf_len)
{
    USART2_ClearRxBuffer();
    ESP8266_SendString("AT+CIFSR");
    
    char rx_buf[256];
    uint16_t total_len = 0;
    for (uint32_t i = 0; i < 3000; i++) 
	{
        char temp[64];
        uint16_t len = USART2_GetRxBuffer(temp, sizeof(temp));
        if (len > 0) 
		{
            if (total_len + len < sizeof(rx_buf)-1) 
			{
                memcpy(rx_buf+total_len, temp, len);
                total_len += len;
                rx_buf[total_len] = '\0';
            }
            // 查找 STAIP,"xxx.xxx.xxx.xxx"
            char *p = strstr(rx_buf, "STAIP,\"");
            if (p) {
                p += 7; // 跳过 "STAIP,\""
                char *q = strchr(p, '"');
                if (q) {
                    uint16_t ip_len = q - p;
                    if (ip_len < buf_len) 
					{
                        memcpy(ip_buf, p, ip_len);
                        ip_buf[ip_len] = '\0';
                        return 1;
                    }
                }
            }
        }
        vTaskDelay(1);
    }
    return 0;
}

//**********************MQTT功能函数*********************
uint8_t ESP8266_MQTT_Connect(void)
{
    char cmd[256];
    
    // 清除之前的 MQTT 连接（若有）
    ESP8266_SendCmd("AT+MQTTCLEAN=0", "OK", 2000);
    
    // 配置 MQTT 用户参数（client_id 填 "NULL"）
    sprintf(cmd, "AT+MQTTUSERCFG=0,1,\"NULL\",\"%s\",\"%s\",0,0,\"\"",
            HW_CLOUD_USERNAME, HW_CLOUD_PASSWORD);
    if (!ESP8266_SendCmd(cmd, "OK", 2000)) 
        return 0;

    // 设置客户端 ID
    sprintf(cmd, "AT+MQTTCLIENTID=0,\"%s\"", HW_CLOUD_CLIENT_ID);
    if (!ESP8266_SendCmd(cmd, "OK", 2000)) 
        return 0;

    // 连接到华为云 MQTT 服务器
    sprintf(cmd, "AT+MQTTCONN=0,\"%s\",%d,1", HW_CLOUD_SERVER, HW_CLOUD_PORT);
    return  ESP8266_SendCmd(cmd, "0,1", 10000);   // 等待成功标志中的 "0,1"
}


// 2.发布数据（属性上报）
void ESP8266_MQTT_Publish(const char *payload)
{
    char topic[128];
    char cmd[512];
    int len = strlen(payload);
    
    sprintf(topic, "$oc/devices/%s/sys/properties/report", HW_CLOUD_DEVICE_ID);
    sprintf(cmd, "AT+MQTTPUBRAW=0,\"%s\",%d,1,0", topic, len);
    
    // 发送指令头
    ESP8266_SendCmd(cmd, ">", 2000);
	vTaskDelay(10);
    // 直接发送原始 JSON（无需转义）
    USART2_SendString(payload);
}

uint8_t ESP8266_MQTT_Subscribe(void)
{
    char topic[128] = {0};
    char cmd[256] = {0};

    // 修复：直接写死完整Topic，删除多余参数，警告消失！
    snprintf(topic, sizeof(topic), "$oc/devices/69d78bf16b6c4d5f8d59fb65_STM32MCU/sys/properties/set/#");
    
    // QoS=0 兼容ESP8266大部分固件
    snprintf(cmd, sizeof(cmd), "AT+MQTTSUB=0,\"%s\",0", topic);
    
    printf("订阅Topic: %s\r\n", topic);
    printf("发送AT指令: %s\r\n", cmd);
    
    uint8_t ret = ESP8266_SendCmd(cmd, "OK", 8000);
    if(ret == 0) {
        printf("MQTT Subscribe Success!\r\n");
    } else {
        printf("MQTT Subscribe Failed!\r\n");
    }
    return ret;
}

