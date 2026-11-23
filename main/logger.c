
#include "logger.h"

#include <stdbool.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "esp_timer.h"
#include "esp_spiffs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#define LOGGER_SPIFFS_PARTITION_LABEL  "storage"
#define LOGGER_SPIFFS_BASE_PATH        "/spiffs"
#define LOGGER_FILE_PATH               LOGGER_SPIFFS_BASE_PATH "/log.txt"

#define LOGGER_QUEUE_LENGTH            20
#define LOGGER_MESSAGE_LENGTH          192
#define LOGGER_FILE_NAME_LENGTH        40
#define LOGGER_TASK_NAME_LENGTH        16
#define LOGGER_TASK_STACK_SIZE         4096
#define LOGGER_TASK_PRIORITY           2

typedef struct
{
    time_t unix_timestamp;
    uint64_t uptime_ms;
    log_level_t level;
    int line;
    char file[LOGGER_FILE_NAME_LENGTH];
    char task[LOGGER_TASK_NAME_LENGTH];
    char message[LOGGER_MESSAGE_LENGTH];
} logger_message_t;

static const char * const log_level_string[] =
{
    "DEBUG",
    "INFO",
    "WARNING",
    "ERROR"
};

static QueueHandle_t logger_queue;
static TaskHandle_t logger_task_handle;
static FILE *logger_file;

static log_level_t current_level = LOG_LEVEL_DEBUG;
static uint32_t dropped_message_count;
static portMUX_TYPE logger_mux = portMUX_INITIALIZER_UNLOCKED;
static bool logger_initialized;


/* Convert Unix timestamp into readable local date and time. */
static void LOGGER_FormatTimestamp(time_t unix_timestamp,
                                   uint64_t uptime_ms,
                                   char *buffer,
                                   size_t buffer_size)
{
    struct tm time_info;

    /* Check whether the system clock has been synchronized. */
    if (unix_timestamp < (time_t)1577836800)
    {
        snprintf(buffer, buffer_size,
                 "TIME_NOT_SET +%llu ms",
                 (unsigned long long)uptime_ms);
        return;
    }

    if (localtime_r(&unix_timestamp, &time_info) == NULL)
    {
        snprintf(buffer, buffer_size, "TIME_ERROR");
        return;
    }

    strftime(buffer, buffer_size,
             "%Y-%m-%d %H:%M:%S",
             &time_info);
}


/* Background logger task. */
static void LOGGER_Task(void *parameter)
{
    logger_message_t message;

    (void)parameter;

    for (;;)
    {
        if (xQueueReceive(logger_queue, &message, portMAX_DELAY) == pdTRUE)
        {
            const char *level_name = "UNKNOWN";
            char timestamp_text[40];

            if ((message.level >= LOG_LEVEL_DEBUG) &&
                (message.level <= LOG_LEVEL_ERROR))
            {
                level_name = log_level_string[message.level];
            }

            LOGGER_FormatTimestamp(message.unix_timestamp,
                                   message.uptime_ms,
                                   timestamp_text,
                                   sizeof(timestamp_text));

            /* Print to serial console. */
            printf("[%s] [%s] [%s] [%s:%d] %s\n",
                   timestamp_text,
                   level_name,
                   message.task,
                   message.file,
                   message.line,
                   message.message);

            /* Write to SPIFFS log file. */
            if (logger_file != NULL)
            {
                fprintf(logger_file,
                        "[%s] [%s] [%s] [%s:%d] %s\n",
                        timestamp_text,
                        level_name,
                        message.task,
                        message.file,
                        message.line,
                        message.message);

                fflush(logger_file);
            }
        }
    }
}


/* Initialize logger. */
esp_err_t LOGGER_Init(void)
{
    esp_err_t err;

    const esp_vfs_spiffs_conf_t spiffs_config =
    {
        .base_path = LOGGER_SPIFFS_BASE_PATH,
        .partition_label = LOGGER_SPIFFS_PARTITION_LABEL,
        .max_files = 3,
        .format_if_mount_failed = true
    };

    if (logger_initialized)
    {
        return ESP_OK;
    }

    /*
     * Indian Standard Time = UTC + 05:30.
     * Unix timestamps themselves remain UTC-based.
     */
    setenv("TZ", "IST-5:30", 1);
    tzset();

    /* Mount SPIFFS. */
    err = esp_vfs_spiffs_register(&spiffs_config);

    if (err != ESP_OK)
    {
        printf("LOGGER: SPIFFS mount failed: %s\n",
               esp_err_to_name(err));
        return err;
    }

    /* Open log file in append mode. */
    logger_file = fopen(LOGGER_FILE_PATH, "a");

    if (logger_file == NULL)
    {
        printf("LOGGER: Could not open %s\n", LOGGER_FILE_PATH);
        (void)esp_vfs_spiffs_unregister(LOGGER_SPIFFS_PARTITION_LABEL);
        return ESP_FAIL;
    }

    /* Create logger queue. */
    logger_queue = xQueueCreate(LOGGER_QUEUE_LENGTH,
                                sizeof(logger_message_t));

    if (logger_queue == NULL)
    {
        fclose(logger_file);
        logger_file = NULL;

        (void)esp_vfs_spiffs_unregister(LOGGER_SPIFFS_PARTITION_LABEL);
        return ESP_ERR_NO_MEM;
    }

    /* Create logger background task. */
    if (xTaskCreate(LOGGER_Task,
                    "logger_task",
                    LOGGER_TASK_STACK_SIZE,
                    NULL,
                    LOGGER_TASK_PRIORITY,
                    &logger_task_handle) != pdPASS)
    {
        vQueueDelete(logger_queue);
        logger_queue = NULL;

        fclose(logger_file);
        logger_file = NULL;

        (void)esp_vfs_spiffs_unregister(LOGGER_SPIFFS_PARTITION_LABEL);
        return ESP_ERR_NO_MEM;
    }

    logger_initialized = true;

    PRINT_INFO("Logger initialized; writing to %s",
               LOGGER_FILE_PATH);

    return ESP_OK;
}


/* Set minimum log level. */
void LOGGER_SetLevel(log_level_t level)
{
    if ((level < LOG_LEVEL_DEBUG) || (level > LOG_LEVEL_ERROR))
    {
        return;
    }

    taskENTER_CRITICAL(&logger_mux);
    current_level = level;
    taskEXIT_CRITICAL(&logger_mux);
}


/* Get dropped message count. */
uint32_t LOGGER_GetDroppedCount(void)
{
    uint32_t count;

    taskENTER_CRITICAL(&logger_mux);
    count = dropped_message_count;
    taskEXIT_CRITICAL(&logger_mux);

    return count;
}


/* Main logging function. */
void LOGGER_Print(log_level_t level,
                  const char *file,
                  int line,
                  const char *format,
                  ...)
{
    logger_message_t message;
    log_level_t minimum_level;
    va_list args;
    const char *task_name;

    if ((logger_queue == NULL) || (format == NULL))
    {
        return;
    }

    if ((level < LOG_LEVEL_DEBUG) || (level > LOG_LEVEL_ERROR))
    {
        return;
    }

    taskENTER_CRITICAL(&logger_mux);
    minimum_level = current_level;
    taskEXIT_CRITICAL(&logger_mux);

    if (level < minimum_level)
    {
        return;
    }

    memset(&message, 0, sizeof(message));

    /* Capture Unix time and uptime when the log is submitted. */
    message.unix_timestamp = time(NULL);
    message.uptime_ms = (uint64_t)(esp_timer_get_time() / 1000);

    message.level = level;
    message.line = line;

    snprintf(message.file, sizeof(message.file), "%s",
             (file != NULL) ? file : "unknown");

    task_name = pcTaskGetName(NULL);

    snprintf(message.task, sizeof(message.task), "%s",
             (task_name != NULL) ? task_name : "unknown");

    va_start(args, format);
    vsnprintf(message.message, sizeof(message.message), format, args);
    va_end(args);

    /* Non-blocking queue operation. */
    if (xQueueSend(logger_queue, &message, 0) != pdPASS)
    {
        taskENTER_CRITICAL(&logger_mux);
        dropped_message_count++;
        taskEXIT_CRITICAL(&logger_mux);
    }
}


/* Log function return code. */
void LOGGER_PrintReturn(const char *file,
                        int line,
                        const char *function,
                        long return_code)
{
    LOGGER_Print((return_code == 0) ? LOG_LEVEL_INFO : LOG_LEVEL_ERROR,
                 file,
                 line,
                 "%s() returned: %ld [%s]",
                 (function != NULL) ? function : "unknown",
                 return_code,
                 (return_code == 0) ? "SUCCESS" : "FAILURE");
}


/* Log condition result. */
void LOGGER_PrintCheck(const char *file,
                       int line,
                       const char *description,
                       int result)
{
    LOGGER_Print(result ? LOG_LEVEL_INFO : LOG_LEVEL_ERROR,
                 file,
                 line,
                 "%s : %s",
                 (description != NULL) ? description : "Condition",
                 result ? "PASS" : "FAIL");
}


/* Diagnostic function to read stored log file. */
void LOGGER_TestFile(void)
{
    FILE *file;
    char line[256];

    file = fopen(LOGGER_FILE_PATH, "r");

    if (file == NULL)
    {
        printf("Log file does not exist!\n");
        return;
    }

    printf("\n--- LOG FILE CONTENTS ---\n");

    while (fgets(line, sizeof(line), file) != NULL)
    {
        printf("%s", line);
    }

    printf("\n--- END OF LOG FILE ---\n");

    fclose(file);
}
