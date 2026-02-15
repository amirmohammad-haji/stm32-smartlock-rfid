/*
 * database.c
 *
 * Card Database Management with Flash Storage
 * Stores authorized cards permanently in STM32 Flash memory
 */

#include "database.h"
#include "stm32f1xx_hal.h"
#include <string.h>

// ============================================================================
// Flash Memory Configuration for STM32F103C8
// ============================================================================

// STM32F103C8 Flash: 64KB total
// Page size: 1KB (1024 bytes)
// We'll use the last page (Page 63) for card storage
// Flash address: 0x0800F800 to 0x0800FFFF (last 2KB - 2 pages)

#define FLASH_USER_START_ADDR   0x0800F800   // Start of page 62 (last 2 pages)
#define FLASH_USER_END_ADDR     0x0800FFFF   // End of flash
#define FLASH_PAGE_SIZE         0x400        // 1KB per page

// Magic number to verify flash data validity
#define FLASH_MAGIC_NUMBER      0xABCD1234

// Structure stored in Flash
typedef struct {
    uint32_t magic;                                  // Magic number for validation
    uint8_t card_count;                              // Number of cards stored
    uint8_t cards[MAX_TRUSTED_CARDS][4];            // Card UIDs (4 bytes each)
    uint32_t checksum;                               // Simple checksum for validation
} FlashData_t;

// ============================================================================
// Global Variables
// ============================================================================

// Card database in RAM (working copy)
uint8_t trusted_cards[MAX_TRUSTED_CARDS][4] = {0};
static uint8_t card_count = 0;

// ============================================================================
// Helper Functions
// ============================================================================

/**
 * @brief Calculate simple checksum
 */
static uint32_t Calculate_Checksum(FlashData_t *data) {
    uint32_t sum = 0;
    sum += data->magic;
    sum += data->card_count;

    for (int i = 0; i < MAX_TRUSTED_CARDS; i++) {
        for (int j = 0; j < 4; j++) {
            sum += data->cards[i][j];
        }
    }

    return sum;
}

/**
 * @brief Erase flash pages
 */
static HAL_StatusTypeDef Flash_Erase(void) {
    HAL_StatusTypeDef status;
    FLASH_EraseInitTypeDef EraseInitStruct;
    uint32_t PageError = 0;

    // Unlock Flash
    HAL_FLASH_Unlock();

    // Fill EraseInit structure
    EraseInitStruct.TypeErase   = FLASH_TYPEERASE_PAGES;
    EraseInitStruct.PageAddress = FLASH_USER_START_ADDR;
    EraseInitStruct.NbPages     = 2;  // Erase 2 pages (2KB)

    // Erase Flash
    status = HAL_FLASHEx_Erase(&EraseInitStruct, &PageError);

    // Lock Flash
    HAL_FLASH_Lock();

    return status;
}

/**
 * @brief Write data to Flash
 */
static HAL_StatusTypeDef Flash_Write(FlashData_t *data) {
    HAL_StatusTypeDef status = HAL_OK;
    uint32_t *pData = (uint32_t*)data;
    uint32_t data_size = sizeof(FlashData_t);
    uint32_t address = FLASH_USER_START_ADDR;

    // Calculate and store checksum
    data->checksum = Calculate_Checksum(data);

    // Unlock Flash
    HAL_FLASH_Unlock();

    // Write data word by word (4 bytes at a time)
    for (uint32_t i = 0; i < (data_size / 4); i++) {
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address, pData[i]) != HAL_OK) {
            status = HAL_ERROR;
            break;
        }
        address += 4;
    }

    // Lock Flash
    HAL_FLASH_Lock();

    return status;
}

/**
 * @brief Read data from Flash
 */
static HAL_StatusTypeDef Flash_Read(FlashData_t *data) {
    uint32_t *pFlash = (uint32_t*)FLASH_USER_START_ADDR;
    uint32_t *pData = (uint32_t*)data;
    uint32_t data_size = sizeof(FlashData_t);

    // Read data from Flash
    for (uint32_t i = 0; i < (data_size / 4); i++) {
        pData[i] = pFlash[i];
    }

    // Validate magic number
    if (data->magic != FLASH_MAGIC_NUMBER) {
        return HAL_ERROR;
    }

    // Validate checksum
    uint32_t calculated_checksum = Calculate_Checksum(data);
    if (data->checksum != calculated_checksum) {
        return HAL_ERROR;
    }

    return HAL_OK;
}

/**
 * @brief Save current database to Flash
 */
static HAL_StatusTypeDef DB_SaveToFlash(void) {
    FlashData_t flash_data;

    // Prepare data
    flash_data.magic = FLASH_MAGIC_NUMBER;
    flash_data.card_count = card_count;
    memcpy(flash_data.cards, trusted_cards, sizeof(trusted_cards));

    // Erase Flash
    if (Flash_Erase() != HAL_OK) {
        return HAL_ERROR;
    }

    // Write to Flash
    if (Flash_Write(&flash_data) != HAL_OK) {
        return HAL_ERROR;
    }

    return HAL_OK;
}

/**
 * @brief Load database from Flash
 */
static HAL_StatusTypeDef DB_LoadFromFlash(void) {
    FlashData_t flash_data;

    // Read from Flash
    if (Flash_Read(&flash_data) != HAL_OK) {
        return HAL_ERROR;
    }

    // Validate card count
    if (flash_data.card_count > MAX_TRUSTED_CARDS) {
        return HAL_ERROR;
    }

    // Load data into RAM
    card_count = flash_data.card_count;
    memcpy(trusted_cards, flash_data.cards, sizeof(trusted_cards));

    return HAL_OK;
}

// ============================================================================
// Public API Functions
// ============================================================================

/**
 * @brief Initialize database
 * Loads cards from Flash if available, otherwise uses default cards
 */
void DB_Init(void) {
    // Try to load from Flash
    if (DB_LoadFromFlash() == HAL_OK) {
        // Successfully loaded from Flash
        return;
    }

    // Flash is empty or corrupted, initialize with default cards
    card_count = 2;

    // Default card 1
    trusted_cards[0][0] = 0x05;
    trusted_cards[0][1] = 0xAD;
    trusted_cards[0][2] = 0xDB;
    trusted_cards[0][3] = 0x21;

    // Default card 2
    trusted_cards[1][0] = 0x21;
    trusted_cards[1][1] = 0xDB;
    trusted_cards[1][2] = 0xAD;
    trusted_cards[1][3] = 0x05;

    // Save default cards to Flash
    DB_SaveToFlash();
}

/**
 * @brief Check if card is registered
 * @param uid Pointer to card UID (4 bytes)
 * @return true if card is registered, false otherwise
 */
bool DB_IsCardRegistered(uint8_t *uid) {
    for (int i = 0; i < card_count; i++) {
        if (memcmp(uid, trusted_cards[i], 4) == 0) {
            return true;  // Card found
        }
    }
    return false;  // Card not found
}

/**
 * @brief Add new card to database
 * @param uid Pointer to card UID (4 bytes)
 * @return true if card added successfully, false if database is full or card already exists
 */
bool DB_AddCard(uint8_t *uid) {
    // Check if card already exists
    if (DB_IsCardRegistered(uid)) {
        return false;  // Card already registered
    }

    // Check if database is full
    if (card_count >= MAX_TRUSTED_CARDS) {
        return false;  // Database full
    }

    // Add card to database
    memcpy(trusted_cards[card_count], uid, 4);
    card_count++;

    // Save to Flash
    if (DB_SaveToFlash() == HAL_OK) {
        return true;
    }

    // If Flash write failed, rollback
    card_count--;
    memset(trusted_cards[card_count], 0, 4);
    return false;
}

/**
 * @brief Remove card from database
 * @param uid Pointer to card UID (4 bytes)
 * @return true if card removed successfully, false if card not found
 */
bool DB_RemoveCard(uint8_t *uid) {
    int found_index = -1;

    // Find card index
    for (int i = 0; i < card_count; i++) {
        if (memcmp(uid, trusted_cards[i], 4) == 0) {
            found_index = i;
            break;
        }
    }

    // Card not found
    if (found_index == -1) {
        return false;
    }

    // Shift cards to remove gap
    for (int i = found_index; i < card_count - 1; i++) {
        memcpy(trusted_cards[i], trusted_cards[i + 1], 4);
    }

    // Clear last card
    card_count--;
    memset(trusted_cards[card_count], 0, 4);

    // Save to Flash
    if (DB_SaveToFlash() == HAL_OK) {
        return true;
    }

    // If Flash write failed, this is critical - data may be inconsistent
    // In production, you might want to retry or handle this differently
    return false;
}

/**
 * @brief Get number of registered cards
 * @return Number of cards in database
 */
uint8_t DB_GetCardCount(void) {
    return card_count;
}

/**
 * @brief Clear all cards from database
 * @return true if successful
 */
bool DB_ClearAll(void) {
    // Clear RAM
    memset(trusted_cards, 0, sizeof(trusted_cards));
    card_count = 0;

    // Save to Flash
    if (DB_SaveToFlash() == HAL_OK) {
        return true;
    }

    return false;
}

/**
 * @brief Get card UID by index
 * @param index Card index (0 to card_count-1)
 * @param uid Buffer to store UID (4 bytes)
 * @return true if successful, false if index out of range
 */
bool DB_GetCardByIndex(uint8_t index, uint8_t *uid) {
    if (index >= card_count) {
        return false;
    }

    memcpy(uid, trusted_cards[index], 4);
    return true;
}
