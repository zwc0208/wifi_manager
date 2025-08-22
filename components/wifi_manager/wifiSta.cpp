#include "wifiSta.h"
#include <esp_netif.h>
#include <esp_wifi.h>
#include <esp_err.h>
#include <esp_log.h>
#include <cstring>
#include <algorithm>

#include "wifiStorage.h"


#define WIFI_CONNECTED_BIT          (1 << 0)
#define WIFI_DISCONNECT_BIT         (1 << 1)

#define WIFI_RECONNECT_MAX_COUNT    (5)

const char *wifiSta::TAG = "wifiSta";

wifiSta::wifiSta()
{
    m_wifi_event_group_ = xEventGroupCreate();
    if (m_wifi_event_group_ == nullptr) {
        ESP_LOGE(TAG, "wifi sta event group create failed");
    }
    m_wifi_sta_list_ = wifiStorage::getInstance().getWifiStaInfoList();
}

wifiSta::~wifiSta()
{
    vEventGroupDelete(m_wifi_event_group_);
    m_wifi_event_group_ = nullptr;
}

void wifiSta::start()
{
    /* 初始化网络接口 */
    ESP_ERROR_CHECK(esp_netif_init());
    /* 创建默认的WiFi STA网络接口 */
    esp_netif_create_default_wifi_sta();

    /* 注册WiFi事件处理函数 */
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &wifiEventHandler,
                                                        this,
                                                        &m_wifi_event_instance_));
    /* 注册IP事件处理函数 */
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &ipEventHandler,
                                                        this,
                                                        &m_ip_event_instance_));
    /* 初始化WiFi */
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    cfg.nvs_enable = false;
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    /* 设置WiFi模式为STA */
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    /* 启动WiFi */
    ESP_ERROR_CHECK(esp_wifi_start());
}

void wifiSta::stop()
{
    /* 注销WiFi事件处理函数 */
    if (m_wifi_event_instance_ != nullptr) {
        ESP_ERROR_CHECK(esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, m_wifi_event_instance_));
        m_wifi_event_instance_ = nullptr;
    }
    /* 注销IP事件处理函数 */
    if (m_ip_event_instance_ != nullptr) {
        ESP_ERROR_CHECK(esp_event_handler_instance_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, m_ip_event_instance_));
        m_ip_event_instance_ = nullptr;
    }
    /* 停止WiFi */
    ESP_ERROR_CHECK(esp_wifi_stop());
    /* 注销WiFi */
    ESP_ERROR_CHECK(esp_wifi_deinit());
}

bool wifiSta::connect(const std::string& ssid, const std::string& password)
{
    /* 检查SSID是否为空 */
    if (ssid.empty() || password.empty()) {
        ESP_LOGE(TAG, "SSID or password is empty");
        return false;
    }

    /* 配置WiFi */
    wifi_config_t wifi_cfg;
    m_ssid_ = ssid;
    m_password_ = password;
    bzero(&wifi_cfg, sizeof(wifi_cfg));
    strcpy((char*)wifi_cfg.sta.ssid, ssid.c_str());
    strcpy((char*)wifi_cfg.sta.password, password.c_str());
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_cfg));  
    /* 连接WiFi */
    ESP_ERROR_CHECK(esp_wifi_connect());

    return true;
}

bool wifiSta::autoConnect()
{
    /* 检查wifi列表是否为空 */
    if (m_wifi_sta_list_.empty()) {
        ESP_LOGE(TAG, "wifi sta list is empty");
        return false;
    }

    /* 尝试连接 */
    for (const auto& wifi : m_wifi_sta_list_) {
        connect(wifi.ssid, wifi.password);
        EventBits_t bits = xEventGroupWaitBits(m_wifi_event_group_, WIFI_CONNECTED_BIT | WIFI_DISCONNECT_BIT, pdTRUE, pdFALSE, portMAX_DELAY);
       
        /* 如果连接失败,继续尝试下一个WiFi */
        if (bits & WIFI_DISCONNECT_BIT) {
            /* 清除断开位 */
            xEventGroupClearBits(m_wifi_event_group_, WIFI_DISCONNECT_BIT);
            ESP_LOGW(TAG, "Failed to connect to %s, trying next...", wifi.ssid.c_str());
            continue;
        }

        /* 如果连接成功,返回true */
        if (bits & WIFI_CONNECTED_BIT) {
            ESP_LOGI(TAG, "Successfully connected to %s", wifi.ssid.c_str());
            return true;
        }
    }

    return false;
}

void wifiSta::wifiEventHandler(void* arg, esp_event_base_t base, int32_t id, void* data)
{
    wifiSta* this_ = static_cast<wifiSta*>(arg);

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

void wifiSta::ipEventHandler(void* arg, esp_event_base_t base, int32_t id, void* data)
{
    auto* this_ = static_cast<wifiSta*>(arg);

    if (id == IP_EVENT_STA_GOT_IP) {
        auto* event_ = static_cast<ip_event_got_ip_t*>(data);
        xEventGroupSetBits(this_->m_wifi_event_group_, WIFI_CONNECTED_BIT);
        char ip[16];
        esp_ip4addr_ntoa(&event_->ip_info.ip, ip, sizeof(ip));
        this_->m_wifi_reconnect_count_ = 0;
    }
}



