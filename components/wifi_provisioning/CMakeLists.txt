idf_component_register(
    SRCS "wifi_provisioning.cpp"
         "wifi_prov_web.cpp"
    INCLUDE_DIRS "include"
    REQUIRES esp_wifi esp_netif esp_http_server esp_event log nvs_flash
)