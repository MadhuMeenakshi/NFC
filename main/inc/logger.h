#ifndef LOGGER_H
#define LOGGER_H

#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARNING,
    LOG_LEVEL_ERROR
} log_level_t;

/* Call once from app_main(), before application tasks start. */
esp_err_t LOGGER_Init(void);

/* Set the minimum log level. */
void LOGGER_SetLevel(log_level_t level);

/* Returns the number of messages dropped because the queue was full. */
uint32_t LOGGER_GetDroppedCount(void);

void LOGGER_Print(log_level_t level,
                  const char *file,
                  int line,
                  const char *format,
                  ...);

void LOGGER_PrintReturn(const char *file,
                        int line,
                        const char *function,
                        long return_code);

void LOGGER_PrintCheck(const char *file,
                       int line,
                       const char *description,
                       int result);

void LOGGER_TestFile(void);

#define PRINT_DEBUG(...) \
    LOGGER_Print(LOG_LEVEL_DEBUG, __FILE__, __LINE__, __VA_ARGS__)

#define PRINT_INFO(...) \
    LOGGER_Print(LOG_LEVEL_INFO, __FILE__, __LINE__, __VA_ARGS__)

#define PRINT_WARNING(...) \
    LOGGER_Print(LOG_LEVEL_WARNING, __FILE__, __LINE__, __VA_ARGS__)

#define PRINT_ERROR(...) \
    LOGGER_Print(LOG_LEVEL_ERROR, __FILE__, __LINE__, __VA_ARGS__)

#define PRINT_RETURN(ret) \
    LOGGER_PrintReturn(__FILE__, __LINE__, __func__, (long)(ret))

#define PRINT_CHECK(condition, description) \
    LOGGER_PrintCheck(__FILE__, __LINE__, (description), !!(condition))

#define PRINT_VALUE(name, format, value) \
    PRINT_DEBUG(name " = " format, (value))

#ifdef __cplusplus
}
#endif

#endif /* LOGGER_H */
