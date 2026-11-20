#ifndef _24C02C_H
#define _24C02C_H

#include "stm32f446xx.h"
#include "i2c.h"

void init_24C02C(void);
void write_24C02C(uint8_t address, uint8_t *data, uint16_t length);
void read_24C02C(uint8_t address, uint8_t *data, uint16_t length);

#endif // _24C02C_H