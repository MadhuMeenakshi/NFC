#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_err.h"

#include "logger.h"
#include "stepper.h"

void app_main(void)
{
    /* Initialize logger */
    if (LOGGER_Init() != ESP_OK)
    {
        printf("Logger initialization failed\n");
        return;
    }

    PRINT_INFO("Application started");

    /* Initialize stepper */
    if (stepper_init() != ESP_OK)
    {
        PRINT_ERROR("Stepper initialization failed");
        return;
    }

    PRINT_INFO("Stepper initialized");

    /* Enable motor */
    if (stepper_enable() != ESP_OK)
    {
        PRINT_ERROR("Stepper enable failed");
        return;
    }

    PRINT_INFO("Motor enabled");

    /* Forward movement */
    PRINT_INFO("Moving forward");

    if (stepper_move_forward() != ESP_OK)
    {
        PRINT_ERROR("Forward movement failed");
        stepper_disable();
        return;
    }

    vTaskDelay(pdMS_TO_TICKS(3000));

    /* Stop */
    if (stepper_stop() != ESP_OK)
    {
        PRINT_ERROR("Motor stop failed");
        stepper_disable();
        return;
    }

    PRINT_INFO("Motor stopped");

    vTaskDelay(pdMS_TO_TICKS(1000));

    /* Backward movement */
    PRINT_INFO("Moving backward");

    if (stepper_move_backward() != ESP_OK)
    {
        PRINT_ERROR("Backward movement failed");
        stepper_disable();
        return;
    }

    vTaskDelay(pdMS_TO_TICKS(3000));

    /* Stop */
    if (stepper_stop() != ESP_OK)
    {
        PRINT_ERROR("Motor stop failed");
        stepper_disable();
        return;
    }

    PRINT_INFO("Motor stopped");

    /* Disable motor */
    if (stepper_disable() != ESP_OK)
    {
        PRINT_ERROR("Motor disable failed");
        return;
    }

    PRINT_INFO("Stepper test completed");
}