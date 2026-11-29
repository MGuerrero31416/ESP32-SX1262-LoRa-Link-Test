#pragma once

#include "driver/gpio.h"

// Heltec WiFi LoRa 32 V4 radio wiring, verified against the V4 pinmap.
#define LORA_NSS GPIO_NUM_8
#define LORA_SCK GPIO_NUM_9
#define LORA_MOSI GPIO_NUM_10
#define LORA_MISO GPIO_NUM_11
#define LORA_RESET GPIO_NUM_12
#define LORA_BUSY GPIO_NUM_13
#define LORA_DIO1 GPIO_NUM_14

// KCT8103L front-end module control.
#define LORA_PA_POWER GPIO_NUM_7
#define LORA_PA_CSD GPIO_NUM_2
#define LORA_PA_CTX GPIO_NUM_5

// Heltec WiFi LoRa 32 V4 onboard OLED wiring.
#define OLED_SDA GPIO_NUM_17
#define OLED_SCL GPIO_NUM_18
#define OLED_RESET GPIO_NUM_21
#define BOARD_VEXT GPIO_NUM_36
