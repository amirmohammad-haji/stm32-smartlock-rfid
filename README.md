# 🔐 Smart Lock - RFID Access Control System

An intelligent access control system using RFID and STM32F103C8T6 microcontroller

## 🎯 Key Features

- RFID card reading with RC522 module
- Authorized card storage in Flash Memory
- Electromagnetic lock control
- Network communication via Ethernet (ENC28J60)
- Access log transmission to server
- Door status detection sensor

## 🛠️ Hardware Components

- **Microcontroller:** STM32F103C8T6 (Blue Pill)
- **RFID Reader:** MFRC522 (13.56MHz)
- **Ethernet Module:** ENC28J60
- **Relay:** For lock control
- **Door Sensor:** Reed Switch/Magnetic Sensor

## 📌 Pin Mapping

### RFID (SPI2):
- SCK: PB13
- MISO: PB14
- MOSI: PB15
- CS: PB12
- RST: PB11

### Ethernet (SPI1):
- SCK: PA5
- MISO: PA6
- MOSI: PA7
- CS: PA4
- RST: PB0

### Other:
- Relay: PA0
- Door Sensor: PA1
- LED: PC13

## 📦 Project Structure
```
Core/
├── Inc/           # Header files
├── Src/           # Source files
└── Startup/       # Startup files

Drivers/
├── CMSIS/         # CMSIS library
└── STM32F1xx_HAL_Driver/  # HAL drivers
```

## 🔧 Build and Flash Instructions

1. Open the project in STM32CubeIDE
2. Build: `Project > Build All`
3. Flash: `Run > Debug` or use ST-Link

## 🌐 Network Configuration

Device IP: `192.168.137.100`  
Server IP: `192.168.137.1`  
Port: `8080`

## 📖 API Commands

The device receives the following commands via UDP:

- `ADD_CARD:AABBCCDD` - Add new card
- `REMOVE_CARD:AABBCCDD` - Remove card
- `LIST_CARDS` - List all registered cards
- `CLEAR_ALL` - Clear all cards
- `OPEN_DOOR` - Remote door opening
- `GET_STATUS` - Get system status

## 📝 Transmitted Logs

- `CARD:XXXXXXXX-AUTH:1/0` - Card scan report (authorized/unauthorized)
- `DOOR:OPENED/CLOSED` - Door status report

## 🔒 Security Features

- Cards are stored in microcontroller Flash Memory
- Checksum validation for data integrity
- Maximum 10 cards can be registered
- Persistent storage survives power cycles

## 🚀 Getting Started

### Prerequisites

- STM32CubeIDE
- ST-Link debugger/programmer
- Hardware components listed above

### Installation

1. Clone the repository:
```bash
   git clone https://github.com/username/stm32-smartlock-rfid.git
```

2. Open `SmartLock.ioc` in STM32CubeIDE

3. Build the project

4. Flash to your STM32 board

### Configuration

Edit the following in `network_manager.h`:
```c
#define DEST_IP_ADDR "192.168.137.1"  // Server IP
#define DEST_PORT 8080                 // Server Port
```

## 📊 System Architecture
```
┌─────────────┐
│  RFID Card  │
└──────┬──────┘
       │
       ▼
┌─────────────────────────────────────┐
│         STM32F103C8T6               │
│  ┌──────────────────────────────┐  │
│  │   RFID Handler (RC522)       │  │
│  └────────────┬─────────────────┘  │
│               ▼                     │
│  ┌──────────────────────────────┐  │
│  │   Database (Flash Storage)   │  │
│  └────────────┬─────────────────┘  │
│               ▼                     │
│  ┌──────────────────────────────┐  │
│  │   Door System Control        │  │
│  └────────────┬─────────────────┘  │
│               ▼                     │
│  ┌──────────────────────────────┐  │
│  │   Network Manager (Ethernet) │  │
│  └────────────┬─────────────────┘  │
└───────────────┼─────────────────────┘
                ▼
         ┌──────────────┐
         │    Server    │
         └──────────────┘
```

## 🐛 Troubleshooting

### RFID not reading cards
- Check SPI2 connections
- Verify 3.3V power supply
- Ensure RC522 antenna is not damaged

### Network not connecting
- Verify Ethernet cable connection
- Check IP configuration
- Ensure ENC28J60 is properly powered

### Door not opening
- Check relay connections
- Verify relay power supply
- Test door sensor with multimeter

## 📈 Future Improvements

- [ ] Add web interface for card management
- [ ] Implement AES encryption for network communication
- [ ] Add real-time clock (RTC) for timestamped logs
- [ ] Support for multiple door zones
- [ ] Mobile app integration
- [ ] Backup server support

## 🤝 Contributing

Contributions are welcome! Please feel free to submit a Pull Request.

1. Fork the project
2. Create your feature branch (`git checkout -b feature/AmazingFeature`)
3. Commit your changes (`git commit -m 'Add some AmazingFeature'`)
4. Push to the branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

## 👨‍💻 Author

Amirmohammad Hajimohammadyan
- Email:amirmohammadhajiw@gmail.com