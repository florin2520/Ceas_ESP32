#pragma once

#include "driver/gpio.h"

// U11, pinul 4, comandă buzzerul BZ1 prin R20 și Q2. Activ la nivel înalt.
#define BOARD_BUZZER_GPIO GPIO_NUM_2
#define BOARD_TEMP_GPIO GPIO_NUM_3

#define BOARD_LIGHT_GPIO GPIO_NUM_0
#define BOARD_SW1_GPIO GPIO_NUM_1
#define BOARD_SW2_GPIO GPIO_NUM_4

// D1/D2 folosesc linia comună cu LCD_RST. J3 trebuie să rămână liber.
#define BOARD_SEPARATOR_GPIO GPIO_NUM_5

// U10 TXS0102, OE activ la 1. SDA și SCL sunt pe partea A, la 3,3 V.
#define BOARD_DISPLAY_OE_GPIO GPIO_NUM_10
#define BOARD_I2C_SDA_GPIO GPIO_NUM_6
#define BOARD_I2C_SCL_GPIO GPIO_NUM_7
