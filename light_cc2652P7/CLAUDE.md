# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is a Zigbee 3.0 Light (ZLight) application for the CC2652P7 microcontroller, built on TI's Z-Stack 3.0 and TI-RTOS 7. The device implements an On/Off light with optional Level Control (dimmable), supporting BDB commissioning and Green Power proxy functionality.

**Current Configuration:**
- **CUI (Common User Interface) is DISABLED** - No interactive menu system
- **Touchlink is NOT enabled** - No BDB_TL_INITIATOR or BDB_TL_TARGET defined
- **Device requires button press to join network** - Does not automatically search for networks on first boot

## Build Commands

```bash
# Build the project
cd /home/paolo/workspace/zigbee/ZLight/light_cc2652P7/default
make all

# Clean build
make clean && make all

# Build outputs are in default/:
#   light_cc2652P7.out  - ELF executable
#   light_cc2652P7.hex  - Firmware hex file
#   light_cc2652P7.map  - Symbol/size map
```

**Build Requirements:**
- TI Code Composer Studio 11+
- SimpleLink CC13xx/CC26xx SDK 8.31.0.11
- TI CLANG Compiler 3.2.2 LTS
- Environment variable: `COM_TI_SIMPLELINK_CC13XX_CC26XX_SDK_INSTALL_DIR`

## Architecture

### Source Organization

```
Application/
├── StartUp/
│   ├── main.c              - Entry point, hardware initialization
│   └── zstackstartup.c     - Zigbee Stack startup
├── zcl_app.c               - MAIN APPLICATION: ZCL cluster handlers, light control logic
├── zcl_app.h               - Light device definitions (endpoint 8)
├── zcl_data.c              - ZCL attribute data and defaults
├── Services/               - NV storage, CRC, address services
├── util/                   - Timer utilities, MAC utilities
└── ZStackApi/              - Stack API wrapper (zstackapi.c)

Stack/                      - Linked from TI SDK (not modified directly)
├── af/                     - Application Framework
├── bdb/                    - Base Device Behavior commissioning
├── zdo/                    - Zigbee Device Object
├── nwk/                    - Network layer
├── MAC/                    - 802.15.4 MAC layer
└── ...

default/
├── makefile                - Build script
├── syscfg/                 - Generated SysConfig outputs
│   ├── ti_drivers_config.c/.h
│   ├── ti_zstack_config.c/.h
│   └── ti_radio_config.c/.h
└── *.out, *.hex, *.map     - Build outputs
```

### Key Files to Modify

1. **zcl_app.c** - Primary application logic: cluster callbacks, light control, UI handling
2. **zcl_data.c** - ZCL attribute definitions and default values
3. **zcl_app.h** - Application constants, endpoint definition (LIGHT_EP = 8)
4. **zr_light.syscfg** - Hardware/driver configuration (open in SysConfig editor)

### Runtime Architecture

- **RTOS**: TI-RTOS 7 with task-based scheduling
- **Event Model**: Semaphore-driven events posted to `appSemHandle`
- **Key Events**: `POLL_CONTROL_TIMEOUT_EVT`, `LEVEL_CTRL_EVT`, `END_DEVICE_REJOIN_EVT`, `DISCOVERY_TIMEOUT_EVT`
- **Callbacks**: ZCL cluster handlers registered via `zclGeneral_AppCallbacks_t`

### Conditional Compilation

**Enabled in this build:**
- `ZCL_LEVEL_CTRL` - Dimmable light with level control cluster
- `BDB_REPORTING` - ZCL attribute reporting
- `CUI_DISABLE` - Common User Interface disabled (no menu system)

**Not enabled:**
- `USE_DMM` - Dual-mode (BLE + Zigbee) not configured
- `BDB_TL_INITIATOR` / `BDB_TL_TARGET` - Touchlink not enabled

## Hardware Configuration

- **Board**: LP_CC1352P7_4 LaunchPad
- **LED**: CONFIG_LED_RED - Light state indicator
- **Button**: CONFIG_BTN_LEFT - User input
- **NVS**: Internal flash at 0xAA000 (16KB)
- **Bootloader**: Enabled with backdoor on Pin 15 (Active Low)
- **LD2410**: used for occupancy cluster

## Startup and Commissioning Behavior

### Initial Boot (zcl_app.c:771-773)
On first power-up, the device calls `Zstackapi_bdbStartCommissioningReq()` with `commissioning_mode = 0` (BDB_COMMISSIONING_INITIALIZATION):
- Attempts to restore previous network configuration from NV memory
- If previously connected: attempts automatic rejoin to stored network
- If never connected: **remains idle, waiting for user action**

### Joining a Network
The device does **NOT** automatically search for networks on first boot. Network joining requires:

**Button Press (CONFIG_BTN_LEFT)**: Triggers commissioning with modes:
- `BDB_COMMISSIONING_MODE_NWK_STEERING` - Search and join open network
- `BDB_COMMISSIONING_MODE_FINDING_BINDING` - Automatic binding with other devices

See `zcl_app.c:2805-2808` and `zcl_app.c:724` for implementation.

### Commissioning Callbacks (zcl_app.c:1730-1796)
Status updates are handled in `zclSampleLight_ProcessCommissioningStatus()`:
- `BDB_COMMISSIONING_INITIALIZATION` - Startup complete, restored from NV if applicable
- `BDB_COMMISSIONING_NWK_STEERING` - Network join attempt result
- `BDB_COMMISSIONING_FINDING_BINDING` - Binding process result
- `BDB_COMMISSIONING_PARENT_LOST` - (End devices only) Parent connection lost

## Code Patterns

### Callback Registration Pattern
```c
static zclGeneral_AppCallbacks_t zclLight_CmdCallbacks = {
    zclLight_OnOffCB,       // On/Off cluster callback
    zclLight_LevelControlCB // Level control callback
};
zclGeneral_RegisterCmdCallbacks(LIGHT_EP, &zclLight_CmdCallbacks);
```

### Clock-Based Timer Pattern
```c
ClockP_Params clkParams;
ClockP_Params_init(&clkParams);
clkParams.period = 0;
clkParams.startFlag = FALSE;
ClockP_construct(&levelCtrlClkStruct, levelCtrlClkCallback, 0, &clkParams);
```

### Event Posting Pattern
```c
appServiceTaskEvents |= EVENT_FLAG;
Semaphore_post(appSemHandle);
```

## ⚠️ Critical Implementation Rules

### 1. Interrupt Safety - NEVER Call These from ISR/Callbacks

**Button callbacks run in interrupt context!** The following functions **WILL CRASH** if called from button callbacks or any ISR:

❌ **NEVER call from interrupt context:**
- `uart2_printf()` - Uses dynamic allocation, causes crash
- `Zstackapi_*()` functions - Stack API calls must be from main loop only
- Any function that allocates memory or uses complex operations

✅ **ALWAYS use event posting pattern instead:**
```c
// ❌ WRONG - Will crash!
static void buttonCallback(Button_Handle handle, Button_EventMask events) {
    uart2_printf("Button pressed\n");  // CRASH!
    Zstackapi_bdbStartCommissioningReq(...);  // CRASH!
}

// ✅ CORRECT - Post event to main loop
static void buttonCallback(Button_Handle handle, Button_EventMask events) {
    appServiceTaskEvents |= SAMPLEAPP_BUTTON_CLICK_EVT;
    Semaphore_post(appSemHandle);
}

// Then handle in main loop:
if (appServiceTaskEvents & SAMPLEAPP_BUTTON_CLICK_EVT) {
    appServiceTaskEvents &= ~SAMPLEAPP_BUTTON_CLICK_EVT;
    Zstackapi_bdbStartCommissioningReq(...);  // OK here!
}
```

### 2. Reserved Event Values - DO NOT USE

**CRITICAL:** Some event bit values are reserved by the Z-Stack internally!

❌ **NEVER use these values for application events:**
- `0x8000` - **RESERVED BY STACK** - Will cause spurious events and unpredictable behavior
- Any value ≥ 0x8000 that conflicts with internal stack usage

✅ **Safe event value ranges:**
- Use bit positions 0-15 (values 0x0001 through 0x4000)
- Or use higher bits (0x00010000, 0x00020000, etc.) if appServiceTaskEvents is uint32_t

**Current event allocation (zcl_app.h):**
- 0x0001-0x0080: Core system events
- 0x0100-0x0400: Application button events
- 0x0800-0x1000: Power test events (if enabled)
- **AVOID 0x8000 and above** - Reserved by stack

### 3. Timer Callbacks - NEVER Send ZCL Messages Directly

**CRITICAL:** Timer callbacks (UtilTimer callbacks) execute in interrupt context!

❌ **NEVER call these from timer callbacks:**
- `zcl_SendReportCmd()` - Will cause system crash
- `zcl_SendCommand()` - Will cause system crash
- Any ZCL message sending function
- `Zstackapi_*()` functions
- `uart2_printf()` (uses malloc)

✅ **ALWAYS use event-based pattern for timer callbacks:**

```c
// ❌ WRONG - Timer callback sending ZCL message directly (CRASH!)
static void myTimerCallback(UArg a0) {
    (void)a0;
    zclSampleLight_SendAttributeReports();  // CRASH!
}

// ✅ CORRECT - Timer callback posts event to main loop
static void myTimerCallback(UArg a0) {
    (void)a0;
    appServiceTaskEvents |= SAMPLEAPP_SEND_REPORTS_EVT;
    Semaphore_post(appSemHandle);
}

// Then handle in main loop (zcl_app.c main event loop):
if (appServiceTaskEvents & SAMPLEAPP_SEND_REPORTS_EVT) {
    zclSampleLight_SendAttributeReports();  // OK here!
    appServiceTaskEvents &= ~SAMPLEAPP_SEND_REPORTS_EVT;
}
```

**Implementation steps:**
1. Define event in zcl_app.h (e.g., `#define SAMPLEAPP_SEND_REPORTS_EVT 0x2000`)
2. Timer callback sets event flag and posts semaphore
3. Main loop checks event and calls the actual function
4. Main loop clears event flag

**Example timer callback implementations:**
- See `zclSampleLight_processDiscoveryTimeoutCallback` (zcl_app.c:949-956)
- See `zclSampleLight_processRetrySteeringTimeoutCallback` (zcl_app.c:967-974)

### 4. Conditional Compilation Blocks

**CRITICAL:** `USE_DMM` and `BLE_START` are **NOT defined** in this build!

Any code inside these blocks is **NEVER EXECUTED:**
```c
#if defined(USE_DMM) && defined(BLE_START)
    // This code is ALWAYS FALSE - never runs!
#endif
```

**When adding new event handlers:**
- Place them **OUTSIDE** of `#if defined(USE_DMM) && defined(BLE_START)` blocks
- Typically add after line ~1261 in zcl_app.c (after `#endif // defined(USE_DMM) && defined(BLE_START)`)
- Before `#ifdef ZCL_LEVEL_CTRL` block

**Safe location for new event handlers:**
```c
#endif // defined(USE_DMM) && defined(BLE_START)

// ✅ Add new event handlers here - they will always execute
if (appServiceTaskEvents & SAMPLEAPP_MY_NEW_EVT) {
    // Your code here
}

#ifdef ZCL_LEVEL_CTRL
```

## Button Control Features

### Button Events
The application uses TI's Button driver with the following events:
- **Button_EV_CLICKED (0x01)** - Short press (network join/commissioning)
- **Button_EV_LONGCLICKED (0x02)** - Long press (~2-3 seconds, factory reset)
- **Button_EV_PRESSED (0x04)** - Button pressed down
- **Button_EV_RELEASED (0x08)** - Button released

### Implemented Functionality

**Short Press (CONFIG_BTN_LEFT):**
- Event: `SAMPLEAPP_BUTTON_CLICK_EVT` (zcl_app.h:84)
- Action: Start BDB commissioning (join network)
- Handler: zcl_app.c:1264-1273

**Long Press (CONFIG_BTN_LEFT, hold 2-3 seconds):**
- Event: `SAMPLEAPP_BUTTON_HOLD_EVT` (zcl_app.h:83)
- Action: Factory reset + leave network + system reset
- Handler: zcl_app.c:1275-1283
- Sequence:
  1. Calls `Zstackapi_bdbResetLocalActionReq()` to leave network
  2. Starts 2-second timer (`SystemResetClkStruct`)
  3. Timer callback executes `SysCtrlSystemReset()` for device reset

### Button Implementation Files
- **Callback**: zcl_app.c:2857-2867 (`zclSampleLight_buttonCallback`)
- **Event Processing**: zcl_app.c:2872-2887 (`zclSampleLight_processKey`)
- **Event Handlers**: zcl_app.c:1264-1283
- **Reset Timer**: zcl_app.c:910-914 (initialization), 1000-1005 (callback)

## LD2410 and occupancy cluster

### comunications from device and LD2410
* it use the UART CONFIG_UART2_1
* baudrate is 256000
* a new task is created to handle the read buffer

### Support Functions
#### LD2410_findNextMessage()
Finds the frame header (data or command)
Extracts the message length
Checks the footer
Extracts the complete message
Updates rxReadIndex to skip the processed message
Returns true if a valid message is found
#### LD2410_determineMessageType()
Distinguishes between data frames and command frames
For data frames, checks the data type byte
Returns the message type:
LD2410_MSG_BASIC_DATA: Basic data (0x02)
LD2410_MSG_ENGINEERING_DATA: Engineering data (0x01)
LD2410_MSG_COMMAND_ACK: Command ACK
LD2410_MSG_UNKNOWN: Unknown type
Message Handler Messages
#### LD2410_handleBasicDataMessage()
Validates message structure (header, tail, checksum)
Extracts target data
Updates Zigbee occupancy attributes
Calls attribute update functions directly
#### LD2410_handleEngineeringDataMessage()
TODO: Implement for engineering mode data
#### LD2410_handleCommandAckMessage()
TODO: Implement for command ACKs
### Advantages of the New Architecture
1. **Separation of Responsibilities**:
    - Interrupt: Copy data only
    - Task: All processing

2. Full Processing:
    - Processes ALL available messages in a loop
    - Does not lose messages if multiple messages arrive
3. Modular and Extensible:
    - Easy to add new message types
    - Each type has its own dedicated handler
4. Thread-Safe:
    - LD2410_getTargetData() returns a copy, not a pointer
    - No problem of competition

## Common Errors to Avoid

### Hardware Configuration
- When debugging device blocking/unresponsiveness issues in Zigbee applications, check interrupt-context dependent hardware initialization functions like `rfDriverCallbackAntennaSwitching` which may not be correctly setting required hardware switches (e.g., PA switch for CC2652P7)
- The `rfDriverCallbackAntennaSwitching` function for CC2652P7 is critical for proper device operation and must correctly configure the PA (Power Amplifier) switch on DIO29 - improper configuration causes device blocking and unresponsiveness
- For CC2652P7 Zigbee module (RF-BM-2652P7), the antenna PA switch control must be properly implemented in `rfDriverCallbackAntennaSwitching` using the configured DIO pins to prevent device hang/blocking

### Code Organization and Debugging
- After debugging and resolving blocking/interrupt-related issues in embedded Zigbee applications, always remove temporary debug logging (`uart2_printf` statements) from production code to avoid potential ISR/callback context violations

## Project Conventions

### Code Modularization
- Large monolithic application files (like the original 3000-line zcl_app.c for Zigbee Light applications) benefit from modularization by extracting related functionality into separate compilation units: `zcl_app_network.c`, `zcl_app_clusters.c`, `zcl_app_ui.c`, `zcl_app_reporting.c`, `zcl_app_uart.c` with a shared internal header (`zcl_app_internal.h`) for cross-module declarations
- When converting a monolithic C file into modules, static storage class declarations must be removed from variables and functions that need to be shared across translation units, and appropriate extern declarations added to a shared internal header file
- Zigbee application modularity pattern: separate cluster handlers (ZCL command processing) from network management (BDB commissioning), from UI layer (button/LED), from reporting logic, and from UART utilities to enable independent testing and maintenance
