#include <stdio.h>

#include "stepper.h"

static QueueHandle_t feederCommandQueue = NULL;
static TaskHandle_t feederTaskHandle = NULL;

static void Feeder_PostEvent(SystemEventId_t eventId)
{
    SystemEvent_t event = { .eventId = eventId };
    MasterSM_PostEvent(&event);
}

void Feeder_Task(void *pvParameters)
{
    (void)pvParameters;
    SystemCommand_t receivedCommand;
    printf("Feeder task started\n");

    while (1)
    {
        if (xQueueReceive(feederCommandQueue, &receivedCommand, portMAX_DELAY) == pdPASS)
        {
            switch (receivedCommand.commandId)
            {
                case CMD_FEEDER_INDEX_PRODUCT:
                    printf("Feeder: Indexing product\n");
                    /* Position at the next detected label gap. */
                    if (stepper_dispense_labels(1U) == ESP_OK)
                    {
                        printf("Feeder: Product positioned\n");
                        Feeder_PostEvent(EVT_PRODUCT_POSITIONED);
                    }
                    else
                    {
                        printf("Feeder: Indexing failed\n");
                        Feeder_PostEvent(EVT_FEEDER_FAILED);
                    }
                    break;

                case CMD_FEEDER_STOP:
                case CMD_TASK_ABORT:
                    printf("Feeder: Stop/abort command received\n");
                    (void)stepper_request_stop();
                    break;

                default:
                    printf("Feeder: Unknown command %d\n", receivedCommand.commandId);
                    break;
            }
        }
    }
}

BaseType_t FeederTask_Init(void)
{
    feederCommandQueue = xQueueCreate(FEEDER_COMMAND_QUEUE_LENGTH, sizeof(SystemCommand_t));
    if (feederCommandQueue == NULL)
    {
        printf("Feeder: Queue creation failed\n");
        return pdFAIL;
    }

    if (MasterSM_RegisterCommandQueue(MASTER_COMMAND_QUEUE_FEEDER, feederCommandQueue) != pdPASS)
    {
        printf("Feeder: Queue registration failed\n");
        return pdFAIL;
    }

    return xTaskCreate(Feeder_Task, "Feeder_Task", FEEDER_TASK_STACK_SIZE,
                       NULL, FEEDER_TASK_PRIORITY, &feederTaskHandle);
}
