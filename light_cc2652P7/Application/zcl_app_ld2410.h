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
extern "C" {
#endif

/*********************************************************************
 * INCLUDES
 */
#include <stdbool.h>
#include <stdint.h>
#include <ti/sysbios/knl/Clock.h>

/*********************************************************************
 * CONSTANTS
 */

// Protocol Frame Constants
#define LD2410_FRAME_HEADER_DATA                                               \
  0xF4F3F2F1 // Data frame header (little-endian view)
#define LD2410_FRAME_FOOTER_DATA 0xF8F7F6F5 // Data frame footer
#define LD2410_FRAME_HEADER_CMD 0xFDFCFBFA  // Command frame header
#define LD2410_FRAME_FOOTER_CMD 0x04030201  // Command frame footer

// Frame byte markers
#define LD2410_DATA_FRAME_START_0 0xF4
#define LD2410_DATA_FRAME_START_1 0xF3
#define LD2410_DATA_FRAME_START_2 0xF2
#define LD2410_DATA_FRAME_START_3 0xF1

#define LD2410_DATA_FRAME_END_0 0xF8
#define LD2410_DATA_FRAME_END_1 0xF7
#define LD2410_DATA_FRAME_END_2 0xF6
#define LD2410_DATA_FRAME_END_3 0xF5

#define LD2410_CMD_FRAME_START_0 0xFD
#define LD2410_CMD_FRAME_START_1 0xFC
#define LD2410_CMD_FRAME_START_2 0xFB
#define LD2410_CMD_FRAME_START_3 0xFA

#define LD2410_CMD_FRAME_END_0 0x04
#define LD2410_CMD_FRAME_END_1 0x03
#define LD2410_CMD_FRAME_END_2 0x02
#define LD2410_CMD_FRAME_END_3 0x01

// Data frame constants
#define LD2410_DATA_TYPE_BASIC 0x02       // Basic target information
#define LD2410_DATA_TYPE_ENGINEERING 0x01 // Engineering mode data
#define LD2410_DATA_HEADER_BYTE 0xAA      // Data header marker
#define LD2410_DATA_TAIL_BYTE 0x55        // Data tail marker
#define LD2410_DATA_CHECKSUM_BYTE 0x00 // Checksum (always 0x00 in basic mode)

// Target state values (Table 14 from protocol doc)
#define LD2410_TARGET_NONE 0x00       // No target detected
#define LD2410_TARGET_MOVING 0x01     // Moving target detected
#define LD2410_TARGET_STATIONARY 0x02 // Stationary target detected
#define LD2410_TARGET_BOTH 0x03       // Both moving and stationary targets
#define LD2410_TARGET_CALIBRATING 0x04 // Background noise detection in progress
#define LD2410_TARGET_CALIB_SUCCESS 0x05 // Calibration successful
#define LD2410_TARGET_CALIB_FAILED 0x06  // Calibration failed

// Calibration status values (protocol section 2.2.21)
#define LD2410_CALIB_NOT_IN_PROGRESS 0x0000 // Not in progress
#define LD2410_CALIB_IN_PROGRESS 0x0001     // In progress
#define LD2410_CALIB_COMPLETED 0x0002       // Detection completed

// Buffer sizes
#define LD2410_RX_BUFFER_SIZE 256   // UART RX circular buffer
#define LD2410_MAX_FRAME_SIZE 64    // Maximum expected frame size
#define LD2410_BASIC_DATA_LENGTH 13 // Basic mode frame data length (0x000D)

// Command Words (Table 2 from protocol doc)
#define LD2410_CMD_ENABLE_CONFIG 0x00FF   // Enable configuration mode
#define LD2410_CMD_END_CONFIG 0x00FE      // End configuration mode
#define LD2410_CMD_MAX_DISTANCE 0x0060    // Set max distance gates and duration
#define LD2410_CMD_READ_PARAMS 0x0061     // Read all parameters
#define LD2410_CMD_ENABLE_ENG_MODE 0x0062 // Enable engineering mode
#define LD2410_CMD_END_ENG_MODE 0x0063    // End engineering mode
#define LD2410_CMD_SENSITIVITY 0x0064     // Set distance gate sensitivity
#define LD2410_CMD_READ_VERSION 0x00A0    // Read firmware version
#define LD2410_CMD_SET_BAUD 0x00A1        // Set baud rate
#define LD2410_CMD_FACTORY_RESET 0x00A2   // Factory reset
#define LD2410_CMD_RESTART 0x00A3         // Restart module
#define LD2410_CMD_START_CALIBRATION 0x000B // Start background noise calibration
#define LD2410_CMD_QUERY_CALIBRATION 0x001B // Query calibration status

// Command parameter words (Table 5 protocol doc)
#define LD2410_PARAM_MAX_MOTION_GATE                                           \
  0x0000 // Max motion distance gate parameter
#define LD2410_PARAM_MAX_STATIC_GATE                                           \
  0x0001                                  // Max static distance gate parameter
#define LD2410_PARAM_NO_PEOPLE_DUR 0x0002 // No-people duration parameter
#define LD2410_PARAM_DISTANCE_GATE 0x0000 // Distance gate selection parameter
#define LD2410_PARAM_MOTION_SENS 0x0001   // Motion sensitivity parameter
#define LD2410_PARAM_STATIC_SENS 0x0002   // Static sensitivity parameter

// NVS Flash Storage Constants
#define LD2410_NVS_SIGNATURE 0x4C443234   // Magic number: "LD24" (little-endian)
#define LD2410_NVS_VERSION 0x01            // Structure version
#define LD2410_NVS_OFFSET 0                // Offset in CONFIG_INTERNAL1 region

/*********************************************************************
 * TYPEDEFS
 */

/**
 * Target Data Structure (Table 12 - Basic target information from protocol doc)
 * This structure represents the data reported by LD2410 in basic
 * (non-engineering) mode
 */
typedef struct {
  uint8_t
      targetState; // Target state (0x00-0x03) - see LD2410_TARGET_xxx constants
  uint16_t movingTargetDistance; // Moving target distance in cm (little-endian)
  uint8_t movingTargetEnergy;    // Moving target energy value (0-100)
  uint16_t stationaryTargetDistance; // Stationary target distance in cm
                                     // (little-endian)
  uint8_t stationaryTargetEnergy;    // Stationary target energy value (0-100)
  uint16_t detectionDistance;        // Detection distance in cm (little-endian)
} LD2410_TargetData_t;

/**
 * Calibration Parameters Structure (NVS Flash Storage)
 * Stored in CONFIG_INTERNAL1 NVS region at offset 0
 * Total size: 28 bytes
 */
typedef struct {
  uint32_t signature;           // Magic number: 0x4C443234 ("LD24")
  uint8_t version;              // Structure version: 0x01
  uint8_t maxMotionGate;        // Max motion distance gate (2-8)
  uint8_t maxStaticGate;        // Max static distance gate (2-8)
  uint16_t noPeopleDuration;    // No-people duration in seconds
  uint8_t motionSensitivity[9]; // Motion sensitivity for gates 0-8 (0-100)
  uint8_t staticSensitivity[9]; // Static sensitivity for gates 0-8 (0-100)
  uint16_t crc16;               // CRC-16 checksum of data (signature through staticSensitivity)
} LD2410_CalibParams_t;

/*********************************************************************
 * GLOBAL VARIABLES
 */

/*********************************************************************
 * FUNCTIONS
 */

/**
 * @brief   Detect if LD2410 sensor is connected
 *
 * This function performs a quick detection of LD2410 presence before
 * full initialization. It sends an "End Configuration" command and
 * waits for an ACK response with a timeout.
 *
 * Use this before configuring the Zigbee stack to determine if the
 * Occupancy cluster should be included.
 *
 * Note: This function uses blocking UART operations and should only
 * be called during early initialization, before LD2410_init().
 *
 * @param   none
 *
 * @return  true if LD2410 detected, false if not present or timeout
 */
extern bool LD2410_detect(void);

/**
 * @brief   Initialize LD2410 UART driver and processing task
 *
 * This function initializes UART2_1 (CONFIG_UART2_1) for communication with
 * LD2410:
 * - Baud rate: 256000 (default for LD2410)
 * - Read mode: CALLBACK (interrupt-driven RX)
 * - Write mode: BLOCKING (simple command sending)
 * - Creates and starts the LD2410 processing task
 * - Starts continuous reception
 *
 * @param   none
 *
 * @return  none
 */
extern void LD2410_init(void);

/**
 * @brief   Get copy of most recently parsed target data
 *
 * This function returns a copy of the latest sensor data.
 * Thread-safe: can be called from any context.
 *
 * @param   none
 *
 * @return  LD2410_TargetData_t structure containing latest sensor data
 */
extern LD2410_TargetData_t LD2410_getTargetData(void);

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
 * Configures sensitivity thresholds for a specific distance gate (or all
 * gates). Sensitivity range: 0-100 (higher = more sensitive, 100 = disabled)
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
 * @brief   Enable enginering mode to LD2410
 *
 * Command word: 0x0062
 *
 * @param   none
 *
 * @return  none
 */
extern void LD2410_sendEnableEngineeringMode(void);


/**
 * @brief   Disable enginering mode to LD2410
 *
 * Command word: 0x0062
 *
 * @param   none
 *
 * @return  none
 */
extern void LD2410_sendDisableEngineeringMode(void);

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

/**
 * @brief   Start background noise calibration
 *
 * Command word: 0x000B
 * Starts the background noise detection and automatic sensitivity
 * configuration process.
 *
 * Protocol requirements (section 2.2.20):
 * - After receiving this command, module enters detection mode
 * - 10 second countdown before detection starts
 * - All people must leave detection range within 10 seconds
 * - Module automatically calculates background noise values
 * - After completion, sensitivity values are auto-configured
 *
 * Target state values during calibration:
 * - 0x04: Calibration in progress
 * - 0x05: Calibration successful
 * - 0x06: Calibration failed
 *
 * Frame: FD FC FB FA | 04 00 | 0B 00 | [duration LSB] [duration MSB] | 04 03
 * 02 01
 *
 * @param   durationSeconds - detection duration in seconds (recommended: 10)
 *
 * @return  none
 */
extern void LD2410_sendStartCalibration(uint16_t durationSeconds);

/**
 * @brief   Query background noise calibration status
 *
 * Command word: 0x001B
 * Queries the current status of the background noise detection process.
 *
 * Response format:
 * ACK status (2 bytes) + status value (2 bytes)
 *
 * Status values:
 * - 0x0000: Not in progress
 * - 0x0001: In progress
 * - 0x0002: Detection completed
 *
 * Frame: FD FC FB FA | 02 00 | 1B 00 | 04 03 02 01
 *
 * @param   none
 *
 * @return  none
 */
extern void LD2410_sendQueryCalibration(void);

/**
 * @brief   Start calibration sequence with automatic parameter read/save
 *
 * This function initiates a complete calibration sequence:
 * 1. Send enable config command
 * 2. Send start calibration command
 * 3. Wait for calibration to complete (poll status)
 * 4. Read parameters
 * 5. Save parameters to NV flash
 * 6. Send end config command
 *
 * This is the main entry point for Zigbee cluster command handling.
 * The function is event-driven and non-blocking.
 *
 * @return  none
 */
extern void LD2410_startCalibrationSequence();

/**
 * @brief   Load LD2410 configuration parameters from NVS flash
 *
 * Reads calibration parameters from CONFIG_INTERNAL1 NVS region.
 * If valid data is found (correct signature and CRC), loads parameters
 * into the provided structure.
 *
 * @param   pParams - pointer to structure to receive loaded parameters
 *
 * @return  true if parameters loaded successfully, false if invalid/not found
 */
extern bool LD2410_loadParamsFromNVS(void);

/**
 * @brief   Save LD2410 configuration parameters to NVS flash
 *
 * Writes current configuration parameters to CONFIG_INTERNAL1 NVS region
 * at offset 0. Includes signature and CRC16 checksum.
 *
 * @param   none
 *
 * @return  true if save successful, false on error
 */
extern bool LD2410_saveParamsToNVS(void);

/**
 * @brief   Send current ZCL attribute values to LD2410 sensor
 *
 * Reads current values from Zigbee attributes and sends configuration
 * commands to LD2410 sensor:
 * - Enable config mode
 * - Set max distance gates and no-people duration
 * - Set sensitivity for all 9 gates
 * - End config mode
 *
 * Call this after loading parameters from NVS at startup, or after
 * Zigbee attribute changes.
 *
 * @param   none
 *
 * @return  none
 */
extern void LD2410_sendParamsToSensor(void);

/**
 * @brief   Timer callback for LD2410 read params after network join
 *          Posts SAMPLEAPP_LD2410_READ_PARAMS_EVT to main loop
 *
 * @param   a0 - ignored
 * @return  none
 */
extern void LD2410_processReadParamsTimeoutCallback(UArg a0);

/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* ZCL_APP_LD2410_H */
