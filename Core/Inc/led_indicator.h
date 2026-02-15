#ifndef __LED_INDICATOR_H
#define __LED_INDICATOR_H

#include "main.h"
#include <stdint.h>

#define LED_BLINK_CARD_VALID      2
#define LED_BLINK_CARD_INVALID    4
#define LED_BLINK_NETWORK_RX      1
#define LED_BLINK_DOOR_EVENT      1

#define LED_BLINK_ON_TIME         200
#define LED_BLINK_OFF_TIME        200

void LED_Init(void);
void LED_Blink(uint8_t count);
void LED_Process(void);

#endif /* __LED_INDICATOR_H */
