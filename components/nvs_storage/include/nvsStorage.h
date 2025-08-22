#ifndef __NVS_STORAGE_H__
#define __NVS_STORAGE_H__

#include <string>
#include <nvs_flash.h>
#include <vector>
#include <type_traits>
#include <esp_log.h>
#include <esp_err.h>


class nvsStorage
{
public:
    nvsStorage(const std::string& namespace_name, bool read_write);
    ~nvsStorage();

    /**
     * @brief 设置NVS整数
     * @param key 键名
     * @param value 整数值
     * @return esp_err_t 设置是否成功
     */
    template<typename T>
    esp_err_t nvsSetInteger(const std::string& key, T value)
    {
        // 编译时检查类型是否支持
        static_assert(
            std::is_same_v<T, uint8_t> || std::is_same_v<T, int8_t> ||
            std::is_same_v<T, uint16_t> || std::is_same_v<T, int16_t> ||
            std::is_same_v<T, uint32_t> || std::is_same_v<T, int32_t> ||
            std::is_same_v<T, uint64_t> || std::is_same_v<T, int64_t>,
            "nvsSetInteger: unsupported integer type"
        );

        if (!nvsIsHandleValid()) {
            ESP_LOGW(TAG, "nvsSetInteger: nvs handle is not valid");
            return ESP_ERR_NVS_INVALID_HANDLE;
        }

        if (!nvsIsReadWrite()) {
            ESP_LOGW(TAG, "nvsSetInteger: nvs is not read write");
            return ESP_ERR_NVS_READ_ONLY;
        }

        esp_err_t ret;

        if constexpr (std::is_same_v<T, uint8_t>) {
            ret = nvs_set_u8(m_nvs_handle_, key.c_str(), value);
        } else if constexpr (std::is_same_v<T, int8_t>) {
            ret = nvs_set_i8(m_nvs_handle_, key.c_str(), value);
        } else if constexpr (std::is_same_v<T, uint16_t>) {
            ret = nvs_set_u16(m_nvs_handle_, key.c_str(), value);
        } else if constexpr (std::is_same_v<T, int16_t>) {
            ret = nvs_set_i16(m_nvs_handle_, key.c_str(), value);
        } else if constexpr (std::is_same_v<T, uint32_t>) {
            ret = nvs_set_u32(m_nvs_handle_, key.c_str(), value);
        } else if constexpr (std::is_same_v<T, int32_t>) {
            ret = nvs_set_i32(m_nvs_handle_, key.c_str(), value);
        } else if constexpr (std::is_same_v<T, uint64_t>) {
            ret = nvs_set_u64(m_nvs_handle_, key.c_str(), value);
        } else {
            ret = nvs_set_i64(m_nvs_handle_, key.c_str(), value);
        }

        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "nvsSetInteger: failed, ret = %s", esp_err_to_name(ret));
            return ret;
        }

        return ESP_OK;
    }

    /**
     * @brief 获取NVS整数
     * @param key 键名
     * @param value 整数引用
     * @return esp_err_t 获取是否成功
     */
    template<typename T>
    esp_err_t nvsGetInteger(const std::string& key, T& value)
    {
        // 编译时检查类型是否支持
        static_assert(
            std::is_same_v<T, uint8_t> || std::is_same_v<T, int8_t> ||
            std::is_same_v<T, uint16_t> || std::is_same_v<T, int16_t> ||
            std::is_same_v<T, uint32_t> || std::is_same_v<T, int32_t> ||
            std::is_same_v<T, uint64_t> || std::is_same_v<T, int64_t>,
            "nvsGetInteger: unsupported integer type"
        );

        if (!nvsIsHandleValid()) {
            ESP_LOGW(TAG, "nvsGetInteger: nvs handle is not valid");
            return ESP_ERR_NVS_INVALID_HANDLE;
        }

        esp_err_t ret;

        if constexpr (std::is_same_v<T, uint8_t>) {
            ret = nvs_get_u8(m_nvs_handle_, key.c_str(), &value);
        } else if constexpr (std::is_same_v<T, int8_t>) {
            ret = nvs_get_i8(m_nvs_handle_, key.c_str(), &value);
        } else if constexpr (std::is_same_v<T, uint16_t>) {
            ret = nvs_get_u16(m_nvs_handle_, key.c_str(), &value);
        } else if constexpr (std::is_same_v<T, int16_t>) {
            ret = nvs_get_i16(m_nvs_handle_, key.c_str(), &value);
        } else if constexpr (std::is_same_v<T, uint32_t>) {
            ret = nvs_get_u32(m_nvs_handle_, key.c_str(), &value);
        } else if constexpr (std::is_same_v<T, int32_t>) {
            ret = nvs_get_i32(m_nvs_handle_, key.c_str(), &value);
        } else if constexpr (std::is_same_v<T, uint64_t>) {
            ret = nvs_get_u64(m_nvs_handle_, key.c_str(), &value);
        } else {
            ret = nvs_get_i64(m_nvs_handle_, key.c_str(), &value);
        }

        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "nvsGetInteger: failed, ret = %s", esp_err_to_name(ret));
            return ret;
        }

        return ESP_OK;
    }

    /**
     * @brief 设置NVS浮点数
     * @param key 键名
     * @param value 浮点数值
     * @return esp_err_t 设置是否成功

     */
    template<typename T>
    esp_err_t nvsSetFloat(const std::string& key, T value)
    {
        // 编译时检查类型是否支持
        static_assert(
            std::is_same_v<T, float> || std::is_same_v<T, double>,
            "nvsSetFloat: unsupported float type, only float and double are supported"
        );

        if (!nvsIsHandleValid()) {
            ESP_LOGW(TAG, "nvsSetFloat: nvs handle is not valid");
            return ESP_ERR_NVS_INVALID_HANDLE;
        }

        if (!nvsIsReadWrite()) {
            ESP_LOGW(TAG, "nvsSetFloat: nvs is not read write");
            return ESP_ERR_NVS_READ_ONLY;
        }

        esp_err_t ret;

        if constexpr (std::is_same_v<T, float>) {
            ret = nvs_set_blob(m_nvs_handle_, key.c_str(), &value, sizeof(float));
        } else {
            ret = nvs_set_blob(m_nvs_handle_, key.c_str(), &value, sizeof(double));
        }

        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "nvsSetFloat: failed, ret = %s", esp_err_to_name(ret));
            return ret;
        }
 
        return ret;
    }

    /**
     * @brief 获取NVS浮点数
     * @param key 键名
     * @param value 浮点数引用
     * @return esp_err_t 获取是否成功
     */
    template<typename T>
    esp_err_t nvsGetFloat(const std::string& key, T& value)
    {
        // 编译时检查类型是否支持
        static_assert(
            std::is_same_v<T, float> || std::is_same_v<T, double>,
            "nvsGetFloat: unsupported float type, only float and double are supported"
        );

        if (!nvsIsHandleValid()) {
            ESP_LOGW(TAG, "nvsGetFloat: nvs handle is not valid");
            return ESP_ERR_NVS_INVALID_HANDLE;
        }

        esp_err_t ret = ESP_ERR_NVS_INVALID_NAME;
        size_t size;

        if constexpr (std::is_same_v<T, float>) {
            size = sizeof(float);
            ret = nvs_get_blob(m_nvs_handle_, key.c_str(), &value, &size);
        } else {  
            size = sizeof(double);
            ret = nvs_get_blob(m_nvs_handle_, key.c_str(), &value, &size);
        }

        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "nvsGetFloat: failed, ret = %s", esp_err_to_name(ret));
            return ret;
        }

        return ret;
    }

    /**
     * @brief 设置NVS布尔值
     * @param key 键名
     * @param value 布尔值
     * @return esp_err_t 设置是否成功
     */
    esp_err_t nvsSetBool(const std::string& key, bool value);

    /**
     * @brief 获取NVS布尔值
     * @param key 键名
     * @param value 布尔值引用
     * @return esp_err_t 获取是否成功
     */
    esp_err_t nvsGetBool(const std::string& key, bool& value);

    /**
     * @brief 设置NVS字符串
     * @param key 键名
     * @param value 字符串引用
     * @return esp_err_t 设置是否成功
     */
    esp_err_t nvsSetString(const std::string& key, const std::string& value);

    /**
     * @brief 获取NVS字符串
     * @param key 键名
     * @param value 字符串引用
     * @return esp_err_t 获取是否成功
     */
    esp_err_t nvsGetString(const std::string& key, std::string& value);

    /**
     * @brief 设置NVS二进制数据
     * @param key 键名
     * @param data 二进制数据指针
     * @param size 二进制数据大小
     * @return esp_err_t 设置是否成功
     */
    esp_err_t nvsSetBlob(const std::string& key, const void* data, size_t size);

    /**
     * @brief 获取NVS二进制数据
     * @param key 键名
     * @param data 二进制数据指针
     * @param size 二进制数据大小指针
     * @return esp_err_t 获取是否成功
     */
    esp_err_t nvsGetBlob(const std::string& key, void* data, size_t* size);

    /**
     * @brief 获取NVS命名空间名称
     * @return std::string 返回NVS命名空间名称
     */
    inline std::string nvsGetNamespaceName() const { return m_namespace_name_; }

    /**
     * @brief 提交NVS更改
     * @return esp_err_t 提交是否成功
     */
    esp_err_t nvsCommit();

    /**
     * @brief 删除NVS键值对
     * @param key 键名
     * @return esp_err_t 删除是否成功
     */
    esp_err_t nvsEraseKey(const std::string& key);

    /**
     * @brief 删除NVS所有键值对
     * @return esp_err_t 删除是否成功
     */
    esp_err_t nvsEraseAllKeys();

    /**
     * @brief 获取所有键名
     * @param keys 键名列表引用
     * @return esp_err_t 操作结果
     */
    esp_err_t nvsGetAllKeys(std::vector<std::string>& keys);

    /**
     * @brief 获取NVS统计信息
     * @param stats 统计信息引用
     * @return esp_err_t 获取是否成功
     */
    esp_err_t nvsGetStats(nvs_stats_t& stats);

private:
    /**
     * @brief 获取NVS句柄状态
     * @return bool 返回NVS句柄是否有效
     */
    inline bool nvsIsHandleValid() const { return m_nvs_handle_ != 0; }

    /**
     * @brief 获取NVS读写状态
     * @return bool 返回NVS是否为读写模式
     */
    inline bool nvsIsReadWrite() const { return m_read_write_; }
private:
    static const char *TAG;                     /**< 日志标签 */

    nvs_handle_t m_nvs_handle_;                 /**< NVS句柄 */

    bool m_read_write_;                         /**< NVS读写状态 */
    std::string m_namespace_name_;              /**< NVS命名空间名称 */
};

#endif /* __NVS_STORAGE_H__ */


