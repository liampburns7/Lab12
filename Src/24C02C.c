#include "24C02C.h"

void write_24C02C(uint8_t address, uint8_t *data, uint16_t length) {

    // Validate data, length, and write length exceeding eeprom size
    if (!data || !length || address + length > EEPROM_SIZE)
        return;
    
    // Perform a page write for each "chunk"
    while (length > 0) {
        // Remaining page calculated from starting address for this chunk
        uint16_t page_remaining = EEPROM_PAGE_SIZE - (address % EEPROM_PAGE_SIZE);

        // Limit chunk size
        uint16_t chunk = (length < page_remaining) ? length : page_remaining;

        // Write this chunk
        I2C1_pageWrite(SADDR, address, data, chunk);

        // Poll for ack (recommended by datasheet)
        I2C1_ackPoll(SADDR);

        // Advance EEPROM address, data pointer
        address += chunk;
        data += chunk;

        // Reduce remaining length
        length -= chunk;
    }
}

void read_24C02C(uint8_t address, uint8_t *data, uint16_t length) {

    if (!data || !length || address + length > EEPROM_SIZE)
        return;

    I2C1_seqRead(SADDR, address, data, length);
}

void I2C1_ackPoll(uint8_t saddr) {
    while (1) {
        // Wait for bus available
        while (I2C1->SR2 & 0x2);

        I2C1_generateStart();

        // Txmit slave addr
        I2C1->DR = (saddr << 1);

        // Wait for ACK or NACK
        while (!(I2C1->SR1 & (0x2 | 0x400)));

        // Break poll loop when ACK received
        if (I2C1->SR1 & 0x2) {
            I2C1_clearADDR();
            I2C1_generateStop();
            return;
        }

        // NACK received; EEPROM is still busy
        I2C1->SR1 &= ~(0x400);
        I2C1_generateStop();
    }
}
