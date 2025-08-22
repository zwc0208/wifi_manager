#include "wifiStorage.h"
#include <cstring>
#include <algorithm>
#include <esp_log.h>
#include <esp_system.h>
#include <cJSON.h>

const char* wifiStorage::TAG = "wifiStorage";
const char* wifiStorage::WIFI_KEY = "wifi";

#define WIFI_STA_INFO_MAX_COUNT (10)

wifiStorage::wifiStorage() : nvsStorage("wifiStorage", true), m_is_initialized_(false)
{
    
    nvs_stats_t stats;
    if (nvsGetStats(stats) == ESP_OK) {
        m_is_initialized_ = true;
        loadWifiStaInfo();
    } else {
        ESP_LOGE(TAG, "Failed to initialize NVS manager");
    }
}

wifiStorage::~wifiStorage()
{
    ESP_LOGI(TAG, "wifi_storage destructor");
}

esp_err_t wifiStorage::saveWifiStaInfo()
{
    // 检查是否初始化
    if (!m_is_initialized_) {
        ESP_LOGE(TAG, "wifi_storage not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    std::vector<uint8_t> data;
    
    uint32_t record_count = m_wifi_sta_list_.size();
    /* 写入记录数量 */
    data.insert(data.end(), 
        reinterpret_cast<const uint8_t*>(&record_count),
        reinterpret_cast<const uint8_t*>(&record_count) + sizeof(record_count));
    
    for (const auto& wifi : m_wifi_sta_list_) {
        /* 写入记录 */
        std::vector<uint8_t> wifi_data = serializeWifiStaInfo(wifi);
        if (wifi_data.empty()) {
            ESP_LOGE(TAG, "Failed to serialize wifi info");
            return ESP_ERR_INVALID_STATE;
        }
        data.insert(data.end(), wifi_data.begin(), wifi_data.end());
    }

    /* 写入数据 */
    esp_err_t ret = nvsSetBlob(WIFI_KEY, data.data(), data.size());
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save wifi records: %s", esp_err_to_name(ret));
        return ret;
    }

    // 提交更改
    ret = nvsCommit();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to commit changes: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ESP_LOGI(TAG, "Successfully saved %lu wifi records", record_count);
    return ESP_OK;
}

esp_err_t wifiStorage::loadWifiStaInfo()
{
    size_t required_size = 0;
    /* 读取数据大小 */
    esp_err_t ret = nvsGetBlob(WIFI_KEY, nullptr, &required_size);
    if (ret == ESP_ERR_NVS_NOT_FOUND) {
        // 如果key不存在,返回成功但数据为空
        ESP_LOGW(TAG, "wifi key not found in nvs");
        m_wifi_sta_info_count_ = 0;
        m_wifi_sta_list_.clear();
        return ESP_OK;
    } else if (ret != ESP_OK) {
        ESP_LOGE(TAG, "wifi info load failed: %s", esp_err_to_name(ret));
        return ret;
    }

    if (required_size == 0) {
        ESP_LOGW(TAG, "wifi info size is 0");
        m_wifi_sta_info_count_ = 0;
        m_wifi_sta_list_.clear();
        return ESP_OK;
    }

    std::vector<uint8_t> data(required_size);
    /* 读取数据 */
    ret = nvsGetBlob(WIFI_KEY, data.data(), &required_size);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "wifi info load failed: %s", esp_err_to_name(ret));
        return ret;
    }

    if (required_size < sizeof(uint32_t)) {
        ESP_LOGE(TAG, "invalid data size: %d", required_size);
        return ESP_ERR_INVALID_SIZE;
    }

    size_t offset = 0;
    /* 读取记录数量 */
    uint32_t record_count = 0;
    memcpy(&record_count, data.data() + offset, sizeof(record_count));
    offset += sizeof(record_count);

    /* 检查记录数量合法性 */
    if (record_count > 10) {
        ESP_LOGE(TAG, "invalid record count: %lu", record_count);
        return ESP_ERR_INVALID_SIZE;
    }

    /* 记录数量 */
    m_wifi_sta_info_count_ = record_count;    

    /* 清空旧数据 */
    m_wifi_sta_list_.clear();

    /* 读取记录 */
    for (uint32_t i = 0; i < record_count; i++) {
        wifiStaInfo wifi;
        ret = deserializeWifiStaInfo(data, offset, wifi);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "wifi info deserialize failed: %s", esp_err_to_name(ret));
            return ret;
        }
        m_wifi_sta_list_.push_back(wifi);
    }

    ESP_LOGI(TAG, "Successfully loaded %lus wifi records", record_count);
    return ESP_OK;
}

esp_err_t wifiStorage::deleteWifiStaInfo(const std::string& ssid)
{
    // 检查参数合法性
    if (ssid.empty()) {
        ESP_LOGE(TAG, "ssid is empty");
        return ESP_ERR_INVALID_ARG;
    }

    // 检查是否初始化
    if (!m_is_initialized_) {
        ESP_LOGE(TAG, "wifi_storage not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    // 查找要删除的WiFi记录
    auto it = std::find_if(m_wifi_sta_list_.begin(), m_wifi_sta_list_.end(),
        [&ssid](const wifiStaInfo& wifi) {
            return wifi.ssid == ssid;
        });

    // 如果找到记录则删除并保存
    if (it != m_wifi_sta_list_.end()) {
        ESP_LOGI(TAG, "Deleting wifi record: %s", ssid.c_str());
        m_wifi_sta_list_.erase(it);
        m_wifi_sta_info_count_--;
        
        esp_err_t ret = saveWifiStaInfo();
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to save wifi records after deletion: %s", esp_err_to_name(ret));
            return ret;
        }
        return ESP_OK;
    }

    ESP_LOGW(TAG, "wifi record not found: %s", ssid.c_str());
    return ESP_ERR_NOT_FOUND;
}

esp_err_t wifiStorage::clearAllWifiStaInfo()
{
    // 检查是否初始化
    if (!m_is_initialized_) {
        ESP_LOGE(TAG, "wifi_storage not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    // 清空内存中的WiFi列表
    m_wifi_sta_list_.clear();
    m_wifi_sta_info_count_ = 0;

    // 删除NVS中的WiFi数据
    esp_err_t ret = nvsEraseKey("wifi");
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "clear all wifi sta info failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // 提交NVS更改
    ret = nvsCommit();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to commit changes: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "Successfully cleared all wifi records");
    return ESP_OK;
}

esp_err_t wifiStorage::addWifiStaInfo(const wifiStaInfo& wifi)
{
    if (wifi.ssid.empty()) {
        ESP_LOGE(TAG, "ssid is empty");
        return ESP_ERR_INVALID_ARG;
    }

    if (wifi.ssid.length() > 32) {
        ESP_LOGE(TAG, "ssid length exceeds 32 bytes");
        return ESP_ERR_INVALID_ARG;
    }

    if (wifi.password.length() > 64) {
        ESP_LOGE(TAG, "password length exceeds 64 bytes");
        return ESP_ERR_INVALID_ARG;
    }

    auto it = std::find_if(m_wifi_sta_list_.begin(), m_wifi_sta_list_.end(),
        [&wifi](const wifiStaInfo& existing) {
            return existing.ssid == wifi.ssid;
        });

    if (m_wifi_sta_list_.size() >= WIFI_STA_INFO_MAX_COUNT) {
        ESP_LOGW(TAG, "SSID list is full, pop one");
        m_wifi_sta_list_.pop_back();
    }

    /* 检查是否存在 */
    if (it != m_wifi_sta_list_.end()) {
        ESP_LOGW(TAG, "SSID already exists, update password");
        it->password = wifi.password;
    } else {

        /* 检查是否已满 */
        if (m_wifi_sta_info_count_ >= WIFI_STA_INFO_MAX_COUNT) {
            ESP_LOGW(TAG, "SSID list is full, pop one");
            /* 弹出最后一个元素 */ 
            m_wifi_sta_list_.pop_back();
        }

        /* 插入新元素(头部插入) */
        m_wifi_sta_list_.insert(m_wifi_sta_list_.begin(), wifi);
        m_wifi_sta_info_count_++;
    }
        
    esp_err_t ret = saveWifiStaInfo();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "wifi sta info save failed: %s", esp_err_to_name(ret));
        return ret;
    }

    return ESP_OK;
}

std::vector<uint8_t> wifiStorage::serializeWifiStaInfo(const wifiStaInfo& wifi) const
{
    std::vector<uint8_t> data;

    uint16_t ssid_len = wifi.ssid.length();
    /* 写入ssid长度 */
    data.insert(data.end(), reinterpret_cast<const uint8_t*>(&ssid_len), 
        reinterpret_cast<const uint8_t*>(&ssid_len) + sizeof(ssid_len));
    /* 写入ssid */
    data.insert(data.end(), wifi.ssid.begin(), wifi.ssid.end());
    
    uint16_t password_len = wifi.password.length();
    /* 写入密码长度 */
    data.insert(data.end(), reinterpret_cast<const uint8_t*>(&password_len), 
        reinterpret_cast<const uint8_t*>(&password_len) + sizeof(password_len));
    /* 写入密码 */
    data.insert(data.end(), wifi.password.begin(), wifi.password.end());

    return data;
}

esp_err_t wifiStorage::deserializeWifiStaInfo(const std::vector<uint8_t>& data, size_t& offset, wifiStaInfo& wifi) const 
{
    wifi = wifiStaInfo();

    if (offset + sizeof(uint16_t) > data.size()) {
        ESP_LOGE(TAG, "invalid data: insufficient space for ssid length");
        return ESP_ERR_INVALID_SIZE;
    }
    
    uint16_t ssid_len = 0;
    /* 读取ssid长度 */
    memcpy(&ssid_len, data.data() + offset, sizeof(ssid_len));
    offset += sizeof(ssid_len);
    
    if (ssid_len > 32) {
        ESP_LOGE(TAG, "invalid ssid length: %u", ssid_len);
        return ESP_ERR_INVALID_SIZE;
    }
    
    if (offset + ssid_len > data.size()) {
        ESP_LOGE(TAG, "invalid data: insufficient space for ssid content");
        return ESP_ERR_INVALID_SIZE;
    }
    
    if (ssid_len > 0) {
        /* 读取ssid */
        wifi.ssid = std::string(reinterpret_cast<const char*>(data.data() + offset), ssid_len);
        offset += ssid_len;
    }
    
    if (offset + sizeof(uint16_t) > data.size()) {
        ESP_LOGE(TAG, "invalid data: insufficient space for password length");
        return ESP_ERR_INVALID_SIZE;
    }
    
    uint16_t password_len = 0;
    /* 读取密码长度 */
    memcpy(&password_len, data.data() + offset, sizeof(password_len));
    offset += sizeof(password_len);
    
    if (password_len > 64) {
        ESP_LOGE(TAG, "invalid password length: %u", password_len);
        return ESP_ERR_INVALID_SIZE;
    }
    
    if (offset + password_len > data.size()) {
        ESP_LOGE(TAG, "invalid data: insufficient space for password content");
        return ESP_ERR_INVALID_SIZE;
    }
    
    if (password_len > 0) {
        /* 读取密码 */
        wifi.password = std::string(reinterpret_cast<const char*>(data.data() + offset), password_len);
        offset += password_len;
    }

    return ESP_OK;
}


