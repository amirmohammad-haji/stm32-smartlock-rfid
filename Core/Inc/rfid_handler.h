/*
 * rfid_handler.h
 */
#ifndef __RFID_HANDLER_H
#define __RFID_HANDLER_H

#include "main.h"
#include <stdbool.h>

typedef struct {
    uint8_t uidByte[5];
    uint8_t size;
} RFID_UID;

void RFID_Init(void);

bool RFID_CheckCard(RFID_UID *uid);

#endif /* __RFID_HANDLER_H */
