#ifndef FREERTOS_QUEUE_H
#define FREERTOS_QUEUE_H

#include "FreeRTOS.h"

typedef void *QueueHandle_t;

QueueHandle_t xQueueCreate(unsigned int queue_length,
                           unsigned int item_size);

int xQueueSend(QueueHandle_t queue,
               const void *item,
               TickType_t ticks_to_wait);

int xQueueReceive(QueueHandle_t queue,
                 void *buffer,
                 TickType_t ticks_to_wait);

void vQueueDelete(QueueHandle_t queue);

#endif
