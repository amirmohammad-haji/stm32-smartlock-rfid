/*
* network_manager.c
*
* Network Manager - High Level Network Communication
* Handles sending logs and door status to desktop app
* Receives and processes commands from desktop app via UDP
*/

#include "network_manager.h"
#include "ethernet.h"
#include "database.h"
#include "door_system.h"
#include "spi.h"
#include "stm32f1xx_hal.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// External SPI handle for ENC28J60
extern SPI_HandleTypeDef hspi1;

// Keep-alive timer
static uint32_t last_keepalive_tick = 0;
#define KEEPALIVE_INTERVAL_MS 60000  // Send keep-alive every 60 seconds (1 minute)

// ============================================================================
// Command Processing Functions
// ============================================================================

/**
 * @brief Parse and process ADD_CARD command
 * Format: "ADD_CARD:AABBCCDD"
 */
static void Process_AddCard_Command(char *command) {
    uint8_t uid[4];

    // Find the UID part after ":"
    char *uid_str = strchr(command, ':');
    if (uid_str == NULL) {
        Ethernet_Send(DEST_IP_ADDR, DEST_PORT, "ERROR:INVALID_FORMAT\n");
        return;
    }
    uid_str++; // Skip the ':'

    // Parse hex UID (8 characters: AABBCCDD)
    if (strlen(uid_str) < 8) {
        Ethernet_Send(DEST_IP_ADDR, DEST_PORT, "ERROR:INVALID_UID_LENGTH\n");
        return;
    }

    // Convert hex string to bytes
    for (int i = 0; i < 4; i++) {
        char hex[3] = {uid_str[i*2], uid_str[i*2+1], '\0'};
        uid[i] = (uint8_t)strtol(hex, NULL, 16);
    }

    // Add card to database
    if (DB_AddCard(uid)) {
        // Send success response
        char msg[64];
        sprintf(msg, "CARD_ADDED:%02X%02X%02X%02X\n", uid[0], uid[1], uid[2], uid[3]);
        Ethernet_Send(DEST_IP_ADDR, DEST_PORT, msg);
    } else {
        // Send failure response
        Ethernet_Send(DEST_IP_ADDR, DEST_PORT, "ERROR:CARD_ADD_FAILED\n");
    }
}

/**
 * @brief Parse and process REMOVE_CARD command
 * Format: "REMOVE_CARD:AABBCCDD"
 */
static void Process_RemoveCard_Command(char *command) {
    uint8_t uid[4];

    // Find the UID part after ":"
    char *uid_str = strchr(command, ':');
    if (uid_str == NULL) {
        Ethernet_Send(DEST_IP_ADDR, DEST_PORT, "ERROR:INVALID_FORMAT\n");
        return;
    }
    uid_str++; // Skip the ':'

    // Parse hex UID (8 characters: AABBCCDD)
    if (strlen(uid_str) < 8) {
        Ethernet_Send(DEST_IP_ADDR, DEST_PORT, "ERROR:INVALID_UID_LENGTH\n");
        return;
    }

    // Convert hex string to bytes
    for (int i = 0; i < 4; i++) {
        char hex[3] = {uid_str[i*2], uid_str[i*2+1], '\0'};
        uid[i] = (uint8_t)strtol(hex, NULL, 16);
    }

    // Remove card from database
    if (DB_RemoveCard(uid)) {
        // Send success response
        char msg[64];
        sprintf(msg, "CARD_REMOVED:%02X%02X%02X%02X\n", uid[0], uid[1], uid[2], uid[3]);
        Ethernet_Send(DEST_IP_ADDR, DEST_PORT, msg);
    } else {
        // Send failure response
        Ethernet_Send(DEST_IP_ADDR, DEST_PORT, "ERROR:CARD_NOT_FOUND\n");
    }
}

/**
 * @brief Process LIST_CARDS command
 * Sends all registered cards to desktop app
 */
static void Process_ListCards_Command(void) {
    uint8_t card_count = DB_GetCardCount();
    char msg[128];

    // Send card count
    sprintf(msg, "CARD_COUNT:%d\n", card_count);
    Ethernet_Send(DEST_IP_ADDR, DEST_PORT, msg);
    HAL_Delay(20); // Small delay between packets

    // Send each card UID
    for (uint8_t i = 0; i < card_count; i++) {
        uint8_t uid[4];
        if (DB_GetCardByIndex(i, uid)) {
            sprintf(msg, "CARD_%d:%02X%02X%02X%02X\n", i, uid[0], uid[1], uid[2], uid[3]);
            Ethernet_Send(DEST_IP_ADDR, DEST_PORT, msg);
            HAL_Delay(20); // Small delay between packets
        }
    }

    // Send end marker
    Ethernet_Send(DEST_IP_ADDR, DEST_PORT, "LIST_COMPLETE\n");
}

/**
 * @brief Process CLEAR_ALL command
 * Removes all cards from database
 */
static void Process_ClearAll_Command(void) {
    if (DB_ClearAll()) {
        Ethernet_Send(DEST_IP_ADDR, DEST_PORT, "ALL_CARDS_CLEARED\n");
    } else {
        Ethernet_Send(DEST_IP_ADDR, DEST_PORT, "ERROR:CLEAR_FAILED\n");
    }
}

/**
 * @brief Process OPEN_DOOR command
 * Opens door remotely from desktop app
 */
static void Process_OpenDoor_Command(void) {
    Door_Open(3000); // Open door for 3 seconds
    Ethernet_Send(DEST_IP_ADDR, DEST_PORT, "DOOR_OPENED_REMOTELY\n");
}

/**
 * @brief Process GET_STATUS command
 * Sends system status to desktop app
 */
static void Process_GetStatus_Command(void) {
    char msg[128];
    uint8_t card_count = DB_GetCardCount();

    sprintf(msg, "STATUS:ONLINE,CARDS:%d,VERSION:1.0\n", card_count);
    Ethernet_Send(DEST_IP_ADDR, DEST_PORT, msg);
}

/**
 * @brief Process PING command
 * Responds to ping from desktop app
 */
static void Process_Ping_Command(void) {
    Ethernet_Send(DEST_IP_ADDR, DEST_PORT, "PONG\n");
}

/**
 * @brief Process received command from desktop app
 */
static void Process_Command(char *buffer) {
    // Remove trailing newline/whitespace
    size_t len = strlen(buffer);
    while (len > 0 && (buffer[len-1] == '\n' || buffer[len-1] == '\r' || buffer[len-1] == ' ')) {
        buffer[len-1] = '\0';
        len--;
    }

    // Empty command, ignore
    if (len == 0) {
        return;
    }

    // Process commands
    if (strncmp(buffer, "ADD_CARD:", 9) == 0) {
        Process_AddCard_Command(buffer);
    }
    else if (strncmp(buffer, "REMOVE_CARD:", 12) == 0) {
        Process_RemoveCard_Command(buffer);
    }
    else if (strncmp(buffer, "LIST_CARDS", 10) == 0) {
        Process_ListCards_Command();
    }
    else if (strncmp(buffer, "CLEAR_ALL", 9) == 0) {
        Process_ClearAll_Command();
    }
    else if (strncmp(buffer, "OPEN_DOOR", 9) == 0) {
        Process_OpenDoor_Command();
    }
    else if (strncmp(buffer, "GET_STATUS", 10) == 0) {
        Process_GetStatus_Command();
    }
    else if (strncmp(buffer, "PING", 4) == 0) {
        Process_Ping_Command();
    }
    else {
        // Unknown command - limit length to prevent buffer overflow
        char msg[128];
        char truncated_cmd[64];

        // Safely copy command (max 50 chars to leave room for error prefix)
        strncpy(truncated_cmd, buffer, 50);
        truncated_cmd[50] = '\0';

        sprintf(msg, "ERROR:UNKNOWN_COMMAND:%s\n", truncated_cmd);
        Ethernet_Send(DEST_IP_ADDR, DEST_PORT, msg);
    }
}

// ============================================================================
// Public API Functions
// ============================================================================

/**
 * @brief Initialize network stack
 */
void Network_Init(void) {
    // Hardware reset of Ethernet module
    HAL_GPIO_WritePin(ENC_RST_GPIO_Port, ENC_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(100);
    HAL_GPIO_WritePin(ENC_RST_GPIO_Port, ENC_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(100);

    // Set CS pin to inactive (high)
    HAL_GPIO_WritePin(ENC_CS_GPIO_Port, ENC_CS_Pin, GPIO_PIN_SET);

    // Initialize ENC28J60 and TCP/IP stack
    Ethernet_Init();

    // Send initial connection message
    Ethernet_Send(DEST_IP_ADDR, DEST_PORT, "SMARTLOCK_ONLINE\n");

    // Initialize keep-alive timer
    last_keepalive_tick = HAL_GetTick();
}

/**
 * @brief Send card access log to desktop app
 * @param uid Pointer to card UID (4 bytes)
 * @param authorized True if card is authorized, false otherwise
 */
void Network_SendCardLog(uint8_t *uid, bool authorized) {
    char msg[64];

    // Format message: "CARD:AABBCCDD-AUTH:1" or "CARD:AABBCCDD-AUTH:0"
    sprintf(msg, "CARD:%02X%02X%02X%02X-AUTH:%d\n",
            uid[0], uid[1], uid[2], uid[3], authorized ? 1 : 0);

    // Send to desktop app
    Ethernet_Send(DEST_IP_ADDR, DEST_PORT, msg);
}

/**
 * @brief Send door status to desktop app
 * @param is_opened True if door just opened, false if just closed
 */
void Network_SendDoorStatus(bool is_opened) {
    char msg[32];

    // Format message: "DOOR:OPENED" or "DOOR:CLOSED"
    sprintf(msg, "DOOR:%s\n", is_opened ? "OPENED" : "CLOSED");

    // Send to desktop app
    Ethernet_Send(DEST_IP_ADDR, DEST_PORT, msg);
}

/**
 * @brief Process incoming network packets (called in main loop)
 * This function should be called frequently to handle incoming commands
 */
void Network_Process(void) {
    char buffer[256];

    // Check for incoming packets
    if (Ethernet_Receive(buffer, sizeof(buffer))) {
        // Process received command
        Process_Command(buffer);
    }

    // Send periodic keep-alive message
    uint32_t current_tick = HAL_GetTick();
    if (current_tick - last_keepalive_tick >= KEEPALIVE_INTERVAL_MS) {
        Ethernet_Send(DEST_IP_ADDR, DEST_PORT, "KEEPALIVE\n");
        last_keepalive_tick = current_tick;
    }
}
