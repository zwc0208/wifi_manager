#include <algorithm>
#include <cstring>
#include "wifiScan.h"
#include <esp_log.h>
#include <esp_err.h>


const char* TAG = "wifiScan";

wifiScan::wifiScan()
    : m_scan_timer_(nullptr)
    ,  m_is_initialized_(false)
    ,  m_is_scanning_(false)
    ,  m_scan_interval_ms_(10000)
{
}

wifiScan::~wifiScan()
{
}

esp_err_t wifiScan::init()
{
    if (m_is_initialized_) {
        ESP_LOGE(TAG, "wifiScan already initialized");
        return ESP_ERR_INVALID_STATE;
    }

    esp_timer_create_args_t timer_args = {
        .callback = [](void* arg) {
            wifiScan* this_ = static_cast<wifiScan*>(arg);
            this_->startScan();
        },
        .arg = this,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "wifi_scan_timer",
        .skip_unhandled_events = true
    };

    esp_err_t ret = esp_timer_create(&timer_args, &m_scan_timer_);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to create wifi scan timer: %s", esp_err_to_name(ret));
        return ret;
    }
    m_is_initialized_ = true;

    return ret;
}

esp_err_t wifiScan::start()
{
    if (!m_is_initialized_) {
        ESP_LOGE(TAG, "wifiScan not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t ret = esp_timer_start_periodic(m_scan_timer_, m_scan_interval_ms_);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start wifi scan timer: %s", esp_err_to_name(ret));
        return ret;
    }

    return ret;
}

esp_err_t wifiScan::stop()
{
    if (!m_is_initialized_) {
        ESP_LOGE(TAG, "wifiScan not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    if (m_is_scanning_) {
        stopScan();
    }

    esp_timer_stop(m_scan_timer_);
    esp_timer_delete(m_scan_timer_);
    m_scan_timer_ = nullptr;
    m_is_initialized_ = false;

    return ESP_OK;
}

void wifiScan::startScan()
{
    if (m_is_scanning_) {
        return;
    }
    esp_wifi_scan_start(nullptr, false);
}

void wifiScan::stopScan()
{
    if (!m_is_scanning_) {
        return;
    }
    esp_wifi_scan_stop();
    m_is_scanning_ = false;
}

esp_err_t wifiScan::setScanInterval(uint32_t interval_ms)
{
    if (!m_is_initialized_) {
        ESP_LOGE(TAG, "wifiScan not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    m_scan_interval_ms_ = interval_ms;

    if (m_is_initialized_ && !m_is_scanning_) {
        esp_timer_stop(m_scan_timer_);
        esp_timer_start_periodic(m_scan_timer_, m_scan_interval_ms_);
    }

    return ESP_OK;
}

uint32_t wifiScan::getScanInterval()
{
    return m_scan_interval_ms_;
}

esp_err_t wifiScan::wifiScanResult()
{
    uint16_t ap_count = 0;

    // 获取扫描到的AP数量
    esp_err_t ret = esp_wifi_scan_get_ap_num(&ap_count);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to get AP count: %s", esp_err_to_name(ret));
        return ret;
    }

    if (ap_count == 0) {
        ESP_LOGI(TAG, "No AP records found");
        return ESP_OK;
    }

    // 使用vector存储AP记录,预分配空间避免重新分配
    std::vector<wifi_ap_record_t> ap_records;
    ap_records.reserve(ap_count);
    ap_records.resize(ap_count);


    // 获取扫描记录
    ret = esp_wifi_scan_get_ap_records(&ap_count, ap_records.data());
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to get AP records: %s", esp_err_to_name(ret));
        return ret;
    }

    std::sort(ap_records.begin(), ap_records.end(), [](const wifi_ap_record_t& a, const wifi_ap_record_t& b) {
        return a.rssi > b.rssi;
    });

    m_wifi_ap_list_.clear();
    m_wifi_ap_list_.reserve(ap_count);

    for (int i = 0; i < ap_count; i++) {
        wifiApInfo info;
        info.ssid = reinterpret_cast<char*>(ap_records[i].ssid);
        info.channel = ap_records[i].primary;
        info.rssi = ap_records[i].rssi;
        info.authmode = ap_records[i].authmode;
        std::memcpy(info.bssid, ap_records[i].bssid, sizeof(info.bssid));
        m_wifi_ap_list_.push_back(info);
    }

    ESP_LOGI(TAG, "Successfully scanned %d APs", ap_count);

    return ESP_OK;
}

void wifiScan::getScanResults(std::vector<wifiApInfo>& results)
{
    results = m_wifi_ap_list_;
}

