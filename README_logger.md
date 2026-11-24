# ESP32 Logger Module

## 1. Overview

The Logger Module provides a common logging interface for the ESP32
application. Other modules can use the logger macros to report debug
information, normal operation, warnings, errors, return codes, and
condition checks.

The logger runs a background FreeRTOS task. Application modules submit
log messages to a FreeRTOS queue; the logger task processes the messages
and writes them to:

-   Serial output (UART/USB serial console)
-   A log file stored in SPIFFS: `/spiffs/log.txt`

The module also supports timestamps. Until the ESP32 system clock is
synchronized, log entries use a `TIME_NOT_SET` uptime value. After SNTP
synchronizes the system clock, new log entries can include the actual
date and time.

## 2. Project structure

The logger-related files are organized as follows:

``` text
NFC_2/
├── main/
│   ├── inc/
│   │   └── logger.h
│   ├── logger.c
│   ├── time_sync.c
│   ├── main.c
│   └── CMakeLists.txt
├── partitions.csv
├── CMakeLists.txt
└── sdkconfig.defaults
```

`logger.c` and `logger.h` implement the logging functionality.
`time_sync.c` and `time_sync.h` provide the SNTP time synchronization
function used to set the ESP32 system clock.

## 3. Logger initialization

### `LOGGER_Init()`

**Purpose:** Initializes the logger before any application module sends
log messages.

**Prototype:**

``` c
esp_err_t LOGGER_Init(void);
```

**What it does:**

1.  Mounts the SPIFFS partition with the label `storage` at `/spiffs`.
2.  Creates the logger's FreeRTOS queue.
3.  Starts the background logger task.
4.  Opens the log file in append mode and writes incoming log records.

**How to call it:**

Call `LOGGER_Init()` once during application startup, before using any
logging macros.

``` c
#include "logger.h"

void app_main(void)
{
    esp_err_t ret = LOGGER_Init();

    if (ret != ESP_OK)
    {
        printf("Logger initialization failed: %s\n",
               esp_err_to_name(ret));
        return;
    }

    PRINT_INFO("Logger initialized successfully");

    /* Continue application initialization */
}
```

Do not use the logger macros before successful initialization.

## 4. Log levels

### `LOGGER_SetLevel()`

**Purpose:** Selects the minimum severity level that the logger will
process.

**Prototype:**

``` c
void LOGGER_SetLevel(log_level_t level);
```

The log levels are declared in `logger.h`:

``` c
typedef enum
{
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARNING,
    LOG_LEVEL_ERROR
} log_level_t;
```

  -----------------------------------------------------------------------
  Level                               Purpose
  ----------------------------------- -----------------------------------
  `LOG_LEVEL_DEBUG`                   Detailed information useful during
                                      development and debugging

  `LOG_LEVEL_INFO`                    Normal application events and
                                      status

  `LOG_LEVEL_WARNING`                 Unexpected conditions that do not
                                      stop the application

  `LOG_LEVEL_ERROR`                   Errors that require attention
  -----------------------------------------------------------------------

**Example:**

``` c
LOGGER_SetLevel(LOG_LEVEL_DEBUG);
```

With `LOG_LEVEL_INFO`, debug messages are filtered out while INFO,
WARNING, and ERROR messages are retained.

## 5. Logging macros

Include the logger header in every source file that uses the logger:

``` c
#include "logger.h"
```

### 5.1 `PRINT_DEBUG()`

Use for detailed diagnostic information.

``` c
PRINT_DEBUG("SPI transfer started");
PRINT_DEBUG("Received data: 0x%02X", received_data);
```

### 5.2 `PRINT_INFO()`

Use for normal application events and status information.

``` c
PRINT_INFO("System initialization started");
PRINT_INFO("Wi-Fi connected");
PRINT_INFO("Motor started");
```

### 5.3 `PRINT_WARNING()`

Use when an unexpected condition occurs but execution can continue.

``` c
PRINT_WARNING("Queue is almost full");
PRINT_WARNING("Retrying communication");
```

### 5.4 `PRINT_ERROR()`

Use when an operation fails.

``` c
PRINT_ERROR("SPI initialization failed");
PRINT_ERROR("Failed to open log file");
```

### 5.5 `PRINT_RETURN()`

Use to log a function's return code.

``` c
esp_err_t ret = SPI_Init();

PRINT_RETURN(ret);
```

The current macro records the source file, line number, function name at
the macro call site, and return code. Therefore, place it inside the
function whose return value you want to report.

### 5.6 `PRINT_CHECK()`

Use to record whether a condition is true or false.

``` c
PRINT_CHECK(ret == ESP_OK, "SPI initialization");
```

The macro evaluates the condition and passes its result to the logger.

### 5.7 `PRINT_VALUE()`

Use to print a variable with a format specifier.

``` c
uint32_t count = 10;

PRINT_VALUE("Packet count", "%lu", (unsigned long)count);
PRINT_VALUE("Sensor value", "%d", sensor_value);
PRINT_VALUE("Voltage", "%.2f", voltage);
```

Use a format specifier that matches the variable's type.

## 6. Logger API reference

The public declarations are in `main/inc/logger.h`.

  ----------------------------------------------------------------------------
  Function / macro             Purpose                 Typical use
  ---------------------------- ----------------------- -----------------------
  `LOGGER_Init()`              Mounts SPIFFS and       Once during startup
                               starts the logger       
                               queue/task              

  `LOGGER_SetLevel(level)`     Sets the minimum log    During startup or when
                               severity                changing verbosity

  `LOGGER_GetDroppedCount()`   Returns the number of   Diagnostics or
                               messages dropped        monitoring
                               because they could not  
                               be queued               

  `LOGGER_Print()`             Submits a formatted     Usually called through
                               message with a          the logging macros
                               specified log level     

  `LOGGER_PrintReturn()`       Submits a return-code   Usually called through
                               log record              `PRINT_RETURN()`

  `LOGGER_PrintCheck()`        Submits a               Usually called through
                               condition-check log     `PRINT_CHECK()`
                               record                  

  `LOGGER_TestFile()`          Reads the log file and  Debug/testing only
                               prints its contents for 
                               testing                 
  ----------------------------------------------------------------------------

The lower-level `LOGGER_Print()`, `LOGGER_PrintReturn()`, and
`LOGGER_PrintCheck()` functions are normally accessed through the macros
rather than called directly.

### `LOGGER_GetDroppedCount()`

**Prototype:**

``` c
uint32_t LOGGER_GetDroppedCount(void);
```

**Purpose:** Returns the number of log messages that were dropped
because the logger queue could not accept them.

**Example:**

``` c
uint32_t dropped = LOGGER_GetDroppedCount();

if (dropped > 0)
{
    printf("Logger dropped %lu messages\n",
           (unsigned long)dropped);
}
```

This function is useful for checking whether the application is
producing log messages faster than the logger task can process them.

### `LOGGER_TestFile()`

**Prototype:**

``` c
void LOGGER_TestFile(void);
```

**Purpose:** Reads the SPIFFS log file and prints its contents. This is
a test/diagnostic helper, not a function that needs to be called during
normal operation.

Example:

``` c
vTaskDelay(pdMS_TO_TICKS(1000));
LOGGER_TestFile();
```

The delay gives the background logger task time to process queued
messages before the file is read.

## 7. Timestamp support

### Why timestamp synchronization is needed

The ESP32 does not automatically know the current calendar date and time
after power-up. The logger can measure uptime from boot, but a valid
wall-clock time must be obtained from an external time source.

This project uses SNTP (Simple Network Time Protocol) to obtain time
from an NTP server after Wi-Fi has connected.

### `TIME_ConfigureFromWiFi()`

**Header:**

``` c
#include "time_sync.h"
```

**Prototype:**

``` c
esp_err_t TIME_ConfigureFromWiFi(void);
```

**Purpose:** Initializes SNTP so the ESP32 can synchronize its system
clock with the configured NTP server.

**When to call:** Call it after the Wi-Fi station has connected and
received an IP address, typically in the `IP_EVENT_STA_GOT_IP` event
handler.

Example Wi-Fi event-handler section:

``` c
case IP_EVENT_STA_GOT_IP:
{
    PRINT_INFO("Wi-Fi connected and IP address received");

    esp_err_t ret = TIME_ConfigureFromWiFi();

    if (ret != ESP_OK)
    {
        PRINT_ERROR("SNTP initialization failed: %s",
                    esp_err_to_name(ret));
    }

    break;
}
```

The time synchronization module does not connect to Wi-Fi or obtain
credentials. The application's Wi-Fi code is responsible for that.

### Internal time synchronization callback

`TIME_SyncCallback()` is a private (`static`) function in `time_sync.c`.
SNTP invokes it after the system clock is updated. It logs a
synchronization message and the current date/time.

The application should call `TIME_ConfigureFromWiFi()`, not the
callback.

### Timestamp behavior

-   Before synchronization: the logger uses `TIME_NOT_SET` with the
    device uptime in milliseconds.
-   After synchronization: new log messages can use the actual date and
    time.
-   Existing records in the log file are not rewritten when time becomes
    available.

The timezone in the current implementation is set to India Standard Time
(UTC+05:30). The NTP server configured in the current implementation is
`pool.ntp.org`.

**Important:** A successful return from `TIME_ConfigureFromWiFi()` means
SNTP initialization succeeded. It does not mean the clock has already
synchronized. Check for the synchronization callback log message.

## 8. How the logger works internally

The logger uses a queue and a background FreeRTOS task so application
tasks do not need to write directly to the SPIFFS file.

``` text
Application task
      |
      | PRINT_INFO(), PRINT_ERROR(), etc.
      v
LOGGER_Print() / related API
      |
      v
FreeRTOS logger queue
      |
      v
Background logger task
      |
      +------> Serial output
      |
      +------> SPIFFS log file
               /spiffs/log.txt
```

The current implementation uses:

  Item                           Configuration
  ------------------------ -------------------
  Queue length                     20 messages
  Maximum message length        192 characters
  Logger task stack                 4096 bytes
  Logger task priority                       2
  SPIFFS mount path                  `/spiffs`
  Log file                   `/spiffs/log.txt`
  SPIFFS partition label             `storage`

These values are implementation settings in the current source. Change
them in `logger.c` only if the application's memory, throughput, or
logging requirements call for it.

## 9. SPIFFS storage behavior

The logger stores records in:

``` text
/spiffs/log.txt
```

The file is opened in append mode (`"a"`). This means new messages are
added to the end of the existing file; previous records are not
automatically erased on each reboot.

The SPIFFS partition must exist in the project's partition table. The
current partition table includes a partition named `storage` with
subtype `spiffs`.

**Formatting warning:** The current logger initialization uses
`format_if_mount_failed = true`. If SPIFFS mounting fails, the
filesystem may be formatted, which can erase previously stored log data.
Do not rely on SPIFFS as permanent storage for critical records without
an appropriate retention and recovery strategy.

## 10. Example application integration

A simple application startup sequence can look like this:

``` c
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "logger.h"

void app_main(void)
{
    esp_err_t ret = LOGGER_Init();

    if (ret != ESP_OK)
    {
        printf("Logger initialization failed: %s\n",
               esp_err_to_name(ret));
        return;
    }

    LOGGER_SetLevel(LOG_LEVEL_DEBUG);

    PRINT_INFO("Application startup");

    ret = SPI_Init();
    PRINT_RETURN(ret);

    if (ret != ESP_OK)
    {
        PRINT_ERROR("SPI initialization failed");
    }

    PRINT_DEBUG("Debug message example");
    PRINT_WARNING("Warning message example");
    PRINT_VALUE("Application state", "%d", 1);

    PRINT_INFO("Application initialization completed");
}
```

`SPI_Init()` above is an example application function. Replace it with
the actual function in your project. The logger module itself does not
initialize SPI, Wi-Fi, or other peripherals.

For Wi-Fi time synchronization, initialize the Wi-Fi subsystem
separately and call `TIME_ConfigureFromWiFi()` when the station receives
`IP_EVENT_STA_GOT_IP`.

## 11. ESP-IDF component configuration

The `main/CMakeLists.txt` must compile the logger and time
synchronization source files and declare the required component
dependencies.

For the current logger and time synchronization files:

``` cmake
idf_component_register(
    SRCS "main.c" "logger.c" "time_sync.c"
    INCLUDE_DIRS "inc"
    REQUIRES spiffs esp_timer esp_netif lwip
)
```

Retain any other component dependencies already required by your
application. When Wi-Fi implementation files are added, include their
required ESP-IDF components, such as `esp_wifi` and `esp_event`.

## 12. Build, flash, and monitor

Run the following commands in the WSL Ubuntu terminal:

``` bash
source ~/esp-idf/export.sh

cd /mnt/c/Btsilica_Projects/logger_module/NFC_2

idf.py build

idf.py -p /dev/ttyACM0 flash monitor
```

If `/dev/ttyACM0` is unavailable, attach the USB serial device to WSL
before flashing.

To exit the serial monitor, press `Ctrl+]`.

## 13. Example output

Before network time synchronization, messages may look like:

``` text
[TIME_NOT_SET +49 ms] [INFO] [main] [main.c:41] Application startup
[TIME_NOT_SET +50 ms] [DEBUG] [main] [main.c:52] Debug message example
```

After SNTP synchronization, new messages may look like:

``` text
[2026-11-23 16:21:00] [INFO] [main] [main.c:60] Application initialization completed
```

The date and time shown above are examples; actual output depends on the
NTP response and the device clock.

## 14. Integration checklist

-   [ ] Include `logger.h` in source files that use logging.
-   [ ] Call `LOGGER_Init()` once before using logger macros.
-   [ ] Check the return value from `LOGGER_Init()`.
-   [ ] Set the required verbosity using `LOGGER_SetLevel()`.
-   [ ] Use the appropriate logging macro for each message severity.
-   [ ] Check `LOGGER_GetDroppedCount()` when diagnosing lost log
    messages.
-   [ ] Confirm the `storage` SPIFFS partition is present.
-   [ ] Include `time_sync.c` in the ESP-IDF component build.
-   [ ] Call `TIME_ConfigureFromWiFi()` after Wi-Fi obtains an IP
    address.
-   [ ] Confirm the log reports successful SNTP synchronization.
-   [ ] Never log Wi-Fi passwords, tokens, or other secrets.

## 15. Current scope and limitations

The current module provides queued logging to serial and SPIFFS,
severity filtering, helper macros, a dropped-message counter, a file
test helper, and SNTP-based system time synchronization.

The following are not part of the implementation described here unless
added separately:

-   Wi-Fi connection and reconnection management
-   Wi-Fi credential provisioning
-   A mobile application
-   Remote log upload
-   Log rotation, file-size limits, or automatic retention cleanup
-   A public API for querying whether SNTP synchronization has completed
-   A complete SNTP retry and restart policy for network outages

Keep Wi-Fi management separate from the logger. The logger should remain
usable even when Wi-Fi is disconnected; in that case it can continue to
log using uptime until the system clock is synchronized.
