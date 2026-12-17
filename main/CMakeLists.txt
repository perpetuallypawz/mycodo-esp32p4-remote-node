# IDF 5.5.4 scans requirements in a separate CMake process without the
# project cache. Set MYCODO_BENCH_SD_CSV=ON in the build environment so
# both that scan and the normal configure step see the same opt-in.
set(sd_bench_default OFF)
if("$ENV{MYCODO_BENCH_SD_CSV}" STREQUAL "ON")
    set(sd_bench_default ON)
endif()
option(MYCODO_BENCH_SD_CSV "Enable the bounded microSD CSV bench" ${sd_bench_default})
if((MYCODO_BENCH_SD_CSV AND NOT sd_bench_default) OR
   (sd_bench_default AND NOT MYCODO_BENCH_SD_CSV))
    message(FATAL_ERROR
        "MYCODO_BENCH_SD_CSV must match the build environment. Set it to ON "
        "in the environment for a bench build and use separate build directories.")
endif()

set(sd_bench_sources "")
set(sd_bench_requires "")
if(MYCODO_BENCH_SD_CSV)
    list(APPEND sd_bench_sources "sd_csv_bench.c")
    list(APPEND sd_bench_requires esp_driver_spi esp_driver_sdspi esp_hw_support fatfs sdmmc)
endif()

# Main firmware component.
# Every .c file listed here is compiled into the application.

idf_component_register(
    SRCS
        "main.c"
        ${sd_bench_sources}
        "app_state.c"
        "wifi_manager.c"
        "mqtt_manager.c"
        "ui_manager.c"
        "sensor_manager.c"
        "control_manager.c"
        "storage_manager.c"
        "safety_manager.c"
        "log_manager.c"
    PRIV_REQUIRES ${sd_bench_requires}
    INCLUDE_DIRS
        "."
    REQUIRES
        esp_common
        esp_event
        esp_netif
        esp_timer
        esp_wifi
        freertos
        log
        lwip
        mqtt
        nvs_flash
)

if(MYCODO_BENCH_SD_CSV)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE MYCODO_BENCH_SD_CSV=1)
endif()
