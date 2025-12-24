# STM32F042G6U6 Wireless Receiver

NRF24L01 wireless receiver ported to STM32F042G6U6 for a compact USB dongle.

## Features

- **Ultra-compact**: STM32F042G6U6 in UFQFPN28 (4x4mm) package
- **Wireless**: NRF24L01 2.4GHz transceiver support
- **Debug**: UART output on PA9/PA10 at 115200 baud
- **Small footprint**: Perfect for tiny USB dongle designs

## Pin Configuration

### NRF24L01 SPI Interface
- **PA4**: NSS/CS (Chip Select)
- **PA5**: SCK (SPI Clock)
- **PA6**: MISO (Master In Slave Out)
- **PA7**: MOSI (Master Out Slave In)
- **PA8**: CE (Chip Enable)

### Debug UART
- **PA9**: UART TX (115200 baud)
- **PA10**: UART RX

## Project Structure

```
STM32F042G6U6_dongle/
├── Inc/
│   ├── stm32f0xx_hal_conf.h    # HAL configuration
│   ├── stm32f0xx_it.h          # Interrupt handlers header
│   ├── nrf_driver.h            # Low-level NRF24L01 driver
│   └── nrf24l01.h              # High-level NRF24L01 API
├── Src/
│   ├── main.c                  # Main application
│   ├── stm32f0xx_hal_msp.c     # HAL MSP initialization
│   ├── stm32f0xx_it.c          # Interrupt service routines
│   ├── system_stm32f0xx.c      # System initialization
│   ├── nrf_driver.c            # NRF24L01 low-level driver
│   ├── nrf24l01.c              # NRF24L01 high-level driver
│   ├── startup_stm32f0x2xx.S   # Startup code
│   ├── syscall.c               # System calls (printf support)
│   └── sysmem.c                # Memory management
├── cmake/
│   ├── gnu-tools-for-stm32.cmake
│   └── vscode_generated.cmake
├── CMakeLists.txt
├── CMakePresets.json
└── stm32f042x6_flash.ld        # Linker script
```

## Setup Instructions

### 1. Install Prerequisites

- **STM32CubeIDE** or **GNU Arm Embedded Toolchain**
- **CMake** (version 3.20 or higher)
- **Ninja** build system
- **STM32CubeF0** HAL library

### 2. Configure STM32Cube Path

The project needs the STM32CubeF0 HAL library. Set the path in one of these ways:

**Option A**: Environment variable
```powershell
$env:STM32_CUBE_F0_PATH = "C:\Path\To\STM32Cube_FW_F0"
```

**Option B**: Edit CMakeLists.txt
Update line ~27 in `CMakeLists.txt`:
```cmake
set(STM32_CUBE_F0_PATH "C:/Your/Path/To/STM32Cube_FW_F0_V1.11.0")
```

Common STM32Cube locations:
- `C:/ST/STM32CubeF0`
- `C:/STM32Cube/Repository/STM32Cube_FW_F0_V1.11.0`
- `C:/Users/<YourName>/STM32Cube/Repository/STM32Cube_FW_F0_V1.11.0`

### 3. Build the Project

```powershell
# Configure (from project root)
cmake --preset Release

# Build
cmake --build build/Release

# Output files will be in build/Release/
# - STM32F042G6U6_dongle.elf
# - STM32F042G6U6_dongle.hex
# - STM32F042G6U6_dongle.bin
```

### 4. Flash the Firmware

Using ST-Link:
```powershell
# Using STM32CubeProgrammer CLI
STM32_Programmer_CLI -c port=SWD -w build/Release/STM32F042G6U6_dongle.hex -v -rst
```

Or use STM32CubeIDE, STM32CubeProgrammer GUI, or openocd.

### 5. Monitor Debug Output

Connect a USB-to-UART adapter to PA9 (TX) and PA10 (RX):
- **Baud rate**: 115200
- **Data bits**: 8
- **Stop bits**: 1
- **Parity**: None

Use PuTTY, TeraTerm, or any serial terminal.

## Code Overview

### main.c
- Initializes STM32 peripherals (SPI, UART, GPIO)
- Configures system clock to 48 MHz (HSI48)
- Initializes NRF24L01 in RX mode
- Continuously monitors for wireless packets
- Outputs received data via UART

### nrf24l01.c/h
High-level API for NRF24L01:
- `nrf24_init()` - Initialize the module
- `nrf24_init_rx()` - Enter receive mode
- `nrf24_init_tx()` - Enter transmit mode
- `nrf24_available()` - Check if data is available
- `nrf24_read()` - Read received data
- `nrf24_send()` - Send data

### nrf_driver.c/h
Low-level SPI communication with NRF24L01:
- Register read/write operations
- Command execution
- CS and CE pin control
- Portable between different MCU platforms

## Porting from Raspberry Pi Pico

This project was ported from the original Pico-based receiver:

**Original**: `x:\MARSVLT\firmware\receiver\`
- Used Pico SDK
- TinyUSB for USB HID
- Pico's default SPI pins

**STM32 Version**: Uses:
- STM32 HAL instead of Pico SDK
- UART debug instead of USB HID (for now)
- Custom pin mapping for PA4-PA7

## Future Enhancements

- [ ] USB HID support (keyboard/mouse emulation)
- [ ] USB CDC (virtual COM port)
- [ ] Low-power modes
- [ ] LED indicators
- [ ] Bidirectional communication
- [ ] Bootloader for firmware updates via USB

## Hardware Considerations

### Minimal BOM for USB Dongle
- STM32F042G6U6 (UFQFPN28)
- NRF24L01+ module or IC
- USB Type-A connector
- 3.3V LDO regulator
- Decoupling capacitors
- Optional: LED indicator on unused GPIO

### PCB Design Tips
- Keep NRF24L01 antenna clear
- Add proper RF grounding
- Place decoupling caps close to IC power pins
- Consider USB ESD protection
- UFQFPN28 requires fine-pitch PCB (0.5mm pitch)

## Troubleshooting

### Build Errors

**"STM32Cube F0 library path not found"**
- Set `STM32_CUBE_F0_PATH` environment variable or edit CMakeLists.txt

**"undefined reference to HAL_..."**
- Verify STM32Cube path is correct
- Check that HAL source files are being found

### Runtime Issues

**No UART output**
- Check PA9/PA10 connections
- Verify UART adapter is 3.3V compatible
- Ensure correct baud rate (115200)

**NRF24L01 not responding**
- Check SPI connections (PA4-PA7)
- Verify CE connection (PA8)
- Check NRF24L01 power supply (3.3V)
- Ensure proper decoupling capacitors

## License

This project is based on the original receiver code and uses STM32 HAL libraries.
- STM32 HAL: Copyright © STMicroelectronics
- Application code: Your license here

## Author

Ported to STM32F042G6U6 for compact USB dongle design.

Original Pico-based receiver: `x:\MARSVLT\firmware\receiver\`
