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

#include "RccConfig.h"
#include "stm32f446xx.h"
#include "USART.h"
#include "systick.h"
#include "button.h"
#include "rotary_encoder.h"
#include "RccConfig.h"
#include "ILI9341.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/******************** DEFINES ********************/

#define BUTTON_DEBOUNCE_MS 50
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define MIN(a, b) (((a) < (b)) ? (a) : (b))


/******************** GLOBAL VARIABLES ********************/
typedef enum {
    STATE_MENU,
    STATE_EEPROM_READ,
    STATE_EEPROM_WRITE,
    STATE_RTC_SET,
    STATE_DISPLAY_RESULT,
    STATE_ERROR
} AppState_t;

typedef enum {
    MENU_READ_EEPROM,
    MENU_WRITE_EEPROM,
    MENU_SET_RTC
} MenuOption_t;

typedef enum {
    RTC_INPUT_MONTH,
    RTC_INPUT_DAY,
    RTC_INPUT_YEAR,
    RTC_INPUT_HOUR,
    RTC_INPUT_MINUTE,
    RTC_INPUT_SECOND,
    RTC_INPUT_DONE
} RTC_InputState_t;

typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
} DateTime_t;

char menu_options[3][100] = {
  "Read EEPROM",
  "Write to EEPROM",
  "Write to RTC"
};

volatile uint32_t encoder_position = 0; // Global variable to track the encoder position

/******************** FUNCTION PROTOTYPES ********************/
void draw_menu(uint8_t selection);
void EXTI9_5_IRQHandler(void);

/******************** MAIN ********************/

int main(void)
{
  USART_Init();
  Timebase_Init();
  init_encoder();
  SysClockConfig();
  Display_Init();
  Rotate_Display(3);

  AppState_t app_state = STATE_MENU;
  MenuOption_t selected_option = MENU_READ_EEPROM;
  RTC_InputState_t rtc_input_state = RTC_INPUT_MONTH;

  Button_t button1;
  Button_Init(&button1, GPIOC, 7, true, BUTTON_DEBOUNCE_MS);

  uint32_t last_encoder_position = 0; // Store the previous encoder position

  // Flags
  bool menu_dirty = true;

  while (1)
  {
    // Update inputs
    Button_Update(&button1, millis());

    switch (app_state)
    {
      case STATE_MENU:

        int32_t current_position = encoder_position;
        int32_t delta = current_position - last_encoder_position;

        if (delta != 0) {
          last_encoder_position = current_position;

          // Calculate new selection
          int32_t new_selection = (int32_t)selected_option + delta;

          // Clamp selection to valid menu range
          if (new_selection < 0)
              new_selection = 0;

          if (new_selection >= 3)
              new_selection = 3 - 1;

          // Update selection if changed
          if (new_selection != selected_option) {
              selected_option = (MenuOption_t)new_selection;
              menu_dirty = true;
          }
        }

        if (menu_dirty) {
          draw_menu(selected_option);
          menu_dirty = false;
        }
        
        if (Button_WasPressed(&button1))
        {
          switch (selected_option)
          {
            case MENU_READ_EEPROM:
              app_state = STATE_EEPROM_READ;
              break;

            case MENU_WRITE_EEPROM:
              app_state = STATE_EEPROM_WRITE;
              break;

            case MENU_SET_RTC:
              rtc_input_state = RTC_INPUT_MONTH;
              app_state = STATE_RTC_SET;
              break;

            default:
                break;
          }
        }
        break;


      case STATE_EEPROM_READ:

        // Read data from EEPROM
        // Store data for LCD display

        app_state = STATE_DISPLAY_RESULT;
        break;


      case STATE_EEPROM_WRITE:

        // Read current RTC date/time
        // Write values to EEPROM

        app_state = STATE_DISPLAY_RESULT;
        break;


      case STATE_RTC_SET:

        // if (key_pressed)
        // {
        //   switch (rtc_input_state)
        //   {
        //     case RTC_INPUT_MONTH:
        //       // Collect month
        //       // Advance when complete
        //       break;

        //     case RTC_INPUT_DAY:
        //       // Collect day
        //       break;

        //     case RTC_INPUT_YEAR:
        //       // Collect year
        //       break;

        //     case RTC_INPUT_HOUR:
        //       // Collect hour
        //       break;

        //     case RTC_INPUT_MINUTE:
        //       // Collect minute
        //       break;

        //     case RTC_INPUT_SECOND:
        //       // Collect second
        //       break;

        //     case RTC_INPUT_DONE:
        //       // Write entered values to RTC
        //       app_state = STATE_DISPLAY_RESULT;
        //       break;
        //   }
        // }
        break;


      case STATE_DISPLAY_RESULT:

        if (Button_WasPressed(&button1)) {
          app_state = STATE_MENU;
          menu_dirty = true;
        }

        break;


      case STATE_ERROR:

        if (Button_WasPressed(&button1)) {
          app_state = STATE_MENU;
          menu_dirty = true;
        }

        break;
    }
  }
}



/******************** FUNCTION DEFINITIONS ********************/
void draw_menu(uint8_t selection) {
  /* Draw menu options, title, etc */
  uint8_t num_options = (uint8_t)(sizeof(menu_options) / sizeof(menu_options[0]));
  
  for (uint8_t i = 0; i < num_options; i++) {
    uint8_t x = 30;
    uint8_t y = 30 + (30 * i);
    uint8_t str_size = 2;

    if (i == selection) {
      DrawStringS(x, y, menu_options[i], WHITE, BLACK, str_size);
    }
    else {
      DrawStringS(x, y, menu_options[i], BLACK, WHITE, str_size);
    }
    
  }
}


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
