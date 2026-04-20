#include "cloud.h"
#include "esp8266.h"
#include "sensor_data.h"
#include "usart.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
#include <stdio.h>

#define SERVICE_ID  "environment"

static uint8_t mqtt_connected = 0;
#define GET_TICK() xTaskGetTickCount()

// 上报传感器数据（手动拼接 JSON）
static void ReportSensorData(void)
{
    if (!mqtt_connected) return;

	const char* air_quality_str;
	switch (g_sensorData.air_quality) {
		case AIR_QUALITY_NORMAL: air_quality_str = "Normal"; break;
		case AIR_QUALITY_LIGHT:  air_quality_str = "Light"; break;
		case AIR_QUALITY_SEVERE: air_quality_str = "Severe"; break;
		default: air_quality_str = "正常"; break;
	}
    char payload[512];
    snprintf(payload, sizeof(payload),
        "{\"services\":[{\"service_id\":\"%s\",\"properties\":{"
        "\"temperature\":%.1f,"
        "\"humidity\":%.1f,"
        "\"smoke_ppm\":%.1f,"
        "\"air_vol\":%.1f,"
        "\"armed_status\":%s,"
        "\"alarm_level\":%d,"
		"\"temp_rise_rate\":%.1f,"
		"\"air_quality\":\"%s\"}}]}",
        SERVICE_ID,
        g_sensorData.temperature,
        g_sensorData.humidity,
        g_sensorData.smoke_ppm,
        g_sensorData.air_vol,
        g_sensorData.armed_status ? "true" : "false",
        g_sensorData.alarm_level,		
		g_sensorData.temp_rise_rate,
		air_quality_str);

    // 上传数据
    ESP8266_MQTT_Publish(payload);
}

// ===================== 修复：嵌套JSON解析辅助函数 =====================
// 从嵌套的 properties 中提取布尔值
static bool ParseBoolFromProperties(const char *json, const char *key)
{
    // 先定位到 properties 节点
    char *prop_pos = strstr(json, "\"properties\"");
    if (!prop_pos) return false;

    // 再在 properties 内部搜索目标key
    char search[64];
    snprintf(search, sizeof(search), "\"%s\"", key);
    char *p = strstr(prop_pos, search);
    if (!p) return false;

    p = strchr(p, ':');
    if (!p) return false;
    p++;
    while (*p == ' ' || *p == '\t') p++;

    return (strncmp(p, "true", 4) == 0);
}

// 从嵌套的 properties 中提取浮点数
static float ParseFloatFromProperties(const char *json, const char *key)
{
    char *prop_pos = strstr(json, "\"properties\"");
    if (!prop_pos) return 0.0f;

    char search[64];
    snprintf(search, sizeof(search), "\"%s\"", key);
    char *p = strstr(prop_pos, search);
    if (!p) return 0.0f;

    p = strchr(p, ':');
    if (!p) return 0.0f;
    p++;
    while (*p == ' ' || *p == '\t') p++;

    float val = 0.0f;
    sscanf(p, "%f", &val);
    return val;
}

// ===================== 修复：解析属性下发 =====================
static void ParsePropertySet(const char *payload)
{
    printf("Parsing payload: %s\r\n", payload);

    // 从嵌套的 properties 解析（核心修复）
    g_sensorData.fan_switch = ParseBoolFromProperties(payload, "fan_switch");

    g_sensorData.temp_threshold         = ParseFloatFromProperties(payload, "temp_threshold");
    g_sensorData.smoke_light_threshold  = ParseFloatFromProperties(payload, "smoke_light_threshold");
    g_sensorData.smoke_severe_threshold = ParseFloatFromProperties(payload, "smoke_severe_threshold");
    g_sensorData.air_light_threshold    = ParseFloatFromProperties(payload, "air_light_threshold");
    g_sensorData.air_severe_threshold   = ParseFloatFromProperties(payload, "air_severe_threshold");
    g_sensorData.temp_rise_threshold    = ParseFloatFromProperties(payload, "temp_rise_threshold");

    printf("Cloud thresholds updated:\r\n");
    printf("  fan_switch = %d\r\n", g_sensorData.fan_switch);
    printf("  temp_threshold = %.1f\r\n", g_sensorData.temp_threshold);
}

// ===================== 修复：标准华为云响应格式 =====================
static void SendPropertySetResponse(const char *request_id)
{
    if (strlen(request_id) == 0) return;

    char topic[256];
    // 华为云标准响应（必须带 paras）
    char payload[] = "{\"result_code\":0,\"result_desc\":\"success\",\"paras\":{}}";
    char cmd[512];

    // 安全拼接
    snprintf(topic, sizeof(topic), "$oc/devices/%s/sys/properties/set/response/request_id=%s",
             HW_CLOUD_DEVICE_ID, request_id);
    snprintf(cmd, sizeof(cmd), "AT+MQTTPUB=0,\"%s\",\"%s\",1,0", topic, payload);

    // 发送AT指令
    ESP8266_SendCmd(cmd, "OK", 2000);
    printf("Sent property set response success! request_id=%s\r\n", request_id);
}

// ===================== 修复：健壮的消息处理（核心修复） =====================
static void HandleCloudMessages(void)
{
    char rx_buf[512] = {0};  // 初始化清零
    uint16_t len = USART2_GetRxBuffer(rx_buf, sizeof(rx_buf) - 1);

    if (len == 0) return;
    rx_buf[len] = '\0';  // 强制补结束符（必须！）

    // 1. 匹配MQTT接收消息
    char *sub_ptr = strstr(rx_buf, "+MQTTSUBRECV");
    if (!sub_ptr) return;

    // 2. 仅处理【属性设置Topic】（过滤无效消息）
    char *topic_start = strstr(sub_ptr, "/sys/properties/set/");
    if (!topic_start) return;

    // 3. 提取JSON payload
    char *payload_start = strchr(sub_ptr, '{');
    char *payload_end = strrchr(sub_ptr, '}');
    if (!payload_start || !payload_end) return;
    *(payload_end + 1) = '\0';

    // 4. 修复：提取 request_id（无引号，直接取到结尾）
    char request_id[64] = {0};
    char *req_ptr = strstr(sub_ptr, "request_id=");
    if (req_ptr) {
        req_ptr += 11;  // 跳过 "request_id="
        // 直接复制到非数字/字母结束（Topic无引号）
        int i = 0;
        while (req_ptr[i] != '\0' && req_ptr[i] != '"' && req_ptr[i] != '/' && i < 63) {
            request_id[i] = req_ptr[i];
            i++;
        }
    }

    // 5. 解析 + 响应
    printf("Received cloud set command: %s\r\n", payload_start);
    ParsePropertySet(payload_start);
    SendPropertySetResponse(request_id);
}

// ---------- 对外接口 ----------
int Cloud_Init(const char *ssid, const char *pwd)
{
    printf("Cloud_Init: starting...\r\n");

    if (!ESP8266_Init()) {
        printf("ESP8266 init failed\r\n");
        return -1;
    }

    if (!ESP8266_ConnectWiFi(ssid, pwd)) {
        printf("WiFi connect failed\r\n");
        return -1;
    }
    printf("WiFi connected\r\n");

    vTaskDelay(pdMS_TO_TICKS(500)); // 等待模块稳定

    ESP8266_SendCmd("AT+MQTTCLEAN=0", "OK", 2000);
    vTaskDelay(pdMS_TO_TICKS(100));

    if (!ESP8266_MQTT_Connect()) {
        printf("MQTT connect failed\r\n");
        return -1;
    }
    printf("MQTT connected\r\n");
	vTaskDelay(10);
    ESP8266_MQTT_Subscribe();
    mqtt_connected = 1;
    return 0;
}

uint8_t Cloud_IsConnected(void)
{
    return mqtt_connected;
}

void Cloud_Process(void)
{
    static uint32_t last_report = 0;
    uint32_t now = GET_TICK();

    if (now - last_report >= pdMS_TO_TICKS(2000)) {
        last_report = now;
        ReportSensorData();
    }

    HandleCloudMessages();
}

