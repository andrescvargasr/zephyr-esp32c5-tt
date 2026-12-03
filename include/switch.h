/**
 * @file switch.h
 * @author Andres C. Vargas R. (camilo.vargas@technaid.com gh: @andrescvargasr)
 * @brief This code is the new version for switch code developed for TEREFES
 * that it's implemented with an ATMEGA 8-bit microcontroller. In this case we
 * have a new RTOS (Zephyr OS) and ST32 32-bit microcontroller.
 * @version 0.1
 * @date 2025-03-18
 *
 *
 * TODO:
 * [x] Declare switch_bus_set()
 * [] Declare switch_clear()
 * [] Declare enable_swtich()
 * [] Declare set_swtich()
 * FIXME:
 * []
 */

#ifndef SWITCH_H
#define SWITCH_H

#include <zephyr/kernel.h> // uint_8

// Switch hardware device pins
extern const struct gpio_dt_spec din_sw;
extern const struct gpio_dt_spec clk_sw;
extern const struct gpio_dt_spec le_sw;
extern const struct gpio_dt_spec clr_sw;

int switch_bus_set(void);
// void switch_clear(void);
// void switch_enable(void);
// void switch_set(uint8_t, bool);
// void switch_set_test(uint8_t, bool, uint8_t);
// void switch_clear_all(void);

#endif // End SWITCH_H