# Stepper Motor Module

## 1. Overview

The Stepper Motor Module controls the stepper motor used by the
label-feeding mechanism in the NFC label dispensing system.

It is responsible for configuring the ESP32 GPIO pins, configuring the
RMT peripheral to generate STEP pulses, controlling the motor-driver
enable signal, and rotating the motor for a requested number of steps.

The motor module does **not** decide when a label should be fed. The
Feeder Task calls the motor API when it receives a feeder command from
the Master State Machine.

## 2. Module files

  -----------------------------------------------------------------------
  File                                Responsibility
  ----------------------------------- -----------------------------------
  `stepper.c`                         Implements GPIO setup, RMT setup,
                                      motor enable/disable and step
                                      generation.

  `stepper.h`                         Declares the public stepper APIs.

  `feed_config.h`                     Contains motor pin assignments and
                                      motion configuration constants.
  -----------------------------------------------------------------------

## 3. Hardware interface

The current firmware configuration uses:

  Signal     ESP32 GPIO Purpose
  -------- ------------ ---------------------------------------------------------
  STEP               25 Receives pulses that control the number of motor steps.
  DIR                26 Selects motor direction.
  ENABLE             27 Enables or disables the motor driver.

The direction is fixed using `MOTOR_DIRECTION`; the current module does
not provide a runtime direction-selection API.

**Important:** Confirm the driver board's pin labels, logic levels,
wiring and motor supply before connecting or powering the motor. ESP32
GPIO pins are logic signals; they do not directly drive motor coils.

## 4. Motion configuration

The current configuration includes:

  -------------------------------------------------------------------------
  Configuration                         Current value Meaning
  ---------------------- ---------------------------- ---------------------
  `STEP_FREQUENCY_HZ`                          500 Hz STEP pulse frequency.

  `STEP_RESOLUTION_HZ`                   1,000,000 Hz RMT timing
                                                      resolution.

  `STEP_PIN`                                  GPIO 25 STEP output.

  `DIR_PIN`                                   GPIO 26 Direction output.

  `ENABLE_PIN`                                GPIO 27 Driver enable output.

  `MOTOR_DIRECTION`                                 1 Fixed direction level
                                                      configured at
                                                      initialization.
  -------------------------------------------------------------------------

The enable levels are configured through `MOTOR_ENABLE_LEVEL` and
`MOTOR_DISABLE_LEVEL` in `feed_config.h`. The current project
configuration uses an active-low enable signal.

These are firmware configuration values, not proof that the selected
frequency or direction is correct for the connected motor and driver.
Validate them against the hardware datasheets.

## 5. Public APIs

Include the module header:

``` c
#include "stepper.h"
```

### `stepper_init()`

``` c
esp_err_t stepper_init(void);
```

Initializes the motor-control hardware:

1.  Configures STEP, DIR and ENABLE GPIOs.
2.  Sets the initial enable, direction and STEP output levels.
3.  Creates an RMT transmit channel on the STEP pin.
4.  Creates the RMT copy encoder.
5.  Enables the RMT channel.

Call this once during system startup, before a task attempts to move the
motor.

Returns `ESP_OK` on success or an ESP-IDF error code on failure.

### `stepper_enable()`

``` c
esp_err_t stepper_enable(void);
```

Sets the ENABLE GPIO to `MOTOR_ENABLE_LEVEL`, enabling the motor driver.

### `stepper_disable()`

``` c
esp_err_t stepper_disable(void);
```

Sets the ENABLE GPIO to `MOTOR_DISABLE_LEVEL`, disabling the motor
driver.

Disabling the driver may remove its holding torque. Whether the motor
should remain enabled between movements depends on the mechanical design
and safety requirements.

### `stepper_move_steps()`

``` c
esp_err_t stepper_move_steps(uint32_t steps);
```

Requests movement for the specified number of STEP pulses.

The current implementation:

1.  Returns immediately if `steps` is zero.
2.  Checks that the RMT channel and encoder have been initialized.
3.  Calculates high and low pulse durations from `STEP_RESOLUTION_HZ`
    and `STEP_FREQUENCY_HZ`.
4.  Allocates an array containing one RMT symbol per requested step.
5.  Fills each symbol with a high interval followed by a low interval.
6.  Enables the motor driver.
7.  Starts RMT transmission.
8.  Waits for the transmission to finish.
9.  Frees the allocated symbol array.

The function returns `ESP_OK` when the RMT transmission completes
successfully, or an ESP-IDF error code if a check or operation fails.

**Note:** The function waits for transmission completion. Therefore, the
task that calls it remains blocked inside this function until the RMT
transmission finishes. Other FreeRTOS tasks can still run.

## 6. When and where the motor is called

The motor should not be started directly from `MasterSM_ProcessEvent()`.

The intended call flow is:

``` text
Master State Machine
        |
        | sends CMD_FEEDER_INDEX_PRODUCT
        v
Feeder Command Queue
        |
        | Feeder Task receives command
        v
Feeder Task
        |
        | calls stepper_move_steps(number_of_steps)
        v
Stepper Module (stepper.c)
        |
        | RMT generates STEP pulses
        v
Stepper Driver and Motor
        |
        | movement finishes
        v
Feeder Task
        |
        | posts EVT_PRODUCT_POSITIONED or EVT_FEEDER_FAILED
        v
Master Event Queue
        |
        v
Master State Machine
```

The Master State Machine coordinates the sequence. The Feeder Task owns
the feeder operation. The Stepper Module performs low-level motor
control.

### Example: calling the motor from the Feeder Task

This is an integration example. The queue handle and event/command
definitions must match the project's actual headers.

``` c
case CMD_FEEDER_INDEX_PRODUCT:
{
    uint32_t steps = /* calculate from calibrated feed distance */;

    esp_err_t ret = stepper_move_steps(steps);

    SystemEvent_t event;

    if (ret == ESP_OK)
    {
        event.eventId = EVT_PRODUCT_POSITIONED;
    }
    else
    {
        event.eventId = EVT_FEEDER_FAILED;
    }

    MasterSM_PostEvent(&event);
    break;
}
```

The value passed as `steps` must come from the feeder's motion
calculation. A test value such as `1000` is only an example, not a
validated label-feed distance.

## 7. Startup order

Initialize the stepper hardware before starting the Feeder Task:

``` c
void app_main(void)
{
    ESP_ERROR_CHECK(stepper_init());

    /* Create system queues. */
    /* Initialize the Master State Machine. */
    /* Register command queues. */
    /* Create the Feeder Task and other module tasks. */
    /* Start the Master State Machine after its dependencies are ready. */
}
```

The Master Event Queue must exist before any task can post events to it.
Each command queue must be created and registered before the Master
sends commands to that module. Check all queue creation, registration
and task creation return values.

Do not call `stepper_init()` repeatedly for every label. It is a
one-time hardware initialization function.

## 8. Determining the number of steps

The motor API accepts a number of steps. It does not currently calculate
label travel distance.

The basic relationship for a calibrated feed mechanism is:

``` text
steps_to_move = feed_distance_mm * calibrated_steps_per_mm
```

For example, if a validated calibration gives 20 steps/mm and the
required feed distance is 30 mm:

``` text
steps_to_move = 30 * 20 = 600 steps
```

These example values are illustrative only.

The actual `calibrated_steps_per_mm` depends on:

-   Motor full steps per revolution.
-   Driver microstep setting.
-   Roller or pulley circumference.
-   Mechanical transmission ratio.
-   Actual slip and calibration results.

For label feeding, the required distance may depend on label length, gap
length and the NFC station position. Those values and the mechanical
arrangement must be defined before implementing the final calculation.

## 9. Current implementation limitations and items to verify

The current source is a starting implementation. Review these items
before running the motor in the actual mechanism:

1.  **RMT symbol allocation:** The implementation allocates one symbol
    for every requested step. Large moves can require substantial heap
    memory. Add a bounded or chunked transmission strategy before
    supporting large movements.
2.  **Encoder configuration:** Verify `rmt_copy_encoder_config_t`
    initialization against the ESP-IDF version used by the project. Do
    not leave configuration data indeterminate if the API expects
    initialized fields.
3.  **Driver disable policy:** `stepper_move_steps()` enables the driver
    but does not automatically disable it after a successful move.
    Decide whether holding torque is required and explicitly manage the
    enable state.
4.  **Error handling:** If transmission fails after enabling the driver,
    define whether the error path should disable the driver.
5.  **Motion profile:** The current implementation uses a fixed pulse
    frequency. It does not implement acceleration or deceleration.
    Confirm that the motor and load can start and stop reliably at the
    configured frequency.
6.  **Direction:** Direction is configured once during initialization.
    There is no API to change direction for an individual move.
7.  **Safety and limits:** Add suitable jam detection, travel limits,
    timeout handling and emergency-stop behavior at the system level
    where required.
8.  **Calibration:** Validate the number of steps per millimetre using
    the actual motor, driver, roller and label path.

A successful RMT transmission does not prove that the label physically
moved to the correct position. That requires feedback from the actual
mechanism, such as a sensor or validated position measurement.

## 10. Validation checklist

Before connecting the mechanism for normal operation:

-   [ ] Verify STEP, DIR and ENABLE wiring.
-   [ ] Verify driver supply voltage and current settings.
-   [ ] Verify active-low or active-high enable logic.
-   [ ] Verify the configured direction.
-   [ ] Confirm RMT initialization succeeds.
-   [ ] Review and bound the memory required for pulse generation.
-   [ ] Test a small, controlled number of steps with the mechanism
    safely unloaded.
-   [ ] Confirm actual direction and pulse count.
-   [ ] Measure feed distance and calibrate steps per millimetre.
-   [ ] Verify completion and failure events reach the Master State
    Machine.
-   [ ] Test stop, jam and timeout handling before unattended operation.

## 11. Summary

The Stepper Motor Module is the low-level hardware-control layer:

-   `stepper_init()` prepares the hardware once at startup.
-   `stepper_move_steps()` generates the pulses that rotate the motor.
-   `stepper_enable()` and `stepper_disable()` control the driver enable
    signal.
-   The Feeder Task calls the movement API when it receives a feeder
    command.
-   The Feeder Task reports the result to the Master State Machine.

The Master decides **when** feeding should happen. The Feeder Task
decides **when to call** the motor API. The Stepper Module controls
**how the motor is electrically driven**.
