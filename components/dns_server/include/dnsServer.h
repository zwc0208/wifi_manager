#ifndef __DNS_SERVER_H__
#define __DNS_SERVER_H__
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <string.h>
#include <esp_netif_ip_addr.h>
#include <esp_err.h>

/**
 * @brief DNS服务器配置结构体
 */
typedef struct {
    uint16_t port;              /**< DNS服务器端口，默认53 */
    esp_ip4_addr_t gateway_ip;  /**< 网关IP地址，所有域名将解析到此IP */
    uint32_t ttl;               /**< DNS记录TTL值，单位秒 */
} dns_server_config_t;

/**
 * @brief DNS服务器C++类
 * 
 * 提供完整的DNS服务器功能，支持将所有域名查询重定向到指定的网关IP地址。
 * 特别适用于WiFi热点模式下的强制门户功能。
 */
class dnsServer {
public:
    /**
     * @brief 构造函数
     */
    dnsServer();
    
    /**
     * @brief 析构函数
     */
    ~dnsServer();
    
    /**
     * @brief 初始化DNS服务器
     * 
     * @param config DNS服务器配置
     * @return esp_err_t 
     *         - ESP_OK: 成功
     *         - ESP_ERR_INVALID_ARG: 参数无效
     *         - ESP_ERR_INVALID_STATE: 服务器已初始化
     */
    esp_err_t init(const dns_server_config_t &config);
    
    /**
     * @brief 启动DNS服务器
     * 
     * @return esp_err_t 
     *         - ESP_OK: 成功
     *         - ESP_ERR_INVALID_STATE: 服务器未初始化或已在运行
     *         - ESP_FAIL: 启动失败
     */
    esp_err_t start();
    
    /**
     * @brief 停止DNS服务器
     * 
     * @return esp_err_t 
     *         - ESP_OK: 成功
     *         - ESP_ERR_INVALID_STATE: 服务器未运行
     */
    esp_err_t stop();
    
    /**
     * @brief 获取当前配置
     * 
     * @return const dns_server_config_t& 配置引用
     */
    const dns_server_config_t& getConfig() const;
    
    /**
     * @brief 设置网关IP地址
     * 
     * @param gateway_ip 新的网关IP地址
     * @return esp_err_t 
     *         - ESP_OK: 成功
     *         - ESP_ERR_INVALID_STATE: 服务器正在运行时不能修改
     */
    void setGatewayIp(const esp_ip4_addr_t &gateway_ip);
    
    /**
     * @brief 设置TTL值
     * 
     * @param ttl 新的TTL值（秒）
     * @return esp_err_t 
     *         - ESP_OK: 成功
     *         - ESP_ERR_INVALID_STATE: 服务器正在运行时不能修改
     */
    void setTtl(uint32_t ttl);

private:
    static const char *TAG;                 /**< 日志标签 */
    
    dns_server_config_t m_config_;          /**< DNS服务器配置 */
    int m_socket_fd_;                       /**< UDP socket文件描述符 */
    TaskHandle_t m_task_handle_;            /**< DNS服务器任务句柄 */
    bool m_is_initialized_;                 /**< 初始化状态标志 */

    /**
     * @brief 处理DNS请求的主循环
     */
    void run();
    
    /**
     * @brief 处理单个DNS查询请求
     * 
     * @param buffer 请求/响应缓冲区
     * @param len 请求长度
     * @param client_addr 客户端地址
     * @return int 响应长度，-1表示错误
     */
    int processDnsQuery(char *buffer, int len, const struct sockaddr_in &client_addr);
    
    // 禁用拷贝构造和赋值操作
    dnsServer(const dnsServer&) = delete;
    dnsServer& operator=(const dnsServer&) = delete;
};

#endif /* __DNS_SERVER_H__ */


