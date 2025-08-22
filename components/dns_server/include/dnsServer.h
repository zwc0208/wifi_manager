#ifndef __DNS_SERVER_H__
#define __DNS_SERVER_H__
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <string.h>
#include <lwip/sockets.h>
#include <lwip/netdb.h>
#include <esp_netif_ip_addr.h>
#include <esp_err.h>

#define DNS_SERVER_DEFAULT_CONFIG() { \
    .port = 53, \
    .ttl = 300 \
    .gateway_ip = {0}, \
}

/**
 * @brief DNS服务器配置结构体
 */
typedef struct {
    uint16_t port;              /**< DNS服务器端口，默认53 */
    uint32_t ttl;               /**< DNS记录TTL值，单位秒 */
    esp_ip4_addr_t gateway_ip;  /**< 网关IP地址，所有域名将解析到此IP */    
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
     * @brief 启动DNS服务器
     * 
     * @param config DNS服务器配置
     * @return bool 启动是否成功
     */
    bool start(dns_server_config_t config);
    
    /**
     * @brief 停止DNS服务器
     */
    void stop();

private:
    // 禁用拷贝构造和赋值操作
    dnsServer(const dnsServer&) = delete;
    dnsServer& operator=(const dnsServer&) = delete;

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

private:
    static const char *TAG;                 /**< 日志标签 */

    int m_socket_fd_ = -1;                  /**< UDP socket文件描述符 */
    dns_server_config_t m_dns_config_;      /**< DNS服务器配置 */
    TaskHandle_t m_task_handle_ = nullptr;  /**< DNS服务器任务句柄 */
    bool m_is_initialized_ = false;         /**< 初始化状态标志 */


    

    

};

#endif /* __DNS_SERVER_H__ */


