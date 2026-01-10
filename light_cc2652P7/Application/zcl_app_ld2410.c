/**************************************************************************************************
  Filename:       zcl_app_ld2410.c
  Description:    HLK-LD2410C radar sensor driver implementation

  Copyright 2026 Texas Instruments Incorporated. All rights reserved.

  IMPORTANT: Your use of this Software is limited to those specific rights
  granted under the terms of a software license agreement between the user
  who downloaded the software, his/her employer (which must be your employer)
  and Texas Instruments Incorporated (the "License").
**************************************************************************************************/

/*********************************************************************
 * INCLUDES
 */
#include "zcl_app_ld2410.h"
#include "zcl_app.h"
#include "zcl_app_internal.h"
#include "zcl_app_uart.h"
#include <ti/drivers/UART2.h>
#include <ti/sysbios/knl/Semaphore.h>
#include "ti_drivers_config.h"
#include <string.h>

/*********************************************************************
 * MACROS
 */

/*********************************************************************
 * CONSTANTS
 */

/*********************************************************************
 * TYPEDEFS
 */

// Parser state machine states
typedef enum {
    PARSER_IDLE = 0,
    PARSER_SEEK_HEADER,
    PARSER_READ_LENGTH_LSB,
    PARSER_READ_LENGTH_MSB,
    PARSER_READ_DATA,
    PARSER_VERIFY_FOOTER
} ParserState_t;

/*********************************************************************
 * GLOBAL VARIABLES
 */

/*********************************************************************
 * LOCAL VARIABLES
 */

// UART handle for LD2410
static UART2_Handle ld2410Handle = NULL;

// UART async read buffer (for callback mode)
static uint8_t uartRxBuffer[32];

// Circular buffer for incoming UART data
static uint8_t rxCircularBuffer[LD2410_RX_BUFFER_SIZE];
static volatile uint16_t rxWriteIndex = 0;
static uint16_t rxReadIndex = 0;

// Parser state
static ParserState_t parserState = PARSER_IDLE;
static uint8_t frameBuffer[LD2410_MAX_FRAME_SIZE];
static uint16_t frameIndex = 0;
static uint16_t expectedDataLength = 0;

// Most recent target data
static LD2410_TargetData_t currentTargetData = {0};
static bool newDataAvailable = false;

// Semaphore from main application (extern declaration)
extern Semaphore_Handle appSemHandle;
extern uint32_t appServiceTaskEvents;

/*********************************************************************
 * LOCAL FUNCTIONS
 */

static void LD2410_uartReadCallback(UART2_Handle handle, void *buf,
                                    size_t count, void *userArg,
                                    int_fast16_t status);
static bool LD2410_searchAndParseFrame(void);
static bool LD2410_validateAndExtractData(uint8_t *pData, uint16_t dataLen);

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

/**
 * @brief   Initialize LD2410 UART driver
 */
void LD2410_init(void) {
    UART2_Params uart2Params;

    uart2_printf("[LD2410] Initializing LD2410 radar sensor driver\r\n");

    // Initialize UART parameters
    UART2_Params_init(&uart2Params);
    uart2Params.baudRate = 256000;  // LD2410 default baud rate
    uart2Params.readMode = UART2_Mode_CALLBACK;  // Interrupt-driven RX
    uart2Params.readCallback = LD2410_uartReadCallback;
    uart2Params.writeMode = UART2_Mode_BLOCKING;  // Simple blocking writes

    // Open UART2_1 (configured in SysConfig)
    ld2410Handle = UART2_open(CONFIG_UART2_1, &uart2Params);

    if (ld2410Handle != NULL) {
        uart2_printf("[LD2410] UART initialized successfully at 256000 baud\r\n");

        // Initialize parser state
        parserState = PARSER_IDLE;
        rxWriteIndex = 0;
        rxReadIndex = 0;
        frameIndex = 0;
        newDataAvailable = false;

        // Start async read (callback mode requires explicit UART2_read call)
        int32_t readStatus = UART2_read(ld2410Handle, uartRxBuffer, sizeof(uartRxBuffer), NULL);

        if (readStatus == UART2_STATUS_SUCCESS) {
            uart2_printf("[LD2410] Async read started, ready to receive data\r\n");
        } else {
            uart2_printf("[LD2410] WARNING: Failed to start async read (status=%d)\r\n", readStatus);
        }
    } else {
        uart2_printf("[LD2410] ERROR: Failed to initialize UART\r\n");
    }
    // If init fails, ld2410Handle will be NULL - calling functions will handle this
}

/**
 * @brief   UART RX Callback - RUNS IN INTERRUPT CONTEXT!
 *
 * CRITICAL: This callback executes in interrupt context
 * DO NOT call:
 *   - uart2_printf() (uses malloc)
 *   - Zstackapi_*() functions
 *   - Any complex processing
 *
 * Only post event to main loop for safe processing
 */
static void LD2410_uartReadCallback(UART2_Handle handle, void *buf,
                                    size_t count, void *userArg,
                                    int_fast16_t status) {
    (void)userArg;

    // CRITICAL: Interrupt context - only post event and restart read
    if (status == UART2_STATUS_SUCCESS && count > 0) {
        // Copy received data from buffer to circular buffer
        uint8_t *pData = (uint8_t *)buf;
        for (size_t i = 0; i < count; i++) {
            rxCircularBuffer[rxWriteIndex] = pData[i];
            rxWriteIndex = (rxWriteIndex + 1) % LD2410_RX_BUFFER_SIZE;
        }

        // Post event to main loop for safe processing
        appServiceTaskEvents |= SAMPLEAPP_LD2410_DATA_RX_EVT;
        Semaphore_post(appSemHandle);
    }
    else if (status != UART2_STATUS_SUCCESS) {
        // UART error occurred
        appServiceTaskEvents |= SAMPLEAPP_LD2410_ERROR_EVT;
        Semaphore_post(appSemHandle);
    }

    // Restart async read to continue receiving data
    UART2_read(handle, uartRxBuffer, sizeof(uartRxBuffer), NULL);
}

/**
 * @brief   Parse incoming UART data for valid LD2410 frames
 *
 * This function is called from main loop (safe context) when
 * SAMPLEAPP_LD2410_DATA_RX_EVT is posted.
 *
 * Searches circular buffer for frame header and validates frame structure.
 *
 * @return  true if valid frame parsed, false otherwise
 */
bool LD2410_parseIncomingData(void) {
    if (ld2410Handle == NULL) {
        return false;
    }

    // Calculate buffer occupancy
    uint16_t bufferOccupancy;
    if (rxWriteIndex >= rxReadIndex) {
        bufferOccupancy = rxWriteIndex - rxReadIndex;
    } else {
        bufferOccupancy = LD2410_RX_BUFFER_SIZE - rxReadIndex + rxWriteIndex;
    }

    if (bufferOccupancy == 0) {
        uart2_printf("[LD2410] Parse called but buffer is empty\r\n");
        return false;
    }

    // Search for valid frame in circular buffer
    bool frameFound = LD2410_searchAndParseFrame();
    if (!frameFound && bufferOccupancy > 0) {
        uart2_printf("[LD2410] No valid frame found in %d bytes\r\n", bufferOccupancy);
    }

    return frameFound;
}

/**
 * @brief   Search circular buffer for frame header and parse frame
 *
 * Frame structure (basic mode):
 * [F4 F3 F2 F1] - Header (4 bytes)
 * [LL LL]       - Length LSB, MSB (2 bytes) - should be 0x000D (13)
 * [TT]          - Data type (1 byte) - 0x02 for basic mode
 * [AA]          - Data header (1 byte)
 * [DD...DD]     - Target data (9 bytes - see LD2410_TargetData_t)
 * [55]          - Tail (1 byte)
 * [00]          - Checksum (1 byte)
 * [F8 F7 F6 F5] - Footer (4 bytes)
 *
 * Total: 4 + 2 + 13 + 4 = 23 bytes
 *
 * @return  true if valid frame found and parsed
 */
static bool LD2410_searchAndParseFrame(void) {
    uint16_t availableBytes;
    uint16_t searchIndex;
    uint16_t tempReadIndex;
    bool frameFound = false;

    // Calculate available bytes in circular buffer
    if (rxWriteIndex >= rxReadIndex) {
        availableBytes = rxWriteIndex - rxReadIndex;
    } else {
        availableBytes = LD2410_RX_BUFFER_SIZE - rxReadIndex + rxWriteIndex;
    }

    // Need at least 23 bytes for complete basic frame
    if (availableBytes < 23) {
        return false;
    }

    // Search for frame header: F4 F3 F2 F1
    tempReadIndex = rxReadIndex;
    for (searchIndex = 0; searchIndex < availableBytes - 22; searchIndex++) {
        uint16_t idx = (rxReadIndex + searchIndex) % LD2410_RX_BUFFER_SIZE;
        uint16_t idx1 = (idx + 1) % LD2410_RX_BUFFER_SIZE;
        uint16_t idx2 = (idx + 2) % LD2410_RX_BUFFER_SIZE;
        uint16_t idx3 = (idx + 3) % LD2410_RX_BUFFER_SIZE;

        if (rxCircularBuffer[idx] == LD2410_DATA_FRAME_START_0 &&
            rxCircularBuffer[idx1] == LD2410_DATA_FRAME_START_1 &&
            rxCircularBuffer[idx2] == LD2410_DATA_FRAME_START_2 &&
            rxCircularBuffer[idx3] == LD2410_DATA_FRAME_START_3) {

            // Found header! Extract frame
            uint16_t frameIdx = (idx + 4) % LD2410_RX_BUFFER_SIZE;  // Skip header

            // Read length (2 bytes, little-endian)
            uint8_t lengthLSB = rxCircularBuffer[frameIdx];
            frameIdx = (frameIdx + 1) % LD2410_RX_BUFFER_SIZE;
            uint8_t lengthMSB = rxCircularBuffer[frameIdx];
            frameIdx = (frameIdx + 1) % LD2410_RX_BUFFER_SIZE;
            uint16_t dataLength = lengthLSB | (lengthMSB << 8);

            // Validate length (should be 0x000D = 13 for basic mode)
            if (dataLength != LD2410_BASIC_DATA_LENGTH) {
                // Invalid length, skip this byte and continue searching
                continue;
            }

            // Extract data section (13 bytes)
            uint8_t dataSection[LD2410_BASIC_DATA_LENGTH];
            for (uint16_t i = 0; i < LD2410_BASIC_DATA_LENGTH; i++) {
                dataSection[i] = rxCircularBuffer[frameIdx];
                frameIdx = (frameIdx + 1) % LD2410_RX_BUFFER_SIZE;
            }

            // Verify footer: F8 F7 F6 F5
            uint16_t footerIdx = frameIdx;
            if (rxCircularBuffer[footerIdx] == LD2410_DATA_FRAME_END_0 &&
                rxCircularBuffer[(footerIdx + 1) % LD2410_RX_BUFFER_SIZE] == LD2410_DATA_FRAME_END_1 &&
                rxCircularBuffer[(footerIdx + 2) % LD2410_RX_BUFFER_SIZE] == LD2410_DATA_FRAME_END_2 &&
                rxCircularBuffer[(footerIdx + 3) % LD2410_RX_BUFFER_SIZE] == LD2410_DATA_FRAME_END_3) {

                // Valid frame! Validate and extract target data
                if (LD2410_validateAndExtractData(dataSection, dataLength)) {
                    frameFound = true;
                    newDataAvailable = true;

                    // Update read index to skip parsed frame
                    rxReadIndex = (footerIdx + 4) % LD2410_RX_BUFFER_SIZE;
                    break;
                } else {
                    uart2_printf("[LD2410] Frame validation failed\r\n");
                }
            }
        }
    }

    // If no frame found, advance read index to prevent buffer overflow
    if (!frameFound && availableBytes > LD2410_RX_BUFFER_SIZE / 2) {
        // Discard oldest half of buffer
        rxReadIndex = (rxReadIndex + availableBytes / 2) % LD2410_RX_BUFFER_SIZE;
    }

    return frameFound;
}

/**
 * @brief   Validate data section and extract target data
 *
 * Data section structure (13 bytes):
 * Byte 0:    Data type (0x02 = basic)
 * Byte 1:    Data header (0xAA)
 * Byte 2:    Target state (0x00-0x03)
 * Bytes 3-4: Moving target distance (uint16_t, little-endian, cm)
 * Byte 5:    Moving target energy (uint8_t, 0-100)
 * Bytes 6-7: Stationary target distance (uint16_t, little-endian, cm)
 * Byte 8:    Stationary target energy (uint8_t, 0-100)
 * Bytes 9-10: Detection distance (uint16_t, little-endian, cm)
 * Byte 11:   Tail (0x55)
 * Byte 12:   Checksum (0x00)
 *
 * @param   pData - pointer to data section
 * @param   dataLen - length of data section (should be 13)
 *
 * @return  true if valid data extracted
 */
static bool LD2410_validateAndExtractData(uint8_t *pData, uint16_t dataLen) {
    if (pData == NULL || dataLen != LD2410_BASIC_DATA_LENGTH) {
        return false;
    }

    // Validate data type (0x02 = basic mode)
    if (pData[0] != LD2410_DATA_TYPE_BASIC) {
        return false;
    }

    // Validate data header (0xAA)
    if (pData[1] != LD2410_DATA_HEADER_BYTE) {
        return false;
    }

    // Validate tail (0x55)
    if (pData[11] != LD2410_DATA_TAIL_BYTE) {
        return false;
    }

    // Validate checksum (0x00)
    if (pData[12] != LD2410_DATA_CHECKSUM_BYTE) {
        return false;
    }

    // Extract target data (Table 12 from protocol doc)
    currentTargetData.targetState = pData[2];
    currentTargetData.movingTargetDistance = pData[3] | (pData[4] << 8);  // Little-endian
    currentTargetData.movingTargetEnergy = pData[5];
    currentTargetData.stationaryTargetDistance = pData[6] | (pData[7] << 8);
    currentTargetData.stationaryTargetEnergy = pData[8];
    currentTargetData.detectionDistance = pData[9] | (pData[10] << 8);

    // Log presence detection data
    const char* targetStateStr;
    switch (currentTargetData.targetState) {
        case LD2410_TARGET_NONE:
            targetStateStr = "NO TARGET";
            break;
        case LD2410_TARGET_MOVING:
            targetStateStr = "MOVING";
            break;
        case LD2410_TARGET_STATIONARY:
            targetStateStr = "STATIONARY";
            break;
        case LD2410_TARGET_BOTH:
            targetStateStr = "BOTH";
            break;
        default:
            targetStateStr = "UNKNOWN";
            uart2_printf("[LD2410] Detection: UNKNOWN state (0x%02X)\r\n",
                         currentTargetData.targetState);
            break;
    }

    return true;
}

/**
 * @brief   Get pointer to most recent target data
 */
LD2410_TargetData_t* LD2410_getTargetData(void) {
    return &currentTargetData;
}

/**
 * @brief   Send "Enable Configuration" command
 *
 * Frame structure:
 * [FD FC FB FA] - Command frame header
 * [04 00]       - Data length = 4 bytes
 * [FF 00]       - Command word = 0x00FF
 * [01 00]       - Command value = 0x0001 (enable)
 * [04 03 02 01] - Command frame footer
 */
void LD2410_sendEnableConfig(void) {
    if (ld2410Handle == NULL) {
        uart2_printf("[LD2410] ERROR: Cannot send Enable Config - UART not initialized\r\n");
        return;
    }

    uart2_printf("[LD2410] Sending Enable Configuration command\r\n");

    uint8_t cmd[] = {
        LD2410_CMD_FRAME_START_0, LD2410_CMD_FRAME_START_1,
        LD2410_CMD_FRAME_START_2, LD2410_CMD_FRAME_START_3,  // Header
        0x04, 0x00,                                           // Length = 4
        0xFF, 0x00,                                           // Command = 0x00FF
        0x01, 0x00,                                           // Value = 0x0001
        LD2410_CMD_FRAME_END_0, LD2410_CMD_FRAME_END_1,
        LD2410_CMD_FRAME_END_2, LD2410_CMD_FRAME_END_3       // Footer
    };

    size_t bytesWritten = 0;
    UART2_write(ld2410Handle, cmd, sizeof(cmd), &bytesWritten);

    uart2_printf("[LD2410] Enable Config sent (%d bytes)\r\n", bytesWritten);
}

/**
 * @brief   Send "End Configuration" command
 *
 * Frame structure:
 * [FD FC FB FA] - Command frame header
 * [02 00]       - Data length = 2 bytes
 * [FE 00]       - Command word = 0x00FE
 * [04 03 02 01] - Command frame footer
 */
void LD2410_sendEndConfig(void) {
    if (ld2410Handle == NULL) {
        uart2_printf("[LD2410] ERROR: Cannot send End Config - UART not initialized\r\n");
        return;
    }

    uart2_printf("[LD2410] Sending End Configuration command\r\n");

    uint8_t cmd[] = {
        LD2410_CMD_FRAME_START_0, LD2410_CMD_FRAME_START_1,
        LD2410_CMD_FRAME_START_2, LD2410_CMD_FRAME_START_3,  // Header
        0x02, 0x00,                                           // Length = 2
        0xFE, 0x00,                                           // Command = 0x00FE
        LD2410_CMD_FRAME_END_0, LD2410_CMD_FRAME_END_1,
        LD2410_CMD_FRAME_END_2, LD2410_CMD_FRAME_END_3       // Footer
    };

    size_t bytesWritten = 0;
    UART2_write(ld2410Handle, cmd, sizeof(cmd), &bytesWritten);

    uart2_printf("[LD2410] End Config sent (%d bytes)\r\n", bytesWritten);
}

/**
 * @brief   Send max distance gates and no-people duration configuration
 *
 * Frame structure:
 * [FD FC FB FA] - Command frame header
 * [14 00]       - Data length = 20 bytes (0x14)
 * [60 00]       - Command word = 0x0060
 * [00 00]       - Parameter word = 0x0000 (max motion gate)
 * [XX 00 00 00] - Max motion gate value (4 bytes, little-endian)
 * [01 00]       - Parameter word = 0x0001 (max static gate)
 * [XX 00 00 00] - Max static gate value (4 bytes, little-endian)
 * [02 00]       - Parameter word = 0x0002 (no-people duration)
 * [XX XX 00 00] - Duration value (4 bytes, little-endian, seconds)
 * [04 03 02 01] - Command frame footer
 */
void LD2410_sendMaxDistanceConfig(uint8_t maxMotionGate,
                                  uint8_t maxStaticGate,
                                  uint16_t noPeopleDuration) {
    if (ld2410Handle == NULL) {
        uart2_printf("[LD2410] ERROR: Cannot send Max Distance Config - UART not initialized\r\n");
        return;
    }

    uart2_printf("[LD2410] Setting Max Distance: Motion=%d, Static=%d, NoPeopleDur=%ds\r\n",
                 maxMotionGate, maxStaticGate, noPeopleDuration);

    uint8_t cmd[] = {
        LD2410_CMD_FRAME_START_0, LD2410_CMD_FRAME_START_1,
        LD2410_CMD_FRAME_START_2, LD2410_CMD_FRAME_START_3,  // Header
        0x14, 0x00,                                           // Length = 20 (0x14)
        0x60, 0x00,                                           // Command = 0x0060
        0x00, 0x00,                                           // Param word = max motion gate
        maxMotionGate, 0x00, 0x00, 0x00,                      // Max motion gate (4 bytes)
        0x01, 0x00,                                           // Param word = max static gate
        maxStaticGate, 0x00, 0x00, 0x00,                      // Max static gate (4 bytes)
        0x02, 0x00,                                           // Param word = duration
        (uint8_t)(noPeopleDuration & 0xFF),                   // Duration LSB
        (uint8_t)((noPeopleDuration >> 8) & 0xFF),            // Duration MSB
        0x00, 0x00,                                           // Duration upper bytes
        LD2410_CMD_FRAME_END_0, LD2410_CMD_FRAME_END_1,
        LD2410_CMD_FRAME_END_2, LD2410_CMD_FRAME_END_3       // Footer
    };

    size_t bytesWritten = 0;
    UART2_write(ld2410Handle, cmd, sizeof(cmd), &bytesWritten);

    uart2_printf("[LD2410] Max Distance Config sent (%d bytes)\r\n", bytesWritten);
}

/**
 * @brief   Send distance gate sensitivity configuration
 *
 * Frame structure:
 * [FD FC FB FA] - Command frame header
 * [14 00]       - Data length = 20 bytes (0x14)
 * [64 00]       - Command word = 0x0064
 * [00 00]       - Parameter word = 0x0000 (distance gate)
 * [XX 00 00 00] - Gate value (4 bytes) - gate number (0-8) or 0xFF for all
 * [01 00]       - Parameter word = 0x0001 (motion sensitivity)
 * [XX 00 00 00] - Motion sensitivity (4 bytes, 0-100)
 * [02 00]       - Parameter word = 0x0002 (static sensitivity)
 * [XX 00 00 00] - Static sensitivity (4 bytes, 0-100)
 * [04 03 02 01] - Command frame footer
 */
void LD2410_sendSensitivityConfig(uint8_t gate,
                                  uint8_t motionSensitivity,
                                  uint8_t staticSensitivity) {
    if (ld2410Handle == NULL) {
        uart2_printf("[LD2410] ERROR: Cannot send Sensitivity Config - UART not initialized\r\n");
        return;
    }

    // For "all gates", use 0xFFFF as gate value
    uint16_t gateValue = (gate == 0xFF) ? 0xFFFF : gate;

    if (gate == 0xFF) {
        uart2_printf("[LD2410] Setting Sensitivity for ALL gates: Motion=%d, Static=%d\r\n",
                     motionSensitivity, staticSensitivity);
    } else {
        uart2_printf("[LD2410] Setting Sensitivity for gate %d: Motion=%d, Static=%d\r\n",
                     gate, motionSensitivity, staticSensitivity);
    }

    uint8_t cmd[] = {
        LD2410_CMD_FRAME_START_0, LD2410_CMD_FRAME_START_1,
        LD2410_CMD_FRAME_START_2, LD2410_CMD_FRAME_START_3,  // Header
        0x14, 0x00,                                           // Length = 20 (0x14)
        0x64, 0x00,                                           // Command = 0x0064
        0x00, 0x00,                                           // Param word = distance gate
        (uint8_t)(gateValue & 0xFF),                          // Gate value LSB
        (uint8_t)((gateValue >> 8) & 0xFF),                   // Gate value MSB
        0x00, 0x00,                                           // Gate value upper bytes
        0x01, 0x00,                                           // Param word = motion sens
        motionSensitivity, 0x00, 0x00, 0x00,                  // Motion sens (4 bytes)
        0x02, 0x00,                                           // Param word = static sens
        staticSensitivity, 0x00, 0x00, 0x00,                  // Static sens (4 bytes)
        LD2410_CMD_FRAME_END_0, LD2410_CMD_FRAME_END_1,
        LD2410_CMD_FRAME_END_2, LD2410_CMD_FRAME_END_3       // Footer
    };

    size_t bytesWritten = 0;
    UART2_write(ld2410Handle, cmd, sizeof(cmd), &bytesWritten);

    uart2_printf("[LD2410] Sensitivity Config sent (%d bytes)\r\n", bytesWritten);
}

/**
 * @brief   Send read parameters command
 *
 * Frame structure:
 * [FD FC FB FA] - Command frame header
 * [02 00]       - Data length = 2 bytes
 * [61 00]       - Command word = 0x0061
 * [04 03 02 01] - Command frame footer
 *
 * Expected ACK format (Table 4 protocol doc):
 * [FD FC FB FA] - Header
 * [1C 00]       - Length = 28 (0x1C)
 * [61 01]       - ACK = 0x0161 (command word | 0x0100)
 * [00 00]       - Status (0x0000 = success)
 * [AA]          - Header byte
 * [08]          - Max distance gate N (8)
 * [XX]          - Configured max motion gate
 * [XX]          - Configured max static gate
 * [XX...XX]     - Motion sensitivities for gates 0-8 (9 bytes)
 * [XX...XX]     - Static sensitivities for gates 0-8 (9 bytes)
 * [XX XX]       - No-people duration (2 bytes, little-endian)
 * [04 03 02 01] - Footer
 */
void LD2410_sendReadParams(void) {
    if (ld2410Handle == NULL) {
        uart2_printf("[LD2410] ERROR: Cannot send Read Params - UART not initialized\r\n");
        return;
    }

    uart2_printf("[LD2410] Requesting current parameters from sensor\r\n");

    uint8_t cmd[] = {
        LD2410_CMD_FRAME_START_0, LD2410_CMD_FRAME_START_1,
        LD2410_CMD_FRAME_START_2, LD2410_CMD_FRAME_START_3,  // Header
        0x02, 0x00,                                           // Length = 2
        0x61, 0x00,                                           // Command = 0x0061
        LD2410_CMD_FRAME_END_0, LD2410_CMD_FRAME_END_1,
        LD2410_CMD_FRAME_END_2, LD2410_CMD_FRAME_END_3       // Footer
    };

    size_t bytesWritten = 0;
    UART2_write(ld2410Handle, cmd, sizeof(cmd), &bytesWritten);

    uart2_printf("[LD2410] Read Params command sent (%d bytes)\r\n", bytesWritten);
}

/**************************************************************************************************
**************************************************************************************************/
