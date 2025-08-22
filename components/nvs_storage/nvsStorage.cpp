#include "nvsStorage.h"


const char *nvsStorage::TAG = "nvsStorage";

nvsStorage::nvsStorage(const std::string& namespace_name, bool read_write) 
    : m_namespace_name_(namespace_name), m_read_write_(read_write), m_nvs_handle_(0)
{
    ESP_LOGI(TAG, "nvsStorage constructor, namespace: %s", namespace_name.c_str());

    esp_err_t ret = nvs_open(namespace_name.c_str(), read_write ? NVS_READWRITE : NVS_READONLY, &m_nvs_handle_);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to open NVS namespace '%s': %s", 
                namespace_name.c_str(), esp_err_to_name(ret));
        m_nvs_handle_ = 0;
    }
}

nvsStorage::~nvsStorage()
{
    if (nvsIsHandleValid()) {
        nvs_close(m_nvs_handle_);
        m_nvs_handle_ = 0;
    }
    ESP_LOGI(TAG, "nvsStorage destructor");
}

esp_err_t nvsStorage::nvsSetBool(const std::string& key, bool value)
{
    if (!nvsIsHandleValid()) {
        ESP_LOGW(TAG, "nvs_set_bool: nvs handle is not valid");
        return ESP_ERR_NVS_INVALID_HANDLE;
    }

    if (!nvsIsReadWrite()) {
        ESP_LOGW(TAG, "nvs_set_bool: nvs is not read write");
        return ESP_ERR_NVS_READ_ONLY;
    }

    uint8_t u8_value = value ? 1 : 0;
    esp_err_t ret = nvs_set_u8(m_nvs_handle_, key.c_str(), u8_value);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to set bool value for key '%s': %s", 
                key.c_str(), esp_err_to_name(ret));
        return ret;
    }

    return ret;
}

esp_err_t nvsStorage::nvsGetBool(const std::string& key, bool& value)
{
    if (!nvsIsHandleValid()) {
        ESP_LOGW(TAG, "nvs_get_bool: nvs handle is not valid");
        return ESP_ERR_NVS_INVALID_HANDLE;
    }

    uint8_t u8_value = 0;
    esp_err_t ret = nvs_get_u8(m_nvs_handle_, key.c_str(), &u8_value);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to get bool value for key '%s': %s", 
                key.c_str(), esp_err_to_name(ret));
        return ret;
    }
    
    value = (u8_value != 0);

    return ret;
}

esp_err_t nvsStorage::nvsSetString(const std::string& key, const std::string& value)
{
    if (!nvsIsHandleValid()) {
        ESP_LOGW(TAG, "nvs_set_string: nvs handle is invalid");
        return ESP_ERR_NVS_INVALID_HANDLE;
    }

    if (!nvsIsReadWrite()) {
        ESP_LOGW(TAG, "nvs_set_string: nvs is not read write");
        return ESP_ERR_NVS_READ_ONLY;
    }

    esp_err_t ret = nvs_set_str(m_nvs_handle_, key.c_str(), value.c_str());
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to set string value for key '%s': %s", 
                key.c_str(), esp_err_to_name(ret));        
        return ret;    
    }

    return ret;
}

esp_err_t nvsStorage::nvsGetString(const std::string& key, std::string& value)
{
    if (!nvsIsHandleValid()) {
        ESP_LOGW(TAG, "nvs_get_string: nvs handle is not valid");
        return ESP_ERR_NVS_INVALID_HANDLE;
    }

    size_t required_size = 0;
    esp_err_t ret = nvs_get_str(m_nvs_handle_, key.c_str(), NULL, &required_size);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to get string size for key '%s': %s", 
                key.c_str(), esp_err_to_name(ret));
        return ret;
    }

    value.resize(required_size);

    ret = nvs_get_str(m_nvs_handle_, key.c_str(), value.data(), &required_size);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to get string value for key '%s': %s", 
                key.c_str(), esp_err_to_name(ret));
        return ret;
    }

    if (!value.empty() && value.back() == '\0') {
        value.pop_back();
    }

    return ret;
}

esp_err_t nvsStorage::nvsSetBlob(const std::string& key, const void* data, size_t size)
{
    if (!nvsIsHandleValid()) {
        ESP_LOGW(TAG, "nvs_set_blob: nvs handle is not valid");
        return ESP_ERR_NVS_INVALID_HANDLE;
    }

    if (!nvsIsReadWrite()) {
        ESP_LOGW(TAG, "nvs_set_blob: nvs is not read write");
        return ESP_ERR_NVS_READ_ONLY;
    }

    esp_err_t ret = nvs_set_blob(m_nvs_handle_, key.c_str(), data, size);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to set blob value for key '%s': %s", 
                key.c_str(), esp_err_to_name(ret));
        return ret;
    }

    return ret;
}

esp_err_t nvsStorage::nvsGetBlob(const std::string& key, void* data, size_t* size)
{
    if (!nvsIsHandleValid()) {
        ESP_LOGW(TAG, "nvs_get_blob: nvs handle is not valid");
        return ESP_ERR_NVS_INVALID_HANDLE;
    }

    esp_err_t ret = nvs_get_blob(m_nvs_handle_, key.c_str(), data, size);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to get blob value for key '%s': %s", 
                key.c_str(), esp_err_to_name(ret));
        return ret;
    }

    return ret;
}

esp_err_t nvsStorage::nvsCommit()
{
    if (!nvsIsHandleValid()) {
        ESP_LOGW(TAG, "nvs_commit: nvs handle is not valid");
        return ESP_ERR_NVS_INVALID_HANDLE;
    }

    esp_err_t ret = nvs_commit(m_nvs_handle_);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to commit nvs: %s", esp_err_to_name(ret));
        return ret;
    }

    return ret;
}

esp_err_t nvsStorage::nvsEraseKey(const std::string& key)
{
    if (!nvsIsHandleValid()) {
        ESP_LOGW(TAG, "nvs_erase_key: nvs handle is not valid");
        return ESP_ERR_NVS_INVALID_HANDLE;
    }

    if (!nvsIsReadWrite()) {
        ESP_LOGW(TAG, "nvs_erase_key: nvs is not read write");
        return ESP_ERR_NVS_READ_ONLY;
    }

    esp_err_t ret = nvs_erase_key(m_nvs_handle_, key.c_str());
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to erase key '%s': %s", 
                key.c_str(), esp_err_to_name(ret));
        return ret;
    }

    return ret;
}

esp_err_t nvsStorage::nvsEraseAllKeys()
{
    if (!nvsIsHandleValid()) {
        ESP_LOGW(TAG, "nvs_erase_all: nvs handle is not valid");
        return ESP_ERR_NVS_INVALID_HANDLE;
    }

    if (!nvsIsReadWrite()) {
        ESP_LOGW(TAG, "nvs_erase_all: nvs is not read write");
        return ESP_ERR_NVS_READ_ONLY;
    }

    esp_err_t ret = nvs_erase_all(m_nvs_handle_);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to erase all keys in namespace '%s': %s", 
                m_namespace_name_.c_str(), esp_err_to_name(ret));
    }

    return ret;
}

esp_err_t nvsStorage::nvsGetAllKeys(std::vector<std::string>& keys)
{
    if (!nvsIsHandleValid()) {
        ESP_LOGW(TAG, "nvs_get_all_keys: nvs handle is not valid");
        return ESP_ERR_NVS_INVALID_HANDLE;
    }

    nvs_iterator_t it = nullptr;
    esp_err_t ret = nvs_entry_find(NVS_DEFAULT_PART_NAME, m_namespace_name_.c_str(), NVS_TYPE_ANY, &it);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to find nvs entry: %s", esp_err_to_name(ret));
        return ret;
    }

    while (ret == ESP_OK) {
        nvs_entry_info_t info;
        nvs_entry_info(it, &info);
        keys.emplace_back(info.key);
        ret = nvs_entry_next(&it);
    }
    nvs_release_iterator(it);

    return ESP_OK;
}

esp_err_t nvsStorage::nvsGetStats(nvs_stats_t& stats) 
{
    esp_err_t ret = nvs_get_stats(NVS_DEFAULT_PART_NAME, &stats);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to get NVS stats: %s", esp_err_to_name(ret));
    }

    return ret;
}


