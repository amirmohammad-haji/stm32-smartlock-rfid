/*
 * rfid_handler.c
 *
 * MFRC522 RFID Reader Driver Implementation
 * SPI Communication with MFRC522 Module
 */

#include "rfid_handler.h"
#include "stm32f1xx_hal.h"
#include "spi.h"
#include <string.h>

// ============================================================================
// MFRC522 Register Definitions
// ============================================================================
#define MFRC522_REG_COMMAND         0x01    // Command register
#define MFRC522_REG_COMM_IEN        0x02    // Interrupt enable register
#define MFRC522_REG_COMM_IRQ        0x04    // Interrupt request register
#define MFRC522_REG_ERROR           0x06    // Error register
#define MFRC522_REG_STATUS2         0x08    // Status2 register
#define MFRC522_REG_FIFO_DATA       0x09    // FIFO data register
#define MFRC522_REG_FIFO_LEVEL      0x0A    // FIFO level register
#define MFRC522_REG_CONTROL         0x0C    // Control register
#define MFRC522_REG_BIT_FRAMING     0x0D    // Bit framing register
#define MFRC522_REG_MODE            0x11    // Mode register
#define MFRC522_REG_TX_CONTROL      0x14    // Transmit control register
#define MFRC522_REG_TX_ASK          0x15    // Transmit ASK register
#define MFRC522_REG_CRC_RESULT_H    0x21    // CRC result register high
#define MFRC522_REG_CRC_RESULT_L    0x22    // CRC result register low
#define MFRC522_REG_MOD_WIDTH       0x24    // Modulation width register
#define MFRC522_REG_T_MODE          0x2A    // Timer mode register
#define MFRC522_REG_T_PRESCALER     0x2B    // Timer prescaler register
#define MFRC522_REG_T_RELOAD_H      0x2C    // Timer reload high register
#define MFRC522_REG_T_RELOAD_L      0x2D    // Timer reload low register
#define MFRC522_REG_VERSION         0x37    // Version register

// MFRC522 Commands
#define MFRC522_CMD_IDLE            0x00    // No action
#define MFRC522_CMD_MEM             0x01    // Store 25 bytes to internal buffer
#define MFRC522_CMD_CALC_CRC        0x03    // Calculate CRC
#define MFRC522_CMD_TRANSMIT        0x04    // Transmit data
#define MFRC522_CMD_NO_CMD_CHANGE   0x07    // No command change
#define MFRC522_CMD_RECEIVE         0x08    // Receive data
#define MFRC522_CMD_TRANSCEIVE      0x0C    // Transmit and receive data
#define MFRC522_CMD_AUTHENT         0x0E    // Authentication
#define MFRC522_CMD_SOFT_RESET      0x0F    // Soft reset

// PICC Commands (ISO 14443A)
#define PICC_CMD_REQA               0x26    // Request command, Type A
#define PICC_CMD_WUPA               0x52    // Wake-up command
#define PICC_CMD_SEL_CL1            0x93    // Anti-collision/Select, Cascade Level 1
#define PICC_CMD_SEL_CL2            0x95    // Anti-collision/Select, Cascade Level 2
#define PICC_CMD_HLTA               0x50    // Halt command

// Pin definitions (from main.h)
extern SPI_HandleTypeDef hspi2;

// ============================================================================
// Low-Level SPI Functions
// ============================================================================

/**
 * @brief Write a byte to MFRC522 register via SPI
 * @param reg Register address
 * @param value Value to write
 */
static void MFRC522_WriteRegister(uint8_t reg, uint8_t value) {
    uint8_t address = (reg << 1) & 0x7E;  // Address format: 0XXXXXX0

    HAL_GPIO_WritePin(RFID_CS_GPIO_Port, RFID_CS_Pin, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi2, &address, 1, 100);
    HAL_SPI_Transmit(&hspi2, &value, 1, 100);
    HAL_GPIO_WritePin(RFID_CS_GPIO_Port, RFID_CS_Pin, GPIO_PIN_SET);
}

/**
 * @brief Read a byte from MFRC522 register via SPI
 * @param reg Register address
 * @return Register value
 */
static uint8_t MFRC522_ReadRegister(uint8_t reg) {
    uint8_t address = ((reg << 1) & 0x7E) | 0x80;  // Address format: 1XXXXXX0
    uint8_t value = 0;

    HAL_GPIO_WritePin(RFID_CS_GPIO_Port, RFID_CS_Pin, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi2, &address, 1, 100);
    HAL_SPI_Receive(&hspi2, &value, 1, 100);
    HAL_GPIO_WritePin(RFID_CS_GPIO_Port, RFID_CS_Pin, GPIO_PIN_SET);

    return value;
}

/**
 * @brief Set specific bits in a register
 * @param reg Register address
 * @param mask Bit mask to set
 */
static void MFRC522_SetRegisterBits(uint8_t reg, uint8_t mask) {
    uint8_t tmp = MFRC522_ReadRegister(reg);
    MFRC522_WriteRegister(reg, tmp | mask);
}

/**
 * @brief Clear specific bits in a register
 * @param reg Register address
 * @param mask Bit mask to clear
 */
static void MFRC522_ClearRegisterBits(uint8_t reg, uint8_t mask) {
    uint8_t tmp = MFRC522_ReadRegister(reg);
    MFRC522_WriteRegister(reg, tmp & (~mask));
}

// ============================================================================
// MFRC522 Core Functions
// ============================================================================

/**
 * @brief Turn on the antenna
 */
static void MFRC522_AntennaOn(void) {
    uint8_t temp = MFRC522_ReadRegister(MFRC522_REG_TX_CONTROL);
    if (!(temp & 0x03)) {
        MFRC522_SetRegisterBits(MFRC522_REG_TX_CONTROL, 0x03);
    }
}

/**
 * @brief Communicate with PICC (card)
 * @param command Command to send
 * @param sendData Data to transmit
 * @param sendLen Length of data to transmit
 * @param backData Buffer for received data
 * @param backLen Pointer to length of received data
 * @return Status (0 = success)
 */
static uint8_t MFRC522_ToCard(uint8_t command, uint8_t *sendData, uint8_t sendLen,
                               uint8_t *backData, uint16_t *backLen) {
    uint8_t status = 1;
    uint8_t irqEn = 0x00;
    uint8_t waitIRq = 0x00;
    uint8_t lastBits;
    uint8_t n;
    uint16_t i;

    switch (command) {
        case MFRC522_CMD_AUTHENT:
            irqEn = 0x12;
            waitIRq = 0x10;
            break;
        case MFRC522_CMD_TRANSCEIVE:
            irqEn = 0x77;
            waitIRq = 0x30;
            break;
        default:
            break;
    }

    MFRC522_WriteRegister(MFRC522_REG_COMM_IEN, irqEn | 0x80);
    MFRC522_ClearRegisterBits(MFRC522_REG_COMM_IRQ, 0x80);
    MFRC522_SetRegisterBits(MFRC522_REG_FIFO_LEVEL, 0x80);

    MFRC522_WriteRegister(MFRC522_REG_COMMAND, MFRC522_CMD_IDLE);

    // Write data to FIFO
    for (i = 0; i < sendLen; i++) {
        MFRC522_WriteRegister(MFRC522_REG_FIFO_DATA, sendData[i]);
    }

    // Execute command
    MFRC522_WriteRegister(MFRC522_REG_COMMAND, command);

    if (command == MFRC522_CMD_TRANSCEIVE) {
        MFRC522_SetRegisterBits(MFRC522_REG_BIT_FRAMING, 0x80);
    }

    // Wait for completion (timeout: ~25ms)
    i = 2000;
    do {
        n = MFRC522_ReadRegister(MFRC522_REG_COMM_IRQ);
        i--;
    } while ((i != 0) && !(n & 0x01) && !(n & waitIRq));

    MFRC522_ClearRegisterBits(MFRC522_REG_BIT_FRAMING, 0x80);

    if (i != 0) {
        if (!(MFRC522_ReadRegister(MFRC522_REG_ERROR) & 0x1B)) {
            status = 0;

            if (n & irqEn & 0x01) {
                status = 1;
            }

            if (command == MFRC522_CMD_TRANSCEIVE) {
                n = MFRC522_ReadRegister(MFRC522_REG_FIFO_LEVEL);
                lastBits = MFRC522_ReadRegister(MFRC522_REG_CONTROL) & 0x07;

                if (lastBits) {
                    *backLen = (n - 1) * 8 + lastBits;
                } else {
                    *backLen = n * 8;
                }

                if (n == 0) {
                    n = 1;
                }
                if (n > 16) {
                    n = 16;
                }

                // Read data from FIFO
                for (i = 0; i < n; i++) {
                    backData[i] = MFRC522_ReadRegister(MFRC522_REG_FIFO_DATA);
                }
            }
        } else {
            status = 1;
        }
    }

    return status;
}

/**
 * @brief Request card
 * @param reqMode Request mode (0x26 = REQA, 0x52 = WUPA)
 * @param TagType Buffer to store card type (2 bytes)
 * @return Status (0 = success)
 */
static uint8_t MFRC522_Request(uint8_t reqMode, uint8_t *TagType) {
    uint8_t status;
    uint16_t backBits;

    MFRC522_WriteRegister(MFRC522_REG_BIT_FRAMING, 0x07);

    TagType[0] = reqMode;
    status = MFRC522_ToCard(MFRC522_CMD_TRANSCEIVE, TagType, 1, TagType, &backBits);

    if ((status != 0) || (backBits != 0x10)) {
        status = 1;
    }

    return status;
}

/**
 * @brief Anti-collision detection
 * @param serNum Buffer to store card serial number (5 bytes)
 * @return Status (0 = success)
 */
static uint8_t MFRC522_Anticoll(uint8_t *serNum) {
    uint8_t status;
    uint8_t i;
    uint8_t serNumCheck = 0;
    uint16_t unLen;

    MFRC522_WriteRegister(MFRC522_REG_BIT_FRAMING, 0x00);

    serNum[0] = PICC_CMD_SEL_CL1;
    serNum[1] = 0x20;

    status = MFRC522_ToCard(MFRC522_CMD_TRANSCEIVE, serNum, 2, serNum, &unLen);

    if (status == 0) {
        // Check card serial number
        for (i = 0; i < 4; i++) {
            serNumCheck ^= serNum[i];
        }

        if (serNumCheck != serNum[i]) {
            status = 1;
        }
    }

    return status;
}

/**
 * @brief Calculate CRC using MFRC522
 * @param pIndata Input data
 * @param len Data length
 * @param pOutData Output CRC (2 bytes)
 */
static void MFRC522_CalulateCRC(uint8_t *pIndata, uint8_t len, uint8_t *pOutData) {
    uint8_t i, n;

    MFRC522_ClearRegisterBits(MFRC522_REG_COMM_IRQ, 0x04);
    MFRC522_SetRegisterBits(MFRC522_REG_FIFO_LEVEL, 0x80);

    // Write data to FIFO
    for (i = 0; i < len; i++) {
        MFRC522_WriteRegister(MFRC522_REG_FIFO_DATA, *(pIndata + i));
    }

    MFRC522_WriteRegister(MFRC522_REG_COMMAND, MFRC522_CMD_CALC_CRC);

    // Wait for CRC calculation to complete
    i = 0xFF;
    do {
        n = MFRC522_ReadRegister(MFRC522_REG_COMM_IRQ);
        i--;
    } while ((i != 0) && !(n & 0x04));

    // Read CRC result
    pOutData[0] = MFRC522_ReadRegister(MFRC522_REG_CRC_RESULT_L);
    pOutData[1] = MFRC522_ReadRegister(MFRC522_REG_CRC_RESULT_H);
}

// ============================================================================
// Public API Functions
// ============================================================================

/**
 * @brief Initialize MFRC522 module
 */
void RFID_Init(void) {
    // Hardware reset
    HAL_GPIO_WritePin(RFID_RST_GPIO_Port, RFID_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(RFID_RST_GPIO_Port, RFID_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(50);

    // Deselect the chip
    HAL_GPIO_WritePin(RFID_CS_GPIO_Port, RFID_CS_Pin, GPIO_PIN_SET);

    // Soft reset
    MFRC522_WriteRegister(MFRC522_REG_COMMAND, MFRC522_CMD_SOFT_RESET);
    HAL_Delay(50);

    // Timer configuration
    MFRC522_WriteRegister(MFRC522_REG_T_MODE, 0x8D);
    MFRC522_WriteRegister(MFRC522_REG_T_PRESCALER, 0x3E);
    MFRC522_WriteRegister(MFRC522_REG_T_RELOAD_L, 30);
    MFRC522_WriteRegister(MFRC522_REG_T_RELOAD_H, 0);

    // Force 100% ASK modulation
    MFRC522_WriteRegister(MFRC522_REG_TX_ASK, 0x40);

    // Set CRC preset value to 0x6363
    MFRC522_WriteRegister(MFRC522_REG_MODE, 0x3D);

    // Turn on the antenna
    MFRC522_AntennaOn();

    // Read version register for verification
    uint8_t version = MFRC522_ReadRegister(MFRC522_REG_VERSION);

    // Version should be 0x91 or 0x92 for MFRC522
    // Optional: Add error handling here if version is incorrect
}

/**
 * @brief Check for card presence and read UID
 * @param uid Pointer to structure to store UID
 * @return true if card detected and UID read successfully
 */
bool RFID_CheckCard(RFID_UID *uid) {
    uint8_t status;
    uint8_t cardType[2];
    uint8_t serNum[5];

    // Request card
    status = MFRC522_Request(PICC_CMD_REQA, cardType);

    if (status == 0) {
        // Card detected, perform anti-collision
        status = MFRC522_Anticoll(serNum);

        if (status == 0) {
            // Successfully read UID
            memcpy(uid->uidByte, serNum, 4);
            uid->size = 4;

            // Halt the card
            uint8_t haltCmd[4] = {PICC_CMD_HLTA, 0};
            MFRC522_CalulateCRC(haltCmd, 2, &haltCmd[2]);
            uint16_t dummyLen;
            MFRC522_ToCard(MFRC522_CMD_TRANSCEIVE, haltCmd, 4, haltCmd, &dummyLen);

            return true;
        }
    }

    return false;
}

/**
 * @brief Get MFRC522 version (for debugging)
 * @return Version register value
 */
uint8_t RFID_GetVersion(void) {
    return MFRC522_ReadRegister(MFRC522_REG_VERSION);
}
