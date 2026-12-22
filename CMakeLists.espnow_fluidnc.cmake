# Insert before idf_component_register() in ESP32/main/CMakeLists.txt.
# Source files are placed in ESP32/main/espnow_fluidnc/.
list(APPEND SRCS
    "espnow_fluidnc/espnow_fluidnc_proto.c"
    "espnow_fluidnc/espnow_fluidnc_nvs.c"
    "espnow_fluidnc/espnow_fluidnc_transport.c"
    "espnow_fluidnc/espnow_fluidnc_plugin.c"
    "espnow_fluidnc/espnow_fluidnc_crypto_esp32.c")
