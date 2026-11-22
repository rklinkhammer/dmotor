# Backport the SOF tolerance/frame-counter fix to the pinned ESP-IDF v6.1.
# Scope: this ESP32-S3 bench application only. Never mutate the installed SDK.
set(usj_original "$ENV{IDF_PATH}/components/esp_driver_usb_serial_jtag/src/usb_serial_jtag_connection_monitor.c")
file(SHA256 "${usj_original}" usj_hash)
if(NOT usj_hash STREQUAL "ac8fd6de48f3bc660b880f07de8701f1a468b1183b929247be2eedfe4aa04c47")
    message(FATAL_ERROR "USB connection backport requires reviewed pinned IDF source; review/remove it for this SDK")
endif()
if(NOT IDF_TARGET STREQUAL "esp32s3")
    message(FATAL_ERROR "USB connection backport is reviewed for ESP32-S3 only")
endif()
file(READ "${usj_original}" usj_source)
string(REPLACE "static uint32_t remaining_allowed_no_sof_ticks;"
    "static uint32_t remaining_allowed_no_sof_ticks;\nstatic uint32_t s_last_frame_num;" usj_source "${usj_source}")
string(REPLACE "    if (s_usb_serial_jtag_conn_status != sof_received) {"
    "    // Frame progress survives the SOF interrupt read/clear race.\n    uint32_t frame_num = USB_SERIAL_JTAG.fram_num.sof_frame_index;\n    if (frame_num != s_last_frame_num) {\n        s_last_frame_num = frame_num;\n        sof_received = true;\n    }\n    // Only consecutive missing frames consume the disconnect allowance.\n    if (sof_received && s_usb_serial_jtag_conn_status) {\n        remaining_allowed_no_sof_ticks = ALLOWED_NO_SOF_TICKS;\n    }\n    if (s_usb_serial_jtag_conn_status != sof_received) {"
    usj_source "${usj_source}")
string(REPLACE "    return esp_register_freertos_tick_hook(usb_serial_jtag_sof_tick_hook);"
    "    s_last_frame_num = USB_SERIAL_JTAG.fram_num.sof_frame_index;\n    return esp_register_freertos_tick_hook(usb_serial_jtag_sof_tick_hook);" usj_source "${usj_source}")
set(usj_fixed "${CMAKE_BINARY_DIR}/usb_connection_fix/usb_serial_jtag_connection_monitor.c")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/usb_connection_fix")
# Avoid recompiling the SDK component on every configure when unchanged.
file(WRITE "${usj_fixed}.tmp" "${usj_source}")
configure_file("${usj_fixed}.tmp" "${usj_fixed}" COPYONLY)
file(REMOVE "${usj_fixed}.tmp")
if(NOT CMAKE_SCRIPT_MODE_FILE)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${usj_original}")
    idf_component_get_property(usj_lib esp_driver_usb_serial_jtag COMPONENT_LIB)
    get_target_property(usj_sources ${usj_lib} SOURCES)
    list(FILTER usj_sources EXCLUDE REGEX "(^|/)usb_serial_jtag_connection_monitor\\.c$")
    set_property(TARGET ${usj_lib} PROPERTY SOURCES "${usj_sources}")
    target_sources(${usj_lib} PRIVATE "${usj_fixed}")
    message(STATUS "Applied bench USB SOF connection backport (tolerance reset + frame progress)")
endif()
