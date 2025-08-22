/**
 * @file example_usage.cpp
 * @brief WiFi配网基类使用示例
 * 
 * 本文件展示了如何使用wifiProvisioning基类及其Web配网实现。
 */

#include "wifi_provisioning.h"
#include "wifi_prov_web.h"
#include <esp_log.h>
#include <esp_wifi.h>
#include <esp_netif.h>
#include <esp_event.h>
#include <nvs_flash.h>

static const char* TAG = "example";

/**
 * @brief WiFi配网事件回调函数
 * @param state 配网状态
 * @param message 状态消息
 */
void provisioningEventCallback(wifi_prov_state_t state, const std::string& message)
{
    switch (state) {
        case PROV_STATE_IDLE:
            ESP_LOGI(TAG, "配网状态: 空闲 - %s", message.c_str());
            break;
        case PROV_STATE_STARTING:
            ESP_LOGI(TAG, "配网状态: 启动中 - %s", message.c_str());
            break;
        case PROV_STATE_STARTED:
            ESP_LOGI(TAG, "配网状态: 已启动 - %s", message.c_str());
            break;
        case PROV_STATE_CREDENTIAL_RECV:
            ESP_LOGI(TAG, "配网状态: 已接收凭据 - %s", message.c_str());
            break;
        case PROV_STATE_CONNECTING:
            ESP_LOGI(TAG, "配网状态: 连接中 - %s", message.c_str());
            break;
        case PROV_STATE_SUCCESS:
            ESP_LOGI(TAG, "配网状态: 成功 - %s", message.c_str());
            // 配网成功，可以停止配网服务
            break;
        case PROV_STATE_FAILED:
            ESP_LOGE(TAG, "配网状态: 失败 - %s", message.c_str());
            break;
        case PROV_STATE_STOPPED:
            ESP_LOGI(TAG, "配网状态: 已停止 - %s", message.c_str());
            break;
        default:
            ESP_LOGW(TAG, "未知配网状态: %d - %s", state, message.c_str());
            break;
    }
}

/**
 * @brief 初始化WiFi AP模式
 */
esp_err_t initWifiAP()
{
    // 创建默认WiFi AP网络接口
    esp_netif_create_default_wifi_ap();
    
    // 配置WiFi AP
    wifi_config_t wifi_config = {};
    strcpy((char*)wifi_config.ap.ssid, "ESP32-Config");
    strcpy((char*)wifi_config.ap.password, "12345678");
    wifi_config.ap.ssid_len = strlen((char*)wifi_config.ap.ssid);
    wifi_config.ap.channel = 1;
    wifi_config.ap.max_connection = 4;
    wifi_config.ap.authmode = WIFI_AUTH_WPA_WPA2_PSK;
    
    if (strlen((char*)wifi_config.ap.password) == 0) {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
    }
    
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
    
    ESP_LOGI(TAG, "WiFi AP started. SSID: %s, Password: %s", 
             wifi_config.ap.ssid, wifi_config.ap.password);
    
    return ESP_OK;
}

/**
 * @brief 使用Web配网的示例
 */
void webProvisioningExample()
{
    ESP_LOGI(TAG, "=== Web配网示例 ===");
    
    // 创建Web配网实例
    wifiProvWeb webProv(80);  // 使用端口80
    
    // 设置配网参数
    webProv.setDeviceName("ESP32-SmartDevice");
    webProv.setTimeout(300);  // 5分钟超时
    
    // 设置事件回调
    webProv.setEventCallback(provisioningEventCallback);
    
    // 启动配网服务
    esp_err_t ret = webProv.start();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start web provisioning: %s", esp_err_to_name(ret));
        return;
    }
    
    ESP_LOGI(TAG, "Web配网已启动");
    ESP_LOGI(TAG, "请连接到WiFi: ESP32-Config (密码: 12345678)");
    ESP_LOGI(TAG, "然后在浏览器中打开: %s", webProv.getProvisioningUrl().c_str());
    
    // 等待配网完成或超时
    uint32_t timeout = webProv.getTimeout();
    uint32_t elapsed = 0;
    
    while (elapsed < timeout && webProv.isRunning()) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        elapsed++;
        
        wifi_prov_state_t state = webProv.getState();
        if (state == PROV_STATE_SUCCESS) {
            ESP_LOGI(TAG, "配网成功完成！");
            break;
        } else if (state == PROV_STATE_FAILED) {
            ESP_LOGE(TAG, "配网失败！");
            break;
        }
        
        if (elapsed % 30 == 0) {  // 每30秒打印一次状态
            ESP_LOGI(TAG, "配网进行中... 已等待 %lu 秒", elapsed);
        }
    }
    
    if (elapsed >= timeout) {
        ESP_LOGW(TAG, "配网超时");
    }
    
    // 停止配网服务
    webProv.stop();
    ESP_LOGI(TAG, "Web配网示例结束");
}

/**
 * @brief 主函数示例
 */
void app_main()
{
    // 初始化NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    // 初始化网络接口
    ESP_ERROR_CHECK(esp_netif_init());
    
    // 创建默认事件循环
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    
    // 初始化WiFi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    
    // 初始化WiFi AP模式
    initWifiAP();
    
    // 运行Web配网示例
    webProvisioningExample();
    
    ESP_LOGI(TAG, "示例程序结束");
}

/**
 * @brief 自定义配网实现示例
 * 
 * 展示如何继承wifiProvisioning基类创建自定义配网实现
 */
class CustomProvisioning : public wifiProvisioning
{
public:
    CustomProvisioning() : wifiProvisioning(PROV_MODE_SMARTCONFIG) {}
    
    virtual esp_err_t start() override {
        updateState(PROV_STATE_STARTING, "Starting custom provisioning");
        // 在这里实现自定义的配网启动逻辑
        updateState(PROV_STATE_STARTED, "Custom provisioning started");
        return ESP_OK;
    }
    
    virtual esp_err_t stop() override {
        updateState(PROV_STATE_STOPPED, "Custom provisioning stopped");
        // 在这里实现自定义的配网停止逻辑
        return ESP_OK;
    }
    
    virtual bool isRunning() const override {
        return getState() == PROV_STATE_STARTED || getState() == PROV_STATE_CONNECTING;
    }
};