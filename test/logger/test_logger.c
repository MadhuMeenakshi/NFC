#include "unity.h"
#include "logger.h"
#include "mock_esp_freertos.h"
#include <time.h>
#include <stdint.h>
#include <string.h>

void test_logger_dropped_message(void);
typedef struct
{
    time_t unix_timestamp;
    uint64_t uptime_ms;
    log_level_t level;
    int line;
    char file[40];
    char task[16];
    char message[192];
} test_logger_message_t;

void setUp(void) {}
void tearDown(void) {}

void test_logger_initialization(void)
{
    TEST_ASSERT_EQUAL_INT(ESP_OK, LOGGER_Init());
    TEST_ASSERT_EQUAL_INT(1, mock_spiffs_register_calls);
    TEST_ASSERT_EQUAL_INT(1, mock_queue_create_calls);
    TEST_ASSERT_EQUAL_INT(1, mock_task_create_calls);
}

void test_logger_level_filtering(void)
{
    LOGGER_SetLevel(LOG_LEVEL_ERROR);

    int previous_send_calls = mock_queue_send_calls;

    PRINT_INFO("This message should be filtered");

    TEST_ASSERT_EQUAL_INT(previous_send_calls, mock_queue_send_calls);

    PRINT_ERROR("Captured error message");

    TEST_ASSERT_EQUAL_INT(previous_send_calls + 1, mock_queue_send_calls);
    TEST_ASSERT_EQUAL_INT(sizeof(test_logger_message_t),
                         mock_last_queue_message_size);

    test_logger_message_t *captured =
        (test_logger_message_t *)mock_last_queue_message;

    TEST_ASSERT_EQUAL_INT(LOG_LEVEL_ERROR, captured->level);
    TEST_ASSERT_EQUAL_STRING("Captured error message", captured->message);
    TEST_ASSERT_EQUAL_STRING("unit_test_task", captured->task);
    TEST_ASSERT_TRUE(captured->uptime_ms > 0);
    TEST_ASSERT_TRUE(strlen(captured->file) > 0);
}

void test_logger_invalid_level(void)
{
    int previous_send_calls = mock_queue_send_calls;

    LOGGER_SetLevel((log_level_t)99);
    PRINT_INFO("Logger level remains unchanged");

    TEST_ASSERT_EQUAL_INT(previous_send_calls, mock_queue_send_calls);
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_logger_initialization);
    RUN_TEST(test_logger_level_filtering);
    RUN_TEST(test_logger_invalid_level);
    RUN_TEST(test_logger_dropped_message);

    return UNITY_END();
}

void test_logger_dropped_message(void)
{
    uint32_t previous_dropped = LOGGER_GetDroppedCount();

    mock_queue_send_result = pdFALSE;

    PRINT_ERROR("Simulated queue failure");

    TEST_ASSERT_EQUAL_UINT32(previous_dropped + 1,
                             LOGGER_GetDroppedCount());

    mock_queue_send_result = pdPASS;
}
