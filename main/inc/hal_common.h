#ifndef HAL_COMMON_H
#define HAL_COMMON_H

/*
* Common HAL status codes
*/

typedef enum {
    HAL_OK = 0,
    HAL_ERROR = -1,
    HAL_BUSY = -2,
    HAL_TIMEOUT = -3,
    HAL_INVALID_ARG = -4,
} hal_status_t;

#endif // HAL_COMMON_H