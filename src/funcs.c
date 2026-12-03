/**
 * @file funcs.c
 * @author Andres C. Vargas R. (camilo.vargas@technaid.com gh: @andrescvargasr)
 * @brief
 * @version 0.2
 * @date 2024-11-26
 *
 *
 */
#include "params.h"
#include "serial_utilities.h" // send_tx()

#include "funcs.h"

/** TODO:
 * [x] parameter_set() call NVS and wait a mutex.
 * [x] Implement parameters_reset()
 * [x] Implement an own parameters_get() function to read NVS.
 * [] Implement STATE MACHINE and add reset values in parameters_reset()
 * [] Implement mutex to wake up stimulation thread.
 *
 * FIXME: [] adding check range for UPGRADE_RAMP and DOWNGRADE_RAMP
 * FIXME: [] Read PARAM_ERROR
 * FIXME: [] Repeat the msgq request in parameters_get()
 * FIXME: [x] Check range for PARAM_UPGRADE_RAMP & PARAM_DOWNGRADE_RAMP
 * FIXME: [x] Solve bad message when we set two times FLAG_STIMULATION_CONTROL
 */

// NVS thread
#ifdef THD_NVS
extern const k_tid_t thd_nvs;
// Read NVS
extern data_nvs_t parameters_nvs_rd;
extern struct k_msgq msgq_to_read_nvs; // Read parameters
// Update NVS
extern data_nvs_store_t parameters_nvs_store_wr;
extern struct k_msgq msgq_to_write_nvs; // Update parameters

// Mutex to ensure NVS was initialize and working
extern struct k_mutex nvs_mutex;
#else
// Read non-store in memory parameters
// extern data_nvs_t parameters_nvs_rd;
data_nvs_t parameters_nvs_rd = {0};
#endif

#ifdef THD_STIMULATION
extern const k_tid_t thd_stimulation;
#endif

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
#define LOG_NAME func_module
#if LOG_EN_LEVEL == 4
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_DBG);
#elif LOG_EN_LEVEL == 3
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_INF);
#elif LOG_EN_LEVEL == 2
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_WRN);
#elif LOG_EN_LEVEL == 1
LOG_MODULE_REGISTER(LOG_NAME, LOG_LEVEL_ERR);
#endif

/*====================================================*/
/**
 * @fn         int parameter_check_range(size_t, int)
 * @brief      This function check the range to set every value in each
 *             PARAM_* is correct.
 * @param[in]  size_t   Address in the EEPROM
 * @param[in]  int16_t  Value to store in the EEPROM
 * @return     int      Value between to correct range
 * @section Parameters
 *====================================================*/
int parameter_check_range(size_t number, int16_t value)
{
  switch (number)
  {
  case PARAM_POS_AMP_1: /* Amplitude */
  case PARAM_NEG_AMP_1:
  case PARAM_POS_AMP_2:
  case PARAM_NEG_AMP_2:
  case PARAM_POS_AMP_3:
  case PARAM_NEG_AMP_3:
  case PARAM_POS_AMP_4:
  case PARAM_NEG_AMP_4:
  case PARAM_UMBRAL_MOTOR_1: /* Umbral motor */
  case PARAM_UMBRAL_MOTOR_2:
  case PARAM_UMBRAL_MOTOR_3:
  case PARAM_UMBRAL_MOTOR_4:
  case PARAM_UMBRAL_COMFORT_1: /* Umbral comfort */
  case PARAM_UMBRAL_COMFORT_2:
  case PARAM_UMBRAL_COMFORT_3:
  case PARAM_UMBRAL_COMFORT_4:
  case PARAM_MIN_CURRENT_1: /* Minimum current */
  case PARAM_MIN_CURRENT_2:
  case PARAM_MIN_CURRENT_3:
  case PARAM_MIN_CURRENT_4:
  case PARAM_MAX_CURRENT_1: /* Maximum current */
  case PARAM_MAX_CURRENT_2:
  case PARAM_MAX_CURRENT_3:
  case PARAM_MAX_CURRENT_4:
    value = value > (MAX_AMP_RANGE)
                ? (MAX_AMP_RANGE)
            : value < (MIN_AMP_RANGE)
                ? (MIN_AMP_RANGE)
                : value;
    break;

  case PARAM_POS_TIME_1: /* Pulse period */
  case PARAM_NEG_TIME_1:
  case PARAM_POS_TIME_2:
  case PARAM_NEG_TIME_2:
  case PARAM_POS_TIME_3:
  case PARAM_NEG_TIME_3:
  case PARAM_POS_TIME_4:
  case PARAM_NEG_TIME_4:
    value = value > (MAX_PERIOD_RANGE)
                ? (MAX_PERIOD_RANGE)
            : value < (MIN_PERIOD_RANGE)
                ? (MIN_PERIOD_RANGE)
                : value;
    break;

  case PARAM_REPETITIONS:
    value = value > (MASK_REPETITIONS)
                ? (MAX_REP_RANGE)
            : value < (MIN_REP_RANGE)
                ? (MIN_REP_RANGE)
                : value;
    break;

  case PARAM_INV_PULSE:
    value = value > (MASK_INV)
                ? MASK_INV
            : value < (NO_INV)
                ? (NO_INV)
                : value;
    break;

  case PARAM_INTRA_FREQ: /* Frequency */
  case PARAM_GROUP_FREQ:
    value = value > (MAX_FREQ_RANGE)
                ? (MAX_FREQ_RANGE)
            : value < (MIN_FREQ_RANGE)
                ? (MIN_FREQ_RANGE)
                : value;
    break;

  case PARAM_UPGRADE_RAMP: /* Ramp */
  case PARAM_DOWNGRADE_RAMP:
    value = value > (MAX_RAMP)
                ? (MAX_RAMP)
            : value < (MIN_RAMP)
                ? (MIN_RAMP)
                : value;
    break;

  case PARAM_STIMULATION_MODE: /* Symmetric/Asymmetric */
    value = value > (STIMULATION_ASYM)
                ? (STIMULATION_ASYM)
            : value < (STIMULATION_SYM)
                ? (STIMULATION_SYM)
                : value;
    break;
  case PARAM_DELAY: /* Delay */
    value = value > (MAX_DELAY)
                ? (MAX_DELAY)
            : value < (MIN_DELAY)
                ? (MIN_DELAY)
                : value;
    break;

  default:
    break;
  }

  return value;
}

/**
 * The function `parameter_bit_get` reads a specific bit from a parameter stored in non-volatile memory and returns its state.
 *
 * @param parameterAddress The `parameterAddress` is the address of the parameter in the parameters array that you want to access.
 * @param parameterFlag The `parameterFlag` is a 16-bit unsigned integer that represents a flag used to extract a specific bit from a parameter stored in non-volatile memory.
 *
 * @return The function `parameter_bit_get` returns the state of a specific bit in a parameter stored in non-volatile memory. The state is determined by shifting the parameter value at the given address by the specified flag and then performing a bitwise AND operation with `0x0001`. The resulting value is returned as an integer.
 */
bool parameter_bit_get(size_t parameterAddress, uint16_t bitToRead)
{
  return (((parameters_nvs_rd.parameters[parameterAddress]) >> bitToRead) & 0x0001);
}

/**
 * The function `parameter_set` sets and saves a parameter value, handles
 * message queue full condition, and logs events.
 *
 * @param number The `number` parameter in the `parameter_set` function
 * represents the index or identifier of the parameter being set and saved. It
 * is used to identify which parameter is being updated in the system.
 * @param value The `value` parameter in the `parameter_set` function
 * represents the integer value that you want to set for a specific parameter
 * identified by the `number` parameter. This function sets and saves the
 * parameter value after performing a range check on it.
 */
void parameter_set(size_t number, int16_t value)
{
  // Wake up thd_stimulation if FLAG_STIMULATION_CONTROL is enable
  static bool is_stimulation_enabled = false;
  // Read FLAG_STIMULATION_CONTROL to check if stimulation was enabled previously
  // is_stimulation_enabled = parameter_bit_get(PARAM_ENABLED, FLAG_STIMULATION_CONTROL);

  if (number == PARAM_LOG_COUNTER)
  {
    LOG_ERR("LOG_COUNTER IS NOT EDITABLE BY USER!!!");
    return;
  }

  size_t err;
  // Check the range for every PARAM_*
  value = parameter_check_range(number, value);

#ifdef THD_NVS
  // Check if the new value is different from the previous one
  if (value != parameter_get(number))
  {

    // Data to store in NVS
    parameters_nvs_store_wr.number = number;
    parameters_nvs_store_wr.value = value;
    // k_msgq_put(&msgq_to_read_nvs, &parameters_nvs_store_wr, K_NO_WAIT);
    while (k_msgq_put(&msgq_to_write_nvs, &parameters_nvs_store_wr, K_NO_WAIT) != 0)
    {
      /* message queue is full: purge old data & try again */
      LOG_WRN("Clean message queue for write parameter!");
      k_msgq_purge(&msgq_to_write_nvs);
    }

    k_wakeup(thd_nvs);
    k_yield();                           // Let NVS thd with less priority calls the mutex
    k_mutex_lock(&nvs_mutex, K_FOREVER); // Wait until NVS thd unlock the mutex

    err = 0;

    k_mutex_unlock(&nvs_mutex);
  }
  else
  {
    // It's not necessary to call NVS thread, the actual value is the same
    err = 0;
  }

#else
  parameters_nvs_rd.parameters[number] = value;
  err = -ENOSYS;
#endif
  switch (err)
  {
  case -ENOMSG:
    LOG_WRN("No waiting time.");
    break;
  case -ENOSYS:
    LOG_INF("Thread NVS is not implemented");
    break;
  default:
    LOG_DBG("Message was sent to update parameters[]");
    break;
  }

  // Enable stimulation thread
  // If PARAM_ENABLED has been setting, check if FLAG_STIMULATION_CONTROL was set or it was previously set
  if ((number == PARAM_ENABLED) && (((value) & ((0x0001) << (FLAG_STIMULATION_CONTROL))) || (is_stimulation_enabled == true)))
  {
    // FIXME: [x] Solve bad message when we set two times FLAG_STIMULATION_CONTROL
    // TODO: [x] Wake up stimulation thread
    if ((!is_stimulation_enabled) || ((value) & ((0x0001) << (FLAG_STIMULATION_CONTROL))))
    {
      LOG_INF("Sending to Stimulation a Start request");
      // is_stimulation_enabled = true;
      is_stimulation_enabled = ((value) & ((0x0001) << (FLAG_STIMULATION_CONTROL)));

#ifdef THD_STIMULATION
      k_wakeup(thd_stimulation);
#else
      LOG_WRN("thd_stimulation is not implemented");
#endif
    }
    else
    {
      LOG_INF("Sending to Stimulation a Stop request");
      is_stimulation_enabled = ((value) & ((0x0001) << (FLAG_STIMULATION_CONTROL)));
#ifdef THD_STIMULATION
      k_wakeup(thd_stimulation);
#else
      LOG_WRN("thd_stimulation is not implemented");
#endif
    }
  }

#ifdef EVENT_LOGGING
  writeLog(EVENT_PARAMETER_SET + number, value);
#endif
}

/**
 * The function `parameters_get` reads parameters stored in NVS and returns an error code.
 *
 * @return The function `parameters_get()` returns an integer value, which is
 * the error code `err`. The error code is obtained from reading parameters
 * stored in NVS (Non-Volatile Storage) based on the conditional compilation
 * directives in the code. The specific error code returned depends on the
 * execution path taken by the code based on the preprocessor directives.
 */
int parameters_get()
{
  int err;
  bool waiting_for_mutex = false;

  // Get the parameters stored in NVS
  // err = k_msgq_peek(&msgq_to_read_nvs, &parameters_nvs_rd);
  // NVS thread
#ifdef THD_NVS
  do
  {
    k_wakeup(thd_nvs);

    // FIXME: [] If the thread has a priority level less than or equal to NVS, call k_yield()
    k_yield(); // Let NVS thd with less priority calls the mutex
    // FIXME: [] If the thread has a priority level more than NVS, call k_sleep()
    // k_mutex_lock(&nvs_mutex, K_MSEC(100) K_FOREVER); // Wait for unlocked mutex from NVS thd
    do
    {
      err = k_mutex_lock(&nvs_mutex, K_MSEC(100)); // Wait for unlocked mutex from NVS thd
      if ((err == (-EAGAIN)) || (err == (-EBUSY)))
      {
        if (waiting_for_mutex)
        {
          LOG_ERR("Waiting period timed out to lock mutex for NVS");
          k_mutex_unlock(&nvs_mutex); // Unlock mutex to avoid deadlocks
          return err;
        }
        waiting_for_mutex = true; // First attempt to take mutex
        k_sleep(K_MSEC(100));     // NVS is doing a erasing process, wait for it
      }
      else
      {
        waiting_for_mutex = false;
      }
    } while (waiting_for_mutex);

    /**
     * This code solve the issue when NVS is active and it's doing a memory dump
     */
    // Check if there is not a message in the queue
    err = k_msgq_peek(&msgq_to_read_nvs, &parameters_nvs_rd);
    // If there is not message, check the order to log or put a msg in msgq_to_read_nvs
    // If there is a message in the queue, store it
    if (err != (-ENOMSG))
    {
      // NVS put a message into msgq, store it
      err = k_msgq_get(&msgq_to_read_nvs, &parameters_nvs_rd, K_FOREVER);
      if (err == 0)
      {
        LOG_DBG("Message was received from NVS");
      }
    }
    k_mutex_unlock(&nvs_mutex);

  } while (err == (-ENOMSG));

#else
  // err = -ENOSYS;
  err = -ESRCH;
#endif

  return err;
}

/**
 * The function `parameters_get_and_bit_check` reads parameters from non-volatile storage, checks a specific parameter, and logs the results.
 *
 * @param parameterAddress The `parameterAddress` is the address of the parameter in non-volatile storage (NVS) that you want to read and check.
 * @param parameterFlag The `parameterFlag` is a uint16_t type parameter that is used as a flag to check a specific condition related to a parameter. It is passed to the `parameter_bit_get` function along with the `parameterAddress` to validate the parameter.
 *
 * @return The function `parameters_get_and_bit_check` returns an integer value, which is the result of the `parameter_bit_get` function.
 * @retval 1 Parameter flag is high
 * @retval 0 Parameter flag is low
 */
int parameters_get_and_bit_check(size_t parameterAddress, uint16_t parameterFlag)
{
  int err = parameters_get(); // Update 'parameters_nvs_rd'

  switch (err)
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

  err = parameter_bit_get(parameterAddress, parameterFlag);

  if (err)
  {
    LOG_DBG("Parameter Flag is high");
  }
  else
  {
    LOG_DBG("Parameter Flag is low");
  }

  return err;
}

/**
 * The function `parameter_print` prints a formatted message containing a
 * numerical parameter.
 *
 * @param number The `parameter_print` function takes a `size_t` parameter named
 * `number`. This function formats the `number` parameter into a specific string
 * format and sends it over serial communication. If the `number` is greater
 * than 25, it appends an additional character to the string based on a
 */
void parameter_print(size_t number)
{
  size_t err;
  // char tx_buf[SERIAL_BUFFER_LENGTH];
  char *tx_buffer;
  tx_buffer = k_malloc(SERIAL_BUFFER_LENGTH);
  if (tx_buffer == NULL)
  {
    LOG_ERR("Memory not allocated");
  }

  size_t size_tx_buffer = snprintk(tx_buffer, SERIAL_BUFFER_LENGTH, "%d-", number);

  // Check if the number is more than A-Z and add A-Z respectively, ex: [AA, AB, ..., BA, BB, ...] before it
  if (number > 25)
  {
    size_tx_buffer += snprintk(&tx_buffer[size_tx_buffer], SERIAL_BUFFER_LENGTH - size_tx_buffer, "%c", ((number / 26 + 64)));
  }
  else
  {
    size_tx_buffer += snprintk(&tx_buffer[size_tx_buffer], SERIAL_BUFFER_LENGTH - size_tx_buffer, " ");
  }

  size_tx_buffer += snprintk(&tx_buffer[size_tx_buffer], SERIAL_BUFFER_LENGTH - size_tx_buffer, "%c", (number % 26 + 65));
  size_tx_buffer += snprintk(&tx_buffer[size_tx_buffer], SERIAL_BUFFER_LENGTH - size_tx_buffer, ": ");
  // Adding a value from te parameters array to show in log
  size_tx_buffer += snprintk(&tx_buffer[size_tx_buffer], SERIAL_BUFFER_LENGTH - size_tx_buffer, "%d", parameters_nvs_rd.parameters[number]);

  // LOG_ERR("%d-", number);

  // USB-CDC-UCM or Serial communication
  // SEND_SERIAL(tx_buffer, size_tx_buffer, err);
  LOG_INF("%s", tx_buffer);

  k_free(tx_buffer);
}

void parameters_print()
{
  int err = parameters_get();

  switch (err)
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

  for (size_t index_parameters = 0; index_parameters < (MAX_PARAMS); index_parameters++)
  {
    parameter_print(index_parameters);
  }
}

/**
 * The function `parameter_get` retrieves a parameter value from a specific index in an array.
 *
 * @param number The `parameter_get` function takes a `size_t` parameter named `number`, which is used as an index to access a specific element in the `parameters` array stored in the `parameters_nvs_rd` structure. The function then returns the value at that index in the array.
 *
 * @return The function `parameter_get` is returning a value of type `int16_t`, which is the value stored in the `parameters` array at the index specified by the `number` parameter.
 */
int16_t parameter_get(size_t number)
{
  return parameters_nvs_rd.parameters[number];
}

/**
 * The function `parameter_bit_set` sets a specific bit in a parameter value if it is not already set.
 *
 * @param number The `number` parameter represents the index or position of the parameter in the parameters array. It is used to identify which parameter needs to be modified or checked.
 * @param bitToSet The `bitToSet` parameter represents the position of the bit that needs to be set in the parameter value.
 *
 * @return The function `parameter_bit_set` will return a boolean value - `true` if the bit was successfully set, and `false` if the bit was already set before.
 */
bool parameter_bit_set(size_t number, uint16_t bitToSet)
{
  if (parameter_bit_get(number, bitToSet))
  {
    return false;
  }

  parameter_set(number, ((parameters_nvs_rd.parameters[number]) | (1 << (bitToSet))));
  // parameters[number] |= 1 << (bitToSet);
  return true;
}

/**
 * The function `parameter_bit_clear` clears a specific bit in a parameter associated with a given number.
 *
 * @param number The `number` parameter is used to specify which parameter to work with. It is of type `size_t`, which is an unsigned integer type typically used for representing sizes and array indices.
 * @param bitToSet The `bitToSet` parameter represents the specific bit position that you want to clear in the parameter value.
 *
 * @return The function `parameter_bit_clear` is returning a boolean value `true`.
 */
bool parameter_bit_clear(size_t number, uint16_t bitToSet)
{
  parameter_set(number, ((parameters_nvs_rd.parameters[number]) & ~((0x0001) << (bitToSet))));

  return true;
}

// #include "ToHex.h"

// #ifdef THR_EEPROM_LOGGER
// #include "EEPROMLogger.h"
// #endif

// volatile int parameters[MAX_PARAM];

// bool clearParameterBit(uint8_t number, uint8_t bitToClear)
// {
//   if (!parameter_bit_get(number, bitToClear))
//    {
//     return false;
//    }
//   parameters[number] &= ~(1 << (bitToClear));
//   return true;
// }

// void toggleParameterBit(uint8_t number, uint8_t bitToToggle)
// {
//   parameters[number] ^= 1 << bitToToggle;
// }

// void setupParameters()
// {
//   eeprom_busy_wait();
//   // We copy all the values in the parameters table
//   eeprom_read_block((void *)parameters, (const void *)EE_START_PARAM,
//                     MAX_PARAM * 2);
// }

// void setParameter(uint8_t number, int value)
// {
//   parameters[number] = value;
// }

// void incrementParameter(uint8_t number)
// {
//   parameters[number]++;
// }

// void saveParameters()
// {
//   eeprom_busy_wait();
//   uint8_t oldSREG = SREG;
//   cli();
//   for (uint8_t i = 0; i < (MAX_PARAM); i++)
//   {
//     eeprom_write_word((uint16_t *)EE_START_PARAM + i, parameters[i]);  // WARNING: 16-bit unsigned int assumed
//   }
//   sei();
//   SREG = oldSREG;
// #ifdef EVENT_LOGGING
// #ifdef THR_EEPROM_LOGGER
//   writeLog();
// #else
//   writeLog(EVENT_SAVE_ALL_PARAMETER, 0);
// #endif
// #endif
// }

// // this method will check if there was a change in the error status and log it
// // in this case
// bool saveAndLogError(bool isError, uint8_t errorFlag)
// {
//   if (isError)
//   {
//     if (setParameterBit(PARAM_ERROR, errorFlag))
//     { // the status has changed
// #ifdef EVENT_LOGGING
//       writeLog(EVENT_ERROR_FAILED, errorFlag);
// #endif
//       return true;
//     }
//   }
//   else
//   {
//     if (clearParameterBit(PARAM_ERROR, errorFlag))
//     { // the status has changed
// #ifdef EVENT_LOGGING
//       writeLog(EVENT_ERROR_RECOVER, errorFlag);
// #endif
//       return true;
//     }
//   }
//   return false;
// }

// void parameter_print(Print *output, uint8_t number)
// {
//   output->print(number);
//   output->print("-");
//   if (number > 25)
//   {
//     output->print((char)(floor(number / 26) + 64));  // WARNING: char assumed
//   }
//   else
//   {
//     output->print(" ");
//   }
//   output->print((char)(number - floor(number / 26) * 26 + 65));  // WARNING: char assumed
//   output->print(": ");
//   output->println(parameters[number]);
// }

// void parameters_print(Print *output)
// {
//   for (int i = 0; i < (MAX_PARAM); i++)
//   {
//     parameter_print(output, i);
//   }
// }

// uint8_t printCompactParameters(Print *output, uint8_t number)
// {
//   if (number > (MAX_PARAM))
//   {
//     number = (MAX_PARAM);
//   }
//   uint8_t checkDigit = 0;

//   // we first add epoch
//   checkDigit ^= toHex(output, (long)now());
//   for (int i = 0; i < number; i++)
//   {
//     int value = getParameter(i);
//     checkDigit ^= toHex(output, value);
//   }
//   checkDigit ^= toHex(output, (int)getQualifier());  // WARNING: 32-bit int assumed
//   toHex(output, checkDigit);
//   output->println("");
//   return 1;
// }

// uint8_t printCompactParameters(Print *output)
// {
//   return printCompactParameters(output, MAX_PARAM);
// }

void parameters_reset()
{
  parameter_set(PARAM_POS_AMP_1, (MIN_AMP_RANGE));
  parameter_set(PARAM_NEG_AMP_1, (MIN_AMP_RANGE));
  parameter_set(PARAM_POS_TIME_1, (MIN_PERIOD_RANGE));
  parameter_set(PARAM_NEG_TIME_1, (MIN_PERIOD_RANGE));

  parameter_set(PARAM_POS_AMP_2, (MIN_AMP_RANGE));
  parameter_set(PARAM_NEG_AMP_2, (MIN_AMP_RANGE));
  parameter_set(PARAM_POS_TIME_2, (MIN_PERIOD_RANGE));
  parameter_set(PARAM_NEG_TIME_2, (MIN_PERIOD_RANGE));

  parameter_set(PARAM_POS_AMP_3, (MIN_AMP_RANGE));
  parameter_set(PARAM_NEG_AMP_3, (MIN_AMP_RANGE));
  parameter_set(PARAM_POS_TIME_3, (MIN_PERIOD_RANGE));
  parameter_set(PARAM_NEG_TIME_3, (MIN_PERIOD_RANGE));

  parameter_set(PARAM_POS_AMP_4, (MIN_AMP_RANGE));
  parameter_set(PARAM_NEG_AMP_4, (MIN_AMP_RANGE));
  parameter_set(PARAM_POS_TIME_4, (MIN_PERIOD_RANGE));
  parameter_set(PARAM_NEG_TIME_4, (MIN_PERIOD_RANGE));

  parameter_set(PARAM_ORDER_CHANNELS, (ORDER_VALUES));
  // parameter_set(PARAM_ORDER_CHANNELS, enable);

  parameter_set(PARAM_REPETITIONS, (MIN_REP_RANGE)); // [single - triple]
  parameter_set(PARAM_INV_PULSE, (INVERSE_RANGE));

  for (uint8_t index_parameters = (PARAM_UMBRAL_MOTOR_1); index_parameters <= (PARAM_MAX_CURRENT_4); ++index_parameters)
  {
    parameter_set(index_parameters, 0);
  }

  parameter_set(PARAM_INTRA_FREQ, (MIN_FREQ_RANGE));
  parameter_set(PARAM_GROUP_FREQ, (MIN_FREQ_RANGE));

  parameter_set(PARAM_UPGRADE_RAMP, (MIN_RAMP));
  parameter_set(PARAM_DOWNGRADE_RAMP, (MIN_RAMP));
  parameter_set(PARAM_STIMULATION_MODE, (STIMULATION_SYM));
  parameter_set(PARAM_DELAY, (MIN_DELAY));

  parameter_set(PARAM_DEVICE_ID, (PRODUCT_ID));
  parameter_set(PARAM_FIRMWARE_VERSION, (SOFTWARE_VERSION_SEMVER));

  int active = ((1 << (FLAG_CHANNEL_1)) | (1 << (FLAG_CHANNEL_2)) | (1 << (FLAG_CHANNEL_3)) | (1 << (FLAG_CHANNEL_4))); // All channels are active waiting to be enable

  int inactive = 0x0000; // All channels are inactive

  int enable = ~((0xFFFF) & ~((1 << (FLAG_CHANNEL_1)) | (1 << (FLAG_CHANNEL_2)) | (1 << (FLAG_CHANNEL_3)) | (1 << (FLAG_CHANNEL_4)))); // Only channels are enable, nor stimulation neither ramp

  parameter_set(PARAM_ERROR, (NO_ERRORS));
  parameter_set(PARAM_STATUS, inactive); // Active/Inactive
  parameter_set(PARAM_ENABLED, enable);  // Enable/Disable

  // PARAM_LOG_COUNTER is not erased

  // TODO: [] Implement STATE MACHINE
  // for (uint8_t i = (FIRST_STEP_PARAMETER); i <= (LAST_STEP_PARAMETER); i++)
  // {
  //   parameter_set(i, 0);
  // }
}

void get_device_descriptor(device_descriptor_t *device_descriptor)
{
  device_descriptor_t device_descr = {
      // .length = sizeof(device_descriptor_t),
      .len = 38,
      .descriptor_version = DESCRIPTOR_VERSION_SEMVER,
      .device_class = 0, // Electroestimulador
      .device_subclass = 0,
      // .device_id = parameter_get(PARAM_DEVICE_ID) & 0x00FF,
      .device_id = 1,
      .device_protocol = 1, // get_protocol(),  // Por crear
      .max_packetsize = MESSAGE_SIZE,
      .vendor = 1,
      .product = 1,
      .bcd_device = RELEASE_VERSION_SEMVER,
      .serial_number = 1,
      .ids = 16,
      .hardware_version = HARDWARE_VERSION_SEMVER,
      .firmware_version = SOFTWARE_VERSION_SEMVER,
      .protocol_supported = 13,
      .w_ip = 0xC0A80168, /* opcional: htonl(…) si se transmite */
      .can_id = 0,
      .mac = 0x001B44113AB7ULL,
      .port = 3000,
      .byte_speed = 115200,
  };

  memcpy(device_descriptor, &device_descr, sizeof(device_descriptor_t));
}
