#ifndef MOCK_ESP_FREERTOS_H
#define MOCK_ESP_FREERTOS_H

#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"

/* SPIFFS controls */
extern esp_err_t mock_spiffs_register_result;
extern esp_err_t mock_spiffs_unregister_result;
extern int mock_spiffs_register_calls;
extern int mock_spiffs_unregister_calls;

/* Queue controls */
extern int mock_queue_create_fail;
extern int mock_queue_send_result;
extern int mock_queue_create_calls;
extern int mock_queue_send_calls;
extern int mock_queue_delete_calls;

/* Queue message capture */
extern unsigned char mock_last_queue_message[1024];
extern size_t mock_last_queue_message_size;

/* Task controls */
extern int mock_task_create_result;
extern int mock_task_create_calls;
extern const char *mock_task_name;

/* Timer control */
extern int64_t mock_timer_value;

/* Reset all mock settings and counters */
void MOCK_Reset(void);

#endif
