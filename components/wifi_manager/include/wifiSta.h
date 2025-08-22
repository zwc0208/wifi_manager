#ifndef __WIFI_STA_H__
#define __WIFI_STA_H__
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/event_groups.h>
#include <esp_event.h>
#include "wifiStorage.h"

#include <esp_err.h>

class wifiSta
{
public:
    wifiSta();
    ~wifiSta();

    /**
     * @brief 启动WiFi
     * @return void
     */
    void start();

    /**
     * @brief 停止WiFi
     * @return void
     */
    void stop();

    /**
     * @brief 连接WiFi
     * @param ssid WiFi SSID
     * @param password WiFi 密码
     * @return bool 连接成功返回true，否则返回false
     */
    bool connect(const std::string& ssid, const std::string& password);

    /**
     * @brief 自动连接WiFi
     * @return bool 自动连接成功返回true，否则返回false
     */
    bool autoConnect();

private:
    static void wifiEventHandler(void* arg, esp_event_base_t base, int32_t id, void* data);
    static void ipEventHandler(void* arg, esp_event_base_t base, int32_t id, void* data);

private:
    static const char *TAG;                                 /**< 日志标签 */

    esp_event_handler_instance_t m_wifi_event_instance_;    /**< WiFi事件实例 */
    esp_event_handler_instance_t m_ip_event_instance_;      /**< IP事件实例 */
    
    uint8_t m_wifi_reconnect_count_ = 0;                        /**< WiFi重连次数 */
    EventGroupHandle_t m_wifi_event_group_;                 /**< WiFi事件组 */

    std::vector<wifiStaInfo> m_wifi_sta_list_;              /**< WiFi STA信息列表 */

    std::string m_ssid_;                                      /**< WiFi SSID */
    std::string m_password_;                                  /**< WiFi 密码 */
};


#endif /* __WIFI_STA_H__ */


