# C Logger Module

## 1. Overview

The C Logger Module is a reusable logging utility developed in C for embedded software applications.

It provides custom print macros to display different types of log messages, making debugging, error tracking, and monitoring easier during firmware development.

Instead of using standard `printf()` statements throughout the application, developers can use predefined logging macros such as:

- `PRINT_INFO()`
- `PRINT_DEBUG()`
- `PRINT_WARNING()`
- `PRINT_ERROR()`
- `PRINT_RETURN()`
- `PRINT_CHECK()`
- `PRINT_VALUE()`

The logger automatically captures the source filename and line number for log messages.

## 2. Project Structure

       text
logger_module/
│
├── logger.h
├── logger.c
├── main.c
└── README.md
       

| File | Description |
|---|---|
| logger.h | Contains logging function declarations, log levels and custom macros. |
| logger.c | Contains the implementation of the logging functions. |
| main.c | Demonstrates how to use the logger module. |
| README.md | Documentation explaining the module and its usage. |

## 3. Features

- Multiple logging levels: DEBUG, INFO, WARNING and ERROR.
- Automatic source filename and line number identification.
- Function return code logging.
- Condition checking with PASS/FAIL status.
- Variable value printing.
- Configurable minimum logging level.
- Variable argument support using `stdarg.h`.
- Reusable and modular C implementation.

## 4. Logging APIs

### 4.1 PRINT_INFO()

Used to print general application information, such as initialization status and execution progress.

**Syntax:**
       
PRINT_INFO("System initialization completed");
       

### 4.2 PRINT_DEBUG()

Used to print debugging information, variable values and intermediate execution details.

**Syntax:**
       
PRINT_DEBUG("SPI data received: 0x%X", data);
       

### 4.3 PRINT_WARNING()

Used to report unexpected conditions that do not necessarily stop application execution.

**Syntax:**
       
PRINT_WARNING("I2C communication retry");
       

### 4.4 PRINT_ERROR()

Used to report errors and failures during application execution.

**Syntax:**
       
PRINT_ERROR("SPI communication failed");
       

### 4.5 PRINT_RETURN()

Used to print the return value of a function along with the calling function name.

**Syntax:**
       
ret = SPI_Init();
PRINT_RETURN(ret);
       

The current implementation considers:
- Return value `0` → SUCCESS
- Non-zero return value → FAILURE

### 4.6 PRINT_CHECK()

Used to evaluate a condition and display its status as PASS or FAIL.

**Syntax:**
       
PRINT_CHECK(sensor_status == 1, "Sensor initialization");
       

### 4.7 PRINT_VALUE()

Used to print variable names and their corresponding values.

**Syntax:**
       
PRINT_VALUE("Temperature", "%d", temperature);
PRINT_VALUE("Device ID", "0x%X", device_id);
       

## 5. Logger Initialization

Before using the logging macros, initialize the logger.

       
#include "logger.h"

int main(void)
{
    LOGGER_Init();

    PRINT_INFO("Application started");

    return 0;
}
       

The default logging level is `LOG_LEVEL_DEBUG`.

## 6. Configuring Log Levels

The logger supports four logging levels:

| Log Level | Description |
|---|---|
| LOG_LEVEL_DEBUG | Detailed debugging information. |
| LOG_LEVEL_INFO | General application information. |
| LOG_LEVEL_WARNING | Unexpected conditions and warnings. |
| LOG_LEVEL_ERROR | Application errors and failures. |

The minimum logging level can be configured using `LOGGER_SetLevel()`.

**Example:**

       
LOGGER_SetLevel(LOG_LEVEL_WARNING);
       

With this configuration, DEBUG and INFO messages are suppressed. WARNING and ERROR messages are displayed.

## 7. Example Application

       
#include "logger.h"

int SPI_Init(void)
{
    return 0;
}

int main(void)
{
    int ret;
    int temperature = 35;
    int device_id = 0x45;
    int sensor_status = 1;

    LOGGER_Init();

    PRINT_INFO("System initialization started");

    PRINT_DEBUG("Initializing SPI");

    ret = SPI_Init();
    PRINT_RETURN(ret);

    PRINT_VALUE("Temperature", "%d", temperature);

    PRINT_VALUE("Device ID", "0x%X", device_id);

    PRINT_CHECK(sensor_status == 1,
                "Sensor initialization");

    PRINT_WARNING("Low battery warning");

    PRINT_ERROR("Communication failure");

    PRINT_INFO("System initialization completed");

    return 0;
}
       

## 8. Sample Output

       text
========== LOGGER INITIALIZED ==========

[INFO] [main.c:...] System initialization started

[DEBUG] [main.c:...] Initializing SPI

[RETURN] [main.c:...] main() returned: 0 [SUCCESS]

[DEBUG] [main.c:...] Temperature = 35

[DEBUG] [main.c:...] Device ID = 0x45

[CHECK] [main.c:...] Sensor initialization : PASS

[WARNING] [main.c:...] Low battery warning

[ERROR] [main.c:...] Communication failure

[INFO] [main.c:...] System initialization completed
       

*Note: Actual line numbers are generated automatically.*

## 9. Compilation and Execution

### Prerequisites

- GCC compiler
- Linux / Ubuntu / WSL environment
- Standard C library

Install GCC if required:

bash :  
sudo apt update
sudo apt install build-essential
       

### Compile

Navigate to the logger module directory:

bash :  
cd /path/to/logger_module
       

Compile the source files:

bash :  
gcc -Wall -Wextra -std=c99 main.c logger.c -o logger
       

### Execute

bash : 
./logger
       

## 10. C Concepts Used

| Concept | Application |
|---|---|
| Macros (`#define`) | Custom logging interfaces. |
| Enumerations | Logging level definitions. |
| Variadic functions | Supporting variable arguments. |
| `va_list` | Handling variable arguments. |
| `va_start()` | Initializing argument processing. |
| `vprintf()` | Printing formatted variable arguments. |
| `__FILE__` | Capturing source filename. |
| `__LINE__` | Capturing source line number. |
| `__func__` | Capturing function name. |
| Static variables | Maintaining the current logging level. |

## 11. Limitations and Future Enhancements

The current implementation uses standard `printf()` and `vprintf()` for output. It is primarily intended for desktop testing and initial embedded software development.

Possible future enhancements include:

1. UART-based logging backend for microcontrollers.
2. Compile-time control to disable DEBUG logs.
3. Timestamp support using system ticks or RTC.
4. RTOS thread-safe logging using mutexes.
5. Configurable output destinations.
6. Circular buffer support for non-blocking logging.
7. Configurable function return-code success conditions.
8. Support for different embedded platforms.

## 12. Conclusion

The C Logger Module provides a simple and reusable interface for application logging.

By using custom logging macros, developers can maintain consistent log messages, identify errors quickly, inspect variable values and monitor application execution.

The modular design allows future integration with embedded platforms, UART interfaces and RTOS-based applications.

