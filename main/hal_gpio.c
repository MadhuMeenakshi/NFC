/**
 * @file hal_gpio.c
 * @brief Hardware Abstraction Layer (HAL) for GPIO operations on ESP32.
 * This source file implements the GPIO API for initializing, configuring, and controlling GPIO pins on the ESP32 platform.
 * 
 * Typical usage involves initializing a GPIO pin with a specific configuration, 
 * setting its level, and optionally configuring interrupts.
 * 
 * See hal_gpio.h for detailed API documentation.
 */

#include "esp32.h"
#include "hal_gpio.h"
#include "hal_common.h"
#include "esp_err.h"

/*
* Initialize a GPIO pin with the specified configuration
*/

/**
 * @brief Initialize a GPIO pin with the specified configuration.
 *
 * Validates the pin and every field of the config, then applies mode, pull
 * and drive strength through the individual setter functions.
 *
 * @param gpio_num  GPIO number.
 * @param config    Pointer to the GPIO configuration structure.
 * @return HAL_OK on success, HAL_INVALID_ARG on bad input, otherwise the
 *         error returned by the failing setter.
 *
 */
hal_status_t hal_gpio_init(gpio_num_t gpio_num, const hal_gpio_config_t *config)
{
    hal_status_t ret;

    if(config == NULL) {
        return HAL_INVALID_ARG;
    }

    if (gpio_num < GPIO_NUM_0 || gpio_num >= GPIO_NUM_MAX) {
        return HAL_INVALID_ARG;
    }

    if(config->mode < HAL_GPIO_MODE_INPUT || config->mode > HAL_GPIO_MODE_INPUT_OUTPUT_OD) {
        return HAL_INVALID_ARG;
      
    }

    if(config->pull < HAL_GPIO_PULL_FLOATING || config->pull > HAL_GPIO_PULL_UP_DOWN) {
        return HAL_INVALID_ARG;
    }

    if(config->drive < HAL_GPIO_DRIVE_WEAK || config->drive > HAL_GPIO_DRIVE_MAX) {
        return HAL_INVALID_ARG;
    }

    // Set the GPIO mode
    ret = hal_gpio_set_mode(gpio_num, config->mode);
    if (ret != HAL_OK) {
        return ret;
    }

    // Set the pull-up/pull-down configuration
    ret = hal_gpio_set_pull_mode(gpio_num, config->pull);
    if (ret != HAL_OK) {
        return ret;
    }

    // Set the output drive strength
    ret = hal_gpio_set_drive_strength(gpio_num, config->drive);
    if (ret != HAL_OK) {
        return ret;
    }

    return HAL_OK;
} 


/*
* Map HAL GPIO mode to ESP-IDF GPIO mode
*/

/**
 * @brief Map a HAL GPIO mode to the ESP-IDF gpio_mode_t.
 *
 * Internal helper (static, not part of the public API).
 *
 * @param gpio_num  GPIO number (currently unused; kept for future per-pin rules).
 * @param mode      HAL GPIO mode.
 * @return Matching ESP-IDF mode, or GPIO_MODE_DISABLE for an unknown value.
 */
static gpio_mode_t hal_gpio_mode_to_esp(gpio_num_t gpio_num, hal_gpio_mode_t mode)
{
    switch ((int)mode) {
        case HAL_GPIO_MODE_INPUT:
            return GPIO_MODE_INPUT;

        case HAL_GPIO_MODE_OUTPUT:
            return GPIO_MODE_OUTPUT;

        case HAL_GPIO_MODE_OUTPUT_OD:
            return GPIO_MODE_OUTPUT_OD;

        case HAL_GPIO_MODE_INPUT_OUTPUT:
            return GPIO_MODE_INPUT_OUTPUT;

        case HAL_GPIO_MODE_INPUT_OUTPUT_OD:
            return GPIO_MODE_INPUT_OUTPUT_OD;

        default:
            return GPIO_MODE_DISABLE; // Default to disable if invalid mode
    }
}

/*
* Set mode of a GPIO pin
*/
/**
 * @brief Set the mode (direction / output type) of a GPIO pin.
 *
 * @param gpio_num  GPIO number.
 * @param mode      HAL GPIO mode.
 * @return HAL_OK, HAL_INVALID_ARG for a bad pin, HAL_ERROR if the driver
 *         rejects the request (e.g. output mode on input-only GPIO 34-39).
 */
hal_status_t hal_gpio_set_mode(gpio_num_t gpio_num, hal_gpio_mode_t mode)
{
    esp_err_t ret;
    if (gpio_num < GPIO_NUM_0 || gpio_num >= GPIO_NUM_MAX) {
        return HAL_INVALID_ARG;
    }

    // Map HAL GPIO mode to ESP-IDF GPIO mode
    gpio_mode_t esp_mode = hal_gpio_mode_to_esp(gpio_num, mode);

    // Set the GPIO mode
    ret = gpio_set_direction(gpio_num, esp_mode);
    
    if (ret != ESP_OK) {
        return HAL_ERROR;
    }

    return HAL_OK;
}

/*
* Set pull-up/pull-down configuration of a GPIO pin
*/
/**
 * @brief Set the internal pull-up / pull-down configuration of a GPIO pin.
 *
 * @param gpio_num  GPIO number.
 * @param pull      HAL pull configuration.
 * @return HAL_OK, HAL_INVALID_ARG (bad pin or pull value) or HAL_ERROR.
 *
 * @note GPIO 34-39 have no internal pull resistors; the driver will return
 *       an error for pull requests on those pins.
 */
hal_status_t hal_gpio_set_pull_mode(gpio_num_t gpio_num, hal_gpio_pull_t pull)
{
    esp_err_t ret;
    gpio_pull_mode_t esp_pull;
    if (gpio_num < GPIO_NUM_0 || gpio_num >= GPIO_NUM_MAX) {
        return HAL_INVALID_ARG;
    }

    // Set the pull-up/pull-down configuration
    switch (pull) {
        case HAL_GPIO_PULL_FLOATING:
            esp_pull = GPIO_FLOATING;
            break;
        case HAL_GPIO_PULLUP:
            esp_pull = GPIO_PULLUP_ONLY;
            break;
        case HAL_GPIO_PULLDOWN:
            esp_pull = GPIO_PULLDOWN_ONLY;
            break;
        case HAL_GPIO_PULL_UP_DOWN:
            esp_pull = GPIO_PULLUP_PULLDOWN;
            break;
        default:
            return HAL_INVALID_ARG; // Invalid pull configuration
    }

    ret = gpio_set_pull_mode(gpio_num, esp_pull);
    if (ret != ESP_OK) {
        return HAL_ERROR;
    }

    return HAL_OK;
}

/*
* Set output drive strength of a GPIO pin
*/ 
/**
 * @brief Set the output drive strength of a GPIO pin.
 *
 * @param gpio_num  GPIO number.
 * @param drive     HAL drive strength.
 * @return HAL_OK, HAL_INVALID_ARG (bad pin or drive value) or HAL_ERROR.
 */
hal_status_t hal_gpio_set_drive_strength(gpio_num_t gpio_num, hal_gpio_drive_strength_t drive)
{
    esp_err_t ret;
    gpio_drive_cap_t esp_drive;
    if (gpio_num < GPIO_NUM_0 || gpio_num >= GPIO_NUM_MAX) {
        return HAL_INVALID_ARG;
    }
    switch(drive) {
        case HAL_GPIO_DRIVE_WEAK:
            esp_drive = GPIO_DRIVE_CAP_0;
            break;
        case HAL_GPIO_DRIVE_STRONG:
            esp_drive = GPIO_DRIVE_CAP_1;
            break;
        case HAL_GPIO_DRIVE_DEFAULT:
            esp_drive = GPIO_DRIVE_CAP_DEFAULT;
            break;
        case HAL_GPIO_DRIVE_STRONGEST:
            esp_drive = GPIO_DRIVE_CAP_3;
            break;
        case HAL_GPIO_DRIVE_MAX:
            esp_drive = GPIO_DRIVE_CAP_3; // Map to strongest for max
            break;
        default:
            return HAL_INVALID_ARG; // Invalid drive strength
    }

    // Set the output drive strength
    ret = gpio_set_drive_capability(gpio_num, esp_drive);
    if (ret != ESP_OK) {
        return HAL_ERROR;
    }

    return HAL_OK;
}

/* 
* Set the output level of a GPIO pin
*/
/**
 * @brief Set the output level of a GPIO pin.
 *
 * @param gpio_num  GPIO number.
 * @param level     Output level (0 = low, 1 = high).
 * @return HAL_OK, HAL_INVALID_ARG (bad pin or level > 1) or HAL_ERROR.
 */
hal_status_t hal_gpio_set_level(gpio_num_t gpio_num, uint32_t level)
{
    if (gpio_num < GPIO_NUM_0 || gpio_num >= GPIO_NUM_MAX) {
        return HAL_INVALID_ARG;
    }

    if(level > 1) {
        return HAL_INVALID_ARG; // Level should be 0 or 1
    }

    // Set the GPIO level
    esp_err_t ret = gpio_set_level(gpio_num, level);
    if (ret != ESP_OK) {
        return HAL_ERROR;
    }

    return HAL_OK;
}

/*
* Get the input level of a GPIO pin
*/
/**
 * @brief Get the input level of a GPIO pin.
 *
 * @param gpio_num  GPIO number.
 * @param level     Pointer that receives the level (0 or 1).
 * @return HAL_OK, HAL_INVALID_ARG (NULL pointer) or HAL_ERROR (bad pin).
 *
 * @note An invalid pin number returns HAL_ERROR here, while most other
 *       functions return HAL_INVALID_ARG for the same condition.
 */

hal_status_t hal_gpio_get_level(gpio_num_t gpio_num, uint32_t *level)
{
    if (gpio_num < GPIO_NUM_0 || gpio_num >= GPIO_NUM_MAX) {
        return HAL_ERROR;
    }

    if(level == NULL) {
        return HAL_INVALID_ARG;
    }

    int gpio_level = gpio_get_level(gpio_num);
    if (gpio_level < 0) {
        return HAL_ERROR; // Error getting level
    }  

    *level = (uint32_t)gpio_level;
    return HAL_OK;
}

/*
* Toggle the output level of a GPIO pin
*/
/**
 * @brief Toggle the output level of a GPIO pin.
 *
 * Implemented as read-then-write, so it is not atomic: do not call it on the
 * same pin from several tasks/ISRs without protection.
 *
 * @param gpio_num  GPIO number.
 * @return HAL_OK, or the error from hal_gpio_get_level()/hal_gpio_set_level().
 *
 * @note The pin should be in an INPUT_OUTPUT mode so the current level can be
 *       read back reliably.
 */
hal_status_t hal_gpio_toggle(gpio_num_t gpio_num)
{
    uint32_t current_level;
    hal_status_t ret;

    if (gpio_num < GPIO_NUM_0 || gpio_num >= GPIO_NUM_MAX) {
        return HAL_ERROR;
    }

    ret = hal_gpio_get_level(gpio_num, &current_level);
    if (ret != HAL_OK) {
        return ret;
    }
    ret = hal_gpio_set_level(gpio_num, !current_level);
    if (ret != HAL_OK) {
        return ret;
    }

    return HAL_OK;
}

/*
* Deinitialize a GPIO pin (reset to default state)
*/
/**
 * @brief Deinitialize a GPIO pin (reset it to its default state).
 *
 * Uses gpio_reset_pin(): the pin becomes a plain GPIO input with the
 * default pull configuration and interrupts disabled.
 *
 * @param gpio_num  GPIO number.
 * @return HAL_OK or HAL_ERROR.
 */
hal_status_t hal_gpio_deinit(gpio_num_t gpio_num)
{
    esp_err_t ret;
    if (gpio_num < GPIO_NUM_0 || gpio_num >= GPIO_NUM_MAX) {
        return HAL_ERROR;
    }

    // Reset the GPIO pin to default state
    ret = gpio_reset_pin(gpio_num);
    if (ret != ESP_OK) {
        return HAL_ERROR;
    }

    return HAL_OK;
}

/* 
* Interrupt initialization
*/
/**
 * @brief Initialize GPIO interrupt handling for a pin.
 *
 * Installs the shared GPIO ISR service and sets the trigger type.
 * Register the callback afterwards with hal_gpio_add_intr_handler().
 *
 * @param gpio_num   GPIO number.
 * @param intr_type  HAL interrupt trigger type.
 * @return HAL_OK or HAL_ERROR.
 *
 * @note gpio_install_isr_service() can only be installed once. A second call
 *       (for another pin) returns ESP_ERR_INVALID_STATE, which this function
 *       currently reports as HAL_ERROR.
 */
hal_status_t hal_gpio_intr_init(gpio_num_t gpio_num, hal_gpio_intr_type_t intr_type)
{
    esp_err_t ret;
    gpio_int_type_t esp_intr_type;
    if (gpio_num < GPIO_NUM_0 || gpio_num >= GPIO_NUM_MAX) {
        return HAL_ERROR;
    }

    switch (intr_type) {
        case HAL_GPIO_INTR_DISABLE:
            esp_intr_type = GPIO_INTR_DISABLE;
            break;
        case HAL_GPIO_INTR_POSEDGE:
            esp_intr_type = GPIO_INTR_POSEDGE;
            break;
        case HAL_GPIO_INTR_NEGEDGE:
            esp_intr_type = GPIO_INTR_NEGEDGE;
            break;
        case HAL_GPIO_INTR_ANYEDGE:
            esp_intr_type = GPIO_INTR_ANYEDGE;
            break;
        case HAL_GPIO_INTR_LOW_LEVEL:
            esp_intr_type = GPIO_INTR_LOW_LEVEL;
            break;
        case HAL_GPIO_INTR_HIGH_LEVEL:
            esp_intr_type = GPIO_INTR_HIGH_LEVEL;
            break;
        default:
            return HAL_ERROR; // Invalid interrupt type
    }

    ret = gpio_install_isr_service(0);
    if (ret != ESP_OK) {
        return HAL_ERROR;
    }

    // Set the GPIO interrupt type
    ret = gpio_set_intr_type(gpio_num, esp_intr_type);
    if (ret != ESP_OK) {
        return HAL_ERROR;
    }

    return HAL_OK;
}

/*
* Deinitialize GPIO interrupt
*/
/**
 * @brief Deinitialize the interrupt of a GPIO pin.
 *
 * Disables the interrupt, removes the registered handler and clears the
 * trigger type. The shared ISR service itself stays installed.
 *
 * @param gpio_num  GPIO number.
 * @return HAL_OK or HAL_ERROR.
 */
hal_status_t hal_gpio_intr_deinit(gpio_num_t gpio_num)
{
    esp_err_t ret;
    if (gpio_num < GPIO_NUM_0 || gpio_num >= GPIO_NUM_MAX) {
        return HAL_ERROR;
    }

    ret = gpio_intr_disable(gpio_num);
    if (ret != ESP_OK) {
        return HAL_ERROR;
    }

    ret = gpio_isr_handler_remove(gpio_num);
    if (ret != ESP_OK) {
        return HAL_ERROR;
    }
    
    // Disable the GPIO interrupt
    ret = gpio_set_intr_type(gpio_num, GPIO_INTR_DISABLE);
    if (ret != ESP_OK) {
        return HAL_ERROR;
    }

    return HAL_OK;
}

/*
* Set GPIO interrupt type
*/
/**
 * @brief Set the interrupt trigger type of a GPIO pin.
 *
 * @param gpio_num   GPIO number.
 * @param intr_type  HAL interrupt trigger type.
 * @return HAL_OK or HAL_ERROR.
 */
hal_status_t hal_gpio_set_intr_type(gpio_num_t gpio_num, hal_gpio_intr_type_t intr_type)
{

    esp_err_t ret;
    gpio_int_type_t esp_intr_type;

    if (gpio_num < GPIO_NUM_0 || gpio_num >= GPIO_NUM_MAX) {
        return HAL_ERROR;
    }

    switch(intr_type) {
        case HAL_GPIO_INTR_DISABLE:
            esp_intr_type = GPIO_INTR_DISABLE;
            break;
        case HAL_GPIO_INTR_POSEDGE:
            esp_intr_type = GPIO_INTR_POSEDGE;
            break;
        case HAL_GPIO_INTR_NEGEDGE:
            esp_intr_type = GPIO_INTR_NEGEDGE;
            break;
        case HAL_GPIO_INTR_ANYEDGE:
            esp_intr_type = GPIO_INTR_ANYEDGE;
            break;
        case HAL_GPIO_INTR_LOW_LEVEL:
            esp_intr_type = GPIO_INTR_LOW_LEVEL;
            break;
        case HAL_GPIO_INTR_HIGH_LEVEL:
            esp_intr_type = GPIO_INTR_HIGH_LEVEL;
            break;
        default:
            return HAL_ERROR; // Invalid interrupt type
    }
    // Set the GPIO interrupt type
    ret = gpio_set_intr_type(gpio_num, esp_intr_type);
    if (ret != ESP_OK) {
        return HAL_ERROR;
    }

    return HAL_OK;
}

/*
* Add GPIO interrupt handler
*/
/**
 * @brief Add an interrupt handler (ISR callback) for a GPIO pin.
 *
 * The ISR service must already be installed (see hal_gpio_intr_init()).
 * The handler runs in interrupt context, so it must be short and ISR-safe.
 *
 * @param gpio_num  GPIO number.
 * @param handler   Callback invoked when the interrupt fires. Must not be NULL.
 * @param arg       User argument passed to the handler (may be NULL).
 * @return HAL_OK, HAL_INVALID_ARG (bad pin or NULL handler) or HAL_ERROR.
 */
hal_status_t hal_gpio_add_intr_handler(gpio_num_t gpio_num, void (*handler)(void*), void *arg)
{
    esp_err_t ret;
    if (gpio_num < GPIO_NUM_0 || gpio_num >= GPIO_NUM_MAX) {
        return HAL_INVALID_ARG;
    }

    if(handler == NULL) {
        return HAL_INVALID_ARG;
    }

    // Add the GPIO interrupt handler
    ret = gpio_isr_handler_add(gpio_num, handler, arg);
    if (ret != ESP_OK) {
        return HAL_ERROR;
    }

    return HAL_OK;
}


