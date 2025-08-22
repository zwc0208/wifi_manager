#ifndef __WIFI_PROVISIONING_H__
#define __WIFI_PROVISIONING_H__

#include <string>
#include <functional>
#include <esp_err.h>

/**
 * @brief WiFi配网模式枚举
 */
typedef enum {
    PROV_MODE_BLE = 0,      /**< 蓝牙配网模式 */
    PROV_MODE_WEB,          /**< Web配网模式 */
    PROV_MODE_SMARTCONFIG,  /**< SmartConfig配网模式 */
    PROV_MODE_MAX
} wifi_prov_mode_t;

/**
 * @brief WiFi配网状态枚举
 */
typedef enum {
    PROV_STATE_IDLE = 0,        /**< 空闲状态 */
    PROV_STATE_STARTING,        /**< 启动中 */
    PROV_STATE_STARTED,         /**< 已启动 */
    PROV_STATE_CREDENTIAL_RECV, /**< 已接收凭据 */
    PROV_STATE_CONNECTING,      /**< 连接中 */
    PROV_STATE_SUCCESS,         /**< 配网成功 */
    PROV_STATE_FAILED,          /**< 配网失败 */
    PROV_STATE_STOPPED          /**< 已停止 */
} wifi_prov_state_t;

/**
 * @brief WiFi凭据结构体
 */
typedef struct {
    std::string ssid;       /**< WiFi SSID */
    std::string password;   /**< WiFi密码 */
} wifi_credentials_t;

/**
 * @brief WiFi配网事件回调函数类型
 */
typedef std::function<void(wifi_prov_state_t state, const std::string& message)> wifi_prov_event_cb_t;

/**
 * @brief WiFi配网基类
 * 
 * 这是一个抽象基类，定义了WiFi配网的通用接口。
 * 具体的配网实现（如BLE配网、Web配网等）应该继承此类并实现纯虚函数。
 */
class wifiProvisioning
{
public:
    /**
     * @brief 构造函数
     * @param mode 配网模式
     */
    wifiProvisioning(wifi_prov_mode_t mode);
    
    /**
     * @brief 虚析构函数
     */
    virtual ~wifiProvisioning();

    /**
     * @brief 启动配网服务
     * @return esp_err_t 错误码
     */
    virtual esp_err_t start() = 0;

    /**
     * @brief 停止配网服务
     * @return esp_err_t 错误码
     */
    virtual esp_err_t stop() = 0;

    /**
     * @brief 检查配网服务是否正在运行
     * @return true 正在运行
     * @return false 未运行
     */
    virtual bool isRunning() const = 0;

    /**
     * @brief 获取当前配网状态
     * @return wifi_prov_state_t 配网状态
     */
    wifi_prov_state_t getState() const;

    /**
     * @brief 获取配网模式
     * @return wifi_prov_mode_t 配网模式
     */
    wifi_prov_mode_t getMode() const;

    /**
     * @brief 设置事件回调函数
     * @param callback 回调函数
     */
    void setEventCallback(wifi_prov_event_cb_t callback);

    /**
     * @brief 设置设备名称（用于配网时的设备标识）
     * @param name 设备名称
     */
    void setDeviceName(const std::string& name);

    /**
     * @brief 获取设备名称
     * @return std::string 设备名称
     */
    std::string getDeviceName() const;

    /**
     * @brief 设置配网超时时间（秒）
     * @param timeout_sec 超时时间
     */
    void setTimeout(uint32_t timeout_sec);

    /**
     * @brief 获取配网超时时间
     * @return uint32_t 超时时间（秒）
     */
    uint32_t getTimeout() const;

protected:
    /**
     * @brief 更新配网状态
     * @param state 新状态
     * @param message 状态消息
     */
    void updateState(wifi_prov_state_t state, const std::string& message = "");

    /**
     * @brief 处理接收到的WiFi凭据
     * @param credentials WiFi凭据
     * @return esp_err_t 错误码
     */
    virtual esp_err_t handleCredentials(const wifi_credentials_t& credentials);

    /**
     * @brief 验证WiFi凭据格式
     * @param credentials WiFi凭据
     * @return true 格式有效
     * @return false 格式无效
     */
    bool validateCredentials(const wifi_credentials_t& credentials) const;

protected:
    static const char *TAG;                     /**< 日志标签 */
    
    wifi_prov_mode_t m_mode_;                   /**< 配网模式 */
    wifi_prov_state_t m_state_;                 /**< 当前状态 */
    std::string m_device_name_;                 /**< 设备名称 */
    uint32_t m_timeout_sec_;                    /**< 超时时间（秒）*/
    wifi_prov_event_cb_t m_event_callback_;     /**< 事件回调函数 */
    
private:
    // 禁用拷贝构造和赋值操作
    wifiProvisioning(const wifiProvisioning&) = delete;
    wifiProvisioning& operator=(const wifiProvisioning&) = delete;
};

#endif /* __WIFI_PROVISIONING_H__ */


