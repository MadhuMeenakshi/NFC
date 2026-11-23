
#ifndef STEPPER_H
#define STEPPER_H

#include <stdint.h>
#include "esp_err.h"

esp_err_t stepper_init(void);
esp_err_t stepper_enable(void);
esp_err_t stepper_disable(void);
esp_err_t stepper_move_steps(uint32_t steps);

#endif
