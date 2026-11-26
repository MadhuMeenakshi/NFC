/**
 * @file hal_gpio.h
 * @brief Hardware Abstraction Layer (HAL) for GPIO operations on ESP32.
 * 
 * This header file defines the GPIO API for initializing, configuring, and controlling GPIO pins on the ESP32 platform. 
 * It provides a consistent interface for GPIO operations, including setting pin modes, 
 * levels, pull-up/pull-down configurations, drive strengths, and interrupt handling.'
 * 
 * Typical usage involves initializing a GPIO pin with a specific configuration, 
 * setting its level, and optionally configuring interrupts.
 * 
 * Usage example:
 * @code
 * hal_gpio_config_t gpio_config = {
 *     .mode = HAL_GPIO_MODE_OUTPUT,    
 *    .pull = HAL_GPIO_PULLUP,
 *    .drive = HAL_GPIO_DRIVE_STRONG,
 *   .intr_type = HAL_GPIO_INTR_DISABLE
 * };
 * hal_gpio_init(GPIO_NUM_5, &gpio_config);
 * hal_gpio_set_level(GPIO_NUM_5, 1); // Set GPIO 5 high
 * @endcode
 * 
 * Pin names are defined in the esp32.h header file, which maps logical pin names to physical GPIO numbers.
 * 
 * Return values are of type hal_status_t, indicating success (HAL_OK) or specific error conditions (e.g., HAL_ERROR, HAL_INVALID_ARG).
 * 
 * @note This file is part of the HAL BSP (Board Support Package) for ESP32.
 * 
 * @version 1.0
 * @date 2024-06-15
 * 
 */

#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include <stdint.h>
#include "esp32.h"         /* Include the ESP32-specific GPIO definitions */
#include "hal_common.h"    /* Include the common HAL definitions */
#include "driver/gpio.h"   /* Include the ESP32 GPIO driver definitions */

/*
* GPIO direction
*/
/** @brief GPIO mode enumeration
 *  @note The GPIO mode determines whether the pin is configured as input, output, or both.
 *  The open-drain modes allow for external pull-up resistors to be used.
 */
typedef enum {
    HAL_GPIO_MODE_INPUT = 0, /*!< GPIO input mode */
    HAL_GPIO_MODE_OUTPUT,    /*!< GPIO output mode */
    HAL_GPIO_MODE_OUTPUT_OD = 6, /*!< GPIO output open-drain mode */
    HAL_GPIO_MODE_INPUT_OUTPUT = 3, /*!< GPIO input and output mode */
    HAL_GPIO_MODE_INPUT_OUTPUT_OD = 7, /*!< GPIO input and output open-drain mode */
} hal_gpio_mode_t;

/*
* GPIO pull configuration
*/
/**
 * @brief GPIO pull-up/pull-down configuration enumeration
 * @note The pull configuration determines whether the GPIO pin is pulled up, pulled down, or left floating when not driven.
 *       The HAL_GPIO_PULL_UP_DOWN option enables both pull-up and pull-down resistors, which can be useful for certain applications.   
 *  On esp32, GPIO 34-39 are input-only pins and do not support pull-up or pull-down configurations.
 */
typedef enum {
    HAL_GPIO_PULL_FLOATING = 0, /*!< GPIO floating (no pull-up or pull-down) */
    HAL_GPIO_PULLUP = 1,        /*!< GPIO pull-up enabled */
    HAL_GPIO_PULLDOWN = 2,      /*!< GPIO pull-down enabled */
    HAL_GPIO_PULL_UP_DOWN = 3, /*!< GPIO pull-up and pull-down enabled */
} hal_gpio_pull_t;

/*
* Output drive strength configuration
*/
/**
 * @brief GPIO output drive strength configuration enumeration
 * @note The drive strength determines the current driving capability of the GPIO pin when configured as an output.
 *       Higher drive strengths allow for faster signal transitions and can drive larger loads, but may consume more power.
 *       The HAL_GPIO_DRIVE_MAX option maps to the strongest drive strength available on the ESP32.
 */
typedef enum {
    HAL_GPIO_DRIVE_WEAK = 0, /*!< Drive strength level 0 */
    HAL_GPIO_DRIVE_STRONG,     /*!< Drive strength level 1 */
    HAL_GPIO_DRIVE_DEFAULT,     /*!< Drive strength level 2 */
    HAL_GPIO_DRIVE_STRONGEST,     /*!< Drive strength level 3 */
    HAL_GPIO_DRIVE_MAX,    /*!< Drive strength level 4 */
} hal_gpio_drive_strength_t;

/*
* Interrupt configuration for GPIO pins
*/
/**
 * @brief GPIO interrupt type enumeration
 * @note The interrupt type determines the trigger condition for the GPIO interrupt.
 */
typedef enum {
    HAL_GPIO_INTR_DISABLE = 0, /*!< Disable GPIO interrupt */
    HAL_GPIO_INTR_POSEDGE,     /*!< Interrupt on rising edge */
    HAL_GPIO_INTR_NEGEDGE,     /*!< Interrupt on falling edge */
    HAL_GPIO_INTR_ANYEDGE,     /*!< Interrupt on both edges */
    HAL_GPIO_INTR_LOW_LEVEL,   /*!< Interrupt on low level */
    HAL_GPIO_INTR_HIGH_LEVEL,  /*!< Interrupt on high level */
} hal_gpio_intr_type_t;

/*
* GPIO configuration structure
*/
/**
 * @brief GPIO configuration structure
 * @note This structure holds the configuration parameters for a GPIO pin.
 */
typedef struct {
    hal_gpio_mode_t mode;         /*!< GPIO mode */
    hal_gpio_pull_t pull;   /*!< GPIO pull-up configuration */
    hal_gpio_drive_strength_t drive; /*!< GPIO output drive strength configuration */
    hal_gpio_intr_type_t intr_type; /*!< GPIO interrupt type */
} hal_gpio_config_t;

/*
* GPIO API declarations
*/

/*
* Initialize a GPIO pin with the specified configuration
*/
/** 
 *  @brief Initialize a GPIO pin with the specified configuration
 *  @param gpio_num GPIO number
 *  @param config GPIO configuration structure
 *  @return HAL status
 */
hal_status_t hal_gpio_init(gpio_num_t gpio_num, const hal_gpio_config_t *config);   

/* 
* Set the output level of a GPIO pin
*/
/** 
 *  @brief Set the output level of a GPIO pin
 *  @param gpio_num GPIO number
 *  @param level Output level (0 or 1)
 *  @return HAL status
 */
hal_status_t hal_gpio_set_level(gpio_num_t gpio_num, uint32_t level);

/*
* Get the input level of a GPIO pin
*/
/** 
 *  @brief Get the input level of a GPIO pin
 *  @param gpio_num GPIO number
 *  @param level Pointer to store the input level
 *  @return HAL status
 */
hal_status_t hal_gpio_get_level(gpio_num_t gpio_num, uint32_t *level);

/*
* Deinitialize a GPIO pin (reset to default state)
*/
/** 
 *  @brief Deinitialize a GPIO pin (reset to default state)
 *  @param gpio_num GPIO number
 *  @return HAL status
 */
hal_status_t hal_gpio_deinit(gpio_num_t gpio_num);

/*
* Toggle the output level of a GPIO pin
*/
/** 
 *  @brief Toggle the output level of a GPIO pin
 *  @param gpio_num GPIO number
 *  @return HAL status
 */
hal_status_t hal_gpio_toggle(gpio_num_t gpio_num);

/*
* Set mode of a GPIO pin
*/
/** 
 *  @brief Set the mode of a GPIO pin
 *  @param gpio_num GPIO number
 *  @param mode GPIO mode
 *  @return HAL status
 */
hal_status_t hal_gpio_set_mode(gpio_num_t gpio_num, hal_gpio_mode_t mode);

/*
* Set pull-up/pull-down configuration of a GPIO pin
*/
/** 
 *  @brief Set pull-up/pull-down configuration of a GPIO pin
 *  @param gpio_num GPIO number
 *  @param pull Pull-up/pull-down configuration
 *  @return HAL status
 */
hal_status_t hal_gpio_set_pull_mode(gpio_num_t gpio_num, hal_gpio_pull_t pull);

/*
* Set output drive strength of a GPIO pin
*/
/** 
 *  @brief Set output drive strength of a GPIO pin
 *  @param gpio_num GPIO number
 *  @param drive Output drive strength configuration
 *  @return HAL status
 */
hal_status_t hal_gpio_set_drive_strength(gpio_num_t gpio_num, hal_gpio_drive_strength_t drive);

/* 
* Interrupt initialization
*/
/**
 *  @brief Initialize GPIO interrupt
 *  @param gpio_num GPIO number
 *  @param intr_type Interrupt type
 *  @return HAL status
 */
hal_status_t hal_gpio_intr_init(gpio_num_t gpio_num, hal_gpio_intr_type_t intr_type);

/*
* Deinitialize GPIO interrupt
*/
/**
 *  @brief Deinitialize GPIO interrupt
 *  @param gpio_num GPIO number
 *  @return HAL status
 */
hal_status_t hal_gpio_intr_deinit(gpio_num_t gpio_num);

/*
* Set GPIO interrupt type
*/
/** 
 *  @brief Set GPIO interrupt type
 *  @param gpio_num GPIO number
 *  @param intr_type Interrupt type
 *  @return HAL status
 */
hal_status_t hal_gpio_set_intr_type(gpio_num_t gpio_num, hal_gpio_intr_type_t intr_type);

/*
* Add GPIO interrupt handler
*/
/** 
 *  @brief Add GPIO interrupt handler
 *  @param gpio_num GPIO number
 *  @param handler Interrupt handler function
 *  @param arg Argument to pass to the interrupt handler
 *  @return HAL status
 */
hal_status_t hal_gpio_add_intr_handler(gpio_num_t gpio_num, void (*handler)(void*), void *arg);



#endif // HAL_GPIO_H