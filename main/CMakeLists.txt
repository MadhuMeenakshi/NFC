idf_component_register(
    SRCS
        "main.c"
        "feeder_task.c"
        "label_feed.c"
        "logger.c"
        "sensor_manager.c"
        "stepper.c"

    INCLUDE_DIRS
        "."
        "inc"

    REQUIRES
        driver
        freertos
        esp_timer
        spiffs
        sequencer_engine
)