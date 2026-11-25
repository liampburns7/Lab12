#include "I2C.h"

void I2C1_init(void)
{
    RCC->AHB1ENR |= 2;              

    GPIOB->MODER &= ~0x000F0000;
    GPIOB->MODER |=  0x000A0000;    // PB8, PB9 use Alternate Function

    GPIOB->AFR[1] &= ~0x000000FF;
    GPIOB->AFR[1] |=  0x00000044;   // PB8, PB9 I2C SCL SDA

    GPIOB->OTYPER |= 0x00000300;    // Output Open Drain

    RCC->APB1ENR |= 1 << 21;       

    I2C1->CR1 = 0x8000;             // SW Reset I2C1
    I2C1->CR1 &= ~0x8000;           // Out of reset

    I2C1->CR2 = 0x0010;             // Periph Clock @ 16MHz
    I2C1->CCR = 80;                 // Standard Mode, 100kHz
    I2C1->TRISE = 17;               // Max trise

    I2C1->CR1 |= 0x0001;            // Enable I2C1
}

void I2C1_generateStart(void)
{
    I2C1->CR1 |= 0x100;         // Generate start bit
    while(!(I2C1->SR1 & 1));    // Wait until start flag is set
}

void I2C1_generateStop(void)
{
    I2C1->CR1 |= 0x200;         // Generate stop bit
}

void I2C1_setACK(void)
{
    I2C1->CR1 |= 0x400;         // Enable ACK
}

void I2C1_clearACK(void)
{
    I2C1->CR1 &= ~0x400;        // Disable ACK
}

void I2C1_clearADDR(void)
{
    (void)I2C1->SR1;
    (void)I2C1->SR2;
}

void I2C1_sendCtrlByte(uint8_t saddr, uint8_t rw)
{
    I2C1->DR = (saddr << 1) | (rw & 1);

    while (!(I2C1->SR1 & 2)); // Wait until addr flag set
}

void I2C1_sendDataByte(uint8_t data)
{
    while(!(I2C1->SR1 & 0x80));     // Wait until data reg empty
    I2C1->DR = data;                // Transmit data byte
}

void I2C1_readDataByte(uint8_t *data)
{
    while(!(I2C1->SR1 & 0x40));     // Wait until RXNE flag set
    *data = I2C1->DR;               // Read data from DR
}

void I2C1_byteWrite(uint8_t saddr, uint8_t maddr, uint8_t data)
{
    I2C1_pageWrite(saddr, maddr, &data, 1);
}

void I2C1_byteRead(uint8_t saddr, uint8_t maddr, uint8_t *data)
{
    I2C1_seqRead(saddr, maddr, data, 1);
}

void I2C1_pageWrite(uint8_t saddr, uint8_t maddr, uint8_t *data, uint16_t length) {
    /* Write information to given memory address on slave
    *
    * Input:
    *   saddr - slave address
    *   maddr - memory address
    *   data  - write data
    *   length - number of bytes to write
    * Return:
    *   0 when done
    */

    while(I2C1->SR2 & 2);       // Wait until bus not busy

    I2C1_generateStart();

    I2C1_sendCtrlByte(saddr, 0); // Send slave address with write bit
    I2C1_clearADDR();              // Clear addr flag

    I2C1_sendDataByte(maddr);     // Send memory address

    for (uint16_t i = 0; i < length; i++) {
        I2C1_sendDataByte(data[i]);      // Send data
    }

    while(!(I2C1->SR1 & 4));    // Wait until BTF flag set

    I2C1_generateStop();
}

void I2C1_seqRead(uint8_t saddr, uint8_t maddr, uint8_t *data, uint16_t length) {
    /* Read information from given memory address on slave
    *
    * Input:
    *   saddr - slave address
    *   maddr - memory address
    *   data  - buffer to store read data
    *   length - number of bytes to read
    * Return:
    *   0 when done
    */

    if (length == 0) {
        return; // No data to read
    }

    while(I2C1->SR2 & 2);       // Wait until bus not busy

    I2C1_generateStart();   // Generate Start Condition

    I2C1_sendCtrlByte(saddr, 0); // Send slave address with write bit
    I2C1_clearADDR();              // Clear addr flag

    I2C1_sendDataByte(maddr);           // Send memory address

    while(!(I2C1->SR1 & 4)); // Wait until BTF flag set

    I2C1->CR1 &= ~0x800; // Clear POS bit for ACK/NACK control
    I2C1_setACK();             // Enable ACK for multiple bytes

    I2C1_generateStart();   // Generate Repeated Start Condition

    I2C1_sendCtrlByte(saddr, 1); // Send slave address with read bit

    if (length == 1)
    {
        I2C1_clearACK();
        I2C1_clearADDR();

        I2C1_generateStop();

        I2C1_readDataByte(&data[0]);
    }

    // Case 2: Two-byte reception
    else if (length == 2)
    {
        I2C1_clearACK();
        I2C1->CR1 |= 0x800; // Set POS bit for NACK on second byte

        I2C1_clearADDR();

        while (!(I2C1->SR1 & 4)); // Wait until BTF flag set

        I2C1_generateStop();

        data[0] = I2C1->DR;
        data[1] = I2C1->DR;

        I2C1->CR1 &= ~0x800; // Clear POS bit after reception
    }

    // Case 3: Three or more bytes
    else
    {
        I2C1_clearADDR();

        uint16_t i = 0;

        // Read bytes until three remain
        while ((length - i) > 3)
        {
            I2C1_readDataByte(&data[i]);
            i++;
        }

        // Three bytes remaining
        while (!(I2C1->SR1 & 4)); // Wait until BTF flag set

        I2C1_clearACK();

        data[i++] = I2C1->DR;

        // Two bytes remaining
        while (!(I2C1->SR1 & 4)); // Wait until BTF flag set

        I2C1_generateStop();

        data[i++] = I2C1->DR;
        data[i++] = I2C1->DR;
    }
}