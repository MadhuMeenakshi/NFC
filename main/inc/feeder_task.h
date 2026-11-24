#ifndef FEEDER_TASK_H
#define FEEDER_TASK_H

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

/* Create the Feeder FreeRTOS Task */
BaseType_t FeederTask_Create(QueueHandle_t feederQueue);

#endif /* FEEDER_TASK_H */