#ifndef __WIFI_SCAN_H__
#define __WIFI_SCAN_H__
#include <string>
#include <vector>
#include <functional>
#include <esp_wifi.h>
#include <esp_timer.h>


struct wifiApInfo {
    std::string ssid;
    uint8_t bssid[6];
    int8_t rssi;
    wifi_auth_mode_t authmode;
    uint8_t channel;
};

/**
 * @brief WiFi AP扫描类
 */
class wifiScan {

public:
    wifiScan();
    ~wifiScan();

    /**
     * @brief 初始化WiFi扫描器
     * @return esp_err_t 错误码
     */
    esp_err_t init();

    /**
     * @brief 开始wifi定时扫描
     * @param config 扫描配置
     * @return esp_err_t 错误码
     */
    esp_err_t start();

    /**
     * @brief 停止wifi定时扫描
     * @return esp_err_t 错误码
     */
    esp_err_t stop();

    /**
     * @brief 开始wifi扫描
     */
    void startScan();

    /**
     * @brief 停止wifi扫描
     */
    void stopScan();

    /**
     * @brief 设置wifi扫描间隔时间
     * @param interval_ms 扫描间隔时间(毫秒)
     * @return esp_err_t 错误码
     */
    esp_err_t setScanInterval(uint32_t interval_ms);

    /**
     * @brief 获取wifi扫描间隔时间
     * @return uint32_t 扫描间隔时间(毫秒)
     */
    uint32_t getScanInterval();

    /**
     * @brief 处理wifi扫描结果
     * @return esp_err_t 错误码
     */ 
    esp_err_t wifiScanResult();

    /**
     * @brief 获取扫描结果
     * @param results 扫描结果容器
     */
    void getScanResults(std::vector<wifiApInfo>& results);


private:    
    static const char *TAG;                     /**< 日志标签 */

    esp_timer_handle_t m_scan_timer_;           /**< WiFi扫描定时器句柄 */
    bool m_is_initialized_;                     /**< 初始化标志 */
    bool m_is_scanning_;                        /**< 扫描标志 */
    int m_scan_interval_ms_;                    /**< 扫描间隔时间(毫秒) */

    std::vector<wifiApInfo> m_wifi_ap_list_;    /**< WiFi AP列表 */

};


#endif /* __WIFI_SCAN_H__ */


