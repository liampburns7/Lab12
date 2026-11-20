/*
* Main File: Lab 12, Part 1
* 
* Written by Liam Burns
* 
* Description: Interface with an external EEPROM chip, storing and reading values
*   attained from an RTC module via i2c. Pushbutton controls to run read and write
*   operations, USART to display values and information. 
*
* Notes: RTC initialization can be run once and then removed, so long as the RTC 
*   remains powered.
*
*/

/******************** INCLUDES ********************/

#include "stm32f446xx.h"
#include "USART.h"
#include "systick.h"
#include "button.h"
#include <stdbool.h>

/******************** DEFINES ********************/

#define BUTTON_DEBOUNCE_MS 50


/******************** GLOBAL VARIABLES ********************/


/******************** FUNCTION PROTOTYPES ********************/


/******************** MAIN ********************/

int main(void)
{
  USART_Init();
  Timebase_Init();

  Button_t button1;
  Button_Init(&button1, GPIOB, 4, true, BUTTON_DEBOUNCE_MS);

  Button_t button2;
  Button_Init(&button1, GPIOB, 4, true, BUTTON_DEBOUNCE_MS);

  while (1) {
    Button_Update(&button1, millis());
    Button_Update(&button2, millis());

    if (Button_WasPressed(&button1)) {
      /* Logic for write operation */
      USART2_write("Writing RTC data to EEPROM...");
    }

    if (Button_WasPressed(&button1)) {
      /* Logic for read operation */
      USART2_write("Reading RTC data from EEPROM...");
    }
  }
}


/******************** FUNCTION DEFINITIONS ********************/


/******************** INTERRUPT EVENT HANDLERS ********************/

void EXTI9_5_IRQHandler(void) {
  /* Encoder A or B changed 
  *
  * It's important that these interrupts are handled with the
  *   same logic. Duplicating logic per-interrupt caused an 
  *   issue where the state was read twice, occasionally resulting
  *   in a percieved invalid state transition, and therefore a 
  *   "skipped" step.
  * 
  * This approach treats either rising edge simply as "Hey, the
  *   state changed. Go read both pins one time."
  */
  if (EXTI->PR & ((1U << 8) | (1U << 9))) {

    /* Clear both encoder pending flags */
    EXTI->PR = (1U << 8) | (1U << 9);

    update_encoder();
    encoder_position += get_encoder_step();
  }
}
