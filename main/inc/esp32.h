#ifndef ESP32_H
#define ESP32_H

#include "soc/gpio_num.h"
/*
 * This file contains the pin definitions for the board.
 */

/*
 * NFC reader pins - PN5180
 */

#define NFC_SPI_SCK_PIN             GPIO_NUM_18  /* SPI Clock */
#define NFC_SPI_MISO_PIN            GPIO_NUM_19  /* SPI MISO */
#define NFC_SPI_MOSI_PIN            GPIO_NUM_23  /* SPI MOSI */
#define NFC_SPI_CS_PIN              GPIO_NUM_4   /* SPI Chip Select */

#define NFC_BUSY_PIN                GPIO_NUM_22  /*  PN5180 Busy */
#define NFC_RST_PIN                 GPIO_NUM_21  /*  PN5180 Reset */

/*
 *  Stepper motor pins - A4988
 */

#define STEPPER_STEP_PIN            GPIO_NUM_25   /* Stepper Motor Step */
#define STEPPER_DIR_PIN             GPIO_NUM_26  /* Stepper Motor Direction */
#define STEPPER_EN_PIN              GPIO_NUM_27  /* Stepper Motor Enable */

/*
 * Sensor pins
 */

#define LABEL_GAP_SENSOR_PIN        GPIO_NUM_34  /* Label Gap Sensor */
#define LABEL_PRESENCE_SENSOR_PIN   GPIO_NUM_35  /* Label Presence Sensor */
#define PRODUCT_SENSOR_PIN          GPIO_NUM_39  /* Product Sensor */

/*
 * Button pins
 */

#define START_BUTTON_PIN            GPIO_NUM_32  /* Start Button */
#define STOP_BUTTON_PIN             GPIO_NUM_33  /* Stop Button */

/*
 * LED pins
 */
#define GREEN_LED_PIN               GPIO_NUM_16  /* Green LED */
#define RED_LED_PIN                 GPIO_NUM_17  /* Red LED */
#define AMBER_LED_PIN               GPIO_NUM_13  /* Amber LED */

/*
 * UART pins
 */

#define UART_TX_PIN                 GPIO_NUM_1  /* UART TX */
#define UART_RX_PIN                 GPIO_NUM_3  /* UART RX */

#endif // ESP32_H