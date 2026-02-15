/*
 * database.h
 *
 * Card Database Management Header
 * Permanent storage in Flash memory
 */

#ifndef __DATABASE_H
#define __DATABASE_H

#include "main.h"
#include "rfid_handler.h"
#include <stdbool.h>

// Maximum number of trusted cards
#define MAX_TRUSTED_CARDS 100

// External card database (for compatibility with old code)
extern uint8_t trusted_cards[MAX_TRUSTED_CARDS][4];

// ============================================================================
// Public Functions
// ============================================================================

/**
 * @brief Initialize database
 * Loads cards from Flash if available, otherwise uses default cards
 */
void DB_Init(void);

/**
 * @brief Check if card is registered
 * @param uid Pointer to card UID (4 bytes)
 * @return true if card is registered, false otherwise
 */
bool DB_IsCardRegistered(uint8_t *uid);

/**
 * @brief Add new card to database
 * @param uid Pointer to card UID (4 bytes)
 * @return true if card added successfully, false if database is full or card already exists
 */
bool DB_AddCard(uint8_t *uid);

/**
 * @brief Remove card from database
 * @param uid Pointer to card UID (4 bytes)
 * @return true if card removed successfully, false if card not found
 */
bool DB_RemoveCard(uint8_t *uid);

/**
 * @brief Get number of registered cards
 * @return Number of cards in database
 */
uint8_t DB_GetCardCount(void);

/**
 * @brief Clear all cards from database
 * @return true if successful
 */
bool DB_ClearAll(void);

/**
 * @brief Get card UID by index
 * @param index Card index (0 to card_count-1)
 * @param uid Buffer to store UID (4 bytes)
 * @return true if successful, false if index out of range
 */
bool DB_GetCardByIndex(uint8_t index, uint8_t *uid);

#endif /* __DATABASE_H */
