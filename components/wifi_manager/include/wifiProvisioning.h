#ifndef __WIFI_PROVISIONING_H__
#define __WIFI_PROVISIONING_H__

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/event_groups.h>

#include <cstring>
#include <esp_wifi.h>




class wifiProvisioning
{
public:
    wifiProvisioning();
    ~wifiProvisioning();

private:
    static void wifiEventHandler(void* arg, esp_event_base_t base, int32_t id, void* data);
    static void ipEventHandler(void* arg, esp_event_base_t base, int32_t id, void* data);
private:

    EventGroupHandle_t m_wifi_event_group_;

    std::string m_ssid_;
    std::string m_password_;
    uint8_t m_wifi_reconnect_count_;
    
    esp_event_handler_instance_t m_wifi_event_instance_;    /**< WiFi事件实例 */
    esp_event_handler_instance_t m_ip_event_instance_;      /**< IP事件实例 */



};

#endif /* __WIFI_PROVISIONING_H__ */


