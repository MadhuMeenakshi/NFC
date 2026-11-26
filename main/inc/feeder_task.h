#ifndef FEEDER_TASK_H
#define FEEDER_TASK_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"



#define FEEDER_COMMAND_QUEUE_LENGTH    5
#define FEEDER_TASK_STACK_SIZE        4096
#define FEEDER_TASK_PRIORITY          5

BaseType_t FeederTask_Init(void);

void Feeder_Task(void *pvParameters);

#endif