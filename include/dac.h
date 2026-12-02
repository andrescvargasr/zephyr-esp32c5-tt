/**
 * @file thd_dac.h
 * @author Andres C. Vargas R. (camilo.vargas@technaid.com gh: @andrescvargasr)
 * @brief
 * @version 0.2
 * @date 2024-07-24
 *
 *
 */

#ifndef DAC_H
#define DAC_H

#include <zephyr/kernel.h>
#include "params.h"

// Use Stack for Data passing the amplitude
extern struct k_stack amplitude_stack;

// Adjust the current value with the obtained value in the test for v0.1 techstim-node
// FIXME: The correction creates a maximum current from OPA at 80 mA. Check again
#define DAC_CURRENT_CORRECTION(current) \
    ((double)(((double)(current) - (double)0.3549) / (double)0.7664)) // WARNING: 16-bit unsigned int and double assumed
// 24.49 for Rin+ = 14.7 kOhm, the OPA implemented has Rin+ = 14.2 kOhm
// Warning: Check this equation if the hardware is changed (this line takes the values for OPA Howland Current Pump). Current in mA.
#define DAC_CURRENT_TO_VOLTAGE(current) \
    ((uint16_t)((double)(current) * (double)1000.00 / (double)25.35)) // WARNING: 16-bit unsigned int and double assumed
// 24.49 for Rin+ = 14.7 kOhm, the OPA implemented has Rin+ = 14.2 kOhm

bool dac_bus_set(void);

int dac_read(const uint8_t start_addr, const uint8_t *name_register);

uint16_t dac_check_register(const uint8_t start_addr, const uint8_t *name_register);

int dac_write(const uint8_t start_addr, const uint8_t *name_register);

int dac_write_and_read(const uint8_t start_addr, const uint8_t *name_register);

void dac_uint16_to_array8_pkt(uint16_t data, uint8_t pos, uint16_t mask);

int dac_send(uint16_t data, uint16_t position, uint16_t mask, const uint8_t addr, const uint8_t *addr_name);

int dac_send_recv(uint16_t data, uint16_t position, uint16_t mask, const uint8_t addr, const uint8_t *addr_name);

#endif // End DAC_H