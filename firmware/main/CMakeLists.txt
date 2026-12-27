idf_component_register(
    SRCS "main.cpp" "hid_usb.cpp" "store.cpp" "net.cpp" "net_sim.cpp" "web.cpp" "serial.cpp" "led.cpp"
    INCLUDE_DIRS "."
    PRIV_REQUIRES core json esp_wifi esp_eth esp_netif esp_event esp_http_server nvs_flash mbedtls app_update
                  esp_app_format bootloader_support esp_timer esp_driver_uart esp_driver_gpio lwip
    EMBED_FILES "../web/icon.png")

# Sahifa siqilgan holda proshivka ichiga joylanadi
idf_build_get_property(python PYTHON)
set(web ${COMPONENT_DIR}/../web)
set(gz ${CMAKE_CURRENT_BINARY_DIR}/index.html.gz)
add_custom_command(OUTPUT ${gz}
    COMMAND ${python} ${web}/siq.py ${web}/index.html ${gz}
    DEPENDS ${web}/index.html ${web}/pult.js ${web}/siq.py VERBATIM)
add_custom_target(poko_page DEPENDS ${gz})
target_add_binary_data(${COMPONENT_LIB} ${gz} BINARY DEPENDS poko_page)
