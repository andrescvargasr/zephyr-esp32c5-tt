/**
 * @file switch.c
 * @author Andres C. Vargas R. (camilo.vargas@technaid.com gh: @andrescvargasr)
 * @brief Switch configuration (MAX14802, HV2701)
 * This code is the new version for switch code developed for TEREFES
 * that it's implemented with an ATMEGA 8-bit microcontroller. In this case we
 * have a new RTOS (Zephyr OS) and ST32 32-bit microcontroller.
 * @version 0.1
 * @date 2025-03-18
 *
 *
 * TODO:
 * [x] Define init_swtich()
 * [x] Define switch_clear()
 * [x] Define enable_swtich()
 * [x] Define set_swtich()
 * TODO: [x] Check correct indication for LE GPIO_ACTIVE_LOW
 * FIXME:
 * [x] Remove k_usleep() if GPIO change is ok for switch
 */

#include "params.h"
#include "switch.h"

/**
 * @brief Register code with logger intead of printk()
 * | LEVEL           | SEVERITY | MACRO         |
 * | --------------- | -------- | ------------- |
 * | 1 (most severe) | Error    | LOG_LEVEL_ERR |
 * | 2               | Warning  | LOG_LEVEL_WRN |
 * | 3               | Info     | LOG_LEVEL_INF |
 * | 4(least severe) | Debug    | LOG_LEVEL_DBG |
 *
 * Description:
 * - Error: Severe error conditions
 * - Warning: Conditions that should be taken care of
 * - Info: Informational messages that require no action
 * - Debug: Debugging messages
 *
 */
#define LOG_NAME switch_module
#ifndef LOG_EN_SWITCH_LEVEL
#define LOG_EN_SWITCH_LEVEL LOG_EN_LEVEL
#endif
#if LOG_EN_SWITCH_LEVEL == 4
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_DBG);
#elif LOG_EN_SWITCH_LEVEL == 3
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_INF);
#elif LOG_EN_SWITCH_LEVEL == 2
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_WRN);
#elif LOG_EN_SWITCH_LEVEL == 1
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_ERR);
#endif

// PA3  DIN
#define PIN_DIN 3 // Data input
// PA4  CLK
#define PIN_CLK 4 // Clock
// PA5  /LE
#define PIN_LE 5 // Latch enable (active low)
// PA6  CLR
#define PIN_CLR 6 // Clear

// Offeset reset for BSRR register
#define PIN_DIN_RESET (PIN_DIN + 16)
#define PIN_CLK_RESET (PIN_CLK + 16)
#define PIN_LE_RESET (PIN_LE + 16)
#define PIN_CLR_RESET (PIN_CLR + 16)

/**
 * @brief Initialized Switch pins
 * Default initial state: all outputs OFF
 *
 * PA3  DIN
 * PA4  CLK
 * PA5  /LE
 * PA6  CLR
 *
 */
int switch_bus_set(void)
{
    int err = gpio_pin_set_dt(&din_sw, SWITCH_PIN_LOW);
    if (err < 0)
    {
        LOG_ERR("%s is not ready: %d", din_sw.port->name, err);
        return err;
    }
    err = gpio_pin_set_dt(&clk_sw, SWITCH_PIN_LOW);
    if (err < 0)
    {
        LOG_ERR("%s is not ready: %d", clk_sw.port->name, err);
        return err;
    }
    err = gpio_pin_set_dt(&le_sw, SWITCH_PIN_LOW);
    if (err < 0)
    {
        LOG_ERR("%s is not ready: %d", le_sw.port->name, err);
        return err;
    }
    err = gpio_pin_set_dt(&clr_sw, SWITCH_PIN_LOW);
    if (err < 0)
    {
        LOG_ERR("%s is not ready: %d", clr_sw.port->name, err);
        return err;
    }

    return EXIT_SUCCESS;
}

/**
 * @brief Clear output in the Switch and hold /LE and CLR pins until it sets a new state.
 *
 */
void switch_clear()
{
    LOG_DBG("switch_clear!");

    int err;

    // // Direct register access for speed improvement (critical timing) in switch GPIO pins
    // uint32_t base_address_gpioa = DT_REG_ADDR(DT_NODELABEL(gpioa));
    // // Port A output data register (ODR) and bit set/reset register (BSRR)
    // // volatile uint32_t *reg_gpioa_odr = (uint32_t *)(base_address_gpioa + 0x0C);
    // volatile uint32_t *reg_gpioa_bsrr = (uint32_t *)(base_address_gpioa + 0x10);

    // *reg_gpioa_bsrr = ((1 << (PIN_LE)) | (1 << PIN_CLR)); // Reset /LE pin PA5
    // // /LE pin in the switch
    // // LOG_DBG("Disable /LE");
    // // *reg_gpioa_bsrr = (1 << (PIN_LE_RESET)); // Reset /LE pin PA5
    err = gpio_pin_set_dt(&le_sw, SWITCH_PIN_LOW);
    if (err == -EIO)
    {
        LOG_ERR("I/O error when accessing an external GPIO chip");
    }
    else if (err == -EWOULDBLOCK)
    {
        LOG_ERR("Operation would block");
    }
    // // k_sleep(K_SECONDS(5));

    // // LOG_DBG("Enable CLR");
    // // CLR pin in the switch
    // // *reg_gpioa_bsrr = (1 << PIN_CLR); // Set CLR pin PA6
    err = gpio_pin_set_dt(&clr_sw, SWITCH_PIN_HIGH);
    if (err == -EIO)
    {
        LOG_ERR("I/O error when accessing an external GPIO chip");
    }
    else if (err == -EWOULDBLOCK)
    {
        LOG_ERR("Operation would block");
    }

    // *reg_gpioa_bsrr = (1 << (PIN_CLR_RESET)); // Reset CLR pin PA6
    err = gpio_pin_set_dt(&clr_sw, SWITCH_PIN_LOW);
    if (err == -EIO)
    {
        LOG_ERR("I/O error when accessing an external GPIO chip");
    }
    else if (err == -EWOULDBLOCK)
    {
        LOG_ERR("Operation would block");
    }
}

/**
 * @brief Load data bits into the switch outputs
 *
 */
void switch_enable()
{
    // LOG_DBG("switch_enable!");
    int err;

    // // Direct register access for speed improvement (critical timing) in switch GPIO pins
    // uint32_t base_address_gpioa = DT_REG_ADDR(DT_NODELABEL(gpioa));
    // // Port A output data register (ODR) and bit set/reset register (BSRR)
    // // volatile uint32_t *reg_gpioa_odr = (uint32_t *)(base_address_gpioa + 0x0C);
    // volatile uint32_t *reg_gpioa_bsrr = (uint32_t *)(base_address_gpioa + 0x10);

    // // Pull-down CLR pin
    // *reg_gpioa_bsrr = (1 << (PIN_CLR_RESET)); // Reset CLR pin PA6
    err = gpio_pin_set_dt(&clr_sw, SWITCH_PIN_LOW);
    if (err == -EIO)
    {
        LOG_ERR("I/O error when accessing an external GPIO chip");
    }
    else if (err == -EWOULDBLOCK)
    {
        LOG_ERR("Operation would block");
    }

    // // TODO: [x] Check correct indication for LE GPIO_ACTIVE_LOW
    // // /LE pin in the switch (MAX14802)
    // *reg_gpioa_bsrr = (1 << (PIN_LE_RESET)); // Reset /LE pin PA5
    err = gpio_pin_set_dt(&le_sw, SWITCH_PIN_HIGH);
    if (err == -EIO)
    {
        LOG_ERR("I/O error when accessing an external GPIO chip");
    }
    else if (err == -EWOULDBLOCK)
    {
        LOG_ERR("Operation would block");
    }

    // *reg_gpioa_bsrr = (1 << PIN_LE); // Set /LE pin PA5
    err = gpio_pin_set_dt(&le_sw, SWITCH_PIN_LOW);
    if (err == -EIO)
    {
        LOG_ERR("I/O error when accessing an external GPIO chip");
    }
    else if (err == -EWOULDBLOCK)
    {
        LOG_ERR("Operation would block");
    }
}

// /**
//  * @brief Update Channel state in the Switch's Shift register
//  *
//  * @param channel Channel to set outputs
//  * @param inverse_position
//  *              0: Nomal position pulses
//  *              1: Inverse position pulses
//  */
// void switch_set(uint8_t channel, bool inverse_position)
// {
//     // int err;

//     // Direct register access for speed improvement (critical timing) in switch GPIO pins
//     uint32_t base_address_gpioa = DT_REG_ADDR(DT_NODELABEL(gpioa));
//     // Port A output data register (ODR) and bit set/reset register (BSRR)
//     // volatile uint32_t *reg_gpioa_odr = (uint32_t *)(base_address_gpioa + 0x0C);
//     volatile uint32_t *reg_gpioa_bsrr = (uint32_t *)(base_address_gpioa + 0x10);

//     // Check if the number of channel is correct
//     // if (channel <= (MAX_CHANNELS))
//     if (channel & (MASK_CHANNELS))
//     {
//         LOG_DBG("Inside Switch!");
//         uint16_t activate_switch_terminal = 0x0000; // Define buffer (order MSB: Channel 0, LSB: Channel 15)

//         // Check the polarity of the channel
//         if (!inverse_position) // inverse_position == SWITCH_POSITIVE_POLARITY (FALSE)
//         {
//             // Check the position of the channel
//             switch (channel)
//             {
//             case SWITCH_CHANNEL_1:
//                 activate_switch_terminal = 0x9000;
//                 break;
//             case SWITCH_CHANNEL_2:
//                 activate_switch_terminal = 0x0900;
//                 break;
//             case SWITCH_CHANNEL_3:
//                 activate_switch_terminal = 0x0090;
//                 break;
//             case SWITCH_CHANNEL_4:
//                 activate_switch_terminal = 0x0009;
//                 break;

//             default:
//                 LOG_ERR("Bad channel, be sure to send the correct value: 0x%X", channel);
//                 activate_switch_terminal = 0x0000; // No activate channels
//                 break;
//             }

//             LOG_DBG("Activate switch: 0x%X", activate_switch_terminal);

//             // Send data
//             for (size_t index_switch_registers = SWITCH_REGISTER_SIZE; index_switch_registers != 0; index_switch_registers--)
//             {
//                 // LOG_DBG("Sending: %d", SWITCH_REGISTER_SIZE - index_switch_registers + 1);
//                 // CLK set to zero to send data
//                 // *reg_gpioa_odr &= (0xFFFFFFFF & ~(1 << PIN_CLK)); // Toggle CLK pin PA4
//                 *reg_gpioa_bsrr = (1 << (PIN_CLK_RESET)); // Reset CLK pin PA4
//                 // err = gpio_pin_set_dt(&clk_sw, SWITCH_PIN_LOW);
//                 // if (err == -EIO)
//                 // {
//                 //     LOG_ERR("I/O error when accessing an external GPIO chip");
//                 // }
//                 // else if (err == -EWOULDBLOCK)
//                 // {
//                 //     LOG_ERR("Operation would block");
//                 // }

//                 // Is the terminal bit high?
//                 if ((activate_switch_terminal & 0x0001) == 1)
//                 {
//                     // Set data PIN
//                     // *reg_gpioa_odr |= (1 << PIN_DIN); // Toggle DIN pin PA3
//                     *reg_gpioa_bsrr = (1 << PIN_DIN); // Set DIN pin PA3
//                     // err = gpio_pin_set_dt(&din_sw, SWITCH_PIN_HIGH);
//                     // if (err == -EIO)
//                     // {
//                     //     LOG_ERR("I/O error when accessing an external GPIO chip");
//                     // }
//                     // else if (err == -EWOULDBLOCK)
//                     // {
//                     //     LOG_ERR("Operation would block");
//                     // }
//                 }
//                 else
//                 {
//                     // Clear data PIN
//                     // *reg_gpioa_odr &= (0xFFFFFFFF & ~(1 << PIN_DIN)); // Toggle DIN pin PA3
//                     *reg_gpioa_bsrr = (1 << (PIN_DIN_RESET)); // Reset DIN pin PA3
//                     // err = gpio_pin_set_dt(&din_sw, SWITCH_PIN_LOW);
//                     // if (err == -EIO)
//                     // {
//                     //     LOG_ERR("I/O error when accessing an external GPIO chip");
//                     // }
//                     // else if (err == -EWOULDBLOCK)
//                     // {
//                     //     LOG_ERR("Operation would block");
//                     // }
//                 }

//                 // Check next bit
//                 activate_switch_terminal >>= 1;

//                 // Activate the clock to set the bit into the shift register
//                 // *reg_gpioa_odr |= (1 << PIN_CLK); // Toggle CLK pin PA4
//                 *reg_gpioa_bsrr = (1 << PIN_CLK); // Set CLK pin PA4
//                 // err = gpio_pin_set_dt(&clk_sw, SWITCH_PIN_HIGH);
//                 // if (err == -EIO)
//                 // {
//                 //     LOG_ERR("I/O error when accessing an external GPIO chip");
//                 // }
//                 // else if (err == -EWOULDBLOCK)
//                 // {
//                 //     LOG_ERR("Operation would block");
//                 // }
//             }
//         }
//         else // inverse_position == SWITCH_NEGATIVE_POLARITY (TRUE)
//         {
//             switch (channel)
//             {
//             case SWITCH_CHANNEL_1:
//                 activate_switch_terminal = 0x6000;
//                 break;
//             case SWITCH_CHANNEL_2:
//                 activate_switch_terminal = 0x0600;
//                 break;
//             case SWITCH_CHANNEL_3:
//                 activate_switch_terminal = 0x0060;
//                 break;
//             case SWITCH_CHANNEL_4:
//                 activate_switch_terminal = 0x0006;
//                 break;

//             default:
//                 LOG_ERR("Bad channel, be sure to send the correct value: 0x%X", channel);
//                 activate_switch_terminal = 0x0000; // No activate channels
//                 break;
//             }

//             LOG_DBG("Activate switch: 0x%X", activate_switch_terminal);

//             // Send data
//             for (size_t index_switch_registers = SWITCH_REGISTER_SIZE; index_switch_registers != 0; index_switch_registers--)
//             {
//                 // CLK set to zero to send data
//                 // *reg_gpioa_odr &= (0xFFFFFFFF & ~(1 << PIN_CLK_RESET)); // Toggle CLK pin PA4
//                 *reg_gpioa_bsrr = (1 << (PIN_CLK_RESET)); // Reset CLK pin PA4
//                 // err = gpio_pin_set_dt(&clk_sw, SWITCH_PIN_LOW);
//                 // if (err == -EIO)
//                 // {
//                 //     LOG_ERR("I/O error when accessing an external GPIO chip");
//                 // }
//                 // else if (err == -EWOULDBLOCK)
//                 // {
//                 //     LOG_ERR("Operation would block");
//                 // }

//                 // Is the terminal bit high?
//                 if ((activate_switch_terminal & 0x0001) == 1)
//                 {
//                     // Set data PIN
//                     // *reg_gpioa_odr |= (1 << PIN_DIN); // Toggle DIN pin PA3
//                     *reg_gpioa_bsrr = (1 << PIN_DIN); // Set DIN pin PA3
//                     // err = gpio_pin_set_dt(&din_sw, SWITCH_PIN_HIGH);
//                     // if (err == -EIO)
//                     // {
//                     //     LOG_ERR("I/O error when accessing an external GPIO chip");
//                     // }
//                     // else if (err == -EWOULDBLOCK)
//                     // {
//                     //     LOG_ERR("Operation would block");
//                     // }
//                 }
//                 else
//                 {
//                     // Clear data PIN
//                     // *reg_gpioa_odr &= (0xFFFFFFFF & ~(1 << PIN_DIN_RESET)); // Toggle DIN pin PA3
//                     *reg_gpioa_bsrr = (1 << (PIN_DIN_RESET)); // Reset DIN pin PA3
//                     // err = gpio_pin_set_dt(&din_sw, SWITCH_PIN_LOW);
//                     // if (err == -EIO)
//                     // {
//                     //     LOG_ERR("I/O error when accessing an external GPIO chip");
//                     // }
//                     // else if (err == -EWOULDBLOCK)
//                     // {
//                     //     LOG_ERR("Operation would block");
//                     // }
//                 }

//                 // Check next bit
//                 activate_switch_terminal >>= 1;

//                 // Activate the clock to set the bit into the shift register
//                 // *reg_gpioa_odr |= (1 << PIN_CLK); // Toggle CLK pin PA4
//                 *reg_gpioa_bsrr = (1 << PIN_CLK); // Set CLK pin PA4
//                 // err = gpio_pin_set_dt(&clk_sw, SWITCH_PIN_HIGH);
//                 // if (err == -EIO)
//                 // {
//                 //     LOG_ERR("I/O error when accessing an external GPIO chip");
//                 // }
//                 // else if (err == -EWOULDBLOCK)
//                 // {
//                 //     LOG_ERR("Operation would block");
//                 // }
//             }
//         }
//         LOG_DBG("Inside Switch - end of packet");
//     }
//     else
//     {
//         LOG_WRN("Number of channels was exceed or is zero!");
//     }

//     // Be sure that clock is clear to load the register
//     *reg_gpioa_bsrr = (1 << (PIN_CLK_RESET)) | (1 << (PIN_DIN_RESET)); // Reset DIN pin PA3
//     // *reg_gpioa_odr &= (0xFFFFFFFF & ~(1 << PIN_CLK_RESET)); // Toggle pin PA6
//     // *reg_gpioa_bsrr = (1 << (PIN_CLK_RESET)); // Reset CLK pin PA4
//     // Be sure that DIN is clear to load the register
//     // *reg_gpioa_bsrr = (1 << (PIN_DIN_RESET)); // Reset DIN pin PA3
//     // err = gpio_pin_set_dt(&clk_sw, SWITCH_PIN_LOW);
//     // if (err == -EIO)
//     // {
//     //     LOG_ERR("I/O error when accessing an external GPIO chip");
//     // }
//     // else if (err == -EWOULDBLOCK)
//     // {
//     //     LOG_ERR("Operation would block");
//     // }
// }

void switch_set_test(uint8_t channel, bool inverse_position, uint8_t kind_switch)
{
    int err;
    // Check if the number of channel is correct
    // if (channel <= (MAX_CHANNELS))
    if (channel & (MASK_CHANNELS))
    {
        LOG_DBG("Inside Switch!");
        uint16_t activate_switch_terminal = 0x0000; // Define buffer (order MSB: SW0, LSB: SW15). Rigth shift to check each bit = first bit to be send is the D15 bit.

        switch (channel)
        {
        case 0x01:
            channel = 0;
            break;
        case 0x02:
            channel = 4;
            break;
        case 0x04:
            channel = 8;
            break;
        case 0x08:
            channel = 12;
            break;

        default:
            break;
        }

        switch (kind_switch)
        {
        case 1: // VCC-GND
            activate_switch_terminal = (0x9000 >> channel);
            LOG_INF("Setting Channel %u to: VCC-GND: 0x%X", channel, activate_switch_terminal);
            break;
        case 2: // GND-VCC
            activate_switch_terminal = (0x6000 >> channel);
            LOG_INF("Setting Channel %u to: GND-VCC: 0x%X", channel, activate_switch_terminal);
            break;
        case 3: // GND-GND
            activate_switch_terminal = (0x5000 >> channel);
            LOG_INF("Setting Channel %u to: GND-GND: 0x%X", channel, activate_switch_terminal);
            break;
        case 4: // VCC-VCC
            activate_switch_terminal = (0xA000 >> channel);
            LOG_INF("Setting Channel %u to: VCC-VCC: 0x%X", channel, activate_switch_terminal);
            break;

        default:
            LOG_ERR("Bad channel, be sure to send the correct value: 0x%X", channel);
            activate_switch_terminal = 0x0000; // No activate channels
            break;
        }

        // LOG_DBG("Activate switch: 0x%X", activate_switch_terminal);

        // Send data
        for (size_t index_switch_registers = SWITCH_REGISTER_SIZE; index_switch_registers != 0; index_switch_registers--)
        {
            // LOG_DBG("Sending: %d", SWITCH_REGISTER_SIZE - index_switch_registers + 1);
            // CLK set to zero to send data
            err = gpio_pin_set_dt(&clk_sw, SWITCH_PIN_LOW);
            if (err == -EIO)
            {
                LOG_ERR("I/O error when accessing an external GPIO chip");
            }
            else if (err == -EWOULDBLOCK)
            {
                LOG_ERR("Operation would block");
            }

            // Is the terminal bit high?
            if ((activate_switch_terminal & 0x0001) == 1)
            {
                // Set data PIN
                err = gpio_pin_set_dt(&din_sw, SWITCH_PIN_HIGH);
                if (err == -EIO)
                {
                    LOG_ERR("I/O error when accessing an external GPIO chip");
                }
                else if (err == -EWOULDBLOCK)
                {
                    LOG_ERR("Operation would block");
                }
            }
            else
            {
                // Clear data PIN
                err = gpio_pin_set_dt(&din_sw, SWITCH_PIN_LOW);
                if (err == -EIO)
                {
                    LOG_ERR("I/O error when accessing an external GPIO chip");
                }
                else if (err == -EWOULDBLOCK)
                {
                    LOG_ERR("Operation would block");
                }
            }

            // Check next bit
            activate_switch_terminal >>= 1;

            // Activate the clock to set the bit into the shift register
            err = gpio_pin_set_dt(&clk_sw, SWITCH_PIN_HIGH);
            if (err == -EIO)
            {
                LOG_ERR("I/O error when accessing an external GPIO chip");
            }
            else if (err == -EWOULDBLOCK)
            {
                LOG_ERR("Operation would block");
            }
        }
    }

    // Be sure that clock is clear to load the register
    err = gpio_pin_set_dt(&clk_sw, SWITCH_PIN_LOW);
    if (err == -EIO)
    {
        LOG_ERR("I/O error when accessing an external GPIO chip");
    }
    else if (err == -EWOULDBLOCK)
    {
        LOG_ERR("Operation would block");
    }
}

// /**
//  * The function `switch_clear_all` clears all switches by sending data to shift registers using GPIO pins.
//  */
// void switch_clear_all()
// {
//     // int err;

//     // Direct register access for speed improvement (critical timing) in switch GPIO pins
//     uint32_t base_address_gpioa = DT_REG_ADDR(DT_NODELABEL(gpioa));
//     // Port A output data register (ODR) and bit set/reset register (BSRR)
//     // volatile uint32_t *reg_gpioa_odr = (uint32_t *)(base_address_gpioa + 0x0C);
//     volatile uint32_t *reg_gpioa_bsrr = (uint32_t *)(base_address_gpioa + 0x10);

//     // Check if the number of channel is correct
//     // if (channel <= (MAX_CHANNELS))
//     LOG_DBG("Clear all Switches!");
//     uint16_t activate_switch_terminal = 0x5555; // Define buffer (order MSB: SW0, LSB: SW15). Rigth shift to check each bit = first bit to be send is the D15 bit. All channel sets to GND-GND

//     // Send data
//     for (size_t index_switch_registers = SWITCH_REGISTER_SIZE; index_switch_registers != 0; index_switch_registers--)
//     {
//         // LOG_DBG("Sending: %d", SWITCH_REGISTER_SIZE - index_switch_registers + 1);
//         // CLK set to zero to send data
//         *reg_gpioa_bsrr = (1 << (PIN_CLK_RESET)); // Reset CLK pin PA4
//         // err = gpio_pin_set_dt(&clk_sw, SWITCH_PIN_LOW);
//         // if (err == -EIO)
//         // {
//         //     LOG_ERR("I/O error when accessing an external GPIO chip");
//         // }
//         // else if (err == -EWOULDBLOCK)
//         // {
//         //     LOG_ERR("Operation would block");
//         // }

//         // Is the terminal bit high?
//         if ((activate_switch_terminal & 0x0001) == 1)
//         {
//             // Set data PIN
//             *reg_gpioa_bsrr = (1 << PIN_DIN); // Set DIN pin PA3
//             // err = gpio_pin_set_dt(&din_sw, SWITCH_PIN_HIGH);
//             // if (err == -EIO)
//             // {
//             //     LOG_ERR("I/O error when accessing an external GPIO chip");
//             // }
//             // else if (err == -EWOULDBLOCK)
//             // {
//             //     LOG_ERR("Operation would block");
//             // }
//         }
//         else
//         {
//             // Clear data PIN
//             *reg_gpioa_bsrr = (1 << (PIN_DIN_RESET)); // Reset DIN pin PA3
//             // err = gpio_pin_set_dt(&din_sw, SWITCH_PIN_LOW);
//             // if (err == -EIO)
//             // {
//             //     LOG_ERR("I/O error when accessing an external GPIO chip");
//             // }
//             // else if (err == -EWOULDBLOCK)
//             // {
//             //     LOG_ERR("Operation would block");
//             // }
//         }

//         // Check next bit
//         activate_switch_terminal >>= 1;

//         // Activate the clock to set the bit into the shift register
//         *reg_gpioa_bsrr = (1 << PIN_CLK); // Set CLK pin PA4
//         // err = gpio_pin_set_dt(&clk_sw, SWITCH_PIN_HIGH);
//         // if (err == -EIO)
//         // {
//         //     LOG_ERR("I/O error when accessing an external GPIO chip");
//         // }
//         // else if (err == -EWOULDBLOCK)
//         // {
//         //     LOG_ERR("Operation would block");
//         // }
//     }

//     // Be sure that clock is clear to load the register
//     *reg_gpioa_bsrr = (1 << (PIN_CLK_RESET)); // Reset CLK pin PA4
//     // err = gpio_pin_set_dt(&clk_sw, SWITCH_PIN_LOW);
//     // if (err == -EIO)
//     // {
//     //     LOG_ERR("I/O error when accessing an external GPIO chip");
//     // }
//     // else if (err == -EWOULDBLOCK)
//     // {
//     //     LOG_ERR("Operation would block");
//     // }
// }
