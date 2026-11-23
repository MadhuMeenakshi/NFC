
#include <stdio.h>


#include "freertos/FreeRTOS.h"
#include "freertos/task.h"


#include "logger.h"
#include "esp_err.h"

int SPI_Init(void)
{
    return 0;
}

int I2C_Init(void)
{
    return -1;
}

void app_main(void)
{
    int ret;
    int temperature = 35;
    int device_id = 0x45;
    int sensor_status = 1;

    /* Initialize logger */
    ret = LOGGER_Init();

    if (ret != ESP_OK)
    {
        printf("Logger initialization failed: %s\n",
               esp_err_to_name(ret));
        return;
    }

    LOGGER_SetLevel(LOG_LEVEL_DEBUG);

    PRINT_INFO("System initialization started");

    /* DEBUG */
    PRINT_DEBUG("Initializing SPI peripheral");

    /* Function return code */
    ret = SPI_Init();
    PRINT_RETURN(ret);

    /* Another function return code */
    ret = I2C_Init();
    PRINT_RETURN(ret);

    /* WARNING */
    PRINT_WARNING("I2C initialization failed, retrying");

    /* ERROR */
    PRINT_ERROR("Communication failure detected");

    /* Variable values */
    PRINT_VALUE("Temperature", "%d", temperature);
    PRINT_VALUE("Device ID", "0x%X", device_id);

    /* Condition checking */
    PRINT_CHECK(sensor_status == 1,
                "Sensor initialization");

    PRINT_CHECK(temperature < 30,
                "Temperature threshold");

    PRINT_INFO("Logger test completed");

    vTaskDelay(pdMS_TO_TICKS(1000));
LOGGER_TestFile();
}
