#ifndef MASTER_SM_H
#define MASTER_SM_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "master_event.h"
#include "msf_cmds.h"

typedef enum
{
    STATE_IDLE = 0,
    STATE_FETCH_JOB,
    STATE_FEEDLABEL,
    STATE_DETECT_TAG,
    STATE_ENCODE,
    STATE_READBACKVERIFY,
    STATE_REPORTRESULT,
    STATE_DISPENSE,
    STATE_ERROR,
    STATE_REJECTFLAG,
    STATE_RETRY,
    STATE_HALT
} MasterState_t;

#define MASTER_EVENT_QUEUE_LENGTH  15
#define MASTER_TASK_STACK_SIZE     4096
#define MASTER_TASK_PRIORITY       3

typedef enum
{
    MASTER_COMMAND_QUEUE_CLOUD,
    MASTER_COMMAND_QUEUE_FEEDER,
    MASTER_COMMAND_QUEUE_NFC,
    MASTER_COMMAND_QUEUE_DISPENSE
} MasterCommandQueue_t;

BaseType_t MasterSM_Init(void);

BaseType_t MasterSM_Start(void);

BaseType_t MasterSM_RegisterCommandQueue(
    MasterCommandQueue_t queueType,
    QueueHandle_t queueHandle
);

BaseType_t MasterSM_PostEvent(const SystemEvent_t *event);

MasterState_t MasterSM_GetState(void);

void MasterSM_Task(void *pvParameters);

#endif