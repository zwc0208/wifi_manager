#ifndef __WIFI_PROVISIONING_WEB_H__
#define __WIFI_PROVISIONING_WEB_H__

#include "wifiProvisioning.h"
#include <esp_http_server.h>
#include <esp_netif.h>
#include <esp_wifi.h>
#include <esp_event.h>
#include <string>

#define WEB_PROVISIONING_AP_CHANNEL 1
#define WEB_PROVISIONING_AP_MAX_CONN 4

class wifiProvisioningWeb : public wifiProvisioning {

public:
    wifiProvisioningWeb();
    ~wifiProvisioningWeb();
    
    /**
     * @brief 启动Web配网服务
     * @return esp_err_t 错误码
     */
    esp_err_t start() override;
    
    /**
     * @brief 停止Web配网服务
     * @return esp_err_t 错误码
     */
    esp_err_t stop() override;
    
    /**
     * @brief 检查配网服务是否正在运行
     * @return true 正在运行
     * @return false 未运行
     */
    bool isRunning() const override;
    
    /**
     * @brief 设置AP配置
     * @param ssid AP的SSID
     * @param password AP的密码
     */
    void setAPConfig(const std::string& ssid, const std::string& password);
    
    /**
     * @brief 获取配网页面URL
     * @return std::string 配网页面URL
     */
    std::string getProvisioningUrl() const;

private:
    static const char *TAG;                     /**< 日志标签 */
    
    /**
     * @brief WiFi事件处理函数
     */
    static void wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);
    
    /**
     * @brief 启动HTTP服务器
     * @return esp_err_t 错误码
     */
    esp_err_t startHttpServer();
    
    /**
     * @brief 停止HTTP服务器
     * @return esp_err_t 错误码
     */
    esp_err_t stopHttpServer();
    
    /**
     * @brief 注册HTTP处理程序
     * @return esp_err_t 错误码
     */
    esp_err_t registerHandlers();
    
    /**
     * @brief 根页面处理程序
     */
    static esp_err_t rootHandler(httpd_req_t *req);
    
    /**
     * @brief WiFi配置处理程序
     */
    static esp_err_t wifiConfigHandler(httpd_req_t *req);
    
    /**
     * @brief 状态查询处理程序
     */
    static esp_err_t statusHandler(httpd_req_t *req);
    
    /**
     * @brief 解析表单数据
     */
    bool parseFormData(const std::string& data, std::string& ssid, std::string& password);
    
    /**
     * @brief 验证WiFi连接
     */
    esp_err_t validateWifiConnection(const std::string& ssid, const std::string& password);
    
private:
    httpd_handle_t m_server_;                   /**< HTTP服务器句柄 */
    esp_netif_t* ap_netif_;                     /**< AP网络接口 */
    bool ap_started_;                           /**< AP是否已启动 */
    std::string ap_ssid_;                       /**< AP SSID */
    std::string ap_password_;                   /**< AP密码 */
    uint16_t m_port_;                           /**< HTTP服务器端口 */
    bool m_running_;                            /**< 服务是否运行中 */

    esp_netif_t* m_ap_netif_ = nullptr;

    httpd_handle_t server_ = NULL;
};

#endif /* __WIFI_PROVISIONING_WEB_H__ */


