#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "master_sm.h"

void app_main(void)
{
    QueueHandle_t cloudTaskQueue = xQueueCreate(10, sizeof(SystemCommand_t));
    QueueHandle_t feederTaskQueue = xQueueCreate(10, sizeof(SystemCommand_t));
    QueueHandle_t nfcTaskQueue = xQueueCreate(10, sizeof(SystemCommand_t));
    QueueHandle_t dispenseTaskQueue = xQueueCreate(10, sizeof(SystemCommand_t));

    MasterSM_Init();

    MasterSM_RegisterCommandQueue(MASTER_COMMAND_QUEUE_CLOUD, cloudTaskQueue);
    MasterSM_RegisterCommandQueue(MASTER_COMMAND_QUEUE_FEEDER, feederTaskQueue);
    MasterSM_RegisterCommandQueue(MASTER_COMMAND_QUEUE_NFC, nfcTaskQueue);
    MasterSM_RegisterCommandQueue(MASTER_COMMAND_QUEUE_DISPENSE, dispenseTaskQueue);

    MasterSM_Start();
}
