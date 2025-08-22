#include "wifi_prov_web.h"
#include <esp_log.h>
#include <esp_wifi.h>
#include <esp_netif.h>
#include <sstream>
#include <algorithm>

// HTML页面模板
const char* wifiProvWeb::HTML_PAGE = R"(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>WiFi配网</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 40px; background-color: #f5f5f5; }
        .container { max-width: 400px; margin: 0 auto; background: white; padding: 30px; border-radius: 10px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }
        h1 { color: #333; text-align: center; margin-bottom: 30px; }
        .form-group { margin-bottom: 20px; }
        label { display: block; margin-bottom: 5px; color: #555; font-weight: bold; }
        input[type="text"], input[type="password"] { width: 100%; padding: 12px; border: 1px solid #ddd; border-radius: 5px; box-sizing: border-box; }
        button { width: 100%; padding: 12px; background-color: #007bff; color: white; border: none; border-radius: 5px; cursor: pointer; font-size: 16px; }
        button:hover { background-color: #0056b3; }
        .status { margin-top: 20px; padding: 10px; border-radius: 5px; text-align: center; }
        .success { background-color: #d4edda; color: #155724; border: 1px solid #c3e6cb; }
        .error { background-color: #f8d7da; color: #721c24; border: 1px solid #f5c6cb; }
        .info { background-color: #d1ecf1; color: #0c5460; border: 1px solid #bee5eb; }
    </style>
</head>
<body>
    <div class="container">
        <h1>WiFi配网</h1>
        <form id="wifiForm">
            <div class="form-group">
                <label for="ssid">WiFi名称 (SSID):</label>
                <input type="text" id="ssid" name="ssid" required maxlength="32">
            </div>
            <div class="form-group">
                <label for="password">WiFi密码:</label>
                <input type="password" id="password" name="password" maxlength="64">
            </div>
            <button type="submit">连接WiFi</button>
        </form>
        <div id="status" class="status" style="display: none;"></div>
    </div>
    
    <script>
        document.getElementById('wifiForm').addEventListener('submit', function(e) {
            e.preventDefault();
            
            const ssid = document.getElementById('ssid').value;
            const password = document.getElementById('password').value;
            const statusDiv = document.getElementById('status');
            
            if (!ssid.trim()) {
                showStatus('请输入WiFi名称', 'error');
                return;
            }
            
            showStatus('正在连接WiFi...', 'info');
            
            fetch('/wifi-config', {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/x-www-form-urlencoded',
                },
                body: 'ssid=' + encodeURIComponent(ssid) + '&password=' + encodeURIComponent(password)
            })
            .then(response => response.json())
            .then(data => {
                if (data.success) {
                    showStatus('WiFi配置成功！设备将重启并连接到新网络。', 'success');
                    setTimeout(() => {
                        checkStatus();
                    }, 3000);
                } else {
                    showStatus('配置失败: ' + (data.message || '未知错误'), 'error');
                }
            })
            .catch(error => {
                showStatus('网络错误: ' + error.message, 'error');
            });
        });
        
        function showStatus(message, type) {
            const statusDiv = document.getElementById('status');
            statusDiv.textContent = message;
            statusDiv.className = 'status ' + type;
            statusDiv.style.display = 'block';
        }
        
        function checkStatus() {
            fetch('/status')
            .then(response => response.json())
            .then(data => {
                showStatus('当前状态: ' + data.state_name, 'info');
            })
            .catch(error => {
                showStatus('无法获取状态', 'error');
            });
        }
        
        // 页面加载时检查状态
        window.onload = function() {
            checkStatus();
        };
    </script>
</body>
</html>
)";

wifiProvWeb::wifiProvWeb(uint16_t port)
    : wifiProvisioning(PROV_MODE_WEB)
    , m_port_(port)
    , m_server_(nullptr)
    , m_running_(false)
{
    ESP_LOGI(TAG, "Web provisioning initialized on port %d", port);
}

wifiProvWeb::~wifiProvWeb()
{
    stop();
}

esp_err_t wifiProvWeb::start()
{
    if (m_running_) {
        ESP_LOGW(TAG, "Web provisioning already running");
        return ESP_OK;
    }
    
    updateState(PROV_STATE_STARTING, "Starting web provisioning");
    
    esp_err_t ret = startHttpServer();
    if (ret != ESP_OK) {
        updateState(PROV_STATE_FAILED, "Failed to start HTTP server");
        return ret;
    }
    
    m_running_ = true;
    updateState(PROV_STATE_STARTED, "Web provisioning started on port " + std::to_string(m_port_));
    
    ESP_LOGI(TAG, "Web provisioning started successfully");
    ESP_LOGI(TAG, "Open http://192.168.4.1:%d in your browser", m_port_);
    
    return ESP_OK;
}

esp_err_t wifiProvWeb::stop()
{
    if (!m_running_) {
        return ESP_OK;
    }
    
    esp_err_t ret = stopHttpServer();
    m_running_ = false;
    updateState(PROV_STATE_STOPPED, "Web provisioning stopped");
    
    ESP_LOGI(TAG, "Web provisioning stopped");
    return ret;
}

bool wifiProvWeb::isRunning() const
{
    return m_running_;
}

void wifiProvWeb::setPort(uint16_t port)
{
    if (m_running_) {
        ESP_LOGW(TAG, "Cannot change port while server is running");
        return;
    }
    m_port_ = port;
}

uint16_t wifiProvWeb::getPort() const
{
    return m_port_;
}

std::string wifiProvWeb::getProvisioningUrl() const
{
    return "http://192.168.4.1:" + std::to_string(m_port_);
}

esp_err_t wifiProvWeb::startHttpServer()
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = m_port_;
    config.max_open_sockets = 7;
    config.max_uri_handlers = 8;
    
    esp_err_t ret = httpd_start(&m_server_, &config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start HTTP server: %s", esp_err_to_name(ret));
        return ret;
    }
    
    return registerHandlers();
}

esp_err_t wifiProvWeb::stopHttpServer()
{
    if (m_server_) {
        esp_err_t ret = httpd_stop(m_server_);
        m_server_ = nullptr;
        return ret;
    }
    return ESP_OK;
}

esp_err_t wifiProvWeb::registerHandlers()
{
    // 根页面处理程序
    httpd_uri_t root_uri = {
        .uri = "/",
        .method = HTTP_GET,
        .handler = rootHandler,
        .user_ctx = this
    };
    httpd_register_uri_handler(m_server_, &root_uri);
    
    // WiFi配置处理程序
    httpd_uri_t wifi_config_uri = {
        .uri = "/wifi-config",
        .method = HTTP_POST,
        .handler = wifiConfigHandler,
        .user_ctx = this
    };
    httpd_register_uri_handler(m_server_, &wifi_config_uri);
    
    // 状态查询处理程序
    httpd_uri_t status_uri = {
        .uri = "/status",
        .method = HTTP_GET,
        .handler = statusHandler,
        .user_ctx = this
    };
    httpd_register_uri_handler(m_server_, &status_uri);
    
    return ESP_OK;
}

esp_err_t wifiProvWeb::rootHandler(httpd_req_t *req)
{
    wifiProvWeb* self = static_cast<wifiProvWeb*>(req->user_ctx);
    
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, HTML_PAGE, HTTPD_RESP_USE_STRLEN);
    
    return ESP_OK;
}

esp_err_t wifiProvWeb::wifiConfigHandler(httpd_req_t *req)
{
    wifiProvWeb* self = static_cast<wifiProvWeb*>(req->user_ctx);
    
    // 读取POST数据
    char content[512];
    size_t recv_size = std::min(req->content_len, sizeof(content) - 1);
    
    int ret = httpd_req_recv(req, content, recv_size);
    if (ret <= 0) {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);
        }
        return ESP_FAIL;
    }
    content[ret] = '\0';
    
    // 解析WiFi配置
    wifi_credentials_t credentials;
    if (!self->parseWifiConfig(std::string(content), credentials)) {
        httpd_resp_set_type(req, "application/json");
        httpd_resp_send(req, "{\"success\": false, \"message\": \"Invalid data format\"}", HTTPD_RESP_USE_STRLEN);
        return ESP_OK;
    }
    
    // 处理WiFi凭据
    esp_err_t err = self->handleCredentials(credentials);
    
    // 发送响应
    httpd_resp_set_type(req, "application/json");
    if (err == ESP_OK) {
        httpd_resp_send(req, "{\"success\": true, \"message\": \"WiFi configuration received\"}", HTTPD_RESP_USE_STRLEN);
    } else {
        std::string response = "{\"success\": false, \"message\": \"" + std::string(esp_err_to_name(err)) + "\"}";
        httpd_resp_send(req, response.c_str(), HTTPD_RESP_USE_STRLEN);
    }
    
    return ESP_OK;
}

esp_err_t wifiProvWeb::statusHandler(httpd_req_t *req)
{
    wifiProvWeb* self = static_cast<wifiProvWeb*>(req->user_ctx);
    
    wifi_prov_state_t state = self->getState();
    const char* state_names[] = {
        "空闲", "启动中", "已启动", "已接收凭据", "连接中", "成功", "失败", "已停止"
    };
    
    std::string response = "{\"state\": " + std::to_string(state) + 
                          ", \"state_name\": \"" + state_names[state] + 
                          "\", \"device_name\": \"" + self->getDeviceName() + "\"}";
    
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, response.c_str(), HTTPD_RESP_USE_STRLEN);
    
    return ESP_OK;
}

bool wifiProvWeb::parseWifiConfig(const std::string& data, wifi_credentials_t& credentials) const
{
    // 简单的URL解码和参数解析
    std::istringstream iss(data);
    std::string token;
    
    while (std::getline(iss, token, '&')) {
        size_t pos = token.find('=');
        if (pos == std::string::npos) continue;
        
        std::string key = token.substr(0, pos);
        std::string value = token.substr(pos + 1);
        
        // URL解码
        std::string decoded_value;
        for (size_t i = 0; i < value.length(); ++i) {
            if (value[i] == '%' && i + 2 < value.length()) {
                int hex_value;
                std::istringstream hex_stream(value.substr(i + 1, 2));
                hex_stream >> std::hex >> hex_value;
                decoded_value += static_cast<char>(hex_value);
                i += 2;
            } else if (value[i] == '+') {
                decoded_value += ' ';
            } else {
                decoded_value += value[i];
            }
        }
        
        if (key == "ssid") {
            credentials.ssid = decoded_value;
        } else if (key == "password") {
            credentials.password = decoded_value;
        }
    }
    
    return !credentials.ssid.empty();
}