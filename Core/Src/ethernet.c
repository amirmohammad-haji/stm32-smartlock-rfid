/*
* ethernet.c
*
* ENC28J60 Ethernet Controller Driver
* Complete UDP/IP Stack Implementation with RECEIVE support
*/

#include "ethernet.h"
#include "spi.h"
#include "stm32f1xx_hal.h"
#include <string.h>
#include <stdio.h>

// ============================================================================
// ENC28J60 Register Definitions
// ============================================================================
// Control Registers
#define ENC28J60_ERDPTL 0x00
#define ENC28J60_ERDPTH 0x01
#define ENC28J60_EWRPTL 0x02
#define ENC28J60_EWRPTH 0x03
#define ENC28J60_ETXSTL 0x04
#define ENC28J60_ETXSTH 0x05
#define ENC28J60_ETXNDL 0x06
#define ENC28J60_ETXNDH 0x07
#define ENC28J60_ERXSTL 0x08
#define ENC28J60_ERXSTH 0x09
#define ENC28J60_ERXNDL 0x0A
#define ENC28J60_ERXNDH 0x0B
#define ENC28J60_ERXRDPTL 0x0C
#define ENC28J60_ERXRDPTH 0x0D
#define ENC28J60_ERXWRPTL 0x0E
#define ENC28J60_ERXWRPTH 0x0F
#define ENC28J60_EDMASTL 0x10
#define ENC28J60_EDMASTH 0x11
#define ENC28J60_EDMANDL 0x12
#define ENC28J60_EDMANDH 0x13
#define ENC28J60_EDMADSTL 0x14
#define ENC28J60_EDMADSTH 0x15
#define ENC28J60_EDMACSL 0x16
#define ENC28J60_EDMACSH 0x17

// Bank 0 registers
#define ENC28J60_EIE 0x1B
#define ENC28J60_EIR 0x1C
#define ENC28J60_ESTAT 0x1D
#define ENC28J60_ECON2 0x1E
#define ENC28J60_ECON1 0x1F

// Bank 1 registers
#define ENC28J60_EHT0 0x00
#define ENC28J60_EHT1 0x01
#define ENC28J60_EHT2 0x02
#define ENC28J60_EHT3 0x03
#define ENC28J60_EHT4 0x04
#define ENC28J60_EHT5 0x05
#define ENC28J60_EHT6 0x06
#define ENC28J60_EHT7 0x07
#define ENC28J60_EPMM0 0x08
#define ENC28J60_EPMM1 0x09
#define ENC28J60_EPMM2 0x0A
#define ENC28J60_EPMM3 0x0B
#define ENC28J60_EPMM4 0x0C
#define ENC28J60_EPMM5 0x0D
#define ENC28J60_EPMM6 0x0E
#define ENC28J60_EPMM7 0x0F
#define ENC28J60_EPMCSL 0x10
#define ENC28J60_EPMCSH 0x11
#define ENC28J60_EPMOL 0x14
#define ENC28J60_EPMOH 0x15
#define ENC28J60_ERXFCON 0x18
#define ENC28J60_EPKTCNT 0x19

// Bank 2 registers
#define ENC28J60_MACON1 0x00
#define ENC28J60_MACON2 0x01
#define ENC28J60_MACON3 0x02
#define ENC28J60_MACON4 0x03
#define ENC28J60_MABBIPG 0x04
#define ENC28J60_MAIPGL 0x06
#define ENC28J60_MAIPGH 0x07
#define ENC28J60_MACLCON1 0x08
#define ENC28J60_MACLCON2 0x09
#define ENC28J60_MAMXFLL 0x0A
#define ENC28J60_MAMXFLH 0x0B
#define ENC28J60_MICMD 0x12
#define ENC28J60_MIREGADR 0x14
#define ENC28J60_MIWRL 0x16
#define ENC28J60_MIWRH 0x17
#define ENC28J60_MIRDL 0x18
#define ENC28J60_MIRDH 0x19

// Bank 3 registers
#define ENC28J60_MAADR5 0x00
#define ENC28J60_MAADR6 0x01
#define ENC28J60_MAADR3 0x02
#define ENC28J60_MAADR4 0x03
#define ENC28J60_MAADR1 0x04
#define ENC28J60_MAADR2 0x05
#define ENC28J60_EBSTSD 0x06
#define ENC28J60_EBSTCON 0x07
#define ENC28J60_EBSTCSL 0x08
#define ENC28J60_EBSTCSH 0x09
#define ENC28J60_MISTAT 0x0A
#define ENC28J60_EREVID 0x12
#define ENC28J60_ECOCON 0x15
#define ENC28J60_EFLOCON 0x17
#define ENC28J60_EPAUSL 0x18
#define ENC28J60_EPAUSH 0x19

// ENC28J60 Commands
#define ENC28J60_READ_CTRL_REG 0x00
#define ENC28J60_READ_BUF_MEM 0x3A
#define ENC28J60_WRITE_CTRL_REG 0x40
#define ENC28J60_WRITE_BUF_MEM 0x7A
#define ENC28J60_BIT_FIELD_SET 0x80
#define ENC28J60_BIT_FIELD_CLR 0xA0
#define ENC28J60_SOFT_RESET 0xFF

// ECON1 Register Bits
#define ECON1_BSEL0 0x01
#define ECON1_BSEL1 0x02
#define ECON1_RXEN 0x04
#define ECON1_TXRTS 0x08
#define ECON1_CSUMEN 0x10
#define ECON1_DMAST 0x20
#define ECON1_RXRST 0x40
#define ECON1_TXRST 0x80

// EIR Register Bits
#define EIR_RXERIF 0x01
#define EIR_TXERIF 0x02
#define EIR_TXIF 0x08
#define EIR_LINKIF 0x10
#define EIR_DMAIF 0x20
#define EIR_PKTIF 0x40

// ESTAT Register Bits
#define ESTAT_CLKRDY 0x01
#define ESTAT_TXABRT 0x02

// MACON1 Register Bits
#define MACON1_MARXEN 0x01
#define MACON1_PASSALL 0x02
#define MACON1_RXPAUS 0x04
#define MACON1_TXPAUS 0x08

// MACON3 Register Bits
#define MACON3_FULDPX 0x01
#define MACON3_FRMLNEN 0x02
#define MACON3_HFRMEN 0x04
#define MACON3_PHDREN 0x08
#define MACON3_TXCRCEN 0x10
#define MACON3_PADCFG0 0x20
#define MACON3_PADCFG1 0x40
#define MACON3_PADCFG2 0x80

// Buffer boundaries
#define RXSTART_INIT 0x0000
#define RXSTOP_INIT 0x0BFF
#define TXSTART_INIT 0x0C00
#define TXSTOP_INIT 0x11FF
#define MAX_FRAMELEN 1518

// External SPI handle
extern SPI_HandleTypeDef hspi1;

// Current bank selection
static uint8_t enc28j60_current_bank = 0;

// Network configuration
static uint8_t mac_address[6] = {0x00, 0x1A, 0x2B, 0x3C, 0x4D, 0x5E};
static uint8_t ip_address[4] = {192, 168, 137, 100};

// Receive buffer pointer
static uint16_t next_packet_ptr;

// ============================================================================
// Low-Level SPI Functions
// ============================================================================

static void ENC28J60_Select(void) {
    HAL_GPIO_WritePin(ENC_CS_GPIO_Port, ENC_CS_Pin, GPIO_PIN_RESET);
}

static void ENC28J60_Deselect(void) {
    HAL_GPIO_WritePin(ENC_CS_GPIO_Port, ENC_CS_Pin, GPIO_PIN_SET);
}

static void ENC28J60_WriteOp(uint8_t op, uint8_t address, uint8_t data) {
    ENC28J60_Select();
    uint8_t cmd = op | (address & 0x1F);
    HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
    HAL_SPI_Transmit(&hspi1, &data, 1, 100);
    ENC28J60_Deselect();
}

static uint8_t ENC28J60_ReadOp(uint8_t op, uint8_t address) {
    ENC28J60_Select();
    uint8_t cmd = op | (address & 0x1F);
    uint8_t data = 0;
    HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
    // Dummy read for MAC and MII registers
    if (address & 0x80) {
        HAL_SPI_Receive(&hspi1, &data, 1, 100);
    }
    HAL_SPI_Receive(&hspi1, &data, 1, 100);
    ENC28J60_Deselect();
    return data;
}

static void ENC28J60_SetBank(uint8_t address) {
    if ((address & 0x1F) < 0x1B) {
        uint8_t bank = (address >> 5) & 0x03;
        if (bank != enc28j60_current_bank) {
            ENC28J60_WriteOp(ENC28J60_BIT_FIELD_CLR, ENC28J60_ECON1, ECON1_BSEL1 | ECON1_BSEL0);
            ENC28J60_WriteOp(ENC28J60_BIT_FIELD_SET, ENC28J60_ECON1, bank);
            enc28j60_current_bank = bank;
        }
    }
}

static void ENC28J60_WriteReg(uint8_t address, uint8_t data) {
    ENC28J60_SetBank(address);
    ENC28J60_WriteOp(ENC28J60_WRITE_CTRL_REG, address, data);
}

static uint8_t ENC28J60_ReadReg(uint8_t address) {
    ENC28J60_SetBank(address);
    return ENC28J60_ReadOp(ENC28J60_READ_CTRL_REG, address);
}

static void ENC28J60_WriteReg16(uint8_t addressL, uint16_t data) {
    ENC28J60_WriteReg(addressL, data & 0xFF);
    ENC28J60_WriteReg(addressL + 1, data >> 8);
}

static uint16_t ENC28J60_ReadReg16(uint8_t addressL) {
    uint16_t value;
    value = ENC28J60_ReadReg(addressL);
    value |= (ENC28J60_ReadReg(addressL + 1) << 8);
    return value;
}

// Mark as potentially unused to avoid warning if not called
__attribute__((unused))
static void ENC28J60_ReadReg16_Dummy(void) {
    (void)ENC28J60_ReadReg16;
}

static void ENC28J60_WriteBuffer(uint16_t len, uint8_t* data) {
    ENC28J60_Select();
    uint8_t cmd = ENC28J60_WRITE_BUF_MEM;
    HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
    HAL_SPI_Transmit(&hspi1, data, len, 1000);
    ENC28J60_Deselect();
}

static void ENC28J60_ReadBuffer(uint16_t len, uint8_t* data) {
    ENC28J60_Select();
    uint8_t cmd = ENC28J60_READ_BUF_MEM;
    HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
    HAL_SPI_Receive(&hspi1, data, len, 1000);
    ENC28J60_Deselect();
}

// ============================================================================
// Packet Decrement Function (Important for receive!)
// ============================================================================

static void ENC28J60_PacketDecrement(void) {
    ENC28J60_WriteOp(ENC28J60_BIT_FIELD_SET, ENC28J60_ECON2, 0x40);
}

// ============================================================================
// Initialization Functions
// ============================================================================

void Ethernet_Init(void) {
    // Hardware reset
    HAL_GPIO_WritePin(ENC_RST_GPIO_Port, ENC_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(ENC_RST_GPIO_Port, ENC_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(100);

    // Deselect chip
    ENC28J60_Deselect();

    // Soft reset
    ENC28J60_Select();
    uint8_t cmd = ENC28J60_SOFT_RESET;
    HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
    ENC28J60_Deselect();
    HAL_Delay(50);

    // Wait for clock to be ready
    while (!(ENC28J60_ReadReg(ENC28J60_ESTAT) & ESTAT_CLKRDY));

    // Initialize receive buffer
    next_packet_ptr = RXSTART_INIT;
    ENC28J60_WriteReg16(ENC28J60_ERXSTL, RXSTART_INIT);
    ENC28J60_WriteReg16(ENC28J60_ERXRDPTL, RXSTART_INIT);
    ENC28J60_WriteReg16(ENC28J60_ERXNDL, RXSTOP_INIT);

    // Initialize transmit buffer
    ENC28J60_WriteReg16(ENC28J60_ETXSTL, TXSTART_INIT);
    ENC28J60_WriteReg16(ENC28J60_ETXNDL, TXSTOP_INIT);

    // Configure receive filters (accept all packets)
    ENC28J60_WriteReg(ENC28J60_ERXFCON | 0x20, 0x00);

    // Configure MAC
    ENC28J60_WriteReg(ENC28J60_MACON1 | 0x40, MACON1_MARXEN | MACON1_TXPAUS | MACON1_RXPAUS);
    ENC28J60_WriteReg(ENC28J60_MACON2 | 0x40, 0x00);
    ENC28J60_WriteOp(ENC28J60_BIT_FIELD_SET, ENC28J60_MACON3 | 0x40,
                     MACON3_PADCFG0 | MACON3_TXCRCEN | MACON3_FRMLNEN);

    // Set maximum frame length
    ENC28J60_WriteReg16(ENC28J60_MAMXFLL | 0x40, MAX_FRAMELEN);

    // Configure inter-packet gap
    ENC28J60_WriteReg(ENC28J60_MABBIPG | 0x40, 0x12);
    ENC28J60_WriteReg(ENC28J60_MAIPGL | 0x40, 0x12);
    ENC28J60_WriteReg(ENC28J60_MAIPGH | 0x40, 0x0C);

    // Set MAC address
    ENC28J60_WriteReg(ENC28J60_MAADR5 | 0x60, mac_address[0]);
    ENC28J60_WriteReg(ENC28J60_MAADR6 | 0x60, mac_address[1]);
    ENC28J60_WriteReg(ENC28J60_MAADR3 | 0x60, mac_address[2]);
    ENC28J60_WriteReg(ENC28J60_MAADR4 | 0x60, mac_address[3]);
    ENC28J60_WriteReg(ENC28J60_MAADR1 | 0x60, mac_address[4]);
    ENC28J60_WriteReg(ENC28J60_MAADR2 | 0x60, mac_address[5]);

    // Enable packet reception
    ENC28J60_WriteOp(ENC28J60_BIT_FIELD_SET, ENC28J60_ECON1, ECON1_RXEN);
}

// ============================================================================
// IP Parsing Helper Function
// ============================================================================


static bool Parse_IP_String(const char *ip_str, uint8_t *ip_bytes) {
    int octet = 0;
    int value = 0;

    if (!ip_str) return false;

    for (int i = 0; ip_str[i] != '\0' && octet < 4; i++) {
        if (ip_str[i] >= '0' && ip_str[i] <= '9') {
            value = value * 10 + (ip_str[i] - '0');
        } else if (ip_str[i] == '.') {
            if (value > 255) return false;
            ip_bytes[octet++] = (uint8_t)value;
            value = 0;
        } else {
            return false;
        }
    }

    if (value > 255 || octet != 3) return false;
    ip_bytes[octet] = (uint8_t)value;

    return true;
}

// ============================================================================
// Packet Transmission Functions
// ============================================================================

static uint16_t IP_Checksum(uint8_t* data, uint16_t len) {
    uint32_t sum = 0;
    uint16_t i;
    for (i = 0; i < len; i += 2) {
        sum += (data[i] << 8) | data[i + 1];
    }
    while (sum >> 16) {
        sum = (sum & 0xFFFF) + (sum >> 16);
    }
    return ~sum;
}

void Ethernet_Send(const char *dest_ip, uint16_t dest_port, const char *msg) {
    uint16_t len = strlen(msg);
    uint8_t packet[512];
    uint16_t packet_len = 0;

    // Ethernet header (14 bytes)
    // Destination MAC (broadcast for simplicity)
    packet[0] = 0xFF; packet[1] = 0xFF; packet[2] = 0xFF;
    packet[3] = 0xFF; packet[4] = 0xFF; packet[5] = 0xFF;
    // Source MAC
    memcpy(&packet[6], mac_address, 6);
    // EtherType (0x0800 = IPv4)
    packet[12] = 0x08; packet[13] = 0x00;
    packet_len = 14;

    // IP header (20 bytes)
    uint16_t ip_start = packet_len;
    packet[packet_len++] = 0x45; // Version & IHL
    packet[packet_len++] = 0x00; // DSCP & ECN
    uint16_t total_len = 20 + 8 + len; // IP + UDP + Data
    packet[packet_len++] = total_len >> 8;
    packet[packet_len++] = total_len & 0xFF;
    packet[packet_len++] = 0x00; packet[packet_len++] = 0x01; // ID
    packet[packet_len++] = 0x00; packet[packet_len++] = 0x00; // Flags & Fragment
    packet[packet_len++] = 0x40; // TTL
    packet[packet_len++] = 0x11; // Protocol (17 = UDP)
    packet[packet_len++] = 0x00; packet[packet_len++] = 0x00; // Checksum (temp)
    memcpy(&packet[packet_len], ip_address, 4); packet_len += 4; // Source IP

    uint8_t dest_ip_bytes[4];
    if (!Parse_IP_String(dest_ip, dest_ip_bytes)) {
        dest_ip_bytes[0] = 192;
        dest_ip_bytes[1] = 168;
        dest_ip_bytes[2] = 137;
        dest_ip_bytes[3] = 1;
    }
    memcpy(&packet[packet_len], dest_ip_bytes, 4);
    packet_len += 4;

    // Calculate IP checksum
    uint16_t ip_checksum = IP_Checksum(&packet[ip_start], 20);
    packet[ip_start + 10] = ip_checksum >> 8;
    packet[ip_start + 11] = ip_checksum & 0xFF;

    // UDP header (8 bytes)
    packet[packet_len++] = 0x1F; packet[packet_len++] = 0x90; // Source port (8080)
    packet[packet_len++] = dest_port >> 8;
    packet[packet_len++] = dest_port & 0xFF;
    uint16_t udp_len = 8 + len;
    packet[packet_len++] = udp_len >> 8;
    packet[packet_len++] = udp_len & 0xFF;
    packet[packet_len++] = 0x00; packet[packet_len++] = 0x00; // Checksum (optional)

    // Data
    memcpy(&packet[packet_len], msg, len);
    packet_len += len;

    // Send packet
    ENC28J60_WriteReg16(ENC28J60_EWRPTL, TXSTART_INIT);
    ENC28J60_WriteReg16(ENC28J60_ETXNDL, TXSTART_INIT + packet_len);

    // Write control byte
    uint8_t control = 0x00;
    ENC28J60_WriteBuffer(1, &control);

    // Write packet
    ENC28J60_WriteBuffer(packet_len, packet);

    // Start transmission
    ENC28J60_WriteOp(ENC28J60_BIT_FIELD_SET, ENC28J60_ECON1, ECON1_TXRTS);

    // Wait for transmission to complete
    while (ENC28J60_ReadReg(ENC28J60_ECON1) & ECON1_TXRTS);
}

// ============================================================================
// Packet Reception Functions - COMPLETE IMPLEMENTATION
// ============================================================================

/**
 * @brief Receive and parse UDP packet
 * @param buffer Buffer to store received data (payload only)
 * @param buffer_size Maximum buffer size
 * @return true if UDP packet received and parsed successfully
 */
bool Ethernet_Receive(char *buffer, uint16_t buffer_size) {
    uint8_t pkt_cnt = ENC28J60_ReadReg(ENC28J60_EPKTCNT | 0x20);

    if (pkt_cnt == 0) {
        return false; // No packets available
    }

    // Packet structure in RX buffer:
    // [Next Packet Pointer (2 bytes)]
    // [Receive Status Vector (4 bytes)]
    // [Ethernet Frame]

    uint8_t header[6];
    uint16_t current_packet_ptr;
    uint16_t packet_len;

    // Set read pointer to start of packet
    current_packet_ptr = next_packet_ptr;
    ENC28J60_WriteReg16(ENC28J60_ERDPTL, current_packet_ptr);

    // Read next packet pointer and packet length from receive status
    ENC28J60_ReadBuffer(6, header);

    // Extract next packet pointer (little-endian)
    next_packet_ptr = header[0] | (header[1] << 8);

    // Extract packet length (bytes 2-3 of header, little-endian)
    packet_len = header[2] | (header[3] << 8);

    // Validate packet length
    if (packet_len > MAX_FRAMELEN || packet_len < 60) {
        // Invalid packet, skip it
        goto cleanup;
    }

    // Read the Ethernet frame
    uint8_t frame[MAX_FRAMELEN];
    ENC28J60_ReadBuffer(packet_len, frame);

    // Parse Ethernet header (14 bytes)
    // [Dest MAC (6)] [Src MAC (6)] [EtherType (2)]

    uint16_t ethertype = (frame[12] << 8) | frame[13];

    // Check if it's IPv4 (0x0800)
    if (ethertype != 0x0800) {
        goto cleanup; // Not IPv4, skip
    }

    // Parse IP header (starts at byte 14)
    uint8_t *ip_header = &frame[14];

    // Check IP version (should be 4)
    if ((ip_header[0] >> 4) != 4) {
        goto cleanup; // Not IPv4
    }

    // Get IP header length (in 32-bit words)
    uint8_t ip_header_len = (ip_header[0] & 0x0F) * 4;

    // Get protocol (byte 9 of IP header)
    uint8_t protocol = ip_header[9];

    // Check if it's UDP (17)
    if (protocol != 17) {
        goto cleanup; // Not UDP
    }

    // Get destination IP (bytes 16-19 of IP header)
    uint8_t *dest_ip = &ip_header[16];

    // Check if packet is for us (compare with our IP)
    if (memcmp(dest_ip, ip_address, 4) != 0) {
        // Also check for broadcast (255.255.255.255)
        uint8_t broadcast[4] = {255, 255, 255, 255};
        if (memcmp(dest_ip, broadcast, 4) != 0) {
            goto cleanup; // Not for us
        }
    }

    // Parse UDP header (starts after IP header)
    uint8_t *udp_header = &frame[14 + ip_header_len];

    // Get UDP destination port (bytes 2-3)
    uint16_t dest_port = (udp_header[2] << 8) | udp_header[3];

    // Get UDP length (bytes 4-5)
    uint16_t udp_len = (udp_header[4] << 8) | udp_header[5];

    // Check if it's for our port (8080)
    if (dest_port != 8080) {
        goto cleanup; // Not for our port
    }

    // Calculate payload length (UDP length - 8 byte header)
    uint16_t payload_len = udp_len - 8;

    // Check if payload fits in buffer
    if (payload_len >= buffer_size) {
        payload_len = buffer_size - 1; // Truncate if needed
    }

    // Copy UDP payload to buffer
    memcpy(buffer, &udp_header[8], payload_len);
    buffer[payload_len] = '\0'; // Null-terminate

    // Update ERXRDPT to point to next packet
    // Important: ERXRDPT must not equal ERXND
    uint16_t new_rxrdpt = next_packet_ptr - 1;
    if (new_rxrdpt > RXSTOP_INIT || new_rxrdpt < RXSTART_INIT) {
        new_rxrdpt = RXSTOP_INIT;
    }
    ENC28J60_WriteReg16(ENC28J60_ERXRDPTL, new_rxrdpt);

    // Decrement packet counter
    ENC28J60_PacketDecrement();

    return true; // Success!

cleanup:
    // Update ERXRDPT to point to next packet
    // Reuse the same pointer calculation logic
    new_rxrdpt = next_packet_ptr - 1;
    if (new_rxrdpt > RXSTOP_INIT || new_rxrdpt < RXSTART_INIT) {
        new_rxrdpt = RXSTOP_INIT;
    }
    ENC28J60_WriteReg16(ENC28J60_ERXRDPTL, new_rxrdpt);

    // Decrement packet counter
    ENC28J60_PacketDecrement();

    return false; // Packet was not valid UDP for us
}
