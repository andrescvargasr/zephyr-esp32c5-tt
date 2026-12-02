/**
 * @file serial_utilities.c
 * @author Andres C. Vargas R. (camilo.vargas@technaid.com gh: @andrescvargasr)
 * @brief
 * @version 0.1
 * @date 2024-10-30
 *
 */

/** TODO:
 * [] printCompactParameters(Print, int) from Funcs.cpp
 * [] printCompactParameters(Print) from Funcs.cpp
 */

// code taken from
// https://github.com/Hackuarium/simple-spectro/tree/master/arduino/SimpleSpectro.
// Allows serial monitoring communication.

// We're working to remove unnecessary TimeLib on Zephyr RTOS
// #include <TimeLib.h>
//  #include "libraries/time/TimeLib.h"

#include "params.h"
#include "funcs.h" // parameters_reset()

/**
 * @brief Register code with logger intead of printk()
 * | LEVEL | SEVERITY	| MACRO |
 * | --- | --- | --- |
 * | 1 (most severe) | Error | LOG_LEVEL_ERR |
 * | 2 | Warning | LOG_LEVEL_WRN |
 * | 3 | Info | LOG_LEVEL_INF |
 * | 4(least severe) | Debug | LOG_LEVEL_DBG |
 *
 * Description:
 * - Error: Severe error conditions
 * - Warning: Conditions that should be taken care of
 * - Info: Informational messages that require no action
 * - Debug: Debugging messages
 *
 */
#define LOG_NAME serial_module_utilities

#ifndef LOG_EN_SERIAL_LEVEL
#define LOG_EN_SERIAL_LEVEL LOG_EN_LEVEL
#endif

#if LOG_EN_SERIAL_LEVEL == 4
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_DBG);
#elif LOG_EN_SERIAL_LEVEL == 3
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_INF);
#elif LOG_EN_SERIAL_LEVEL == 2
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_WRN);
#elif LOG_EN_SERIAL_LEVEL == 1
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_ERR);
#endif

static bool check_overflow_buffer(size_t size_buffer);
static void print_utilities_help(void);

/**
 * The function `check_overflow_buffer` checks if a given buffer size exceeds a
 * specified maximum size and logs an error message if it does.
 *
 * @param size_buffer The `size_buffer` parameter represents the size of a
 * buffer that is being checked for potential overflow. The function
 * `check_overflow_buffer` compares this size with the maximum allowed size
 * `(SERIAL_BUFFER_LENGTH - 2)` to determine if an overflow condition may occur.
 *
 * @return The function `check_overflow_buffer` returns a boolean value - `true`
 * if the `size_buffer` is greater than or equal to `SERIAL_BUFFER_LENGTH - 2`,
 * and `false` otherwise.
 */
static bool check_overflow_buffer(size_t size_buffer)
{
    if (size_buffer >= (SERIAL_BUFFER_LENGTH - 2))
    {
        LOG_ERR("Check Buffer size. Max size: %d", SERIAL_BUFFER_LENGTH - 2);
        return true;
    }
    else
    {
        return false;
    }
}

/**
 * The function `send_tx` sends a buffer of data over UART with error handling
 * for various scenarios.
 *
 * @param tx_buffer The `tx_buffer` parameter is a pointer to a character array
 * that holds the data to be sent over UART.
 * @param size_tx_buffer The `size_tx_buffer` parameter in the `send_tx`
 * function represents the size of the `tx_buffer` array that holds the data to
 * be sent. It indicates the number of bytes that are available in the buffer
 * for transmission.
 * This parameter is used to ensure that the data to be sent does.
 *
 * @return The function `send_tx` returns `EXIT_SUCCESS` if the transmission is
 * successful (err == 0) and `EXIT_FAILURE` if there is an error during
 * transmission.
 */
int send_tx(char *tx_buffer, size_t size_tx_buffer)
{
    if (check_overflow_buffer(size_tx_buffer))
    {
        LOG_ERR("Buffer is too large to send. Max size: %d", SERIAL_BUFFER_LENGTH - 2);
        return EXIT_FAILURE;
    }

    int err;
    size_t size_tx_buff = size_tx_buffer + snprintk(&tx_buffer[size_tx_buffer], SERIAL_BUFFER_LENGTH - size_tx_buffer, "\n");

    do
    {
        err = uart_tx(uart, tx_buffer, size_tx_buff, SYS_FOREVER_US);
        switch (err)
        {
        case 0:
            k_msleep(1); // Avoid issues with time to transfer data
            break;
        case -EBUSY:
            LOG_DBG("There is already an ongoing transfer: %d", err);
            k_msleep(10);
            break;
        case -ENOTSUP:
            LOG_ERR("UART not enabled: %d", err);
            break;
        default:
            LOG_WRN("Error in tx_uart() not handled: %d", err);
            break;
        }
    } while (err == -EBUSY);

    if (err == 0)
    {
        return EXIT_SUCCESS;
    }
    else
    {
        return EXIT_FAILURE;
    }
}

int send_bin(uint8_t *tx_buffer, size_t size_tx_buffer)
{
    if (check_overflow_buffer(size_tx_buffer))
    {
        LOG_ERR("Buffer is too large to send. Max size: %d", SERIAL_BUFFER_LENGTH - 2);
        return EXIT_FAILURE;
    }

    int err;
    size_t size_tx_buff = size_tx_buffer + snprintk(&tx_buffer[size_tx_buffer], SERIAL_BUFFER_LENGTH - size_tx_buffer, "\n");

    do
    {
        err = uart_tx(uart, tx_buffer, size_tx_buff, SYS_FOREVER_US);
        switch (err)
        {
        case 0:
            k_msleep(1); // Avoid issues with time to transfer data
            break;
        case -EBUSY:
            LOG_DBG("There is already an ongoing transfer: %d", err);
            k_msleep(10);
            break;
        case -ENOTSUP:
            LOG_ERR("UART not enabled: %d", err);
            break;
        default:
            LOG_WRN("Error in tx_uart() not handled: %d", err);
            break;
        }
    } while (err == -EBUSY);

    if (err == 0)
    {
        return EXIT_SUCCESS;
    }
    else
    {
        return EXIT_FAILURE;
    }
}

/**
 * The function `print_utilities_help` prints utility commands and error messages
 * related to utilities serial transmission.
 */
static void print_utilities_help()
{
    char *tx_buffer;
    tx_buffer = k_malloc(SERIAL_BUFFER_LENGTH);
    if (tx_buffer == NULL)
    {
        LOG_ERR("Memory not allocated");
    }
    // LOG_INF("(uc) Compact settings");
    // LOG_INF("(ue) Epoch");
    // LOG_INF("(uf) Free");    // DELETED!!!
    // LOG_INF("(uq) Qualifier");
    // LOG_INF("(ur) Reset");
    // LOG_INF("(uz) eeprom");    // DELETED!!!
    size_t size_tx_buffer = snprintk(tx_buffer, SERIAL_BUFFER_LENGTH, "(uc) Compact settings\r\n(ue) Epoch\r\n(uq) Qualifier\r\n(ur) Reset");

    if (check_overflow_buffer(size_tx_buffer))
    {
        // LOG_ERR("Send message over serial is not possible");
        LOG_ERR("Serial TX is too large: %d. Maximum available: %d", size_tx_buffer, SERIAL_BUFFER_LENGTH - 2);
    }

    size_t err;

    // USB-CDC-UCM or Serial communication
    // SEND_SERIAL(tx_buffer, size_tx_buffer, err);
    LOG_INF("%s", tx_buffer);

    k_free(tx_buffer);
}

void process_utilities_command(char command, char *paramValue)
{ // char and char* ??
    char *tx_buffer;
    tx_buffer = k_malloc(SERIAL_BUFFER_LENGTH);
    if (tx_buffer == NULL)
    {
        LOG_ERR("Memory not allocated");
    }

    LOG_DBG("Utility commands");

    switch (command)
    {
    case 'c':
        if (paramValue[0] != '\0')
        {
            // we may have '\r' and '\n' in the data, but atoi() delete it from paramValue array and only leave the numeric value
            // FIXME:
            // printCompactParameters(output, atoi(paramValue));
            LOG_WRN("TODO printCompactParameters store!: %x (hex atoi)", atoi(paramValue));
        }
        else
        {
            // FIXME:
            // printCompactParameters(output);
            LOG_WRN("TODO printCompactParameters print!");
        }
        break;
    case 'e':
        if (paramValue[0] != '\0')
        {
            uint32_t time_now = k_uptime_get_32(); // milliseconds
            uint32_t time_now_ms = time_now % 1000;
            uint32_t time_now_s = time_now / 1000;
            LOG_INF("Epoch: %d.%.3d [SS.MS]", time_now_s, time_now_ms);
        }
        else
        {
            uint32_t time_now = k_uptime_get_32(); // milliseconds
            uint32_t time_now_ms = time_now % 1000;
            uint32_t time_now_s = time_now / 1000;
            // time_now /= 1000;                      // seconds
            LOG_INF("Epoch: %d.%.3d [SS.MS]", time_now_s, time_now_ms);
        }
        break;
    case 'q':
        if (paramValue[0] != '\0')
        {
            // atoi() remove "\r\n" data automatically
            // setQualifier(atoi(paramValue));
            LOG_WRN("Storing Qualifier: %s", paramValue);
            // LOG_WRN("TODO qualifier store!: %d", atoi(paramValue));
            parameter_set(PARAM_DEVICE_ID, atoi(paramValue));
        }
        else
        {
            // uint16_t a = getQualifier();
            LOG_WRN("Reading Qualifier: %s", paramValue);
            // LOG_INF("%d", PRODUCT_ID);
            // LOG_INF("0x%.4x", PRODUCT_ID);

            uint16_t product_qualifier = parameter_get(PARAM_DEVICE_ID);
            LOG_INF("%d", product_qualifier);
            LOG_INF("0x%.4x", product_qualifier);
        }

        break;
    case 'r':
        size_t size_tx_buffer, err;
        if (paramValue[0] != '\0')
        {
            // LOG_INF("%d", atoi(paramValue) == 1234);
            // LOG_WRN("TODO reset show paramValue!");

            if (atoi(paramValue) == 1234)
            {
                parameters_reset();
                // LOG_WRN("TODO reset done!");
                size_tx_buffer = snprintk(tx_buffer, SERIAL_BUFFER_LENGTH, "Reset done");

                // if (check_overflow_buffer(size_tx_buffer))
                // {
                //     LOG_ERR("Send message over serial is not possible");
                //     LOG_ERR("Serial TX is too large: %d. Maximum available: %d", size_tx_buffer, SERIAL_BUFFER_LENGTH - 2);
                // }

                // USB-CDC-UCM or Serial communication

                // SEND_SERIAL(tx_buffer, size_tx_buffer, err);
                LOG_INF("%s", tx_buffer);
            }
        }
        else
        {
            // LOG_INF("To reset enter ur1234");
            // output->println(F("To reset enter ur1234"));
            size_tx_buffer = snprintk(tx_buffer, SERIAL_BUFFER_LENGTH, "To reset enter ur1234");

            // if (check_overflow_buffer(size_tx_buffer))
            // {
            //     LOG_ERR("Send message over serial is not possible");
            //     LOG_ERR("Serial TX is too large: %d. Maximum available: %d", size_tx_buffer, SERIAL_BUFFER_LENGTH - 2);
            // }

            // USB-CDC-UCM or Serial communication
            // SEND_SERIAL(tx_buffer, size_tx_buffer, err);
            LOG_INF("%s", tx_buffer);
        }
        break;
    default:
        print_utilities_help();
    }

    k_free(tx_buffer);
}
