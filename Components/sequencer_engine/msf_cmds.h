#ifndef MASTER_COMMANDS_H
#define MASTER_COMMANDS_H

#include <stdint.h>

/*
 * Commands sent by Master State Machine
 * to individual subsystem tasks.
 */

typedef enum
{
    CMD_NONE = 0,

    /* Cloud Task Commands */
    CMD_CLOUD_FETCH_JOB,
    CMD_CLOUD_REPORT_SUCCESS,
    CMD_CLOUD_REPORT_FAILURE,

    /* Feeder Task Commands */
    CMD_FEEDER_INDEX_PRODUCT,
    CMD_FEEDER_STOP,
    // CMD_FEEDER_RESET,

    /* NFC Task Commands */
    CMD_NFC_DETECT_TAG,
    CMD_NFC_WRITE_DATA,
    CMD_NFC_READ_DATA,
    CMD_NFC_VERIFY_DATA,
    // CMD_NFC_RESET,

    /* Dispense Task Commands */
    CMD_DISPENSE_PRODUCT,
    CMD_REJECT_PRODUCT,
    CMD_DISPENSE_STOP,

    /* Common Control Commands */
    CMD_TASK_INITIALIZE,
    CMD_TASK_START,
    CMD_TASK_ABORT,

} SystemCommandId_t;

/*
 * Command message structure
 * Used for communication between Master and subsystem tasks.
 */

typedef struct
{
    SystemCommandId_t commandId;

} SystemCommand_t;

#endif /* MASTER_COMMANDS_H */