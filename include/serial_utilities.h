/**
 * @file serial_utilities.h
 * @author Andres C. Vargas R. (camilo.vargas@technaid.com gh: @andrescvargasr)
 * @brief
 * @version 0.1
 * @date 2024-10-30
 *
 *
 */
#ifndef SERIAL_UTILITIES_H
#define SERIAL_UTILITIES_H

#include <zephyr/kernel.h>
int send_tx(char *tx_buffer, size_t size_tx_buffer);
void process_utilities_command(char command, char *paramValue);

// static bool check_overflow_buffer(size_t size_buffer);
// static void print_utilities_help(void);
// static void print_free_memory(void);

#endif // SERIAL_UTILITIES_H
