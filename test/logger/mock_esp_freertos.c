#include <stdlib.h>
#include <string.h>

#include "esp_err.h"
#include "esp_timer.h"
#include "esp_spiffs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "mock_esp_freertos.h"

/* ================= MOCK CONFIGURATION ================= */

/* SPIFFS */
esp_err_t mock_spiffs_register_result = ESP_OK;
esp_err_t mock_spiffs_unregister_result = ESP_OK;
int mock_spiffs_register_calls = 0;
int mock_spiffs_unregister_calls = 0;

/* Queue */
int mock_queue_create_fail = 0;
int mock_queue_send_result = pdPASS;
int mock_queue_create_calls = 0;
int mock_queue_send_calls = 0;
int mock_queue_delete_calls = 0;

/* Queue message capture */
unsigned char mock_last_queue_message[1024];
size_t mock_last_queue_message_size = 0;
static size_t mock_queue_item_size = 0;

/* Task */
int mock_task_create_result = pdPASS;
int mock_task_create_calls = 0;
const char *mock_task_name = "unit_test_task";

/* Timer */
int64_t mock_timer_value = 1000000;

/* ================= MOCK RESET ================= */

void MOCK_Reset(void)
{
    mock_spiffs_register_result = ESP_OK;
    mock_spiffs_unregister_result = ESP_OK;
    mock_spiffs_register_calls = 0;
    mock_spiffs_unregister_calls = 0;

    mock_queue_create_fail = 0;
    mock_queue_send_result = pdPASS;
    mock_queue_create_calls = 0;
    mock_queue_send_calls = 0;
    mock_queue_delete_calls = 0;

    memset(mock_last_queue_message, 0,
           sizeof(mock_last_queue_message));
    mock_last_queue_message_size = 0;
    mock_queue_item_size = 0;

    mock_task_create_result = pdPASS;
    mock_task_create_calls = 0;
    mock_task_name = "unit_test_task";

    mock_timer_value = 1000000;
}

/* ================= ESP ERROR MOCK ================= */

const char *esp_err_to_name(esp_err_t err)
{
    switch (err)
    {
        case ESP_OK:
            return "ESP_OK";

        case ESP_FAIL:
            return "ESP_FAIL";

        case ESP_ERR_NO_MEM:
            return "ESP_ERR_NO_MEM";

        default:
            return "UNKNOWN_ERROR";
    }
}

/* ================= TIMER MOCK ================= */

int64_t esp_timer_get_time(void)
{
    return mock_timer_value;
}

/* ================= SPIFFS MOCK ================= */

esp_err_t esp_vfs_spiffs_register(
    const esp_vfs_spiffs_conf_t *conf)
{
    (void)conf;

    mock_spiffs_register_calls++;

    return mock_spiffs_register_result;
}

esp_err_t esp_vfs_spiffs_unregister(
    const char *partition_label)
{
    (void)partition_label;

    mock_spiffs_unregister_calls++;

    return mock_spiffs_unregister_result;
}

/* ================= QUEUE MOCK ================= */

QueueHandle_t xQueueCreate(unsigned int queue_length,
                           unsigned int item_size)
{
    mock_queue_create_calls++;

    if (mock_queue_create_fail)
    {
        return NULL;
    }

    (void)queue_length;

    mock_queue_item_size = item_size;

    return malloc(1);
}

int xQueueSend(QueueHandle_t queue,
               const void *item,
               TickType_t ticks_to_wait)
{
    (void)queue;
    (void)ticks_to_wait;

    mock_queue_send_calls++;

    if (mock_queue_send_result == pdPASS && item != NULL)
    {
        size_t copy_size = mock_queue_item_size;

        if (copy_size > sizeof(mock_last_queue_message))
        {
            copy_size = sizeof(mock_last_queue_message);
        }

        memcpy(mock_last_queue_message, item, copy_size);
        mock_last_queue_message_size = copy_size;
    }

    return mock_queue_send_result;
}

int xQueueReceive(QueueHandle_t queue,
                 void *buffer,
                 TickType_t ticks_to_wait)
{
    (void)queue;
    (void)buffer;
    (void)ticks_to_wait;

    return pdFALSE;
}

void vQueueDelete(QueueHandle_t queue)
{
    mock_queue_delete_calls++;

    free(queue);
}

/* ================= TASK MOCK ================= */

BaseType_t xTaskCreate(TaskFunction_t task_function,
                       const char *name,
                       uint32_t stack_size,
                       void *parameter,
                       UBaseType_t priority,
                       TaskHandle_t *task_handle)
{
    (void)task_function;
    (void)name;
    (void)stack_size;
    (void)parameter;
    (void)priority;

    mock_task_create_calls++;

    if (mock_task_create_result != pdPASS)
    {
        if (task_handle != NULL)
        {
            *task_handle = NULL;
        }

        return mock_task_create_result;
    }

    if (task_handle != NULL)
    {
        *task_handle = NULL;
    }

    return pdPASS;
}

const char *pcTaskGetName(TaskHandle_t task_handle)
{
    (void)task_handle;

    return mock_task_name;
}
