#pragma once

#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  UART_ACTIVITY_LED_SOURCE_TX = 0,
  UART_ACTIVITY_LED_SOURCE_RX = 1,
} uart_activity_led_source_t;

esp_err_t uart_activity_led_init(void);
esp_err_t uart_activity_led_set_idle_color(uint8_t r, uint8_t g, uint8_t b);
void uart_activity_led_mark_activity(uart_activity_led_source_t source);

#ifdef __cplusplus
}
#endif
