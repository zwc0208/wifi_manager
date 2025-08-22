#include "wifi_provisioning.h"
#include <esp_log.h>
#include <esp_wifi.h>
#include <cstring>

const char *wifiProvisioning::TAG = "wifiProvisioning";

wifiProvisioning::wifiProvisioning(wifi_prov_mode_t mode)
    : m_mode_(mode)
    , m_state_(PROV_STATE_IDLE)
    , m_device_name_("ESP32_Device")
    , m_timeout_sec_(120)
    , m_event_callback_(nullptr)
{
    ESP_LOGI(TAG, "WiFi provisioning base class initialized with mode: %d", mode);
}

wifiProvisioning::~wifiProvisioning()
{
    ESP_LOGI(TAG, "WiFi provisioning base class destroyed");
}

wifi_prov_state_t wifiProvisioning::getState() const
{
    return m_state_;
}

wifi_prov_mode_t wifiProvisioning::getMode() const
{
    return m_mode_;
}

void wifiProvisioning::setEventCallback(wifi_prov_event_cb_t callback)
{
    m_event_callback_ = callback;
    ESP_LOGI(TAG, "Event callback set");
}

void wifiProvisioning::setDeviceName(const std::string& name)
{
    if (name.empty() || name.length() > 32) {
        ESP_LOGW(TAG, "Invalid device name length, using default");
        return;
    }
    m_device_name_ = name;
    ESP_LOGI(TAG, "Device name set to: %s", m_device_name_.c_str());
}

std::string wifiProvisioning::getDeviceName() const
{
    return m_device_name_;
}

void wifiProvisioning::setTimeout(uint32_t timeout_sec)
{
    if (timeout_sec < 30 || timeout_sec > 600) {
        ESP_LOGW(TAG, "Invalid timeout value, using default (120s)");
        return;
    }
    m_timeout_sec_ = timeout_sec;
    ESP_LOGI(TAG, "Timeout set to: %lu seconds", m_timeout_sec_);
}

uint32_t wifiProvisioning::getTimeout() const
{
    return m_timeout_sec_;
}

void wifiProvisioning::updateState(wifi_prov_state_t state, const std::string& message)
{
    if (m_state_ != state) {
        wifi_prov_state_t old_state = m_state_;
        m_state_ = state;
        
        ESP_LOGI(TAG, "State changed from %d to %d: %s", old_state, state, message.c_str());
        
        // 调用事件回调
        if (m_event_callback_) {
            m_event_callback_(state, message);
        }
    }
}

esp_err_t wifiProvisioning::handleCredentials(const wifi_credentials_t& credentials)
{
    ESP_LOGI(TAG, "Handling WiFi credentials for SSID: %s", credentials.ssid.c_str());
    
    // 验证凭据格式
    if (!validateCredentials(credentials)) {
        ESP_LOGE(TAG, "Invalid WiFi credentials");
        updateState(PROV_STATE_FAILED, "Invalid credentials format");
        return ESP_ERR_INVALID_ARG;
    }
    
    updateState(PROV_STATE_CREDENTIAL_RECV, "WiFi credentials received");
    
    // 尝试连接WiFi
    updateState(PROV_STATE_CONNECTING, "Connecting to WiFi");
    
    wifi_config_t wifi_config = {};
    strncpy((char*)wifi_config.sta.ssid, credentials.ssid.c_str(), sizeof(wifi_config.sta.ssid) - 1);
    strncpy((char*)wifi_config.sta.password, credentials.password.c_str(), sizeof(wifi_config.sta.password) - 1);
    
    esp_err_t ret = esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set WiFi config: %s", esp_err_to_name(ret));
        updateState(PROV_STATE_FAILED, "Failed to configure WiFi");
        return ret;
    }
    
    ret = esp_wifi_connect();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to connect to WiFi: %s", esp_err_to_name(ret));
        updateState(PROV_STATE_FAILED, "Failed to connect to WiFi");
        return ret;
    }
    
    ESP_LOGI(TAG, "WiFi connection initiated");
    return ESP_OK;
}

bool wifiProvisioning::validateCredentials(const wifi_credentials_t& credentials) const
{
    // 检查SSID
    if (credentials.ssid.empty() || credentials.ssid.length() > 32) {
        ESP_LOGW(TAG, "Invalid SSID length: %zu", credentials.ssid.length());
        return false;
    }
    
    // 检查密码（可以为空，表示开放网络）
    if (credentials.password.length() > 64) {
        ESP_LOGW(TAG, "Invalid password length: %zu", credentials.password.length());
        return false;
    }
    
    // 检查SSID中是否包含非法字符
    for (char c : credentials.ssid) {
        if (c < 32 || c > 126) {
            ESP_LOGW(TAG, "Invalid character in SSID");
            return false;
        }
    }
    
    return true;
}