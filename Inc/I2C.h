/*
	Driver for I2C code
	Written by: Liam Burns
*/

#ifndef I2C_H
#define I2C_H

#include "stm32f446xx.h"

void I2C1_init(void);
void I2C1_generateStart(void);
void I2C1_generateStop(void);
void I2C1_setACK(void);
void I2C1_clearACK(void);
void I2C1_clearADDR(void);
void I2C1_sendCtrlByte(uint8_t saddr, uint8_t rw);
void I2C1_sendDataByte(uint8_t data);
void I2C1_readDataByte(uint8_t *data);
void I2C1_byteWrite(uint8_t saddr, uint8_t maddr,
				   uint8_t data);	
void I2C1_byteRead(uint8_t saddr, uint8_t maddr,
				  uint8_t *data);
void I2C1_pageWrite(uint8_t saddr, uint8_t maddr,
					uint8_t *data, uint16_t length);
void I2C1_seqRead(uint8_t saddr, uint8_t maddr,
				  uint8_t *data, uint16_t length);

#endif