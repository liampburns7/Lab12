#ifndef _24C02C_H
#define _24C02C_H

#include "stm32f446xx.h"
#include "I2C.h"

#define DEVICE_CODE   0x0A
#define CHIP_SEL_BITS 0x01

#define EEPROM_PAGE_SIZE 16U
#define EEPROM_SIZE     256U

#define SADDR ((DEVICE_CODE << 3) | CHIP_SEL_BITS)

void init_24C02C(void);
void write_24C02C(uint8_t address, uint8_t *data, uint16_t length);
void read_24C02C(uint8_t address, uint8_t *data, uint16_t length);
void I2C1_ackPoll(uint8_t saddr);

#endif // _24C02C_H