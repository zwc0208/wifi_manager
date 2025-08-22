#include "wifiProvisioningWeb.h"
#include <esp_log.h>
#include <esp_err.h>
#include <cstring>
#include <sstream>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

const char *wifiProvisioningWeb::TAG = "wifiProvisioningWeb";

// HTML页面内容
static const char* html_page = R"(
<!DOCTYPE html>
<html>
<head>
    <title>WiFi配网</title>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <style>
        body { font-family: Arial, sans-serif; margin: 40px; background-color: #f5f5f5; }
        .container { max-width: 400px; margin: 0 auto; background: white; padding: 30px; border-radius: 10px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }
        h1 { color: #333; text-align: center; margin-bottom: 30px; }
        .form-group { margin-bottom: 20px; }
        label { display: block; margin-bottom: 5px; color: #555; font-weight: bold; }
        input[type="text"], input[type="password"] { width: 100%; padding: 10px; border: 1px solid #ddd; border-radius: 5px; box-sizing: border-box; }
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
        <h1>WiFi配网设置</h1>
        <form id="wifiForm" onsubmit="submitForm(event)">
            <div class="form-group">
                <label for="ssid">WiFi名称 (SSID):</label>
                <input type="text" id="ssid" name="ssid" required>
            </div>
            <div class="form-group">
                <label for="password">WiFi密码:</label>
                <input type="password" id="password" name="password" required>
            </div>
            <button type="submit">连接WiFi</button>
        </form>
        <div id="status" class="status" style="display: none;"></div>
    </div>

    <script>
        function submitForm(event) {
            event.preventDefault();
            
            const ssid = document.getElementById('ssid').value;
            const password = document.getElementById('password').value;
            const statusDiv = document.getElementById('status');
            
            if (!ssid || !password) {
                showStatus('请填写完整的WiFi信息', 'error');
                return;
            }
            
            showStatus('正在连接WiFi...', 'info');
            
            const formData = new FormData();
            formData.append('ssid', ssid);
            formData.append('password', password);
            
            fetch('/wifi-config', {
                method: 'POST',
                body: formData
            })
            .then(response => response.text())
            .then(data => {
                if (data.includes('success')) {
                    showStatus('WiFi连接成功！设备将重启...', 'success');
                    setTimeout(() => {
                        showStatus('配网完成，您可以关闭此页面', 'success');
                    }, 3000);
                } else {
                    showStatus('WiFi连接失败，请检查密码是否正确', 'error');
                }
            })
            .catch(error => {
                showStatus('连接失败: ' + error.message, 'error');
            });
        }
        
        function showStatus(message, type) {
            const statusDiv = document.getElementById('status');
            statusDiv.textContent = message;
            statusDiv.className = 'status ' + type;
            statusDiv.style.display = 'block';
        }
        
        // 定期检查连接状态
        setInterval(() => {
            fetch('/status')
            .then(response => response.json())
            .then(data => {
                if (data.connected) {
                    showStatus('WiFi已连接成功！', 'success');
                }
            })
            .catch(() => {});
        }, 5000);
    </script>
</body>
</html>
)";

wifiProvisioningWeb::wifiProvisioningWeb()
    : wifiProvisioning()
    , m_server_(nullptr)
    , ap_netif_(nullptr)
    , ap_started_(false)
    , ap_ssid_("ESP32_Config")
    , ap_password_("12345678")
    , m_port_(80)
    , m_running_(false)
{
    ESP_LOGI(TAG, "wifiProvisioningWeb initialized");
}

wifiProvisioningWeb::~wifiProvisioningWeb()
{
    stop();
    ESP_LOGI(TAG, "wifiProvisioningWeb destroyed");
}

esp_err_t wifiProvisioningWeb::start()
{
    if (m_running_) {
        ESP_LOGW(TAG, "Web provisioning already started");
        return ESP_OK;
    }
    
    ESP_LOGI(TAG, "Starting web provisioning...");
    
    // 创建AP网络接口
    ap_netif_ = esp_netif_create_default_wifi_ap();
    if (!ap_netif_) {
        ESP_LOGE(TAG, "Failed to create AP netif");
        return ESP_FAIL;
    }
    
    // 注册WiFi事件处理函数
    esp_err_t ret = esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, 
                                              &wifi_event_handler, this);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register WiFi event handler: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 配置AP
    wifi_config_t wifi_config = {0};
    std::strcpy((char*)wifi_config.ap.ssid, ap_ssid_.c_str());
    std::strcpy((char*)wifi_config.ap.password, ap_password_.c_str());
    wifi_config.ap.ssid_len = ap_ssid_.length();
    wifi_config.ap.channel = WEB_PROVISIONING_AP_CHANNEL;
    wifi_config.ap.max_connection = WEB_PROVISIONING_AP_MAX_CONN;
    wifi_config.ap.authmode = WIFI_AUTH_WPA_WPA2_PSK;
    
    if (ap_password_.empty()) {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
    }
    
    ret = esp_wifi_set_mode(WIFI_MODE_AP);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set WiFi mode: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ret = esp_wifi_set_config(WIFI_IF_AP, &wifi_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set WiFi config: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ret = esp_wifi_start();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start WiFi: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 启动HTTP服务器
    ret = startHttpServer();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start HTTP server: %s", esp_err_to_name(ret));
        esp_wifi_stop();
        return ret;
    }
    
    ap_started_ = true;
    m_running_ = true;
    
    ESP_LOGI(TAG, "Web provisioning started successfully");
    ESP_LOGI(TAG, "AP SSID: %s", ap_ssid_.c_str());
    ESP_LOGI(TAG, "Configuration URL: %s", getProvisioningUrl().c_str());
    
    return ESP_OK;
}

esp_err_t wifiProvisioningWeb::stop()
{
    if (!m_running_) {
        return ESP_OK;
    }
    
    ESP_LOGI(TAG, "Stopping web provisioning...");
    
    // 停止HTTP服务器
    stopHttpServer();
    
    // 停止WiFi
    if (ap_started_) {
        esp_wifi_stop();
        ap_started_ = false;
    }
    
    // 注销事件处理函数
    esp_event_handler_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler);
    
    // 销毁网络接口
    if (ap_netif_) {
        esp_netif_destroy(ap_netif_);
        ap_netif_ = nullptr;
    }
    
    m_running_ = false;
    
    ESP_LOGI(TAG, "Web provisioning stopped");
    return ESP_OK;
}

bool wifiProvisioningWeb::isRunning() const
{
    return m_running_;
}

void wifiProvisioningWeb::setAPConfig(const std::string& ssid, const std::string& password)
{
    if (m_running_) {
        ESP_LOGW(TAG, "Cannot change AP config while running");
        return;
    }
    
    ap_ssid_ = ssid;
    ap_password_ = password;
    
    ESP_LOGI(TAG, "AP config updated - SSID: %s", ssid.c_str());
}

std::string wifiProvisioningWeb::getProvisioningUrl() const
{
    return "http://192.168.4.1:" + std::to_string(m_port_);
}

void wifiProvisioningWeb::wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    auto* self = static_cast<wifiProvisioningWeb*>(arg);
    
    if (event_base == WIFI_EVENT) {
        switch (event_id) {
            case WIFI_EVENT_AP_START:
                ESP_LOGI(TAG, "WiFi AP started");
                break;
            case WIFI_EVENT_AP_STOP:
                ESP_LOGI(TAG, "WiFi AP stopped");
                break;
            case WIFI_EVENT_AP_STACONNECTED:
                {
                    auto* event = static_cast<wifi_event_ap_staconnected_t*>(event_data);
                    ESP_LOGI(TAG, "Station connected, AID=%d", event->aid);
                }
                break;
            case WIFI_EVENT_AP_STADISCONNECTED:
                {
                    auto* event = static_cast<wifi_event_ap_stadisconnected_t*>(event_data);
                    ESP_LOGI(TAG, "Station disconnected, AID=%d", event->aid);
                }
                break;
            default:
                break;
        }
    }
}

esp_err_t wifiProvisioningWeb::startHttpServer()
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

esp_err_t wifiProvisioningWeb::stopHttpServer()
{
    if (m_server_) {
        esp_err_t ret = httpd_stop(m_server_);
        m_server_ = nullptr;
        return ret;
    }
    return ESP_OK;
}

esp_err_t wifiProvisioningWeb::registerHandlers()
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
    
    ESP_LOGI(TAG, "HTTP handlers registered");
    return ESP_OK;
}

esp_err_t wifiProvisioningWeb::rootHandler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, html_page, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

esp_err_t wifiProvisioningWeb::wifiConfigHandler(httpd_req_t *req)
{
    auto* self = static_cast<wifiProvisioningWeb*>(req->user_ctx);
    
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
    
    std::string ssid, password;
    if (!self->parseFormData(std::string(content), ssid, password)) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid form data");
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG, "Received WiFi credentials - SSID: %s", ssid.c_str());
    
    // 验证WiFi连接
    esp_err_t wifi_ret = self->validateWifiConnection(ssid, password);
    
    if (wifi_ret == ESP_OK) {
        httpd_resp_send(req, "success", HTTPD_RESP_USE_STRLEN);
        ESP_LOGI(TAG, "WiFi connection successful");
        
        // 延迟停止配网服务，给客户端时间接收响应
        vTaskDelay(pdMS_TO_TICKS(2000));
        self->stop();
    } else {
        httpd_resp_send(req, "failed", HTTPD_RESP_USE_STRLEN);
        ESP_LOGE(TAG, "WiFi connection failed");
    }
    
    return ESP_OK;
}

esp_err_t wifiProvisioningWeb::statusHandler(httpd_req_t *req)
{
    // 检查WiFi连接状态
    wifi_ap_record_t ap_info;
    esp_err_t ret = esp_wifi_sta_get_ap_info(&ap_info);
    
    const char* response;
    if (ret == ESP_OK) {
        response = "{\"connected\": true}";
    } else {
        response = "{\"connected\": false}";
    }
    
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, response, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

bool wifiProvisioningWeb::parseFormData(const std::string& data, std::string& ssid, std::string& password)
{
    std::istringstream stream(data);
    std::string pair;
    
    while (std::getline(stream, pair, '&')) {
        size_t pos = pair.find('=');
        if (pos == std::string::npos) continue;
        
        std::string key = pair.substr(0, pos);
        std::string value = pair.substr(pos + 1);
        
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
            ssid = decoded_value;
        } else if (key == "password") {
            password = decoded_value;
        }
    }
    
    return !ssid.empty();
}

esp_err_t wifiProvisioningWeb::validateWifiConnection(const std::string& ssid, const std::string& password)
{
    ESP_LOGI(TAG, "Validating WiFi connection to: %s", ssid.c_str());
    
    // 切换到STA模式
    esp_err_t ret = esp_wifi_set_mode(WIFI_MODE_STA);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set STA mode: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 配置WiFi连接
    wifi_config_t wifi_config = {0};
    std::strncpy((char*)wifi_config.sta.ssid, ssid.c_str(), sizeof(wifi_config.sta.ssid) - 1);
    std::strncpy((char*)wifi_config.sta.password, password.c_str(), sizeof(wifi_config.sta.password) - 1);
    
    ret = esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set WiFi config: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ret = esp_wifi_connect();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to connect to WiFi: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 等待连接结果（简化版本，实际应用中可能需要更复杂的状态管理）
    vTaskDelay(pdMS_TO_TICKS(5000));
    
    // 检查连接状态
    wifi_ap_record_t ap_info;
    ret = esp_wifi_sta_get_ap_info(&ap_info);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "Successfully connected to %s", ssid.c_str());
        return ESP_OK;
    } else {
        ESP_LOGE(TAG, "Failed to connect to %s", ssid.c_str());
        return ESP_FAIL;
    }
}