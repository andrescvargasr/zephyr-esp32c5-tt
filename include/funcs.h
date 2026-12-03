/**
 * @file funcs.h
 * @author Andres C. Vargas R. (camilo.vargas@technaid.com gh: @andrescvargasr)
 * @brief
 * @version 0.2
 * @date 2024-11-26
 *
 *
 */
#ifndef FUNCS_H_
#define FUNCS_H_

#include "config.h" // Has device_descriptor_t

int parameter_check_range(size_t, int16_t);

void parameter_set(size_t, int16_t);
int16_t parameter_get(size_t);

bool parameter_bit_set(size_t, uint16_t);
bool parameter_bit_get(size_t, uint16_t);
bool parameter_bit_clear(size_t, uint16_t);
void parameter_print(size_t);

int parameters_get(void);
void parameters_print(void);
void parameters_reset(void);

int parameters_get_and_bit_check(size_t, uint16_t);

// // uint16_t getQualifier();
// bool setParameterBit(uint8_t number, uint8_t bitToSet);
// bool clearParameterBit(uint8_t number, uint8_t bitToClear);
// // void writeLog( uint16_t event_number, int parameter_value );

// void toggleParameterBit(uint8_t, uint8_t);
// void setupParameters();
// void setParameter(uint8_t, int);
// void incrementParameter(uint8_t);
// void saveParameters();

// bool clearParameterBit(uint8_t, uint8_t);
// bool saveAndLogError(bool, uint8_t);

// uint8_t printCompactParameters(Print *, uint8_t);
// uint8_t printCompactParameters(Print *);

// int getParameter(uint8_t);

void get_device_descriptor(device_descriptor_t *);

#endif // FUNCS_H_
