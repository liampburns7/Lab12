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

#include "I2C.h"
#include "RccConfig.h"
#include "24C02C.h"
#include "stm32f446xx.h"
#include "USART.h"
#include "systick.h"
#include "button.h"
#include "rotary_encoder.h"
#include "RccConfig.h"
#include "ILI9341.h"
#include "ds3231.h"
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

char menu_options[3][100] = {
  "Read EEPROM",
  "Write to EEPROM",
  "Write to RTC"
};

volatile uint32_t encoder_position = 0; // Global variable to track the encoder position
bool menu_dirty = true;
uint32_t last_encoder_position = 0; // Store the previous encoder position

/******************** FUNCTION PROTOTYPES ********************/
uint8_t select_rtc_field(Button_t *btn, uint16_t curr_x, uint16_t curr_y, uint8_t min, uint8_t max);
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
  I2C1_init();
  USART_Init();
  Rotate_Display(3);

  AppState_t app_state = STATE_MENU;
  MenuOption_t selected_option = MENU_READ_EEPROM;
  RTC_InputState_t rtc_input_state = RTC_INPUT_MONTH;

  Button_t button1;
  Button_Init(&button1, GPIOC, 7, true, BUTTON_DEBOUNCE_MS);

  uint8_t write_index = 0;
  uint8_t read_index = 0;

  char status_data[100];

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
          int32_t new_selection = (int32_t)selected_option - delta;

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
        uint8_t temp_read_data[3];
        char read_str[100];
        
        read_24C02C(read_index * 4, &temp_read_data, sizeof(temp_read_data));

        if (read_index % 2) {
          sprintf(read_str, "Entry %d: %02d:%02d:%02d", read_index + 1, temp_read_data[0], temp_read_data[1], temp_read_data[2]);
        } else {
          sprintf(read_str, "Entry %d: %02d/%02d/%02d", read_index + 1, temp_read_data[0], temp_read_data[1], temp_read_data[2]);
        }
        
        DrawStringS(30, 150, read_str, RED, WHITE, 2);

        // Increment current entry (0-based), wrap after 5
        read_index = (read_index + 1) % 6;

        strcpy(status_data, "Read From EEPROM    ");

        app_state = STATE_DISPLAY_RESULT;
        break;


      case STATE_EEPROM_WRITE:

        // Get current datetime info from RTC
        DateTime temp_write_data;
        get_datetime(&temp_write_data);
        char entry_str[100];

        // Distinguish even and odd entries
        if (write_index % 2) {
          // Write time
          uint8_t time_data[] = {temp_write_data.hours, temp_write_data.minutes, temp_write_data.seconds};
          write_24C02C(write_index * 4, time_data, sizeof(time_data));

          sprintf(entry_str, "Entry %d: %02d:%02d:%02d", write_index + 1, temp_write_data.hours, temp_write_data.minutes, temp_write_data.seconds);
          DrawStringS(30, 150, entry_str, RED, WHITE, 2);
        } else {
          // Write date
          uint8_t date_data[] = {temp_write_data.month, temp_write_data.day, temp_write_data.year};
          write_24C02C(write_index * 4, date_data, sizeof(date_data));

          sprintf(entry_str, "Entry %d: %02d/%02d/%02d", write_index + 1, temp_write_data.month, temp_write_data.day, temp_write_data.year);
          DrawStringS(30, 150, entry_str, RED, WHITE, 2);
        }

        // Increment current entry (0-based), wrap after 5
        write_index = (write_index + 1) % 6;

        strcpy(status_data, "Written to EEPROM      ");

        app_state = STATE_DISPLAY_RESULT;
        break;


      case STATE_RTC_SET:

        // Prompt for RTC values
        // Write to RTC

        DateTime rtc_entry;
        uint16_t curr_x;

        char curr_entry[50];

        bool rtc_entry_complete = false;

        while (!rtc_entry_complete) {
          switch (rtc_input_state) {

            case RTC_INPUT_MONTH:

              curr_x = 144;
              sprintf(curr_entry, "Enter Date:   /DD/YYYY");
              DrawStringS(30, 150, curr_entry, RED, WHITE, 2);
              DrawStringS(30 + curr_x, 150, "01", WHITE, RED, 2);

              rtc_entry.month = select_rtc_field(&button1, curr_x, 150, 1, 12);

              rtc_input_state = RTC_INPUT_DAY;

              break;

            case RTC_INPUT_DAY:

              // Lookup table for max day
              uint8_t max_day = (uint8_t[]){31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}[rtc_entry.month - 1];

              curr_x = 180;
              sprintf(curr_entry, "Enter Date: %02d/  /YYYY", rtc_entry.month);
              DrawStringS(30, 150, curr_entry, RED, WHITE, 2);
              DrawStringS(30 + curr_x, 150, "01", WHITE, RED, 2);

              rtc_entry.day = select_rtc_field(&button1, curr_x, 150, 1, max_day);

              rtc_input_state = RTC_INPUT_YEAR;

              break;
            
            case RTC_INPUT_YEAR:

              curr_x = 216;
              sprintf(curr_entry, "Enter Date: %02d/%02d/20  ", rtc_entry.month, rtc_entry.day);
              DrawStringS(30, 150, curr_entry, RED, WHITE, 2);

              // Subtract 36 from curr_x here to highlight preceding '20'
              DrawStringS(30 + curr_x, 150, "2000", WHITE, RED, 2);

              rtc_entry.year = select_rtc_field(&button1, curr_x + 24, 150, 0, 99);

              // De-select entry before next row
              sprintf(curr_entry, "Enter Date: %02d/%02d/20%02d  ", rtc_entry.month, rtc_entry.day, rtc_entry.year);
              DrawStringS(30, 150, curr_entry, RED, WHITE, 2);

              rtc_input_state = RTC_INPUT_HOUR;

              break;
            
            case RTC_INPUT_HOUR:

              curr_x = 144;
            
              sprintf(curr_entry, "Enter Time:   :MM:SS");
              DrawStringS(30, 180, curr_entry, RED, WHITE, 2);
              DrawStringS(30 + curr_x, 180, "00", WHITE, RED, 2);

              rtc_entry.hours = select_rtc_field(&button1, curr_x, 180, 0, 23);

              rtc_input_state = RTC_INPUT_MINUTE;

              break;
            
            case RTC_INPUT_MINUTE:

              curr_x = 180;
              sprintf(curr_entry, "Enter Time: %02d:  :SS", rtc_entry.hours);
              DrawStringS(30, 180, curr_entry, RED, WHITE, 2);
              DrawStringS(30 + curr_x, 180, "00", WHITE, RED, 2);

              rtc_entry.minutes = select_rtc_field(&button1, curr_x, 180, 0, 60);

              rtc_input_state = RTC_INPUT_SECOND;

              break;

            case RTC_INPUT_SECOND:

              curr_x = 216;
              sprintf(curr_entry, "Enter Time: %02d:%02d:  ", rtc_entry.hours, rtc_entry.minutes);
              DrawStringS(30, 180, curr_entry, RED, WHITE, 2);
              DrawStringS(30 + curr_x, 180, "00", WHITE, RED, 2);

              rtc_entry.seconds = select_rtc_field(&button1, curr_x, 180, 0, 60);

              rtc_input_state = RTC_INPUT_MONTH;  // Set it up for next time
              rtc_entry_complete = true;
              break;
            
              default: 
                break;
          } 
        }

        set_datetime(rtc_entry);

        Fill_Rect(30, 150, 290, 90, WHITE);

        sprintf(status_data, "RTC Write Successful.");
        app_state = STATE_DISPLAY_RESULT;
        break;


      case STATE_DISPLAY_RESULT:

        DrawStringS(30, 180, status_data, RED, WHITE, 2);

        app_state = STATE_MENU;

        break;


      case STATE_ERROR:

        Fill_Screen(RED);
        DrawStringS(30, 30, "Error Occurred. Press Button.", WHITE, RED, 2);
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

uint8_t select_rtc_field(Button_t *btn, uint16_t curr_x, uint16_t curr_y, uint8_t min, uint8_t max) {
  uint8_t user_selection = min;
  char display_curr[8];

  while (1) {
    Button_Update(btn, millis());
    int32_t current_position = encoder_position;
    int32_t delta = current_position - last_encoder_position;
    

    if (delta != 0) {
      last_encoder_position = current_position;

      user_selection = MAX(min, MIN(max, user_selection + delta));
      sprintf(display_curr, "%02d", user_selection);
      menu_dirty = true;
    }

    if (menu_dirty) {
      DrawStringS(30 + curr_x, curr_y, display_curr, WHITE, RED, 2);
      menu_dirty = false;
    }

    if (Button_WasPressed(btn)) {
      break;
    }
  }

  return user_selection;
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

