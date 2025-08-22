#include "dnsServer.h"
#include <lwip/sockets.h>
#include <lwip/netdb.h>
#include <esp_log.h>

const char *dnsServer::TAG = "dnsServer";


dnsServer::dnsServer() 
    : m_socket_fd_(-1)
    , m_task_handle_(nullptr)
    , m_is_initialized_(false)
{
  
    m_config_.port = 53;
    m_config_.gateway_ip.addr = ESP_IP4TOADDR(192, 168, 4, 1);
    m_config_.ttl = 300;
}

dnsServer::~dnsServer()
{
    stop();
}

esp_err_t dnsServer::init(const dns_server_config_t &config)
{
    if (m_is_initialized_) {
        ESP_LOGE(TAG, "dns server already initialized");
        return ESP_ERR_INVALID_STATE;
    }

    m_config_ = config;
    
    if (m_config_.port == 0) {
        m_config_.port = 53;
    }
    if (m_config_.ttl == 0) {
        m_config_.ttl = 300;
    }
    
    m_is_initialized_ = true;
    
    ESP_LOGI(TAG, "dns server initialized, port: %d, ttl: %lu", m_config_.port, m_config_.ttl);
    
    return ESP_OK;
}

esp_err_t dnsServer::start()
{
    if (!m_is_initialized_) {
        ESP_LOGE(TAG, "dns server not initialized");
        return ESP_ERR_INVALID_STATE;
    }
    
    m_socket_fd_ = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (m_socket_fd_ < 0) {
        ESP_LOGE(TAG, "create socket failed");
        return ESP_FAIL;
    }
    
    /* 
     * 设置套接字选项
     * 设置 SO_REUSEADDR 选项以允许端口重用
     * 这允许新套接字立即绑定到相同的端口
     * 即使之前的套接字仍处于 TIME_WAIT 状态
    */
    int reuse = 1;
    if (setsockopt(m_socket_fd_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        ESP_LOGW(TAG, "set SO_REUSEADDR failed");
    }
    
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(m_config_.port);
    
    if (bind(m_socket_fd_, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        ESP_LOGE(TAG, "bind port %d failed", m_config_.port);
        close(m_socket_fd_);
        m_socket_fd_ = -1;
        return ESP_FAIL;
    }
    
    /* 
     * 设置套接字选项
     * 设置 SO_REUSEPORT 选项以允许端口重用
     * 这允许新套接字立即绑定到相同的端口
     * 即使之前的套接字仍处于 TIME_WAIT 状态
    */
    if (setsockopt(m_socket_fd_, SOL_SOCKET, SO_REUSEPORT, &reuse, sizeof(reuse)) < 0) {
        ESP_LOGW(TAG, "set SO_REUSEPORT failed");
    }

    xTaskCreate([](void* arg) {
        dnsServer* dns = static_cast<dnsServer*>(arg);
        dns->run();
        }, "dns_server", 4096, this, 5, &m_task_handle_);

    return ESP_OK;
}

esp_err_t dnsServer::stop()
{
    if (eTaskGetState(m_task_handle_) != eDeleted) {
        vTaskDelete(m_task_handle_);
    }
    
    m_task_handle_ = nullptr;

    if (m_socket_fd_ >= 0) {
        close(m_socket_fd_);
        m_socket_fd_ = -1;
    }

    ESP_LOGI(TAG, "stop dns server...");

    return ESP_OK;
}

void dnsServer::run()
{
    char buffer[512];
    
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_addr_len = sizeof(client_addr);
        
        struct timeval timeout;
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;
        setsockopt(m_socket_fd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        
        int len = recvfrom(m_socket_fd_, buffer, sizeof(buffer), 0, 
                          (struct sockaddr *)&client_addr, &client_addr_len);
        
        if (len < 0) {
            ESP_LOGE(TAG, "recv dns query failed, errno=%d", errno);
            continue;
        }
        
        int response_len = processDnsQuery(buffer, len, client_addr);
        if (response_len > 0) {
            int sent = sendto(m_socket_fd_, buffer, response_len, 0, 
                             (struct sockaddr *)&client_addr, client_addr_len);
            
            if (sent < 0) {
                ESP_LOGE(TAG, "send dns response failed, errno=%d", errno);
            } else {
                ESP_LOGD(TAG, "send dns response success, pointing to IP: " IPSTR, 
                        IP2STR(&m_config_.gateway_ip));
            }
        }
    }

    vTaskDelete(nullptr);
}

int dnsServer::processDnsQuery(char *buffer, int len, const struct sockaddr_in &client_addr)
{
    ESP_LOGD(TAG, "recv dns query, len: %d", len);
    
    // 构造DNS响应数据包
    // 设置DNS响应头部标志
    buffer[2] |= 0x80;  // QR=1 (响应)
    buffer[3] |= 0x80;  // RA=1 (支持递归)
    buffer[7] = 1;      // ANCOUNT=1 (应答记录数 = 1)
    
    // 添加应答记录
    // 名称指针(2字节): 0xC00C 指向请求中的域名
    memcpy(&buffer[len], "\xc0\x0c", 2);
    len += 2;
    
    // 应答记录的固定字段(10字节):
    // 类型: 0x0001 (A记录)
    // 类: 0x0001 (IN)
    // TTL: 配置的TTL值
    // 数据长度: 0x0004 (4字节IP地址)
    buffer[len++] = 0x00;
    buffer[len++] = 0x01;  // 类型: A
    buffer[len++] = 0x00;
    buffer[len++] = 0x01;  // 类: IN
    
    // TTL (4字节)
    uint32_t ttl = htonl(m_config_.ttl);
    memcpy(&buffer[len], &ttl, 4);
    len += 4;
    
    buffer[len++] = 0x00;
    buffer[len++] = 0x04;  // 数据长度: 4
    
    // 响应IP地址(4字节): 将所有域名解析到网关IP
    memcpy(&buffer[len], &m_config_.gateway_ip.addr, 4);
    len += 4;
    
    return len;
}

const dns_server_config_t& dnsServer::getConfig() const
{
    return m_config_;
}

void dnsServer::setGatewayIp(const esp_ip4_addr_t& gateway_ip)
{
    m_config_.gateway_ip = gateway_ip;
    ESP_LOGI(TAG, " set gateway ip to: " IPSTR, IP2STR(&m_config_.gateway_ip));
}

void dnsServer::setTtl(uint32_t ttl)
{
    m_config_.ttl = ttl;
    ESP_LOGI(TAG, "update ttl to: %lu sec", m_config_.ttl);
}