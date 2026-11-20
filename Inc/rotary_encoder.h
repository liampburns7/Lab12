#ifndef ROTARY_ENCODER_H
#define ROTARY_ENCODER_H

#include "stm32f446xx.h"

#define ENCODER_GPIO_PORT GPIOC
#define ENCODER_PIN_A GPIO_PIN_8
#define ENCODER_PIN_B GPIO_PIN_9

void init_encoder(void);
void update_encoder(void);
int8_t get_encoder_transition(void);
int8_t get_encoder_step(void);
void EXTI9_5_IRQHandler(void);

#endif // ROTARY_ENCODER_H