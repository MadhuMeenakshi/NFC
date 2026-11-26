#include <stdbool.h>
#include <stdint.h>

#include "stepper.h"
#include "esp32.h"
#include "hal_gpio.h"
#include "hal_common.h"
#include "logger.h"
#include "esp_log.h"

#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

/*----------------------------------------------------------
 * Configuration
 *----------------------------------------------------------*/

#define STEP_RESOLUTION_HZ       1000000U
#define STEP_FREQUENCY_HZ        500U

#define STEP_HIGH_DURATION        (STEP_RESOLUTION_HZ / STEP_FREQUENCY_HZ / 2U)
#define STEP_LOW_DURATION        (STEP_RESOLUTION_HZ / STEP_FREQUENCY_HZ / 2U)

#define MOTOR_DIRECTION_FORWARD   1U
#define MOTOR_DIRECTION_BACKWARD  0U

#define MOTOR_ENABLE_LEVEL        0U
#define MOTOR_DISABLE_LEVEL       1U

#define RMT_MEM_BLOCK_SYMBOLS     64U

/*----------------------------------------------------------
 * Private variables
 *----------------------------------------------------------*/

static rmt_channel_handle_t step_rmt_channel = NULL;
static rmt_encoder_handle_t step_encoder = NULL;

static SemaphoreHandle_t stepper_mutex = NULL;

static bool stepper_initialized = false;
static bool motor_running = false;
static bool motor_enabled = false;

/* One repeating STEP pulse symbol */
static const rmt_symbol_word_t step_symbol = {
    .level0 = 1,
    .duration0 = STEP_HIGH_DURATION,
    .level1 = 0,
    .duration1 = STEP_LOW_DURATION
};

/*----------------------------------------------------------
 * Private functions
 *----------------------------------------------------------*/

/* Configure STEP GPIO using GPIO HAL */
static esp_err_t stepper_configure_step_gpio(void)
{
    hal_gpio_config_t config = {
        .mode = HAL_GPIO_MODE_OUTPUT,
        .pull = HAL_GPIO_PULL_FLOATING,
        .drive = HAL_GPIO_DRIVE_DEFAULT,
        .intr_type = HAL_GPIO_INTR_DISABLE
    };

    return (hal_gpio_init(STEPPER_STEP_PIN, &config) == HAL_OK)
               ? ESP_OK
               : ESP_FAIL;
}

/* Configure DIR GPIO using GPIO HAL */
static esp_err_t stepper_configure_dir_gpio(void)
{
    hal_gpio_config_t config = {
        .mode = HAL_GPIO_MODE_OUTPUT,
        .pull = HAL_GPIO_PULL_FLOATING,
        .drive = HAL_GPIO_DRIVE_DEFAULT,
        .intr_type = HAL_GPIO_INTR_DISABLE
    };

    return (hal_gpio_init(STEPPER_DIR_PIN, &config) == HAL_OK)
               ? ESP_OK
               : ESP_FAIL;
}

/* Configure ENABLE GPIO using GPIO HAL */
static esp_err_t stepper_configure_enable_gpio(void)
{
    hal_gpio_config_t config = {
        .mode = HAL_GPIO_MODE_OUTPUT,
        .pull = HAL_GPIO_PULL_FLOATING,
        .drive = HAL_GPIO_DRIVE_DEFAULT,
        .intr_type = HAL_GPIO_INTR_DISABLE
    };

    return (hal_gpio_init(STEPPER_EN_PIN, &config) == HAL_OK)
               ? ESP_OK
               : ESP_FAIL;
}

/* Set motor direction */
static esp_err_t stepper_set_direction(uint32_t direction)
{
    return (hal_gpio_set_level(STEPPER_DIR_PIN, direction) == HAL_OK)
               ? ESP_OK
               : ESP_FAIL;
}

/*----------------------------------------------------------
 * Public APIs
 *----------------------------------------------------------*/

esp_err_t stepper_init(void)
{
    if (stepper_initialized)
    {
        return ESP_OK;
    }

    stepper_mutex = xSemaphoreCreateMutex();

    if (stepper_mutex == NULL)
    {
        return ESP_ERR_NO_MEM;
    }

    /* Configure STEP, DIR and ENABLE GPIOs through HAL */

    if (stepper_configure_step_gpio() != ESP_OK)
    {
        return ESP_FAIL;
    }

    if (stepper_configure_dir_gpio() != ESP_OK)
    {
        return ESP_FAIL;
    }

    if (stepper_configure_enable_gpio() != ESP_OK)
    {
        return ESP_FAIL;
    }

    /* Initially disable the motor driver */

    if (hal_gpio_set_level(STEPPER_EN_PIN,
                           MOTOR_DISABLE_LEVEL) != HAL_OK)
    {
        return ESP_FAIL;
    }

    /* RMT TX channel configuration */

    rmt_tx_channel_config_t tx_config = {
        .gpio_num = STEPPER_STEP_PIN,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = STEP_RESOLUTION_HZ,
        .mem_block_symbols = RMT_MEM_BLOCK_SYMBOLS,
        .trans_queue_depth = 1,
        .intr_priority = 0,
        .flags = {
            .invert_out = false,
            .with_dma = false,
            .io_loop_back = false,
            .io_od_mode = false
        }
    };

    esp_err_t ret = rmt_new_tx_channel(&tx_config,
                                       &step_rmt_channel);

    if (ret != ESP_OK)
    {
        return ret;
    }

    /* Copy encoder */

    rmt_copy_encoder_config_t encoder_config = {};

    ret = rmt_new_copy_encoder(&encoder_config,
                               &step_encoder);

    if (ret != ESP_OK)
    {
        return ret;
    }

    /* Enable RMT channel */

    ret = rmt_enable(step_rmt_channel);

    if (ret != ESP_OK)
    {
        return ret;
    }

    stepper_initialized = true;

    motor_running = false;
    motor_enabled = false;

    ESP_LOGI("STEPPER", "Stepper module initialized");

    return ESP_OK;
}

/*----------------------------------------------------------*/

esp_err_t stepper_enable(void)
{
    if (!stepper_initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    xSemaphoreTake(stepper_mutex, portMAX_DELAY);

    esp_err_t ret = ESP_OK;

    if (!motor_enabled)
    {
        if (hal_gpio_set_level(STEPPER_EN_PIN,
                               MOTOR_ENABLE_LEVEL) != HAL_OK)
        {
            ret = ESP_FAIL;
        }
        else
        {
            motor_enabled = true;
        }
    }

    xSemaphoreGive(stepper_mutex);

    return ret;
}

/*----------------------------------------------------------*/

esp_err_t stepper_disable(void)
{
    if (!stepper_initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    xSemaphoreTake(stepper_mutex, portMAX_DELAY);

    esp_err_t ret = ESP_OK;

    /* Stop movement before disabling driver */

    if (motor_running)
    {
        ret = rmt_disable(step_rmt_channel);

        if (ret == ESP_OK)
        {
            motor_running = false;

            ret = rmt_enable(step_rmt_channel);
        }
    }

    if (ret == ESP_OK)
    {
        if (hal_gpio_set_level(STEPPER_EN_PIN,
                               MOTOR_DISABLE_LEVEL) != HAL_OK)
        {
            ret = ESP_FAIL;
        }
        else
        {
            motor_enabled = false;
        }
    }

    xSemaphoreGive(stepper_mutex);

    return ret;
}

/*----------------------------------------------------------*/

esp_err_t stepper_stop(void)
{
    if (!stepper_initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    xSemaphoreTake(stepper_mutex, portMAX_DELAY);

    esp_err_t ret = ESP_OK;

    if (motor_running)
    {
        /* Disable RMT to terminate ongoing transmission */

        ret = rmt_disable(step_rmt_channel);

        if (ret == ESP_OK)
        {
            motor_running = false;

            /* Re-enable RMT for the next movement */

            ret = rmt_enable(step_rmt_channel);
        }
    }

    xSemaphoreGive(stepper_mutex);

    return ret;
}

/*----------------------------------------------------------*/

static esp_err_t stepper_start(uint32_t direction)
{
    if (!stepper_initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    xSemaphoreTake(stepper_mutex, portMAX_DELAY);

    esp_err_t ret = ESP_OK;

    /* Stop current movement if already running */

    if (motor_running)
    {
        ret = rmt_disable(step_rmt_channel);

        if (ret == ESP_OK)
        {
            motor_running = false;

            ret = rmt_enable(step_rmt_channel);
        }
    }

    if (ret == ESP_OK)
    {
        /* Set direction */

        ret = stepper_set_direction(direction);
    }

    if (ret == ESP_OK)
    {
        /* Enable motor if it is disabled */

        if (!motor_enabled)
        {
            if (hal_gpio_set_level(STEPPER_EN_PIN,
                                   MOTOR_ENABLE_LEVEL) != HAL_OK)
            {
                ret = ESP_FAIL;
            }
            else
            {
                motor_enabled = true;
            }
        }
    }

    if (ret == ESP_OK)
    {
        /* Allow DIR setup time before STEP pulses */

        vTaskDelay(pdMS_TO_TICKS(1));

        /* Configure infinite RMT transmission */

        rmt_transmit_config_t tx_config = {
            .loop_count = -1,
            .flags = {
                .eot_level = 0
            }
        };

        /* Start continuous STEP pulses */

        ret = rmt_transmit(step_rmt_channel,
                           step_encoder,
                           &step_symbol,
                           sizeof(step_symbol),
                           &tx_config);

        if (ret == ESP_OK)
        {
            motor_running = true;
        }
    }

    xSemaphoreGive(stepper_mutex);

    return ret;
}

/*----------------------------------------------------------*/

esp_err_t stepper_move_forward(void)
{
    return stepper_start(MOTOR_DIRECTION_FORWARD);
}

/*----------------------------------------------------------*/

esp_err_t stepper_move_backward(void)
{
    return stepper_start(MOTOR_DIRECTION_BACKWARD);
}

/*----------------------------------------------------------*/