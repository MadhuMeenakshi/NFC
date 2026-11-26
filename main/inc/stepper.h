#ifndef STEPPER_H
#define STEPPER_H

#include "esp_err.h"

/* Initialize the stepper motor module */
esp_err_t stepper_init(void);

/* Start continuous forward rotation */
esp_err_t stepper_move_forward(void);

/* Start continuous backward rotation */
esp_err_t stepper_move_backward(void);

/* Stop motor movement */
esp_err_t stepper_stop(void);

/* Enable motor driver */
esp_err_t stepper_enable(void);

/* Disable motor driver */
esp_err_t stepper_disable(void);

#endif /* STEPPER_H */