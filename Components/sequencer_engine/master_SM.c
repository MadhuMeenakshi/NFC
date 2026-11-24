#include <stdio.h>
#include <string.h>

#include "master_sm.h"

static QueueHandle_t masterEventQueue = NULL;
static QueueHandle_t cloudCommandQueue = NULL;
static QueueHandle_t feederCommandQueue = NULL;
static QueueHandle_t nfcCommandQueue = NULL;
static QueueHandle_t dispenseCommandQueue = NULL;

static TaskHandle_t masterTaskHandle = NULL;

static volatile MasterState_t currentState = STATE_IDLE;

BaseType_t MasterSM_Init(void)
{
    masterEventQueue = xQueueCreate(
        MASTER_EVENT_QUEUE_LENGTH,
        sizeof(SystemEvent_t)
    );

    if (masterEventQueue == NULL)
    {
        printf("Master SM: Queue creation failed\n");
        return pdFAIL;
    }

    cloudCommandQueue = NULL;
    feederCommandQueue = NULL;
    nfcCommandQueue = NULL;
    dispenseCommandQueue = NULL;
    currentState = STATE_IDLE;
    printf("Master SM initialized\n");

    return pdPASS;
}

BaseType_t MasterSM_Start(void)
{
    return xTaskCreate(
        MasterSM_Task,
        "Master_SM",
        MASTER_TASK_STACK_SIZE,
        NULL,
        MASTER_TASK_PRIORITY,
        &masterTaskHandle
    );
}

/* Post event to Master State Machine queue */

BaseType_t MasterSM_PostEvent(const SystemEvent_t *event)
{
    if ((masterEventQueue == NULL) || (event == NULL))
    {
        return pdFAIL;
    }

    return xQueueSend(masterEventQueue, event, 0);
}

/* Get current state */

MasterState_t MasterSM_GetState(void)
{
    return currentState;
}

/* Change state */

static void MasterSM_ChangeState(MasterState_t newState)
{
    currentState = newState;

    printf("Master SM: State changed to %d\n", currentState);
}

static BaseType_t MasterSM_SendCommand(
    QueueHandle_t commandQueue,
    SystemCommandId_t commandId
)
{
    if (commandQueue == NULL)
    {
        printf("Master SM: Command queue not registered\n");
        return pdFAIL;
    }

    SystemCommand_t command = {
        .commandId = commandId
    };

    return xQueueSend(commandQueue, &command, 0);
}

BaseType_t MasterSM_RegisterCommandQueue(
    MasterCommandQueue_t queueType,
    QueueHandle_t queueHandle
)
{
    if (queueHandle == NULL)
    {
        return pdFAIL;
    }

    switch (queueType)
    {
        case MASTER_COMMAND_QUEUE_CLOUD:
            cloudCommandQueue = queueHandle;
            break;

        case MASTER_COMMAND_QUEUE_FEEDER:
            feederCommandQueue = queueHandle;
            break;

        case MASTER_COMMAND_QUEUE_NFC:
            nfcCommandQueue = queueHandle;
            break;

        case MASTER_COMMAND_QUEUE_DISPENSE:
            dispenseCommandQueue = queueHandle;
            break;

        default:
            return pdFAIL;
    }

    return pdPASS;
}

/* Main state transition logic */

static void MasterSM_ProcessEvent(const SystemEvent_t *event)
{
    if (event->eventId == EVT_FATAL_ERROR)
    {
        if (cloudCommandQueue != NULL)
        {
            MasterSM_SendCommand(cloudCommandQueue, CMD_TASK_ABORT);
        }
        if (feederCommandQueue != NULL)
        {
            MasterSM_SendCommand(feederCommandQueue, CMD_TASK_ABORT);
        }
        if (nfcCommandQueue != NULL)
        {
            MasterSM_SendCommand(nfcCommandQueue, CMD_TASK_ABORT);
        }
        if (dispenseCommandQueue != NULL)
        {
            MasterSM_SendCommand(dispenseCommandQueue, CMD_TASK_ABORT);
        }
        MasterSM_ChangeState(STATE_HALT);
        return;
    }

    switch (currentState)
    {
        /* ---------------------------------- */
        case STATE_IDLE:

            if (event->eventId == EVT_CYCLE_START_REQ)
            {
                MasterSM_SendCommand(
                    cloudCommandQueue,
                    CMD_CLOUD_FETCH_JOB
                );
                MasterSM_ChangeState(STATE_FETCH_JOB);
            } else {
                printf("Master SM: wrong event ID %d instead of %d", event->eventId, EVT_CYCLE_START_REQ);
            }
            break;


        /* ---------------------------------- */
        case STATE_FETCH_JOB:

            if (event->eventId == EVT_JOB_ASSIGNED)
            {
                MasterSM_SendCommand(
                    feederCommandQueue,
                    CMD_FEEDER_INDEX_PRODUCT
                );
                MasterSM_ChangeState(STATE_FEEDLABEL);

            }
            else if (event->eventId == EVT_CLOUD_JOB_FAILED)
            {
                MasterSM_SendCommand(
                    cloudCommandQueue,
                    CMD_TASK_ABORT
                );
                MasterSM_ChangeState(STATE_ERROR);
            } else {
                printf("Master SM: wrong event ID %d", event->eventId);
            }
            break;


        /* ---------------------------------- */
        case STATE_FEEDLABEL:

            if (event->eventId == EVT_PRODUCT_POSITIONED)
            {
                MasterSM_SendCommand(
                    nfcCommandQueue,
                    CMD_NFC_DETECT_TAG
                );
                MasterSM_ChangeState(STATE_DETECT_TAG);
            }
            else if (event->eventId == EVT_FEEDER_FAILED)
            {
                MasterSM_SendCommand(
                    feederCommandQueue,
                    CMD_FEEDER_STOP
                );
                MasterSM_ChangeState(STATE_ERROR);
            } else {
                printf("Master SM: wrong event ID %d", event->eventId);
            }
            break;


        /* ---------------------------------- */
        case STATE_DETECT_TAG:

            if (event->eventId == EVT_TAG_DETECTED)
            {
                MasterSM_SendCommand(
                    nfcCommandQueue,
                    CMD_NFC_WRITE_DATA
                );
                MasterSM_ChangeState(STATE_ENCODE);
            } else if (event->eventId == EVT_TAG_NOT_FOUND) {
                MasterSM_SendCommand(
                    dispenseCommandQueue,
                    CMD_REJECT_PRODUCT
                );
                MasterSM_ChangeState(STATE_REJECTFLAG);
            } else {
                printf("Master SM: wrong event ID %d", event->eventId);
            }
            break;
            
        /* ---------------------------------- */
        case STATE_ENCODE:

            if (event->eventId == EVT_NFC_WRITE_SUCCESS)
            {
                MasterSM_SendCommand(
                    nfcCommandQueue,
                    CMD_NFC_VERIFY_DATA
                );
                MasterSM_ChangeState(STATE_READBACKVERIFY);
            }

            else if (event->eventId == EVT_NFC_WRITE_FAILED)
            {
                MasterSM_SendCommand(
                    dispenseCommandQueue,
                    CMD_REJECT_PRODUCT
                );
                MasterSM_ChangeState(STATE_REJECTFLAG);
            } else {
                printf("Master SM: wrong event ID %d", event->eventId);
            }
            break;


        /* ---------------------------------- */
        case STATE_READBACKVERIFY:

            if (event->eventId == EVT_NFC_VERIFY_SUCCESS)
            {
                MasterSM_SendCommand(
                    cloudCommandQueue,
                    CMD_CLOUD_REPORT_SUCCESS
                );
                MasterSM_ChangeState(STATE_REPORTRESULT);
            }

            else if (event->eventId == EVT_NFC_VERIFY_FAILED)
            {
                MasterSM_SendCommand(
                    dispenseCommandQueue,
                    CMD_REJECT_PRODUCT
                );
                MasterSM_ChangeState(STATE_REJECTFLAG);
            } else {
                printf("Master SM: wrong event ID %d", event->eventId);
            }
            break;


        /* ---------------------------------- */
        case STATE_REPORTRESULT:

            if (event->eventId == EVT_CLOUD_REPORT_ACK)
            {
                MasterSM_SendCommand(
                    dispenseCommandQueue,
                    CMD_DISPENSE_PRODUCT
                );
                MasterSM_ChangeState(STATE_DISPENSE);

            }
            else if (event->eventId == EVT_CLOUD_REPORT_FAILED)
            {
                MasterSM_SendCommand(
                    cloudCommandQueue,
                    CMD_CLOUD_REPORT_FAILURE
                );
                MasterSM_ChangeState(STATE_ERROR);
            } else {
                printf("Master SM: wrong event ID %d", event->eventId);
            }

            break;

        /* ---------------------------------- */
        case STATE_DISPENSE:

            if (event->eventId == EVT_PRODUCT_DISPENSED)
            {
                MasterSM_ChangeState(STATE_IDLE);
            } else {
                printf("Master SM: wrong event ID %d", event->eventId);
            }
            break;

        /* ---------------------------------- */
        case STATE_REJECTFLAG:
            if (event->eventId == EVT_PRODUCT_DISPENSED)
            {
                MasterSM_ChangeState(STATE_IDLE);
            } else {
                printf("Master SM: wrong event ID %d", event->eventId);
            }
            break;

        /* ---------------------------------- */
        case STATE_ERROR:

            if (event->eventId == EVT_FATAL_ERROR)
            {
                MasterSM_ChangeState(STATE_HALT);
            } else {
                printf("Master SM: wrong event ID %d", event->eventId);
            } 
            break;

        /* ---------------------------------- */
        case STATE_HALT:

            /*
             * System requires controlled recovery.
             * Do not restart the cycle automatically.
             */

            break;

        default:
            MasterSM_ChangeState(STATE_ERROR);
            break;
    }
}


/* Master State Machine FreeRTOS task */

void MasterSM_Task(void *pvParameters)
{
    SystemEvent_t receivedEvent;

    printf("Master SM task started\n");

    while (1)
    {
        if (xQueueReceive(
                masterEventQueue,
                &receivedEvent,
                portMAX_DELAY) == pdPASS)
        {
            MasterSM_ProcessEvent(&receivedEvent);
        }
    }
}