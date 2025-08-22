#ifndef __WIFI_PROV_WEB_H__
#define __WIFI_PROV_WEB_H__

#include "wifi_provisioning.h"
#include <esp_http_server.h>

/**
 * @brief Web配网实现类
 * 
 * 继承自wifiProvisioning基类，实现基于HTTP服务器的WiFi配网功能。
 * 提供一个简单的Web界面供用户输入WiFi凭据。
 */
class wifiProvWeb : public wifiProvisioning
{
public:
    /**
     * @brief 构造函数
     * @param port HTTP服务器端口，默认80
     */
    explicit wifiProvWeb(uint16_t port = 80);
    
    /**
     * @brief 析构函数
     */
    virtual ~wifiProvWeb();

    /**
     * @brief 启动Web配网服务
     * @return esp_err_t 错误码
     */
    virtual esp_err_t start() override;

    /**
     * @brief 停止Web配网服务
     * @return esp_err_t 错误码
     */
    virtual esp_err_t stop() override;

    /**
     * @brief 检查Web配网服务是否正在运行
     * @return true 正在运行
     * @return false 未运行
     */
    virtual bool isRunning() const override;

    /**
     * @brief 设置HTTP服务器端口
     * @param port 端口号
     */
    void setPort(uint16_t port);

    /**
     * @brief 获取HTTP服务器端口
     * @return uint16_t 端口号
     */
    uint16_t getPort() const;

    /**
     * @brief 获取配网页面URL
     * @return std::string 配网页面URL
     */
    std::string getProvisioningUrl() const;

private:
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
     * @brief 生成配网页面HTML
     * @return std::string HTML内容
     */
    std::string generateProvisioningPage() const;

    /**
     * @brief 解析WiFi配置数据
     * @param data POST数据
     * @param credentials 输出的WiFi凭据
     * @return true 解析成功
     * @return false 解析失败
     */
    bool parseWifiConfig(const std::string& data, wifi_credentials_t& credentials) const;

private:
    uint16_t m_port_;                   /**< HTTP服务器端口 */
    httpd_handle_t m_server_;           /**< HTTP服务器句柄 */
    bool m_running_;                    /**< 运行状态 */
    
    static const char* HTML_PAGE;       /**< 配网页面HTML模板 */
};

#endif /* __WIFI_PROV_WEB_H__ */