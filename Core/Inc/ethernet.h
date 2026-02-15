#ifndef __ETHERNET_H
#define __ETHERNET_H

#include "main.h"


void Ethernet_Init(void);
void Ethernet_Send(const char *ip, uint16_t port, const char *msg);
bool Ethernet_Receive(char *buffer, uint16_t buffer_size);

#endif /* __ETHERNET_H */
