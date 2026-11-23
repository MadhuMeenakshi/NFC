
idf_component_register(
    SRCS
        "label_feed.c"
        "sensor_manager.c"
        "stepper.c"
        "main.c"
        "logger.c"

    INCLUDE_DIRS
        "inc"

    REQUIRES
        driver
        spiffs
        esp_timer
)
