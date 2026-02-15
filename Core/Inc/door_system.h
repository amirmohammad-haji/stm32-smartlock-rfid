/*
 * door_system.h
 */
#ifndef __DOOR_SYSTEM_H
#define __DOOR_SYSTEM_H

#include "main.h"
#include <stdbool.h>

//
#define RELAY_PIN_Pin GPIO_PIN_0
#define RELAY_PIN_GPIO_Port GPIOA
#define DOOR_SENSE_Pin GPIO_PIN_1
#define DOOR_SENSE_GPIO_Port GPIOA
//

void Door_Init(void);

void Door_Open(uint32_t duration_ms);

void Door_Process(void);

bool Door_HasJustClosed(void);

#endif /* __DOOR_SYSTEM_H */
