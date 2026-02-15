/*
 * network_manager.h
 */
#ifndef __NETWORK_MANAGER_H
#define __NETWORK_MANAGER_H

#include "main.h"
#include <stdbool.h>

#define DEST_IP_ADDR  "192.168.137.1"
#define DEST_PORT     8080
void Network_Init(void);

void Network_Process(void);

void Network_SendCardLog(uint8_t *uid, bool authorized);

void Network_SendDoorStatus(bool is_opened);

#endif /* __NETWORK_MANAGER_H */
