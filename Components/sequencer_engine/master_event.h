#ifndef MASTER_EVENTS_H
#define MASTER_EVENTS_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    EVT_NONE = 0,
    /* Cycle and Cloud events */
    EVT_CYCLE_START_REQ,        // Start event for fetching the jobs.
    EVT_JOB_ASSIGNED,           // Event Job successfully Fetched
    EVT_CLOUD_JOB_FAILED,       // Job Fetching Failed Retry
    EVT_CLOUD_REPORT_ACK,       // MES backend change success
    EVT_CLOUD_REPORT_FAILED,    // MES timeout
    /* Feeder events */
    EVT_PRODUCT_POSITIONED,     // Lable has been Positioned successfully
    EVT_FEEDER_FAILED,          // Time-out / Sensor Jam
    /* NFC events */
    EVT_TAG_DETECTED,           // Tag Detected Successfully
    EVT_TAG_NOT_FOUND,          // No-Tag Detected
    EVT_NFC_WRITE_SUCCESS,      // Write to NFC Tag Success
    EVT_NFC_WRITE_FAILED,       // Write to NFC Tag Failed
    EVT_NFC_VERIFY_SUCCESS,     // NFC Tag Verivication Success
    EVT_NFC_VERIFY_FAILED,      // NFC Tag Verification Failed
    /* Dispense / Reject events */
    EVT_PRODUCT_DISPENSED,      // Product Despence for Successfull NFC Write
    // EVT_PRODUCT_REJECTED,       // Need more Analysis
    // EVT_DISPENSE_FAILED,        // Need more Analysis
    // EVT_REJECT_FAILED,          // Need more Analysis
    /* General events */
    // EVT_OPERATION_TIMEOUT,   // Analysis on Timeout oeprations
    EVT_FATAL_ERROR             // Hardware Failures need to reset the system 
} SystemEventId_t;

typedef struct
{
    SystemEventId_t eventId;
} SystemEvent_t;

#endif