#include "wifiProvisioning.h"

#include <esp_log.h>

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_DISCONNECT_BIT BIT1

static const char* TAG = "wifiProvisioning";


wifiProvisioning::wifiProvisioning()
{
    m_wifi_event_group_ = xEventGroupCreate();
}

wifiProvisioning::~wifiProvisioning()
{
    vEventGroupDelete(m_wifi_event_group_);
}

void wifiProvisioning::start()
{
    ESP_ERROR_CHECK(esp_netif_init());
    esp_netif_create_default_wifi_sta();

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &wifiEventHandler,
                                                        this,
                                                        &m_wifi_event_instance_));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &ipEventHandler,
                                                        this,
                                                        &m_ip_event_instance_));
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    cfg.nvs_enable = false;
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());    
}

void wifiProvisioning::stop()
{
    if (m_wifi_event_instance_ != nullptr) {
        ESP_ERROR_CHECK(esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, m_wifi_event_instance_));
        m_wifi_event_instance_ = nullptr;
    }
    if (m_ip_event_instance_ != nullptr) {
        ESP_ERROR_CHECK(esp_event_handler_instance_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, m_ip_event_instance_));
        m_ip_event_instance_ = nullptr;
    }
    ESP_ERROR_CHECK(esp_wifi_stop());
    ESP_ERROR_CHECK(esp_wifi_deinit());
}

bool wifiProvisioning::connect(const std::string& ssid, const std::string& password)
{
    if (ssid.empty() || password.empty()) {
        ESP_LOGE(TAG, "SSID or password is empty");
        return false;
    }

    wifi_config_t wifi_cfg;
    m_ssid_ = ssid;
    m_password_ = password;
    bzero(&wifi_cfg, sizeof(wifi_cfg));
    strcpy((char*)wifi_cfg.sta.ssid, ssid.c_str());
    strcpy((char*)wifi_cfg.sta.password, password.c_str());
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_cfg));  
    ESP_ERROR_CHECK(esp_wifi_connect());

    /* 等待WiFi连接事件或断开事件
     * m_wifi_event_group_: 事件组句柄
     * WIFI_CONNECTED_BIT | WIFI_DISCONNECT_BIT: 等待的事件位
     * pdTRUE: 事件发生后清除对应事件位
     * pdFALSE: 任一事件发生即返回,无需等待所有事件
     * pdMS_TO_TICKS(10000): 将10000ms转换为系统tick数,超时后返回
     * 
     * 如果10秒内没有任何事件发生,函数返回0
     * 如果事件发生,返回触发的事件位
     */
    EventBits_t bits = xEventGroupWaitBits(m_wifi_event_group_, 
                                          WIFI_CONNECTED_BIT | WIFI_DISCONNECT_BIT, 
                                          pdTRUE,  // 清除触发的事件位
                                          pdFALSE, // 任一事件触发即返回
                                          pdMS_TO_TICKS(10000)); // 10秒超时

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "Successfully connected to %s", ssid.c_str());
        return true;
    } 
    
    if (bits & WIFI_DISCONNECT_BIT) {
        ESP_LOGE(TAG, "Failed to connect to %s", ssid.c_str());
        return false;
    }

    ESP_LOGW(TAG, "Connection timeout for %s", ssid.c_str());

    return false;
}

bool wifiProvisioning::autoConnect()
{
    if (m_wifi_sta_list_.empty()) {
        ESP_LOGE(TAG, "wifi sta list is empty");
        return false;
    }

    for (const auto& wifi : m_wifi_sta_list_) {
        ESP_LOGI(TAG, "Trying to connect to %s", wifi.ssid.c_str());
        /* 尝试连接 */
        if (connect(wifi.ssid, wifi.password)) {
            return true;
        }
    }

    return false;
}

void wifiProvisioning::wifiEventHandler(void* arg, esp_event_base_t base, int32_t id, void* data)
{
    auto* this_ = static_cast<wifiProvisioning*>(arg);

    if (id == WIFI_EVENT_STA_DISCONNECTED) {

        xEventGroupClearBits(this_->m_wifi_event_group_, WIFI_CONNECTED_BIT);

        if (this_->m_wifi_reconnect_count_ < WIFI_RECONNECT_MAX_COUNT) {
            esp_wifi_connect();
            this_->m_wifi_reconnect_count_++;
            ESP_LOGI(TAG, "Reconnecting %s (attempt %d / %d)", this_->m_ssid_.c_str(), this_->m_wifi_reconnect_count_, WIFI_RECONNECT_MAX_COUNT);
        }
        this_->m_wifi_reconnect_count_ = 0;
        xEventGroupSetBits(this_->m_wifi_event_group_, WIFI_DISCONNECT_BIT);
    }
}

void wifiProvisioning::ipEventHandler(void* arg, esp_event_base_t base, int32_t id, void* data)
{
    auto* this_ = static_cast<wifiProvisioning*>(arg);

    if (id == IP_EVENT_STA_GOT_IP) {
        auto* event_ = static_cast<ip_event_got_ip_t*>(data);
        xEventGroupSetBits(this_->m_wifi_event_group_, WIFI_CONNECTED_BIT);
        char ip[16];
        esp_ip4addr_ntoa(&event_->ip_info.ip, ip, sizeof(ip));
        this_->m_wifi_reconnect_count_ = 0;
    }
}
