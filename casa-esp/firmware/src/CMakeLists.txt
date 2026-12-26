file(GLOB FONTES ${CMAKE_CURRENT_LIST_DIR}/*.cpp)
idf_component_register(SRCS ${FONTES} INCLUDE_DIRS .
  REQUIRES nucleo ui nvs_flash esp_wifi esp_netif esp_event esp_http_client esp_http_server esp-tls mbedtls
           esp_lcd esp_driver_spi esp_driver_i2c esp_driver_i2s esp_driver_ledc esp_driver_gpio esp_timer
           espressif__esp_lcd_axs15231b espressif__esp_websocket_client espressif__esp_new_jpeg espressif__mdns lvgl__lvgl)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-missing-field-initializers)
