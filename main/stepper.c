
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

#include "stepper.h"
#include "feed_config.h"

#include "driver/gpio.h"
#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"

#include "esp_log.h"

static const char *TAG = "STEPPER";

static rmt_channel_handle_t stepper_channel = NULL;
static rmt_encoder_handle_t copy_encoder = NULL;

static bool channel_enabled = false;

esp_err_t stepper_init(void)
{
    esp_err_t ret;

    gpio_config_t gpio_conf = {
        .pin_bit_mask = (1ULL << STEP_PIN) |
                        (1ULL << DIR_PIN) |
                        (1ULL << ENABLE_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ret = gpio_config(&gpio_conf);
    if (ret != ESP_OK) {
        return ret;
    }

    gpio_set_level(ENABLE_PIN, MOTOR_DISABLE_LEVEL);
    gpio_set_level(DIR_PIN, MOTOR_DIRECTION);
    gpio_set_level(STEP_PIN, 0);

    rmt_tx_channel_config_t tx_config = {
        .gpio_num = STEP_PIN,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = STEP_RESOLUTION_HZ,
        .mem_block_symbols = 64,
        .trans_queue_depth = 1
    };

    ret = rmt_new_tx_channel(&tx_config, &stepper_channel);
    if (ret != ESP_OK) {
        return ret;
    }

    rmt_copy_encoder_config_t encoder_config ;

    ret = rmt_new_copy_encoder(&encoder_config, &copy_encoder);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = rmt_enable(stepper_channel);
    if (ret != ESP_OK) {
        return ret;
    }

    channel_enabled = true;

    ESP_LOGI(TAG, "Stepper initialized");

    return ESP_OK;
}

esp_err_t stepper_enable(void)
{
    return gpio_set_level(ENABLE_PIN, MOTOR_ENABLE_LEVEL);
}

esp_err_t stepper_disable(void)
{
    return gpio_set_level(ENABLE_PIN, MOTOR_DISABLE_LEVEL);
}

esp_err_t stepper_move_steps(uint32_t steps)
{
    if (steps == 0) {
        return ESP_OK;
    }

    if (stepper_channel == NULL || copy_encoder == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    if (!channel_enabled) {
        esp_err_t ret = rmt_enable(stepper_channel);
        if (ret != ESP_OK) {
            return ret;
        }

        channel_enabled = true;
    }

    const uint32_t period_ticks =
        STEP_RESOLUTION_HZ / STEP_FREQUENCY_HZ;

    const uint32_t high_ticks = period_ticks / 2U;
    const uint32_t low_ticks = period_ticks - high_ticks;

    if (high_ticks == 0 || low_ticks == 0 ||
        high_ticks > 32767U || low_ticks > 32767U) {
        return ESP_ERR_INVALID_ARG;
    }

    rmt_symbol_word_t *symbols =
        calloc(steps, sizeof(rmt_symbol_word_t));

    if (symbols == NULL) {
        return ESP_ERR_NO_MEM;
    }

    for (uint32_t i = 0; i < steps; i++) {
        symbols[i].level0 = 1;
        symbols[i].duration0 = high_ticks;
        symbols[i].level1 = 0;
        symbols[i].duration1 = low_ticks;
    }

    esp_err_t ret = stepper_enable();

    if (ret != ESP_OK) {
        free(symbols);
        return ret;
    }

    rmt_transmit_config_t transmit_config = {
        .loop_count = 0
    };

    ret = rmt_transmit(
        stepper_channel,
        copy_encoder,
        symbols,
        (size_t)steps * sizeof(rmt_symbol_word_t),
        &transmit_config
    );

    if (ret == ESP_OK) {
        ret = rmt_tx_wait_all_done(stepper_channel, -1);
    }

    free(symbols);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "RMT transmission failed: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "Completed %lu steps", (unsigned long)steps);

    return ESP_OK;
}
