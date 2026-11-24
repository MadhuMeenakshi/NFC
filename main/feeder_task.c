
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "feeder_task.h"
#include "master_sm.h"
#include "stepper.h"
#include "logger.h"

#include "esp_err.h"

#define FEEDER_TASK_STACK_SIZE    4096
#define FEEDER_TASK_PRIORITY      5

/*
 * Temporary test value.
 * Replace with the calibrated feed-step calculation.
 */
#define FEEDER_INDEX_STEPS        200U

static void Feeder_Task(void *pvParameters)
{
    QueueHandle_t feederQueue = (QueueHandle_t)pvParameters;

    SystemCommand_t command;
    SystemEvent_t event;

    PRINT_INFO("Feeder Task started");

    while (1)
    {
        /*
         * Wait until Master State Machine sends a command.
         */
        if (xQueueReceive(feederQueue,
                          &command,
                          portMAX_DELAY) == pdPASS)
        {
            switch (command.commandId)
            {
                case CMD_FEEDER_INDEX_PRODUCT:
                {
                    esp_err_t ret;

                    PRINT_INFO("Feeder command received");
                    PRINT_INFO("Starting label feeding");

                    /*
                     * This function internally enables
                     * the motor before sending RMT pulses.
                     */
                    ret = stepper_move_steps(FEEDER_INDEX_STEPS);

                    if (ret == ESP_OK)
                    {
                        PRINT_INFO("Stepper movement completed");

                        event.eventId = EVT_PRODUCT_POSITIONED;
                    }
                    else
                    {
                        PRINT_ERROR("Stepper movement failed");

                        event.eventId = EVT_FEEDER_FAILED;
                    }

                    /*
                     * Notify Master State Machine.
                     */
                    if (MasterSM_PostEvent(&event) != pdPASS)
                    {
                        PRINT_ERROR("Failed to post feeder event");
                    }

                    break;
                }

                case CMD_FEEDER_STOP:
                {
                    PRINT_WARNING("Feeder stop command received");

                    /*
                     * This disables the driver.
                     * It does NOT abort an active RMT transmission.
                     */
                    if (stepper_disable() != ESP_OK)
                    {
                        PRINT_ERROR("Stepper disable failed");
                    }

                    break;
                }

                case CMD_TASK_ABORT:
                {
                    PRINT_ERROR("Feeder abort command received");

                    stepper_disable();

                    break;
                }

                default:
                {
                    PRINT_WARNING("Unknown feeder command");
                    break;
                }
            }
        }
    }
}

BaseType_t FeederTask_Create(QueueHandle_t feederQueue)
{
    if (feederQueue == NULL)
    {
        return pdFAIL;
    }

    return xTaskCreate(
        Feeder_Task,
        "Feeder_Task",
        FEEDER_TASK_STACK_SIZE,
        (void *)feederQueue,
        FEEDER_TASK_PRIORITY,
        NULL
    );
}
