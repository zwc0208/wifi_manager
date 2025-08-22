#ifndef __WIFI_STORAGE_H__
#define __WIFI_STORAGE_H__

#include "nvsStorage.h"
#include <vector>
#include <string>
#include <memory>
#include <cstdint>
#include <esp_err.h>

/**
 * @brief WiFi STA信息结构体
 */
struct wifiStaInfo {
    std::string ssid;                       // WiFi名称
    std::string password;                   // WiFi密码

    wifiStaInfo() = default;
    wifiStaInfo(const std::string& ssid, const std::string& password) 
        : ssid(ssid), password(password) {}
};

/**
 * @brief WiFi存储管理类
 * 使用nvsStorage组件实现WiFi列表信息的存储、读取和删除功能
 */
class wifiStorage : public nvsStorage {
public:
    /**
     * @brief 获取WiFi存储管理实例
     * @return wifiStorage& WiFi存储管理实例引用
     */
    static wifiStorage& getInstance() {
        static wifiStorage instance;
        return instance;
    }
    /**
     * @brief 删除指定SSID的WiFi STA信息
     * @param ssid WiFi名称
     * @return esp_err_t 删除结果
     */
    esp_err_t deleteWifiStaInfo(const std::string& ssid);

    /**
     * @brief 清空所有WiFi STA信息
     * @return esp_err_t 清空结果
     */
    esp_err_t clearAllWifiStaInfo();    

    /**
     * @brief 添加WiFi STA信息
     * @param wifi WiFi STA信息结构体
     * @return esp_err_t 添加结果
     */
    esp_err_t addWifiStaInfo(const wifiStaInfo& wifi);

    /**
     * @brief 序列化WiFi STA信息
     * @param wifi WiFi STA信息结构体
     * @return std::vector<uint8_t> 序列化后的WiFi STA信息
     */
    std::vector<uint8_t> serializeWifiStaInfo(const wifiStaInfo& wifi) const;

    /**
     * @brief 反序列化WiFi STA信息
     * @param data 序列化后的WiFi STA信息数据
     * @param offset 数据偏移量
     * @param wifi 输出的WiFi STA信息
     * @return esp_err_t 反序列化结果
     */
    esp_err_t deserializeWifiStaInfo(const std::vector<uint8_t>& data, size_t& offset, wifiStaInfo& wifi) const;

    /**
     * @brief 获取WiFi STA信息数量
     * @return uint32_t WiFi STA信息数量
     */
    uint32_t getWifiStaInfoCount() const { return m_wifi_sta_info_count_; }

    /**
     * @brief 获取WiFi STA信息列表
     * @return std::vector<wifiStaInfo> WiFi STA信息列表
     */
    std::vector<wifiStaInfo> getWifiStaInfoList() const { return m_wifi_sta_list_; }

private:
    wifiStorage();
    ~wifiStorage();

    wifiStorage(const wifiStorage&) = delete;
    wifiStorage& operator=(const wifiStorage&) = delete;

    /**
     * @brief 保存WiFi STA信息
     * @return esp_err_t 保存结果
     */
    esp_err_t saveWifiStaInfo();

    /**
     * @brief 加载WiFi STA信息
     * @return esp_err_t 加载结果
     */
    esp_err_t loadWifiStaInfo(); 

    static const char *TAG;                     /**< 日志标签 */   
    static const char *WIFI_KEY;                /**< WiFi STA信息键 */
    
    bool m_is_initialized_;                     /**< 初始化状态 */
    uint32_t m_wifi_sta_info_count_;            /**< WiFi STA信息数量 */
    std::vector<wifiStaInfo> m_wifi_sta_list_;  /**< WiFi STA信息列表 */

    
};

#endif /* __WIFI_STORAGE_H__ */