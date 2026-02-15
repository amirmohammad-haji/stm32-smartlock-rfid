#include "door_system.h"

//
#include "stm32f1xx_hal.h"
//

static uint32_t relay_off_tick = 0;
static bool last_sensor_state = true;

void Door_Init(void) {
    HAL_GPIO_WritePin(RELAY_PIN_GPIO_Port, RELAY_PIN_Pin, GPIO_PIN_RESET);
}


void Door_Open(uint32_t duration_ms) {
    HAL_GPIO_WritePin(RELAY_PIN_GPIO_Port, RELAY_PIN_Pin, GPIO_PIN_SET);
    relay_off_tick = HAL_GetTick() + duration_ms;
}


void Door_Process(void) {
    if (relay_off_tick != 0 && HAL_GetTick() >= relay_off_tick) {
        HAL_GPIO_WritePin(RELAY_PIN_GPIO_Port, RELAY_PIN_Pin, GPIO_PIN_RESET);
        relay_off_tick = 0; // ریست کردن تایمر
    }
}


bool Door_HasJustClosed(void) {
    GPIO_PinState current_state = HAL_GPIO_ReadPin(DOOR_SENSE_GPIO_Port, DOOR_SENSE_Pin);
    bool is_closed = (current_state == GPIO_PIN_RESET);

    bool result = false;

    if (is_closed && !last_sensor_state) {
        result = true;
    }

    last_sensor_state = is_closed;
    return result;
}
