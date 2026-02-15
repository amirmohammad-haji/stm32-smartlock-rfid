#include "led_indicator.h"
#include "stm32f1xx_hal.h"

typedef enum {
    LED_STATE_IDLE,
    LED_STATE_ON,
    LED_STATE_OFF
} LED_State_t;

static LED_State_t current_state = LED_STATE_IDLE;
static uint8_t remaining_blinks = 0;
static uint32_t state_change_tick = 0;


void LED_Init(void) {
    HAL_GPIO_WritePin(LED_STATUS_GPIO_Port, LED_STATUS_Pin, GPIO_PIN_RESET);
    current_state = LED_STATE_IDLE;
    remaining_blinks = 0;
}


void LED_Blink(uint8_t count) {
    if (count == 0) return;

    remaining_blinks = count;
    current_state = LED_STATE_ON;
    HAL_GPIO_WritePin(LED_STATUS_GPIO_Port, LED_STATUS_Pin, GPIO_PIN_SET);
    state_change_tick = HAL_GetTick();
}


void LED_Process(void) {
    uint32_t current_tick = HAL_GetTick();

    switch (current_state) {
        case LED_STATE_IDLE:
            break;

        case LED_STATE_ON:
            if (current_tick - state_change_tick >= LED_BLINK_ON_TIME) {
                HAL_GPIO_WritePin(LED_STATUS_GPIO_Port, LED_STATUS_Pin, GPIO_PIN_RESET);
                current_state = LED_STATE_OFF;
                state_change_tick = current_tick;
            }
            break;

        case LED_STATE_OFF:
            if (current_tick - state_change_tick >= LED_BLINK_OFF_TIME) {
                remaining_blinks--;

                if (remaining_blinks > 0) {
                    HAL_GPIO_WritePin(LED_STATUS_GPIO_Port, LED_STATUS_Pin, GPIO_PIN_SET);
                    current_state = LED_STATE_ON;
                    state_change_tick = current_tick;
                } else {
                    current_state = LED_STATE_IDLE;
                }
            }
            break;
    }
}
