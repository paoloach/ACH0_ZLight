/**************************************************************************************************
  Filename:       zcl_app_ld2410.h
  Description:    HLK-LD2410C radar sensor driver header

  Copyright 2026 Texas Instruments Incorporated. All rights reserved.

  IMPORTANT: Your use of this Software is limited to those specific rights
  granted under the terms of a software license agreement between the user
  who downloaded the software, his/her employer (which must be your employer)
  and Texas Instruments Incorporated (the "License").
**************************************************************************************************/

#ifndef ZCL_APP_LD2410_H
#define ZCL_APP_LD2410_H

#ifdef __cplusplus
extern "C"
{
#endif

/*********************************************************************
 * INCLUDES
 */
#include <stdint.h>
#include <stdbool.h>

/*********************************************************************
 * CONSTANTS
 */

// Protocol Frame Constants
#define LD2410_FRAME_HEADER_DATA     0xF4F3F2F1  // Data frame header (little-endian view)
#define LD2410_FRAME_FOOTER_DATA     0xF8F7F6F5  // Data frame footer
#define LD2410_FRAME_HEADER_CMD      0xFDFCFBFA  // Command frame header
#define LD2410_FRAME_FOOTER_CMD      0x04030201  // Command frame footer

// Frame byte markers
#define LD2410_DATA_FRAME_START_0    0xF4
#define LD2410_DATA_FRAME_START_1    0xF3
#define LD2410_DATA_FRAME_START_2    0xF2
#define LD2410_DATA_FRAME_START_3    0xF1

#define LD2410_DATA_FRAME_END_0      0xF8
#define LD2410_DATA_FRAME_END_1      0xF7
#define LD2410_DATA_FRAME_END_2      0xF6
#define LD2410_DATA_FRAME_END_3      0xF5

#define LD2410_CMD_FRAME_START_0     0xFD
#define LD2410_CMD_FRAME_START_1     0xFC
#define LD2410_CMD_FRAME_START_2     0xFB
#define LD2410_CMD_FRAME_START_3     0xFA

#define LD2410_CMD_FRAME_END_0       0x04
#define LD2410_CMD_FRAME_END_1       0x03
#define LD2410_CMD_FRAME_END_2       0x02
#define LD2410_CMD_FRAME_END_3       0x01

// Data frame constants
#define LD2410_DATA_TYPE_BASIC       0x02  // Basic target information
#define LD2410_DATA_TYPE_ENGINEERING 0x01  // Engineering mode data
#define LD2410_DATA_HEADER_BYTE      0xAA  // Data header marker
#define LD2410_DATA_TAIL_BYTE        0x55  // Data tail marker
#define LD2410_DATA_CHECKSUM_BYTE    0x00  // Checksum (always 0x00 in basic mode)

// Target state values (Table 14 from protocol doc)
#define LD2410_TARGET_NONE           0x00  // No target detected
#define LD2410_TARGET_MOVING         0x01  // Moving target detected
#define LD2410_TARGET_STATIONARY     0x02  // Stationary target detected
#define LD2410_TARGET_BOTH           0x03  // Both moving and stationary targets

// Buffer sizes
#define LD2410_RX_BUFFER_SIZE        256   // UART RX circular buffer
#define LD2410_MAX_FRAME_SIZE        64    // Maximum expected frame size
#define LD2410_BASIC_DATA_LENGTH     13    // Basic mode frame data length (0x000D)

// Command Words (Table 2 from protocol doc)
#define LD2410_CMD_ENABLE_CONFIG     0x00FF  // Enable configuration mode
#define LD2410_CMD_END_CONFIG        0x00FE  // End configuration mode
#define LD2410_CMD_MAX_DISTANCE      0x0060  // Set max distance gates and duration
#define LD2410_CMD_READ_PARAMS       0x0061  // Read all parameters
#define LD2410_CMD_ENABLE_ENG_MODE   0x0062  // Enable engineering mode
#define LD2410_CMD_END_ENG_MODE      0x0063  // End engineering mode
#define LD2410_CMD_SENSITIVITY       0x0064  // Set distance gate sensitivity
#define LD2410_CMD_READ_VERSION      0x00A0  // Read firmware version
#define LD2410_CMD_SET_BAUD          0x00A1  // Set baud rate
#define LD2410_CMD_FACTORY_RESET     0x00A2  // Factory reset
#define LD2410_CMD_RESTART           0x00A3  // Restart module

// Command parameter words (Table 5 protocol doc)
#define LD2410_PARAM_MAX_MOTION_GATE 0x0000  // Max motion distance gate parameter
#define LD2410_PARAM_MAX_STATIC_GATE 0x0001  // Max static distance gate parameter
#define LD2410_PARAM_NO_PEOPLE_DUR   0x0002  // No-people duration parameter
#define LD2410_PARAM_DISTANCE_GATE   0x0000  // Distance gate selection parameter
#define LD2410_PARAM_MOTION_SENS     0x0001  // Motion sensitivity parameter
#define LD2410_PARAM_STATIC_SENS     0x0002  // Static sensitivity parameter

/*********************************************************************
 * TYPEDEFS
 */

/**
 * Target Data Structure (Table 12 - Basic target information from protocol doc)
 * This structure represents the data reported by LD2410 in basic (non-engineering) mode
 */
typedef struct {
    uint8_t  targetState;               // Target state (0x00-0x03) - see LD2410_TARGET_xxx constants
    uint16_t movingTargetDistance;      // Moving target distance in cm (little-endian)
    uint8_t  movingTargetEnergy;        // Moving target energy value (0-100)
    uint16_t stationaryTargetDistance;  // Stationary target distance in cm (little-endian)
    uint8_t  stationaryTargetEnergy;    // Stationary target energy value (0-100)
    uint16_t detectionDistance;         // Detection distance in cm (little-endian)
} LD2410_TargetData_t;

/*********************************************************************
 * GLOBAL VARIABLES
 */

/*********************************************************************
 * FUNCTIONS
 */

/**
 * @brief   Initialize LD2410 UART driver
 *
 * This function initializes UART2_1 (CONFIG_UART2_1) for communication with LD2410:
 * - Baud rate: 256000 (default for LD2410)
 * - Read mode: CALLBACK (interrupt-driven RX)
 * - Write mode: BLOCKING (simple command sending)
 * - Starts continuous reception
 *
 * @param   none
 *
 * @return  none
 */
extern void LD2410_init(void);

/**
 * @brief   Parse incoming UART data for valid LD2410 frames
 *
 * This function should be called from the main event loop (NOT from interrupt context!)
 * when the SAMPLEAPP_LD2410_DATA_RX_EVT event is posted.
 *
 * Parses circular RX buffer to find:
 * - Frame header: F4 F3 F2 F1
 * - Length: 2 bytes (should be 0x000D for basic mode)
 * - Data type: 0x02 (basic target info)
 * - Header byte: 0xAA
 * - 9 bytes of target data (see LD2410_TargetData_t)
 * - Tail bytes: 0x55 0x00
 * - Frame footer: F8 F7 F6 F5
 *
 * @param   none
 *
 * @return  true if valid frame parsed and currentTargetData updated, false otherwise
 */
extern bool LD2410_parseIncomingData(void);

/**
 * @brief   Get pointer to most recently parsed target data
 *
 * @param   none
 *
 * @return  Pointer to LD2410_TargetData_t structure containing latest sensor data
 */
extern LD2410_TargetData_t* LD2410_getTargetData(void);

/**
 * @brief   Send "Enable Configuration" command to LD2410
 *
 * Command word: 0x00FF
 * Command value: 0x0001
 * This command MUST be sent before any other configuration commands.
 * Puts the sensor into configuration mode where it accepts parameter changes.
 *
 * Frame: FD FC FB FA | 04 00 | FF 00 | 01 00 | 04 03 02 01
 *
 * @param   none
 *
 * @return  none
 */
extern void LD2410_sendEnableConfig(void);

/**
 * @brief   Send "End Configuration" command to LD2410
 *
 * Command word: 0x00FE
 * This command exits configuration mode and resumes normal operation.
 * MUST be sent after completing all configuration commands.
 *
 * Frame: FD FC FB FA | 02 00 | FE 00 | 04 03 02 01
 *
 * @param   none
 *
 * @return  none
 */
extern void LD2410_sendEndConfig(void);

/**
 * @brief   Send max distance gates and no-people duration configuration
 *
 * Command word: 0x0060
 * Sets:
 * - Maximum motion detection distance gate (2-8)
 * - Maximum static detection distance gate (2-8)
 * - No-people duration in seconds (0-65535)
 *
 * Resolution: 0.75m per gate (default)
 * Example: maxMotionGate=8 → 6 meters detection range
 *
 * @param   maxMotionGate - max motion distance gate (2-8)
 * @param   maxStaticGate - max static distance gate (2-8)
 * @param   noPeopleDuration - delay before reporting "no person" (seconds)
 *
 * @return  none
 */
extern void LD2410_sendMaxDistanceConfig(uint8_t maxMotionGate,
                                         uint8_t maxStaticGate,
                                         uint16_t noPeopleDuration);

/**
 * @brief   Send distance gate sensitivity configuration
 *
 * Command word: 0x0064
 * Configures sensitivity thresholds for a specific distance gate (or all gates).
 * Sensitivity range: 0-100 (higher = more sensitive, 100 = disabled)
 *
 * To configure all gates: set gate = 0xFF
 * To configure specific gate: set gate = 0-8
 *
 * @param   gate - distance gate number (0-8) or 0xFF for all gates
 * @param   motionSensitivity - motion detection sensitivity (0-100)
 * @param   staticSensitivity - static detection sensitivity (0-100)
 *
 * @return  none
 */
extern void LD2410_sendSensitivityConfig(uint8_t gate,
                                         uint8_t motionSensitivity,
                                         uint8_t staticSensitivity);

/**
 * @brief   Send read parameters command to LD2410
 *
 * Command word: 0x0061
 * Requests the sensor to return all current configuration parameters:
 * - Max distance gates (motion & static)
 * - Sensitivity values for all 9 gates (0-8)
 * - No-people duration
 *
 * Response format (Table 4 protocol doc):
 * ACK status (2 bytes) + header (0xAA) + max gate (1 byte) +
 * configured gates (2 bytes) + sensitivities (18 bytes) + duration (2 bytes)
 *
 * @param   none
 *
 * @return  none
 */
extern void LD2410_sendReadParams(void);

/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* ZCL_APP_LD2410_H */
