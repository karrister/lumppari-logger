cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(lumppari_logger)

target_sources(app PRIVATE
    src/main.c
    src/sensors.c
    src/flash_storage.c
    src/watchdog.c
)