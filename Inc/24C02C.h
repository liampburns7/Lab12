#ifndef _24C02C_H
#define _24C02C_H

#include "stm32f446xx.h"
#include "I2C.h"

#define DEVICE_CODE 0xA0 // 4-bit address "prefix" for the 24C02C EEPROM
#define CHIP_SEL_BITS 0x1  // 3-bit address set by the A0, A1, and A2 pins of the EEPROM

#define SADDR (DEVICE_CODE | (CHIP_SEL_BITS << 1)) // 7-bit address for the 24C02C EEPROM

void init_24C02C(void);
void write_24C02C(uint8_t address, uint8_t *data, uint16_t length);
void read_24C02C(uint8_t address, uint8_t *data, uint16_t length);

#endif // _24C02C_H