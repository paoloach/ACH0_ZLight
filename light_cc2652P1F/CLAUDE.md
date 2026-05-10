# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Zigbee smart light application for TI CC2652P1FSIP (Cortex-M4) using TI SimpleLink CC13xx/CC26xx SDK 8.32.00.07. The device operates as a Zigbee Router with on/off and level control capabilities, plus an integrated HLK-LD2410C human presence detection sensor.

## Build System

**IDE**: TI Code Composer Studio (CCS) with managed makefile build
**Compiler**: TICLANG 3.2.2.LTS (ARM Clang)

Build from command line:
```bash
cd default && make -j all
```

Clean build:
```bash
cd default && make clean && make -j all
```

Output artifacts in `default/`:
- `light_cc2652P1F.out` - ELF executable
- `light_cc2652P1F.hex` - Intel HEX for flashing

## Hardware Configuration

Configured via SysConfig (`zr_light.syscfg`):
- **CONFIG_UART2_LOG** (UART1): Debug logging, TX-only
- **CONFIG_UART2_LD2410** (UART0): LD2410 sensor at 256000 baud
- **CONFIG_BTN_LEFT**: Commissioning button (boosterpack.13)
- **CONFIG_LED_RED/GREEN**: Status LEDs (boosterpack.25/24)
- **CONFIG_LED_LIGHT**: PWM dimmable output (GPTM0, boosterpack.29)
- **Zigbee**: Channel 15 primary, 2 dBm TX power, Router mode

## Debuging
Se servono maggiori informazioni sul flusso, usa i log mediante UART con le funzioni in light_cc2652P1F/Application/zcl_app_uart.h

## Architecture

### Source Files

Most source files are **linked resources** from the SDK at:
`COM_TI_SIMPLELINK_CC13XX_CC26XX_SDK_INSTALL_DIR/source/ti/zstack/`

Key application files (linked from SDK `apps/light/`):
- `zcl_samplelight.c/h` - Main application logic, event loop, ZCL callbacks
- `zcl_samplelight_data.c` - Endpoint/cluster/attribute definitions

Generated files in `default/syscfg/`:
- `ti_drivers_config.c/h` - Driver initialization from SysConfig
- `ti_zstack_config.c/h` - Z-Stack configuration

### Z-Stack Event Flow

1. Z-Stack runs in `ZStackTask` (see `Stack/ZStackTask/`)
2. Application callbacks defined in `zcl_samplelight.c`
3. Events posted via OSAL port layer (`Stack/osal_port/`)
4. ZCL cluster commands handled through registered callbacks

### LD2410 Presence Sensor

Task-based driver architecture (see `doc/LD2410_Task_Architecture.md`):
- UART interrupt copies data to circular buffer, posts semaphore
- Dedicated processing task parses complete messages
- Message types: basic data (0x02), engineering data (0x01), command ACK
- Updates Zigbee occupancy attributes directly from processing task

Key files (custom, not SDK-linked):
- `zcl_app_ld2410.c/h` - LD2410 driver implementation
- `zcl_app.c` - Custom application extensions

## Key Defines

From `Stack/Config/f8wrouter.opts` and build configuration:
- `ZSTACK_SECURITY` - Security enabled
- `ZCL_ON_OFF`, `ZCL_LEVEL_CTRL` - Lighting clusters
- `BDB_REPORTING` - Attribute reporting
- `RTR_NWK` - Router network role
- `NV_RESTORE`, `NV_INIT` - Non-volatile storage

## Commissioning

- Press BTN-1 to start Finding & Binding (180s identify window)
- Serial console provides network commissioning menu
- LED status reflects light on/off state

## Documentation

- `doc/Z-Stack ZCL API.md` - ZCL API reference
- `doc/HLK-LD2410C Serial communication protocol V1.07.md` - Sensor protocol
- `doc/LD2410_Task_Architecture.md` - LD2410 driver design (Italian)
