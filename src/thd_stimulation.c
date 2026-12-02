/**
 * @file thd_stimulation.c
 * @author Andres C. Vargas R. (camilo.vargas@technaid.com gh: @andrescvargasr)
 * @brief
 * @version 0.1
 * @date 2025-03-05
 *
 *
 * TODO:
 * [] Create a function to check the values of PARAM_STATUS, PARAM_ERROR to start stimulation or turn on a LED.
 * [x] Call the DAC
 * [x] Call the Swtich thd
 * [] Disable stimulation
 * [] Migrate thd_switch to this thread
 * FIXME:
 * [x] Set FLAG_STIMULATION_CONTROL to zero to avoid wrong activation
 * [x] Add variable to check if the thread activation is a stimulus
 */

#include "thd_stimulation.h"
#include "params.h"
#include "funcs.h" // parameters_get()
// #include "switch.h"
#include "dac.h"
// #include "timers.h"

#ifdef CONFIG_DAC63204
#define DAC63204 /* Define DAC part number */
#include "params_dac.h"
#endif

/*******************************************************************************
 *  LOGGER NAME                                                                *
 ******************************************************************************/
#define LOG_NAME thd_stimulation

#ifndef LOG_EN_STIMULATION_LEVEL
#define LOG_EN_STIMULATION_LEVEL LOG_EN_LEVEL
#endif

#if LOG_EN_STIMULATION_LEVEL == 4
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_DBG);
#elif LOG_EN_STIMULATION_LEVEL == 3
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_INF);
#elif LOG_EN_STIMULATION_LEVEL == 2
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_WRN);
#elif LOG_EN_STIMULATION_LEVEL == 1
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_ERR);
#endif

#define PERIOD_TIMER_DELAY 38 // Only for test

/**
 * @brief The function `stimulation_channel_set` sets the configuration for a
 * specific channel based on parameters and conditions provided.
 *
 * @param channel The `channel` parameter in the `stimulation_channel_set`
 * function is of type `channels_t`, which is an enum representing different
 * channels (CHANNEL_1, CHANNEL_2, CHANNEL_3, CHANNEL_4). It is used to
 * determine which channel's configuration to set based on the input.
 * @param symmetric The `symmetric` parameter in the `stimulation_channel_set`
 * function is used to determine whether the stimulation pulse should be
 * symmetric or asymmetric. When `symmetric` is set to `STIMULATION_SYM`, the
 * function sets the current and time values for the second pulse to be the
 * same as first current and time are.
 * @param i The `i` parameter in the `stimulation_channel_set` function
 * represents the index of the current channel being processed. It is used to
 * determine if the current channel is the next active channel based on its
 * position in the sequence of channels.
 *
 * @return The function `stimulation_channel_set` returns a `channel_t` struct
 * which contains configuration parameters for a specific channel. The function
 * may return different configurations based on the input parameters such as
 * the channel number, symmetric flag, and position index. The returned struct
 * includes information such as channel status, current values, time values,
 * and error status.
 */
// static channel_t stimulation_channel_set(channels_t channel, uint8_t symmetric, size_t index_channel)
// {
//     channel_t channel_config = {
//         .channel_error = 0,
//         .channel = 0,
//         .channel_status = 0,
//         .channel_symmetric = symmetric, // [0: symmetric, 1: asymmetric]
//     };
//     // Search the position for the channel
//     uint8_t position = 0;
//     switch (channel)
//     {
//     case CHANNEL_1:
//         position = ((parameter_get(PARAM_ORDER_CHANNELS) & (MASK_ORDER_1)) >> (FLAG_REPETITIONS_1_0));
//         // Activate channel
//         channel_config.channel =
//             (uint8_t)parameter_bit_get(PARAM_ENABLED, FLAG_CHANNEL_1) * (1); // WARNING: 8-bit unsigned int assumed
//         // Check inverse position
//         channel_config.inverse_position =
//             parameter_bit_get(PARAM_INV_PULSE, FLAG_INV_1);
//         // Set Asym by default
//         channel_config.first_current = parameter_get(PARAM_POS_AMP_1);
//         channel_config.first_time = parameter_get(PARAM_POS_TIME_1);

//         channel_config.second_current = parameter_get(PARAM_NEG_AMP_1);
//         channel_config.second_time = parameter_get(PARAM_NEG_TIME_1);
//         break;
//     case CHANNEL_2:
//         position = ((parameter_get(PARAM_ORDER_CHANNELS) & (MASK_ORDER_2)) >> (FLAG_REPETITIONS_2_0));
//         // Activate channel
//         channel_config.channel =
//             (uint8_t)parameter_bit_get(PARAM_ENABLED, FLAG_CHANNEL_2) * (2); // WARNING: 8-bit unsigned int assumed
//         // Check inverse position
//         channel_config.inverse_position =
//             parameter_bit_get(PARAM_INV_PULSE, FLAG_INV_2);
//         // Set Asym by default
//         channel_config.first_current = parameter_get(PARAM_POS_AMP_2);
//         channel_config.first_time = parameter_get(PARAM_POS_TIME_2);

//         channel_config.second_current = parameter_get(PARAM_NEG_AMP_2);
//         channel_config.second_time = parameter_get(PARAM_NEG_TIME_2);
//         break;
//     case CHANNEL_3:
//         position = ((parameter_get(PARAM_ORDER_CHANNELS) & (MASK_ORDER_3)) >> (FLAG_REPETITIONS_3_0));
//         // Activate channel
//         channel_config.channel =
//             (uint8_t)parameter_bit_get(PARAM_ENABLED, FLAG_CHANNEL_3) * (4); // WARNING: 8-bit unsigned int assumed
//         // Check inverse position
//         channel_config.inverse_position =
//             parameter_bit_get(PARAM_INV_PULSE, FLAG_INV_3);
//         // Set Asym by default
//         channel_config.first_current = parameter_get(PARAM_POS_AMP_3);
//         channel_config.first_time = parameter_get(PARAM_POS_TIME_3);

//         channel_config.second_current = parameter_get(PARAM_NEG_AMP_3);
//         channel_config.second_time = parameter_get(PARAM_NEG_TIME_3);
//         break;
//     case CHANNEL_4:
//         position = ((parameter_get(PARAM_ORDER_CHANNELS) & (MASK_ORDER_4)) >> (FLAG_REPETITIONS_4_0));
//         // Activate channel
//         channel_config.channel =
//             (uint8_t)parameter_bit_get(PARAM_ENABLED, FLAG_CHANNEL_4) * (8); // WARNING: 8-bit unsigned int assumed
//         // Check inverse position
//         channel_config.inverse_position =
//             parameter_bit_get(PARAM_INV_PULSE, FLAG_INV_4);
//         // Set Asym by default
//         channel_config.first_current = parameter_get(PARAM_POS_AMP_4);
//         channel_config.first_time = parameter_get(PARAM_POS_TIME_4);

//         channel_config.second_current = parameter_get(PARAM_NEG_AMP_4);
//         channel_config.second_time = parameter_get(PARAM_NEG_TIME_4);
//         break;

//     default:
//         position = ENOTSUP;

//         channel_config.channel_error = EXIT_FAILURE;
//         channel_config.channel = 0;
//         channel_config.inverse_position = 0;
//         channel_config.first_current = 0;
//         channel_config.first_time = 0;
//         channel_config.second_current = 0;
//         channel_config.second_time = 0;
//         channel_config.channel_symmetric = 0; // [0: symmetric, 1: asymmetric]
//         LOG_ERR("The order for the channel is wrong! - check PARAM_ORDERS and PARAM_EEROR");
//         // TODO: [] Set PARAM_ERROR correctly
//         return channel_config;
//         break;
//     }

//     LOG_DBG("Param order for channel %d: %d", channel, position + 1);

//     // Is the channel the next active channel?
//     if ((position + 1) == index_channel)
//     {
//         // Activate channel
//         channel_config.channel_status = channel_config.channel;

//         if (channel_config.channel != 0)
//         {
//             // Set current and time based on symmetric value
//             if (symmetric == STIMULATION_SYM)
//             { // Symmetric pulse

//                 // Set current and time based on polarity value
//                 channel_config.second_current = channel_config.first_current;
//                 channel_config.second_time = channel_config.first_time;
//             }
//             // TODO: [] Asymmetric signal
//             else
//             { // Asymmetric pulse
//                 if (channel_config.inverse_position == true)
//                 { // The first pulse is negative and second is the positive
//                     uint8_t t_current = channel_config.first_current;
//                     uint8_t t_time = channel_config.first_time;
//                     channel_config.first_current = channel_config.second_current;
//                     channel_config.first_time = channel_config.second_time;

//                     channel_config.second_current = t_current;
//                     channel_config.second_time = t_time;
//                 }
//                 else
//                 {
//                     // Asymmetric, no inverse pulse is set by default
//                 }
//             }
//             channel_config.channel_error = EXIT_SUCCESS;
//             return channel_config;
//         }
//         else
//         {
//             // This is not the active channel
//             channel_config.channel_error = -ESRCH;
//             return channel_config;
//         }
//     }
//     else
//     {
//         // This is the position for this channel
//         channel_config.channel_error = -ESRCH;
//     }

//     return channel_config;
// }

// /**
//  * @brief Activate stimulation for one channel (rectangular pulse)
//  *
//  * This code will send: 1) one positive/negative pulse; 2) a constant delay; 3)
//  * one negative/positive pulse and; 3) a last constant delay. The polarity of
//  * the signal depends on the inverse pulse setting.
//  *
//  * @param channel           Channel to activate pulse
//  * @param inverse_position  Polaritiy (+/-) of the pulse
//  * @param first_current     First current value in the pulse
//  * @param second_current    Second current value in the pulse
//  * @param first_time        Time for first pulse
//  * @param second_time       Time for second pulse
//  */
// static void stimulation_set(channel_t *channel_config)
// {
//     int err = 0;

//     uint16_t delay;
//     delay = parameter_get(PARAM_DELAY);

//     // Defining switch position for test
//     // 1 - VCC-GND
//     // 2 - GND-VCC
//     // 3 - GND-GND
//     // 4 - VCC-VCC
//     // uint8_t kind_switch = 3;

//     // 1. Sending first pulse (polarity depends on inverse_position)
//     // 1.1 Set switch first pulse value

//     // TODO: [x] Check the correct pointers to struct
//     // Load channel into the Switch's Shift Register
//     switch_set(channel_config->channel, channel_config->inverse_position);

//     // 1.2 Send pulse to the switch output
//     // 1.2.1 Check switch MAX14802 to activate output first than set DAC output value
// #ifdef CONFIG_MAX14802
//     LOG_DBG("MAX14802 was selected, enabling switch ouput before DAC");
//     // Load latch register and set outputs
//     switch_enable();
// #endif

//     // 1.2.2 DAC activation first pulse

//     // Value to set in the DAC output
//     uint16_t channel_amplitude = 0;

//     // Value to read from NVS
//     static uint8_t amplitude = 0;
//     // static double amplitude_float = 0.0;
//     // Value to check if there is a change in the amplitude
//     static uint16_t previous_amplitude = 0;

//     // FIXME: Only for test purpose
//     amplitude = channel_config->first_current;
//     // amplitude_float = (double)(amplitude);
//     // amplitude_float = DAC_CURRENT_CORRECTION(amplitude);
//     // FIXME: DAC_CURRENT_CORRECTION needs a review

//     // FIXME: Test
//     previous_amplitude = amplitude;
//     // channel_amplitude = DAC_CURRENT_TO_VOLTAGE(amplitude_float);
//     channel_amplitude = DAC_CURRENT_TO_VOLTAGE(amplitude);

//     LOG_DBG("Amplitude raw [mA]: %u", amplitude);
//     // LOG_DBG("Amplitude raw with correction: %u", (uint32_t)amplitude_float);
//     LOG_DBG("Amplitude in raw output [mV]: %u", channel_amplitude);

// // Check if there is DAC63204 available
// #ifdef CONFIG_DAC63204
// // Check if I2C is available
// #if CONFIG_DAC63204_I2C
//     // LOG_INF("Running a little test:");
//     err = dac_send(channel_amplitude, DAC_DATA_Pos, DAC_DATA_Msk, DAC_1_DATA, "DAC_1_DATA");

//     if (err == -EIO)
//     {
//         LOG_ERR("DAC communication error: %d - check PARAM_ERROR", err);

//         parameter_bit_set(PARAM_ERROR, FLAG_DAC_ERROR);

//         // Set amplitud to zero to avoid any issue
//         channel_amplitude = 0;
//     }

// #endif

// #endif

//     // 1.2.3 Check switch HV2701 to activate output after DAC output value
// #ifdef CONFIG_HV2701
//     LOG_DBG("HV2701 was selected, enabling switch ouput after DAC");
//     // Load latch register and set outputs
//     switch_enable();
// #endif

//     // 1.2.4 Activate timer
//     // FIXME: [] Timer settings
//     // CONFIG_TIMER_PERIOD -> Period
//     // CONFIG_TIMER_DELAY -> Delay
//     // CONFIG_TIMER_GROUP_FREQUENCY -> Group Frecuency
//     timer_start(CONFIG_TIMER_PERIOD, channel_config->first_time - PERIOD_TIMER_DELAY);

// #ifdef CONFIG_EVENTS
//     if (k_event_wait(&timer_evt, TIMER_PERIOD_EVENT, true, K_MSEC(50)) == 0)
//     {
//         LOG_WRN("No Timer period are available!");
//     }
// #else
//     // Simulate an time for first amplitude
//     LOG_WRN("Events are not available! Calling k_msleep()");
//     k_sleep(K_USEC(parameter_get(PARAM_POS_TIME_1)));
// #endif

//     // Wait for end of the step 1 pulse
//     // chTimer1A_Wait();

//     // 1.2.4 Check switch HV2701 to activate output before DAC 0 mA output value
// #ifdef CONFIG_HV2701
//     LOG_DBG("HV2701 was selected, desabling switch ouput before DAC = 0 mA");
//     // Load latch register and set outputs
//     switch_clear();
//     // switch_clear_all(); // Set all the channels to GND-GND
// #endif

//     // 1.2.5 DAC set to 0 mA
//     // Set DAC to zero to indicate 0 mA output
//     // Check if there is DAC63204 available
//     // FIXME: [] Remove unnecesary delay with I2C communication
//     // #ifdef CONFIG_DAC63204
//     // // Check if I2C is available
//     // #if CONFIG_DAC63204_I2C
//     //     err = dac_send(0, DAC_DATA_Pos, DAC_DATA_Msk, DAC_1_DATA, "DAC_1_DATA");

//     //     if (err == -EIO)
//     //     {
//     //         LOG_ERR("DAC communication error: %d - check PARAM_ERROR", err);

//     //         parameter_bit_set(PARAM_ERROR, FLAG_DAC_ERROR);

//     //         // Set amplitud to zero to avoid any issue
//     //         channel_amplitude = 0;
//     //     }
//     // #endif
//     // #endif

//     // 1.2.6 Check switch MAX14802 to activate output after DAC 0 mA output value
// #ifdef CONFIG_MAX14802
//     LOG_DBG("MAX14802 was selected, desabling switch ouput after DAC = 0 mA");
//     // Load latch register and set outputs
//     switch_clear();
//     // switch_clear_all(); // Set all the channels to GND-GND
// #endif

//     // 1.2.7 Activate timer
//     // FIXME: [] Timer settings
//     // CONFIG_TIMER_PERIOD -> Period
//     // CONFIG_TIMER_DELAY -> Delay
//     // CONFIG_TIMER_GROUP_FREQUENCY -> Group Frecuency
//     // FIXME: [] Remove unnecesary delay with DELAY timer (DAC I2C communication is to slow)
//     //     timer_start(CONFIG_TIMER_DELAY, delay);

//     // #ifdef CONFIG_EVENTS
//     //     if (k_event_wait(&timer_evt, TIMER_DELAY_EVENT, true, K_MSEC(50)) == 0)
//     //     {
//     //         LOG_WRN("No Timer delay are available!");
//     //     }
//     // #else
//     //     // Simulate delay after first amplitude
//     //     LOG_WRN("Events are not available! Calling k_msleep()");
//     //     k_sleep(K_USEC(parameter_get(PARAM_DELAY)));
//     // #endif

//     // 2. Sending second pulse (polarity depends on inverse_position)

//     // 2.1 Set switch second pulse value

//     // Load channel into the Switch's Shift Register
//     switch_set(channel_config->channel, !channel_config->inverse_position);

//     // 2.2 Send pulse to the switch output
//     // 2.2.1 Check switch MAX14802 to activate output first than set DAC output value
// #ifdef CONFIG_MAX14802
//     LOG_DBG("MAX14802 was selected, enabling switch ouput before DAC");
//     // Load latch register and set outputs
//     switch_enable();
// #endif

//     // FIXME: [] Remove/add I2C current change if the stimulation is symmetric/asymmetric

//     if (channel_config->channel_symmetric == STIMULATION_ASYM) // Asymmetric pulse
//     {
//         LOG_DBG("Asymmetric pulse, change in current amplitude"); // This add a delay of 140 us-200 us

//         // 2.3 Set DAC output for second pulse
//         // 2.3.1 Check if the next current is different from first one
//         // if (channel_config->second_current != channel_config->first_current)
//         // {
//         // Load second current for inverted pulse
//         // FIXME: Only for test purpose
//         amplitude = channel_config->second_current;
//         // amplitude_float = (double)amplitude;
//         // amplitude_float = DAC_CURRENT_CORRECTION(amplitude);
//         // FIXME: DAC_CURRENT_CORRECTION needs a review

//         // channel_amplitude = DAC_CURRENT_TO_VOLTAGE(previous_amplitude);
//         // channel_amplitude = DAC_CURRENT_TO_VOLTAGE(amplitude_float);
//         channel_amplitude = DAC_CURRENT_TO_VOLTAGE(amplitude);

//         LOG_DBG("2nd Amplitude raw: %u", amplitude);
//         // LOG_DBG("2nd Amplitude raw with correction: %u", (uint32_t)amplitude_float);
//         LOG_DBG("2nd Amplitude in raw output: %u", channel_amplitude);

// // Check if there is DAC63204 available
// #ifdef CONFIG_DAC63204
// // Check if I2C is available
// #if CONFIG_DAC63204_I2C
//         // LOG_INF("Running a little test:");
//         err = dac_send(channel_amplitude, DAC_DATA_Pos, DAC_DATA_Msk, DAC_1_DATA, "DAC_1_DATA");

//         if (err == -EIO)
//         {
//             LOG_ERR("DAC communication error: %d - check PARAM_ERROR", err);

//             parameter_bit_set(PARAM_ERROR, FLAG_DAC_ERROR);

//             // Set amplitud to zero to avoid any issue
//             channel_amplitude = 0;
//         }

// #endif
// #endif
//     }
//     else
//     {
//         LOG_DBG("Symmetric pulse, no change in current");
//         // No change in current
//     }

//     // 2.3.2 Check switch HV2701 to activate output after DAC output value
// #ifdef CONFIG_HV2701
//     LOG_DBG("HV2701 was selected, enabling switch ouput after DAC");
//     // Load latch register and set outputs
//     switch_enable();
// #endif

//     // 2.4 Activate timer
//     // FIXME: [] Timer settings
//     // Simulate an time for second amplitude
//     // CONFIG_TIMER_PERIOD -> Period
//     // CONFIG_TIMER_DELAY -> Delay
//     // CONFIG_TIMER_GROUP_FREQUENCY -> Group Frecuency
//     timer_start(CONFIG_TIMER_PERIOD, channel_config->second_time - PERIOD_TIMER_DELAY);

// #ifdef CONFIG_EVENTS
//     if (k_event_wait(&timer_evt, TIMER_PERIOD_EVENT, true, K_MSEC(50)) == 0)
//     {
//         LOG_WRN("No Timer Period are available!");
//     }
// #else
//     // Simulate an time for first amplitude
//     LOG_WRN("Events are not available! Calling k_msleep()");
//     k_sleep(K_USEC(parameter_get(PARAM_POS_TIME_1)));
// #endif

//     // Wait for end of the step 1 pulse
//     // chTimer1A_Wait();

//     // 2.5 Check switch HV2701 to activate output before DAC 0 mA output value
// #ifdef CONFIG_HV2701
//     LOG_DBG("HV2701 was selected, desabling switch ouput before DAC = 0 mA");
//     // Load latch register and set outputs
//     switch_clear();
//     // switch_clear_all(); // Set all the channels to GND-GND
// #endif

//     // 2.6 DAC set to 0 mA
//     // Set DAC to zero to indicate 0 mA output
//     // Check if there is DAC63204 available
// #ifdef CONFIG_DAC63204
// // Check if I2C is available
// #if CONFIG_DAC63204_I2C
//     err = dac_send(0, DAC_DATA_Pos, DAC_DATA_Msk, DAC_1_DATA, "DAC_1_DATA");

//     if (err == -EIO)
//     {
//         LOG_ERR("DAC communication error: %d - check PARAM_ERROR", err);

//         parameter_bit_set(PARAM_ERROR, FLAG_DAC_ERROR);

//         // Set amplitud to zero to avoid any issue
//         channel_amplitude = 0;
//     }
// #endif
// #endif

//     // 2.6.1 Check switch MAX14802 to activate output after DAC 0 mA output value
// #ifdef CONFIG_MAX14802
//     LOG_DBG("MAX14802 was selected, desabling switch ouput after DAC = 0 mA");
//     // Load latch register and set outputs
//     switch_clear();
//     // switch_clear_all(); // Set all the channels to GND-GND
// #endif

//     // 2.7 Activate timer
//     // FIXME: [] Timer settings
//     // Simulate delay after second amplitude
//     // FIXME: [] Remove unnecesary delay with DELAY timer (DAC I2C communication is to slow)
//     //     timer_start(CONFIG_TIMER_DELAY, delay);

//     // #ifdef CONFIG_EVENTS
//     //     if (k_event_wait(&timer_evt, TIMER_DELAY_EVENT, true, K_MSEC(50)) == 0)
//     //     {
//     //         LOG_WRN("No Timer delay are available!");
//     //     }
//     // #else
//     //     // Simulate delay after first amplitude
//     //     LOG_WRN("Events are not available! Calling k_msleep()");
//     //     k_sleep(K_USEC(parameter_get(PARAM_DELAY)));
//     // #endif
// }

// /**
//  * The function `repetitions_get_max` calculates and returns the maximum
//  * repetition value among different channels based on a given parameter.
//  *
//  * @return The function `repetitions_get_max` returns the maximum number of
//  * repetitions among all channels based on the values extracted from the
//  * `repetitions` parameter.
//  */
// static uint8_t repetitions_get_max()
// {
//     uint16_t repetitions = parameter_get(PARAM_REPETITIONS);

//     uint8_t repetition_channel_1 = ((repetitions & (MASK_REPETITIONS_1)) >> (FLAG_REPETITIONS_1_0));
//     uint8_t repetition_channel_2 = ((repetitions & (MASK_REPETITIONS_2)) >> (FLAG_REPETITIONS_2_0));
//     uint8_t repetition_channel_3 = ((repetitions & (MASK_REPETITIONS_3)) >> (FLAG_REPETITIONS_3_0));
//     uint8_t repetition_channel_4 = ((repetitions & (MASK_REPETITIONS_4)) >> (FLAG_REPETITIONS_4_0));

//     uint8_t repetition_all_channels[4] = {repetition_channel_1, repetition_channel_2, repetition_channel_3, repetition_channel_4};

//     uint8_t max_repetition = MIN_REP_RANGE;
//     for (size_t index_repetitions = sizeof(repetition_all_channels); index_repetitions > 0; index_repetitions--)
//     {
//         max_repetition = MAX(max_repetition, repetition_all_channels[index_repetitions - 1]);
//     }

//     return max_repetition;
// }

// Store default values for 0 mA in Channel 1 into NVS to avoid overcurrent in +VS (120 V) and -Vs (-5 V)
/**
 * The function `nvs_default_set` sets configuration values for
 * DAC_1_VOUT_CMP_CONFIG, COMMON_CONFIG, and DAC_1_DATA.
 *
 * @param vout_cmp_config The `vout_cmp_config` parameter is used to set the
 * DAC_1_VOUT_CMP_CONFIG value in the `nvs_default_set` function. It is of type
 * `uint16_t` and is passed as an argument to the function.
 * @param common_config The `common_config` parameter in the `nvs_default_set`
 * function is a 16-bit unsigned integer that represents the configuration
 * settings for the VOUT_1 EN (enable) feature. In the provided code snippet,
 * the `common_config` variable is set to `0x0FCF.
 * @param data The `data` parameter in the `nvs_default_set` function is used
 * to set the value for DAC_1_DATA, which represents the voltage or current
 * output of a digital-to-analog converter channel. In this specific
 * implementation, the value `0x000` is being set for DAC_
 *
 * @return The function `nvs_default_set` is returning an integer value, which
 * is the error code `err`.
 */
static int nvs_default_set(const uint16_t vout_cmp_config, const uint16_t common_config, const uint16_t data, uint16_t device_mode_config, bool prog_nvs)
{
    int err;

    LOG_DBG("Set NVS DAC_1_VOUT_CMP_CONFIG, VREF");
    err = dac_send_recv(vout_cmp_config, VOUT_GAIN_Pos, VOUT_GAIN_Msk, DAC_1_VOUT_CMP_CONFIG, "DAC_1_VOUT_CMP_CONFIG");
    // err = dac_send(vout_cmp_config, VOUT_GAIN_Pos, VOUT_GAIN_Msk, DAC_1_VOUT_CMP_CONFIG, "DAC_1_VOUT_CMP_CONFIG");
    // err = dac_write_and_read(DAC_1_VOUT_CMP_CONFIG, "DAC_1_VOUT_CMP_CONFIG");

    LOG_DBG("Set NVS DAC_0_VOUT_CMP_CONFIG, VREF");
    err = dac_send_recv(vout_cmp_config, VOUT_GAIN_Pos, VOUT_GAIN_Msk, DAC_0_VOUT_CMP_CONFIG, "DAC_0_VOUT_CMP_CONFIG");

    LOG_DBG("Set NVS COMMON_CONFIG, VOUT_1 EN");
    err = dac_send_recv(common_config, 0, 0xFFFF, COMMON_CONFIG, "COMMON_CONFIG");
    // err = dac_send(common_config, 0, 0xFFFF, COMMON_CONFIG, "COMMON_CONFIG");
    // err = dac_write_and_read(COMMON_CONFIG, "COMMON_CONFIG");

    // LOG_INF("Set NVS DAC_1_DATA, 0 mV / 0 mA");

    LOG_INF("Set NVS DAC_1_DATA, 0x000");
    err = dac_send_recv(data, DAC_DATA_Pos, DAC_DATA_Msk, DAC_1_DATA, "DAC_1_DATA");
    // err = dac_send_recv(0x000, DAC_DATA_Pos, DAC_DATA_Msk, DAC_1_DATA, "DAC_1_DATA");
    // err = dac_send(0x0, DAC_DATA_Pos, DAC_DATA_Msk, DAC_1_DATA, "DAC_1_DATA");
    // dac_write_and_read(DAC_1_DATA, "DAC_1_DATA");

    LOG_INF("Set NVS DAC_0_DATA, 0x000");
    err = dac_send_recv(data, DAC_DATA_Pos, DAC_DATA_Msk, DAC_0_DATA, "DAC_0_DATA");

    LOG_INF("Set NVS DEVICE_MODE_CONFIG");
    err = dac_send_recv(device_mode_config, PROTECT_CONFIG_Pos, PROTECT_CONFIG_Msk, DEVICE_MODE_CONFIG, "DEVICE_MODE_CONFIG");

    if (prog_nvs)
    {
        LOG_WRN("NVS will be programmed");
        uint16_t nvm_prog_bit = 0x1;
        err = dac_send(nvm_prog_bit, 0x1, (0x0001 << 0x1), COMMON_TRIGGER, "COMMON_TRIGGER");
    }

    // err = dac_send(nvm_prog, 0x1, (0x0001 << 0x1), COMMON_TRIGGER, "COMMON_TRIGGER");

    return err;
}

/*******************************************************************************
 *  THREAD FUNCTION                                                            *
 ******************************************************************************/
void thread_stimulation(void)
{
#ifdef CONFIG_THREAD_NAME
    LOG_INF("Hello from %s", k_thread_name_get(k_current_get()));
#else
    LOG_INF("Hello from Stimulation!");
#endif

    int ret = 0;
    int err = 0;

    ret = parameters_get(); // Update 'parameters_nvs_rd'

    switch (ret)
    {
    case -ENOMSG:
        LOG_WRN("No parameters read from NVS! Setting to zero.");
        break;
    case -EAGAIN:
        LOG_WRN("Waiting period timed out from NVS!");
        break;
    case -ESRCH:
        LOG_WRN("Thread NVS is not implemented");
        break;
    default:
        LOG_DBG("NVS was read");
        break;
    }

    // At startup, FLAG_STIMULATION_CONTROL MUST be disabled to avoid any issue with the electrodes
    // At startup, PARAM_ENABLED[FLAG_STIMULATION_CONTROL] MUST be zero to avoid wrong report of stimulation with the UI
    parameter_bit_clear(PARAM_ENABLED, FLAG_STIMULATION_CONTROL);
    // At startup, PARAM_STATUS MUST be zero
    parameter_set(PARAM_STATUS, 0x0000);

    /***************************************************************************
     *  SETTING DAC                                                            *
     **************************************************************************/
    bool set_ok = false;

    uint16_t channel_amplitude = 0;

    // Initialize the DAC device with I2C communication
    set_ok = dac_bus_set();

    LOG_INF("DAC init: %s", set_ok ? "Ok" : "Err");

    // Check if there is communication with DAC
    // Read data
    // FIXME: [] Try to connect to DAC
    // err = dac_read(GENERAL_STATUS, "GENERAL_STATUS");
    do
    {
        // dac_read(GENERAL_STATUS, "GENERAL_STATUS");
        static uint8_t dac_connect = 0;
        err = dac_read(GENERAL_STATUS, "GENERAL_STATUS");

        if (++dac_connect > 5)
        {
            break;
        }

        k_sleep(K_MSEC(500));
    } while (err != 0);

    // Read to check if we have the correct configuration at start-up
    bool prog_nvs = false;
    uint16_t check_device_mode = 0;
    uint16_t check_vout_dac = 0x000;
    check_device_mode = dac_check_register(DEVICE_MODE_CONFIG, "DEVICE_MODE_CONFIG");
    check_device_mode = (check_device_mode & PROTECT_CONFIG_Msk) >> PROTECT_CONFIG_Pos;

    LOG_DBG("check_device_mode: %u", check_device_mode);

    check_vout_dac = dac_check_register(DAC_1_DATA, "DAC_1_DATA");
    check_vout_dac = (check_vout_dac & DAC_DATA_Msk) >> DAC_DATA_Pos;
    LOG_DBG("check_vout_dac: %u", check_vout_dac);

    /**
     * Store default values into NVS to set DAC output 0 mV at start-up If:
     * 1. If the values at start up are not loaded from NVS
     * 2. The DAC output value is different from 0 mV at start-up.
     */
    if (check_device_mode != 0b01 || check_vout_dac != 0x000)
    {
        LOG_WRN("DAC default values will be stored into NVS to set DAC output 0 mV at start-up");
        prog_nvs = true;
        // err = nvs_default_set(0b000, 0x0FCF, 0x000, 0x01, prog_nvs); // Channel 1, VOUT_1 EN, 0 mV, NVS programmed
        err = nvs_default_set(0b000, 0x0FF9, 0x000, 0x01, prog_nvs); // Channel 0, VOUT_0 EN, 0 mV, NVS programmed
        if (err == -EIO)
        {
            LOG_ERR("DAC communication error: %d - check PARAM_ERROR", err);

            parameter_bit_set(PARAM_ERROR, FLAG_DAC_ERROR);
        }
        else
        {
            parameter_bit_clear(PARAM_ERROR, FLAG_DAC_ERROR);
        }
    }

    if (err == 0)
    {

        LOG_INF("Set DAC_0_VOUT_CMP_CONFIG, VREF");
        const uint16_t vout_gain = 0b000;
        err = dac_send_recv(vout_gain, VOUT_GAIN_Pos, VOUT_GAIN_Msk, DAC_0_VOUT_CMP_CONFIG, "DAC_0_VOUT_CMP_CONFIG");

        LOG_DBG("Set COMMON_CONFIG, VOUT_0 EN");
        // const uint16_t common_config = 0x0FCF; // Set VOUT_PDN_1 bytes
        const uint16_t common_config = 0x0FF9; // Set VOUT_PDN_0 bytes
        err = dac_send_recv(common_config, 0, 0xFFFF, COMMON_CONFIG, "COMMON_CONFIG");

        LOG_INF("Set DAC_0_DATA, 0 mV / 0 mA");
        const uint16_t dac0_data = 0x000;
        err = dac_send_recv(dac0_data, DAC_DATA_Pos, DAC_DATA_Msk, DAC_0_DATA, "DAC_0_DATA");

        if (err == -EIO)
        {
            LOG_ERR("DAC communication error: %d - check PARAM_ERROR", err);

            // Set amplitud to zero to avoid any issue
            channel_amplitude = 0;
        }
    }
    else // There is no communication
    {
        LOG_ERR("DAC communication is not working!");
    }

    //     /***************************************************************************
    //      *  SETTING HIGH VOLTAGE SWITCH                                            *
    //      **************************************************************************/
    //     // Set PINs for switch control
    //     err = switch_bus_set();
    //     if (err == -EIO)
    //     {
    //         LOG_ERR("I/O error when accessing an external GPIO chip");
    //     }
    //     else if (err == -EWOULDBLOCK)
    //     {
    //         LOG_ERR("Operation would block");
    //     }

    //     /***************************************************************************
    //      *  SETTING TIMERS PERIOD, DELAY, AND FREQUENCY GROUP                      *
    //      **************************************************************************/
    //     set_ok = timers_bus_set_all();
    //     LOG_INF("Timers init: %s", set_ok ? "Ok" : "Err");

    //     k_event_init(&timer_evt);

    //     // Wait for an activation of the stimulus
    //     k_sleep(K_FOREVER);

    for (;;)
    {
        //         static bool stimulation_enabled = true;
        //         static bool stimulation_start_request = true;
        //         LOG_DBG("%s", stimulation_start_request ? "Request to Stimulate!" : "Updating stimulation");

        //         // 1. Check PARAM_ENABLED and PARAM_ERROR before activate stimulation
        //         // Check PARAM_ENABLED
        //         ret = parameters_get_and_bit_check(PARAM_ENABLED, FLAG_STIMULATION_CONTROL);

        //         // 1. FLAG_STIMULATION_CONTROL is set, check the FLAG_ERROR
        //         if (ret)
        //         {
        //             // 1.1 Check PARAM_ERROR
        //             ret = parameter_get(PARAM_ERROR); // 0 - ok, 1 - error

        //             // Check if the errors can be removed
        //             if (ret != NO_ERRORS)
        //             {
        //                 for (size_t i = 0; i < 16; i++)
        //                 {
        //                     uint16_t error_to_check = (uint16_t)ret & (uint16_t)(0x0001 << i);

        //                     switch (error_to_check)
        //                     {
        //                     case (0x0001 << FLAG_DAC_ERROR):
        //                         // Try to connect to DAC again
        //                         err = dac_read(GENERAL_STATUS, "GENERAL_STATUS");
        //                         if (err != 0)
        //                         {
        //                             LOG_ERR("DAC communication still have an error: %d - check PARAM_ERROR", err);

        //                             parameter_bit_set(PARAM_ERROR, FLAG_DAC_ERROR);
        //                         }
        //                         else
        //                         {
        //                             // Set DAC initial values
        //                             const uint16_t vout_gain = 0b000;
        //                             err = dac_send_recv(vout_gain, VOUT_GAIN_Pos, VOUT_GAIN_Msk, DAC_1_VOUT_CMP_CONFIG, "DAC_1_VOUT_CMP_CONFIG");

        //                             const uint16_t common_config = 0x0FCF; // Set VOUT_PDN_1 bytes
        //                             err = dac_send_recv(common_config, 0, 0xFFFF, COMMON_CONFIG, "COMMON_CONFIG");

        //                             const uint16_t dac1_data = 0x000;
        //                             err = dac_send_recv(dac1_data, DAC_DATA_Pos, DAC_DATA_Msk, DAC_1_DATA, "DAC_1_DATA");

        //                             if (err != 0)
        //                             {
        //                                 LOG_ERR("DAC communication still have an error: %d - check PARAM_ERROR", err);

        //                                 parameter_bit_set(PARAM_ERROR, FLAG_DAC_ERROR);

        //                                 // Set amplitud to zero to avoid any issue
        //                                 channel_amplitude = 0;
        //                             }
        //                             else
        //                             {
        //                                 parameter_bit_clear(PARAM_ERROR, FLAG_DAC_ERROR);
        //                             }
        //                         }

        //                         // TODO: Call check_register dac_check_register to confirm that DAC output is zero
        //                         break;
        //                     case (0x0001 << FLAG_SWITCH_ERROR):
        //                         /* code */
        //                         break;
        //                     case (0x0001 << FLAG_FREQUENCY_ERROR):
        //                         // FIXME: Remove 512 (G_FREQ > INTRA_FREQ)
        //                         parameter_bit_clear(PARAM_ERROR, FLAG_FREQUENCY_ERROR);
        //                         break;

        //                     default:
        //                         break;
        //                     }
        //                 }
        //             }

        //             // Reload PARAM_ERROR
        //             ret = parameter_get(PARAM_ERROR);

        //             // If errors still persist, disable stimulation
        //             if (ret != NO_ERRORS)
        //             {
        //                 parameter_set(PARAM_STATUS, 0x0000); // Everything is disabled

        //                 LOG_ERR("Stimulation start failed, PARAM_ERROR: %d", parameter_get(PARAM_ERROR));
        //                 // parameter_set(PARAM_ENABLED, (parameters_nvs_rd.parameters[PARAM_ENABLED] & ~(0x0001 << (FLAG_STIMULATION_CONTROL))));
        //                 parameter_bit_clear(PARAM_ENABLED, FLAG_STIMULATION_CONTROL);

        //                 // Calling Switch
        //                 LOG_INF("Disabling Switches. Calling CLR");
        //                 // FIXME:
        //                 // [x] Set DAC to 0 mA
        //                 // [x] Stop stimulation in switch function

        // // Set DAC to zero to indicate 0 mA output
        // err = dac_send(0x0000, DAC_DATA_Pos, DAC_DATA_Msk, DAC_0_DATA, "DAC_0_DATA");
        // if (err == -EIO)
        // {
        //     LOG_ERR("DAC communication error: %d - check PARAM_ERROR", err);

        //     // Set amplitud to zero to avoid any issue
        //     channel_amplitude = 0;
        // }

        //                 // Disable HVSW to avoid false current output
        //                 switch_clear();

        //                 // Change the value to indicate the stimulation hasn't started
        //                 stimulation_enabled = false;
        //                 stimulation_start_request = true; // Display Request msg

        //                 // Sleep until a new stimulation call
        //                 k_sleep(K_FOREVER);
        //             }
        //             // 1.2 Stimulation was called and there is no error, start stimulation
        //             else
        //             {
        //                 LOG_DBG("Stimulation enable");

        //                 // Change the value to indicate the stimulation has started
        //                 stimulation_enabled = true;

        //                 // How many channels are enabled?
        //                 uint8_t enabled_channels = 0;

        //                 // 1.2.1 Check FLAG_CHANNEL_[1, 2, 3, 4]
        //                 // 1.2.1.1 Is channel 1 enabled?
        //                 // FIXME: [] Implement PARAM_STATUS
        //                 if (parameter_bit_get(PARAM_ENABLED, FLAG_CHANNEL_1))
        //                 {
        //                     // TODO: [x] Stimulate Channel 1 sym/asym option
        //                     // LOG_DBG("Channel 1 in thd_switch was called");
        //                     parameter_bit_set(PARAM_STATUS, FLAG_CHANNEL_1);
        //                     enabled_channels++;
        //                 }
        //                 // 1.2.1.2 Is channel 2 enabled?
        //                 // Is channel 2 enabled?
        //                 // FIXME: [] Implement PARAM_STATUS
        //                 if (parameter_bit_get(PARAM_ENABLED, FLAG_CHANNEL_2))
        //                 {
        //                     // TODO: Stimulate Channel 2 sym/asym option
        //                     // LOG_DBG("Channel 2 in thd_switch was called");
        //                     parameter_bit_set(PARAM_STATUS, FLAG_CHANNEL_2);
        //                     enabled_channels++;
        //                 }
        //                 // 1.2.1.3 Is channel 3 enabled?
        //                 // Is channel 3 enabled?
        //                 // FIXME: [] Implement PARAM_STATUS
        //                 if (parameter_bit_get(PARAM_ENABLED, FLAG_CHANNEL_3))
        //                 {
        //                     // TODO: Stimulate Channel 3 sym/asym option
        //                     // LOG_DBG("Channel 3 in thd_switch was called");
        //                     parameter_bit_set(PARAM_STATUS, FLAG_CHANNEL_3);
        //                     enabled_channels++;
        //                 }
        //                 // 1.2.1.4 Is channel 4 enabled?
        //                 // Is channel 4 enabled?
        //                 // FIXME: [] Implement PARAM_STATUS
        //                 if (parameter_bit_get(PARAM_ENABLED, FLAG_CHANNEL_4))
        //                 {
        //                     // TODO: Stimulate Channel 4 sym/asym option
        //                     // LOG_DBG("Channel 4 in thd_switch was called");
        //                     parameter_bit_set(PARAM_STATUS, FLAG_CHANNEL_4);
        //                     enabled_channels++;
        //                 }

        //                 // TODO: [x] Read GROUP_FREQ
        //                 // 1.2.2 Read INTRAGROUP_FREQ
        //                 uint16_t intragroup_freq = parameter_get(PARAM_INTRA_FREQ);
        //                 // TODO: [x] Read INTRAGROUP_FREQ
        //                 // 1.2.3. Read GROUP_FREQ
        //                 uint16_t group_freq = parameter_get(PARAM_GROUP_FREQ);
        //                 // TODO: [x] Read PARAM_REPETITIONS
        //                 // 1.2.4. Find Maximum repetititions
        //                 uint8_t repetitions = repetitions_get_max(); // [1: single, 2: double, 3: triple per channel]

        //                 LOG_DBG("Enabled channels: %u", enabled_channels);
        //                 LOG_DBG("Intragroup Frequency: %u", intragroup_freq);
        //                 LOG_DBG("Group Frequency: %u", group_freq);
        //                 LOG_DBG("Max Repetitions: %u", repetitions);

        //                 // 1.2.5 Check if intragroup frequency & repetitions are more than group frequency to ensure at least one stimulation in one group frequency
        //                 if (group_freq > ((uint16_t)repetitions * intragroup_freq)) // WARNING: 16-bit unsigned int assumed
        //                 {
        //                     // TODO: [x] Indicate that all the channels are disabled
        //                     parameter_bit_clear(PARAM_STATUS, FLAG_CHANNEL_1);
        //                     parameter_bit_clear(PARAM_STATUS, FLAG_CHANNEL_2);
        //                     parameter_bit_clear(PARAM_STATUS, FLAG_CHANNEL_3);
        //                     parameter_bit_clear(PARAM_STATUS, FLAG_CHANNEL_4);
        //                     parameter_bit_clear(PARAM_STATUS, FLAG_STIMULATION_CONTROL);

        //                     // Set PARAM_ERROR
        //                     parameter_bit_set(PARAM_ERROR, FLAG_FREQUENCY_ERROR);
        //                     enabled_channels = 0;

        //                     LOG_ERR("Intragroup frequency is not enough - check PARAM_ERRORS: %d", parameter_get(PARAM_ERROR));
        //                 }

        //                 // 1.2.6 Check if at least there is one channel enabled
        //                 if (enabled_channels != 0)
        //                 {
        //                     // Set Stimulation is activated in PARAM_STATUS
        //                     parameter_bit_set(PARAM_STATUS, FLAG_STIMULATION_CONTROL);

        //                     // Set start stimulation
        //                     stimulation_enabled = true;

        //                     // FIXME: [] This set is doing many time when we have a continuous stimulation, so NVS storage function is running many times
        //                     // parameter_set(PARAM_STATUS, (parameter_get(PARAM_STATUS) & ~((uint16_t)(MASK_CHANNELS)))); // WARNING: 16-bit unsigned int assumed

        //                     uint16_t status = parameter_get(PARAM_STATUS);

        //                     // Channel, polarity, first time, and second time to send to the Switch
        //                     // Coordinate the first pulse and second pulse order with sym/asym modes
        //                     // Struct to storage the channel configuration
        //                     channel_t channel_setting = {
        //                         .channel = 0,
        //                         .channel_error = 0,
        //                         .channel_status = 0,
        //                         .inverse_position = SWITCH_POSITIVE_FIRST,
        //                         .first_current = MIN_AMP_RANGE,
        //                         .second_current = MIN_AMP_RANGE,
        //                         .first_time = MIN_AMP_RANGE,
        //                         .second_time = MIN_AMP_RANGE,
        //                         .channel_symmetric = 0, // [0: symmetric, 1: asymmetric]
        //                     };

        //                     uint8_t symmetric = parameter_get(PARAM_STIMULATION_MODE); // [0: symmetric, 1: asymmetric]

        //                     // Start Frequency Group timer
        //                     LOG_DBG("Set Frequency timer %ld", FREQUENCY_TO_US(group_freq));
        //                     // CONFIG_TIMER_PERIOD -> Period
        //                     // CONFIG_TIMER_DELAY -> Delay
        //                     // CONFIG_TIMER_GROUP_FREQUENCY -> Group Frecuency
        //                     timer_start(CONFIG_TIMER_GROUP_FREQUENCY, FREQUENCY_TO_US(group_freq));

        //                     // Find the position for each channel and decrease the enabled_channels
        //                     for (size_t j = 0; j < repetitions; j++)
        //                     {
        //                         LOG_DBG("Repetition %d", (j + 1));
        //                         // Use temporary enabled channels for each repetition inside
        //                         // intragroup stimulation
        //                         uint8_t enabled_channels_temp = enabled_channels;

        //                         uint8_t channel_status = 0;

        //                         // Enum to set the channel
        //                         channels_t channel_to_check;

        //                         // Send pulse to each enable channel
        //                         for (size_t index_channel = (CHANNEL_1); index_channel <= (CHANNEL_4); index_channel++)
        //                         {
        //                             // Check if there is a channel pending
        //                             if (enabled_channels_temp != 0)
        //                             {
        //                                 // Checking channel position
        //                                 channel_to_check = index_channel;
        //                                 // Activating channels - Check position for each channel
        //                                 channel_setting = stimulation_channel_set(channel_to_check, symmetric, index_channel);

        //                                 // Check if the channel has this position
        //                                 if (channel_setting.channel_error == (EXIT_SUCCESS))
        //                                 {
        //                                     // Update channel status
        //                                     channel_status += channel_setting.channel_status;
        //                                     stimulation_set(&channel_setting);

        //                                     LOG_DBG("Stimulation for channel %d was send", channel_to_check);

        //                                     // Decrease the number of channels waiting for stimulation
        //                                     --enabled_channels_temp;
        //                                     continue; // for() MAX_CHANNELS continue
        //                                 }
        //                                 else if (channel_setting.channel_error == -ESRCH)
        //                                 {
        //                                     // This is not the position for the actual channel
        //                                 }

        //                             } // End channel pending
        //                             // There is not an active channel waiting for stimulation
        //                             else
        //                             {
        //                                 LOG_DBG("End of the active channels. Repetition %d", (j + 1));
        //                                 break; // for() break
        //                             }
        //                         } // End for() MAX_CHANNELS

        //                         // TODO: [x] Store Activate channels
        //                         parameter_set(PARAM_STATUS, ((status & 0xFFF0) | (uint16_t)channel_status)); // WARNING: 16-bit unsigned int assumed
        //                         LOG_DBG("PARAM_STATUS: %d", parameter_get(PARAM_STATUS));

        //                         // FIXME: [] Wait end of the INTRAGROUP frequency
        //                     } // End for() repetitions

        //                     // FIXME: [] Wait end of the GROUP frequency
        //                     // FIXME: [] Remove simulate a workload
        //                     // 1.2.4 Activate timer
        //                     // FIXME: [] Timer settings
        //                     // CONFIG_TIMER_PERIOD -> Period
        //                     // CONFIG_TIMER_DELAY -> Delay
        //                     // CONFIG_TIMER_GROUP_FREQUENCY -> Group Frecuency
        //                     // timer_start(CONFIG_TIMER_GROUP_FREQUENCY, FREQUENCY_TO_US(group_freq));

        // #ifdef CONFIG_EVENTS
        //                     if (k_event_wait(&timer_evt, TIMER_GROUP_FREQUENCY_EVENT, true, K_SECONDS(MIN_FREQ_RANGE * 1)) == 0)
        //                     {
        //                         LOG_WRN("No Frequency Group are available!");
        //                     }
        // #else
        //                     // Simulate an frequency group timer
        //                     LOG_WRN("Events are not available! Calling k_msleep()");
        //                     k_sleep(K_USEC(MIN_FREQ_RANGE));
        // #endif
        //                     // k_sleep(K_USEC(100)); // We need some time to run Workqueue properly
        //                     // k_sleep(K_MSEC(100)); // We need some time to run Workqueue properly
        //                     // Default CONFIG_SYS_CLOCK_TICKS_PER_SEC is 10 kHz
        //                 } // End if() enabled_channels
        //                 else
        //                 {
        //                     // TODO: [x] Indicate that all the channels are disabled
        //                     parameter_bit_clear(PARAM_STATUS, FLAG_CHANNEL_1);
        //                     parameter_bit_clear(PARAM_STATUS, FLAG_CHANNEL_2);
        //                     parameter_bit_clear(PARAM_STATUS, FLAG_CHANNEL_3);
        //                     parameter_bit_clear(PARAM_STATUS, FLAG_CHANNEL_4);
        //                     parameter_bit_clear(PARAM_STATUS, FLAG_STIMULATION_CONTROL);
        //                     LOG_WRN("There is not any enabled channel!");

        //                     k_sleep(K_SECONDS(5));
        //                 }

        //                 // Calling Switch
        //                 // TODO:
        //                 // [] Check everything works OK!
        //                 // [x] Set DAC output
        //                 // [x] Set HVSW output

        //                 stimulation_start_request = false; // Display Update msg
        //                 // k_sleep(K_SECONDS(1));             // FIXME: DAC Test (norm. 10)
        //             }
        //         }
        //         else // Stimulation is disable
        //         {
        //             // TODO: [x] Indicate that all the channels are disabled
        //             parameter_bit_clear(PARAM_STATUS, FLAG_CHANNEL_1);
        //             parameter_bit_clear(PARAM_STATUS, FLAG_CHANNEL_2);
        //             parameter_bit_clear(PARAM_STATUS, FLAG_CHANNEL_3);
        //             parameter_bit_clear(PARAM_STATUS, FLAG_CHANNEL_4);
        //             parameter_bit_clear(PARAM_STATUS, FLAG_STIMULATION_CONTROL);

        //             // Check if the stimulation has been started before
        //             if (stimulation_enabled)
        //             {
        //                 LOG_INF("Stopping Stimulation");
        //                 // TODO: [x] Disable stimulation

        //                 // Calling Switch
        //                 // FIXME: [x] Stop stimulation in switch function
        //                 LOG_DBG("Disabling Switches. Calling CLR");
        //                 switch_clear();
        //                 switch_clear_all();

        static uint16_t dac_test = 0x000;

        // Test DAC
        // FIXME: [] Check that 0 value was received
        err = dac_send(dac_test, DAC_DATA_Pos, DAC_DATA_Msk, DAC_0_DATA, "DAC_0_DATA");
        if (err == -EIO)
        {
            LOG_ERR("DAC communication error: %d - check PARAM_ERROR", err);

            // Set amplitud to zero to avoid any issue
            channel_amplitude = 0;
        }
        LOG_INF("DAC test value: %04x", dac_test);
        dac_test++;

        if (dac_test > 0x1FF)
        {
            dac_test = 0x000;
        }

        k_sleep(K_MSEC(100)); // We need some time to run Workqueue properly

        // // Set DAC to zero to indicate 0 mA output
        // // FIXME: [] Check that 0 value was received
        // err = dac_send(0x0000, DAC_DATA_Pos, DAC_DATA_Msk, DAC_1_DATA, "DAC_1_DATA");
        // if (err == -EIO)
        // {
        //     LOG_ERR("DAC communication error: %d - check PARAM_ERROR", err);

        //     // Set amplitud to zero to avoid any issue
        //     channel_amplitude = 0;
        // }

        //                 stimulation_start_request = true; // Display Request msg
        //             }

        //             k_sleep(K_FOREVER);
        //         }
    }
}
