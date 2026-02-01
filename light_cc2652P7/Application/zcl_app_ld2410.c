/**************************************************************************************************
  Filename:       zcl_app_ld2410.c
  Description:    HLK-LD2410C radar sensor driver implementation
**************************************************************************************************/

#include "zcl_app_ld2410.h"
#include "ti_drivers_config.h"
#include "zcl_app.h"
#include "zcl_app_internal.h"
#include "zcl_app_uart.h"
#include <string.h>
#include <stddef.h>
#include <ti/drivers/UART2.h>
#include <ti/drivers/NVS.h>
#include <ti/sysbios/BIOS.h>
#include <ti/sysbios/knl/Semaphore.h>
#include <ti/sysbios/knl/Task.h>

#define LD2410_TASK_PRIORITY 3
#define LD2410_TASK_STACK_SIZE 2048

typedef enum {
  LD2410_MSG_UNKNOWN = 0,
  LD2410_MSG_BASIC_DATA,
  LD2410_MSG_ENGINEERING_DATA,
  LD2410_MSG_COMMAND_ACK
} LD2410_MessageType_t;

static UART2_Handle ld2410Handle = NULL;
static uint8_t uartRxBuffer[32];
static uint8_t rxCircularBuffer[LD2410_RX_BUFFER_SIZE];
static volatile uint16_t rxWriteIndex = 0;
static uint16_t rxReadIndex = 0;
static LD2410_TargetData_t currentTargetData = {0};

static Task_Handle ld2410TaskHandle = NULL;
static Semaphore_Handle ld2410SemHandle = NULL;
static Task_Struct ld2410TaskStruct;

#if defined(__TI_COMPILER_VERSION__) 
#pragma DATA_ALIGN(ld2410TaskStack, 8)
#endif
static uint8_t ld2410TaskStack[LD2410_TASK_STACK_SIZE]
    __attribute__((aligned(8)));

static void LD2410_processingTask(UArg arg0, UArg arg1);
static void LD2410_uartReadCallback(UART2_Handle handle, void *buf,
                                    size_t count, void *userArg,
                                    int_fast16_t status);
static bool LD2410_findNextMessage(uint8_t *pMsgBuffer, uint16_t *pMsgLen,
                                   uint16_t *pDataLen);
static LD2410_MessageType_t LD2410_determineMessageType(uint8_t *pMsgBuffer,
                                                        uint16_t msgLen,
                                                        uint16_t dataLen);
static void LD2410_handleBasicDataMessage(uint8_t *pData, uint16_t dataLen);
static void LD2410_handleEngineeringDataMessage(volatile uint8_t *pData, uint16_t dataLen);
static void LD2410_handleCommandAckMessage(uint8_t *pData, uint16_t dataLen);
static uint16_t LD2410_calculateCRC16(const uint8_t *pData, uint16_t length);

// Command ACK specific handlers
static void LD2410_handleEnableConfigAck(uint16_t result, uint8_t *pData, uint16_t dataLen);
static void LD2410_handleEndConfigAck(uint16_t result, uint8_t *pData, uint16_t dataLen);
static void LD2410_handleMaxDistanceConfigAck(uint16_t result, uint8_t *pData, uint16_t dataLen);
static void LD2410_handleReadParamsAck(uint16_t result, uint8_t *pData, uint16_t dataLen);
static void LD2410_handleEnableEngModeAck(uint16_t result, uint8_t *pData, uint16_t dataLen);
static void LD2410_handleEndEngModeAck(uint16_t result, uint8_t *pData, uint16_t dataLen);
static void LD2410_handleSensitivityConfigAck(uint16_t result, uint8_t *pData, uint16_t dataLen);
static void LD2410_handleReadVersionAck(uint16_t result, uint8_t *pData, uint16_t dataLen);
static void LD2410_handleSetBaudAck(uint16_t result, uint8_t *pData, uint16_t dataLen);
static void LD2410_handleFactoryResetAck(uint16_t result, uint8_t *pData, uint16_t dataLen);
static void LD2410_handleRestartAck(uint16_t result, uint8_t *pData, uint16_t dataLen);
static void LD2410_handleStartCalibrationAck(uint16_t result, uint8_t *pData, uint16_t dataLen);
static void LD2410_handleQueryCalibrationAck(uint16_t result, uint8_t *pData, uint16_t dataLen);

// Calibration state machine
typedef enum {
  LD2410_CALIB_STATE_IDLE = 0,
  LD2410_CALIB_STATE_ENABLE_CONFIG,
  LD2410_CALIB_STATE_START_CALIBRATION,
  LD2410_CALIB_STATE_CALIBRATING,
  LD2410_CALIB_STATE_WAIT_COMPLETION,
  LD2410_CALIB_STATE_READ_PARAMS,
  LD2410_CALIB_STATE_SAVE_PARAMS,
  LD2410_CALIB_STATE_END_CONFIG,
  LD2410_CALIB_STATE_COMPLETE
} LD2410_CalibState_t;

static LD2410_CalibState_t calibrationState = LD2410_CALIB_STATE_IDLE;
static uint16_t calibrationDuration = 10; // Default 10 seconds
static uint8_t calibrationPollCount = 0;

// External ZCL attribute declarations (defined in zcl_data.c)
extern uint8_t zclSampleLight_OccupancyMaxMotionGate;
extern uint8_t zclSampleLight_OccupancyMaxStaticGate;
extern uint16_t zclSampleLight_OccupancyNoPeopleDuration;
extern uint8_t zclSampleLight_OccupancyMotionSensitivity[9];
extern uint8_t zclSampleLight_OccupancyStaticSensitivity[9];

// Detection timeout in milliseconds
#define LD2410_DETECT_TIMEOUT_MS 1000
#define LD2410_DETECT_POLL_INTERVAL_US 1000

bool LD2410_detect(void) {
  UART2_Handle detectHandle = NULL;
  UART2_Params uart2Params;
  uint8_t rxBuffer[32];
  size_t bytesRead = 0;
  size_t bytesWritten = 0;
  bool detected = false;

  uart2_write_string("\r\n[LD2410] Detecting sensor presence...\r\n");

  // Open UART in non-blocking mode for polling-based detection
  UART2_Params_init(&uart2Params);
  uart2Params.baudRate = 256000;
  uart2Params.readMode = UART2_Mode_NONBLOCKING;
  uart2Params.writeMode = UART2_Mode_BLOCKING;

  detectHandle = UART2_open(CONFIG_UART2_1, &uart2Params);
  if (detectHandle == NULL) {
    uart2_write_string("[LD2410] ERROR: Failed to open UART for detection\r\n");
    return false;
  }

  // Send "End Configuration" command
  // Frame: FD FC FB FA | 02 00 | FE 00 | 04 03 02 01
  uint8_t endConfigCmd[] = {0xFD, 0xFC, 0xFB, 0xFA, 0x02, 0x00,
                            0xFE, 0x00, 0x04, 0x03, 0x02, 0x01};

  UART2_write(detectHandle, endConfigCmd, sizeof(endConfigCmd), &bytesWritten);
  uart2_printf("[LD2410] Sent End Config command (%d bytes)\r\n", bytesWritten);

  // Wait for response with timeout using polling
  // Expected ACK: FD FC FB FA | 04 00 | FE 01 | 00 00 | 04 03 02 01
  // Or data frame: F4 F3 F2 F1 ... (LD2410 sends data periodically)
  uint32_t startTime = ClockP_getSystemTicks();
  uint32_t timeoutTicks = (LD2410_DETECT_TIMEOUT_MS * 1000) / ClockP_getSystemTickPeriod();
  uint16_t totalRead = 0;

  while ((ClockP_getSystemTicks() - startTime) < timeoutTicks) {
    // Non-blocking read - returns immediately
    int_fast16_t status = UART2_read(detectHandle, &rxBuffer[totalRead],
                                     sizeof(rxBuffer) - totalRead, &bytesRead);

    if (status == UART2_STATUS_SUCCESS && bytesRead > 0) {
      totalRead += bytesRead;

      // Look for valid frame headers if we have enough bytes
      if (totalRead >= 4) {
        for (uint16_t i = 0; i <= totalRead - 4; i++) {
          // Check for command ACK header (FD FC FB FA)
          if (rxBuffer[i] == 0xFD && rxBuffer[i+1] == 0xFC &&
              rxBuffer[i+2] == 0xFB && rxBuffer[i+3] == 0xFA) {
            uart2_printf("[LD2410] Received ACK frame (%d bytes) - SENSOR DETECTED!\r\n", totalRead);
            detected = true;
            break;
          }
          // Check for data frame header (F4 F3 F2 F1) - sensor sending periodic data
          if (rxBuffer[i] == 0xF4 && rxBuffer[i+1] == 0xF3 &&
              rxBuffer[i+2] == 0xF2 && rxBuffer[i+3] == 0xF1) {
            uart2_printf("[LD2410] Received data frame (%d bytes) - SENSOR DETECTED!\r\n", totalRead);
            detected = true;
            break;
          }
        }
      }

      if (detected) break;

      // Buffer overflow protection
      if (totalRead >= sizeof(rxBuffer) - 4) {
        totalRead = 0; // Reset buffer if full without finding valid frame
      }
    }

    // Small delay before next read attempt (1ms)
    Task_sleep(1000 / ClockP_getSystemTickPeriod());
  }

  if (!detected) {
    uart2_write_string("[LD2410] No response - sensor NOT detected\r\n");
  }

  // Close UART - will be reopened by LD2410_init() if needed
  UART2_close(detectHandle);

  return detected;
}

void LD2410_init(void) {
  UART2_Params uart2Params;
  Semaphore_Params semParams;
  Task_Params taskParams;

  uart2_write_string("[LD2410] Driver Init...\r\n");

  if (ld2410SemHandle == NULL) {
    Semaphore_Params_init(&semParams);
    semParams.mode = Semaphore_Mode_BINARY;
    ld2410SemHandle = Semaphore_create(0, &semParams, NULL);
  }

  if (ld2410TaskHandle == NULL) {
    Task_Params_init(&taskParams);
    taskParams.stackSize = LD2410_TASK_STACK_SIZE;
    taskParams.priority = LD2410_TASK_PRIORITY;
    taskParams.stack = ld2410TaskStack;
    Task_construct(&ld2410TaskStruct, (Task_FuncPtr)LD2410_processingTask,
                   &taskParams, NULL);
    ld2410TaskHandle = Task_handle(&ld2410TaskStruct);
  }

  UART2_Params_init(&uart2Params);
  uart2Params.baudRate = 256000;
  uart2Params.readMode = UART2_Mode_CALLBACK;
  uart2Params.readCallback = LD2410_uartReadCallback;
  uart2Params.readReturnMode = UART2_ReadReturnMode_PARTIAL;
  uart2Params.writeMode = UART2_Mode_BLOCKING;

  ld2410Handle = UART2_open(CONFIG_UART2_1, &uart2Params);

  if (ld2410Handle != NULL) {
    uart2_write_string("[LD2410] UART OPEN SUCCESS\r\n");
    rxWriteIndex = 0;
    rxReadIndex = 0;
    UART2_read(ld2410Handle, uartRxBuffer, sizeof(uartRxBuffer), NULL);
  } else {
    uart2_write_string("[LD2410] ERROR: UART OPEN FAILED\r\n");
  }
}

static void LD2410_processingTask(UArg arg0, UArg arg1) {
  uint8_t msgBuffer[LD2410_MAX_FRAME_SIZE];
  uint16_t msgLen, dataLen;
  uint32_t lastLogTime = 0;

  while (1) {
    Semaphore_pend(ld2410SemHandle, BIOS_WAIT_FOREVER);
    while (LD2410_findNextMessage(msgBuffer, &msgLen, &dataLen)) {
      LD2410_MessageType_t msgType =
          LD2410_determineMessageType(msgBuffer, msgLen, dataLen);
      uint8_t *pData = &msgBuffer[6];

      uint32_t now = ClockP_getSystemTicks();
      bool shouldLog =
          (now - lastLogTime) > 500000; // Log ogni ~5 secondi (con tick a 10us)

      switch (msgType) {
      case LD2410_MSG_BASIC_DATA:
        if (shouldLog) {
          uart2_write_string("[LD2410] Basic Data RX\r\n");
          lastLogTime = now;
        }
        LD2410_handleBasicDataMessage(pData, dataLen);
        break;
      case LD2410_MSG_ENGINEERING_DATA:
        if (shouldLog) {
          uart2_write_string("[LD2410] Engineering Data RX\r\n");
          lastLogTime = now;
        }
        LD2410_handleEngineeringDataMessage(pData, dataLen);
        break;
      case LD2410_MSG_COMMAND_ACK:
        LD2410_handleCommandAckMessage(pData, dataLen);
        break;
      default:
        break;
      }
    }
  }
}

static void LD2410_uartReadCallback(UART2_Handle handle, void *buf,
                                    size_t count, void *userArg,
                                    int_fast16_t status) {
  if (status == UART2_STATUS_SUCCESS && count > 0) {
    uint8_t *pData = (uint8_t *)buf;
    for (size_t i = 0; i < count; i++) {
      rxCircularBuffer[rxWriteIndex] = pData[i];
      rxWriteIndex = (rxWriteIndex + 1) % LD2410_RX_BUFFER_SIZE;
    }
    Semaphore_post(ld2410SemHandle);
  }
  UART2_read(handle, uartRxBuffer, sizeof(uartRxBuffer), NULL);
}

static bool LD2410_findNextMessage(uint8_t *pMsgBuffer, uint16_t *pMsgLen,
                                   uint16_t *pDataLen) {
  uint16_t avail;
  if (rxWriteIndex >= rxReadIndex)
    avail = rxWriteIndex - rxReadIndex;
  else
    avail = LD2410_RX_BUFFER_SIZE - rxReadIndex + rxWriteIndex;
  
  if (avail < 10)
    return false;
  for (uint16_t sIdx = 0; sIdx < avail - 9; sIdx++) {
    uint16_t idx = (rxReadIndex + sIdx) % LD2410_RX_BUFFER_SIZE;
    // Data Frame Start: F4 F3 F2 F1
    if (rxCircularBuffer[idx] == 0xF4 &&
        rxCircularBuffer[(idx + 1) % LD2410_RX_BUFFER_SIZE] == 0xF3) {
      uint16_t frameIdx = (idx + 4) % LD2410_RX_BUFFER_SIZE;
      uint16_t dLen =
          rxCircularBuffer[frameIdx] |
          (rxCircularBuffer[(frameIdx + 1) % LD2410_RX_BUFFER_SIZE] << 8);
      uint16_t tLen = 4 + 2 + dLen + 4;
      if (sIdx + tLen > avail)
        return false;
      uint16_t eIdx = idx;
      for (uint16_t i = 0; i < tLen; i++) {
        pMsgBuffer[i] = rxCircularBuffer[eIdx];
        eIdx = (eIdx + 1) % LD2410_RX_BUFFER_SIZE;
      }
      rxReadIndex = (idx + tLen) % LD2410_RX_BUFFER_SIZE;
      *pMsgLen = tLen;
      *pDataLen = dLen;
      return true;
    }
    // CMD Frame Start: FD FC FB FA
    if (rxCircularBuffer[idx] == 0xFD &&
        rxCircularBuffer[(idx + 1) % LD2410_RX_BUFFER_SIZE] == 0xFC) {
      uint16_t frameIdx = (idx + 4) % LD2410_RX_BUFFER_SIZE;
      uint16_t dLen =
          rxCircularBuffer[frameIdx] |
          (rxCircularBuffer[(frameIdx + 1) % LD2410_RX_BUFFER_SIZE] << 8);
      uint16_t tLen = 4 + 2 + dLen + 4;
      if (sIdx + tLen > avail)
        return false;
      uint16_t eIdx = idx;
      for (uint16_t i = 0; i < tLen; i++) {
        pMsgBuffer[i] = rxCircularBuffer[eIdx];
        eIdx = (eIdx + 1) % LD2410_RX_BUFFER_SIZE;
      }
      rxReadIndex = (idx + tLen) % LD2410_RX_BUFFER_SIZE;
      *pMsgLen = tLen;
      *pDataLen = dLen;
      return true;
    }
  }
  return false;
}

static LD2410_MessageType_t LD2410_determineMessageType(uint8_t *pMsgBuffer,
                                                        uint16_t msgLen,
                                                        uint16_t dataLen) {
  if (pMsgBuffer[0] == 0xF4) {
    if (pMsgBuffer[6] == 0x02)
      return LD2410_MSG_BASIC_DATA;
    if (pMsgBuffer[6] == 0x01)
      return LD2410_MSG_ENGINEERING_DATA;
  } else if (pMsgBuffer[0] == 0xFD)
    return LD2410_MSG_COMMAND_ACK;
  return LD2410_MSG_UNKNOWN;
}

static void LD2410_handleBasicDataMessage(uint8_t *pData, uint16_t dataLen) {
  if (dataLen == 13 && pData[1] == 0xAA) {
    currentTargetData.targetState = pData[2];
    currentTargetData.movingTargetDistance = pData[3] | (pData[4] << 8);
    currentTargetData.movingTargetEnergy = pData[5];
    currentTargetData.stationaryTargetDistance = pData[6] | (pData[7] << 8);
    currentTargetData.stationaryTargetEnergy = pData[8];
    currentTargetData.detectionDistance = pData[9] | (pData[10] << 8);

    // Handle calibration states (protocol section 2.2.20, Table 14)
    if (currentTargetData.targetState == LD2410_TARGET_CALIBRATING) {
      uart2_write_string("[LD2410] TARGET STATE: Calibration in progress\r\n");
    } else if (currentTargetData.targetState == LD2410_TARGET_CALIB_SUCCESS) {
      uart2_write_string("[LD2410] TARGET STATE: Calibration successful!\r\n");
      // Query status to get completion confirmation
      if (calibrationState == LD2410_CALIB_STATE_WAIT_COMPLETION) {
        LD2410_sendQueryCalibration();
      }
    } else if (currentTargetData.targetState == LD2410_TARGET_CALIB_FAILED) {
      uart2_write_string("[LD2410] TARGET STATE: Calibration FAILED!\r\n");
      if (calibrationState == LD2410_CALIB_STATE_WAIT_COMPLETION) {
        uart2_write_string("[LD2410] ERROR: Calibration failed - aborting sequence\r\n");
        calibrationState = LD2410_CALIB_STATE_IDLE;
      }
    } else {
      // Normal target states - update occupancy
      zclSampleLight_updateOccupancyAttribute(currentTargetData.targetState != 0);
      if (currentTargetData.targetState != 0){
        // send these data only if something is been detected
        zclSampleLight_updateOccupancyTargetData(
            currentTargetData.movingTargetDistance,
            currentTargetData.stationaryTargetDistance,
            currentTargetData.movingTargetEnergy,
            currentTargetData.stationaryTargetEnergy);
      }
    }
  }
}

static void LD2410_handleEngineeringDataMessage(volatile uint8_t *pData, uint16_t dataLen) {
  // Engineering mode data format (protocol Table 14):
  // Byte 0: Data type (0x01) - already checked
  // Byte 1: Header (0xAA)
  // Byte 2: Target state
  // Byte 3-4: Moving target distance (2 bytes, little-endian)
  // Byte 5: Moving target energy (1 byte)
  // Byte 6-7: Stationary target distance (2 bytes, little-endian)
  // Byte 8: Stationary target energy (1 byte)
  // Byte 9-10: Detection distance (2 bytes, little-endian)
  // Byte 11: Max movement distance gate
  // Byte 12: Max static distance gate
  // Byte 13-21: Moving gate 0-8 energy values (9 bytes)
  // Byte 22-30: Static gate 0-8 energy values (9 bytes)
  // Byte 31+: Extra data (photosensitive, OUT status, etc.)
  // Last-2: Tail (0x55)
  // Last-1: Calibration (0x00)

  // Minimum length check: 1(type) + 1(header) + 9(base) + 2(gates) + 9(moving) + 9(static) + 1(tail) + 1(calib) = 33
  if (dataLen < 33 || pData[1] != 0xAA) {
    uart2_printf("[LD2410] Engineering Data: Invalid format (len=%d, header=0x%02X)\r\n",
                 dataLen, pData[1]);
    return;
  }

  // Parse basic target data (bytes 2-10, total 9 bytes)
  currentTargetData.targetState = pData[2];
  currentTargetData.movingTargetDistance = pData[3] | (pData[4] << 8);
  currentTargetData.movingTargetEnergy = pData[5];
  currentTargetData.stationaryTargetDistance = pData[6] | (pData[7] << 8);
  currentTargetData.stationaryTargetEnergy = pData[8];
  currentTargetData.detectionDistance = pData[9] | (pData[10] << 8);

  // Parse max gate configuration (bytes 11-12)
  uint8_t maxMovementGate = pData[11];
  uint8_t maxStaticGate = pData[12];

  // Update Zigbee attributes with basic data
  zclSampleLight_updateOccupancyAttribute(currentTargetData.targetState != 0);
  if (currentTargetData.targetState != 0){
    // send these data only if something is been detected
    zclSampleLight_updateOccupancyTargetData(
        currentTargetData.movingTargetDistance,
        currentTargetData.stationaryTargetDistance,
        currentTargetData.movingTargetEnergy,
        currentTargetData.stationaryTargetEnergy);
  }
  // Log engineering data (gate energies) - periodically, not every frame
  static uint32_t lastEngLogTime = 0;
  uint32_t now = ClockP_getSystemTicks();

  // Log detailed engineering data every ~10 seconds
  if ((now - lastEngLogTime) > 1000000) {
    uart2_write_string("[LD2410] Engineering Data Detail:\r\n");
    uart2_printf("  Target State: %d, Distance: %d cm\r\n",
                 currentTargetData.targetState, currentTargetData.detectionDistance);
    uart2_printf("  Max Gates: Moving=%d, Static=%d\r\n", maxMovementGate, maxStaticGate);

    uart2_write_string("  Moving Gate Energy (0-8): ");
    for (int gate = 0; gate < 9; gate++) {
      uart2_printf("%d ", pData[13 + gate]);
    }
    uart2_write_string("\r\n");

    uart2_write_string("  Static Gate Energy (0-8): ");
    for (int gate = 0; gate < 9; gate++) {
      uart2_printf("%d ", pData[22 + gate]);
    }
    uart2_write_string("\r\n");

    // Log extra data if available (photosensitive at byte 31, OUT status at byte 32)
    if (dataLen >= 35) {
      uart2_printf("  Photosensitive: %d, OUT Status: %d\r\n", pData[31], pData[32]);
    }

    lastEngLogTime = now;
  }
}

static void LD2410_handleCommandAckMessage(uint8_t *pData, uint16_t dataLen) {
  if (dataLen < 4)
    return;

  uint16_t cmdId = pData[0] | (pData[1] << 8);
  uint16_t result = pData[2] | (pData[3] << 8);

  // Per protocol Table 5: ACK command word = Send command word | 0x0100
  // Strip the ACK bit to get the original command
  uint16_t originalCmd = cmdId & ~0x0100;

  // Route to specific handler based on original command ID
  switch (originalCmd) {
    case LD2410_CMD_ENABLE_CONFIG:
      LD2410_handleEnableConfigAck(result, pData, dataLen);
      break;

    case LD2410_CMD_END_CONFIG:
      LD2410_handleEndConfigAck(result, pData, dataLen);
      break;

    case LD2410_CMD_MAX_DISTANCE:
      LD2410_handleMaxDistanceConfigAck(result, pData, dataLen);
      break;

    case LD2410_CMD_READ_PARAMS:
      LD2410_handleReadParamsAck(result, pData, dataLen);
      break;

    case LD2410_CMD_ENABLE_ENG_MODE:
      LD2410_handleEnableEngModeAck(result, pData, dataLen);
      break;

    case LD2410_CMD_END_ENG_MODE:
      LD2410_handleEndEngModeAck(result, pData, dataLen);
      break;

    case LD2410_CMD_SENSITIVITY:
      LD2410_handleSensitivityConfigAck(result, pData, dataLen);
      break;

    case LD2410_CMD_READ_VERSION:
      LD2410_handleReadVersionAck(result, pData, dataLen);
      break;

    case LD2410_CMD_SET_BAUD:
      LD2410_handleSetBaudAck(result, pData, dataLen);
      break;

    case LD2410_CMD_FACTORY_RESET:
      LD2410_handleFactoryResetAck(result, pData, dataLen);
      break;

    case LD2410_CMD_RESTART:
      LD2410_handleRestartAck(result, pData, dataLen);
      break;

    case LD2410_CMD_START_CALIBRATION:
      LD2410_handleStartCalibrationAck(result, pData, dataLen);
      break;

    case LD2410_CMD_QUERY_CALIBRATION:
      LD2410_handleQueryCalibrationAck(result, pData, dataLen);
      break;

    default:
      uart2_printf("[LD2410] ACK Unknown Cmd: 0x%04X (Original: 0x%04X), Result: %d\r\n",
                   cmdId, originalCmd, result);
      break;
  }
}

// ====================================================================
// Command ACK Handler Implementations
// ====================================================================

static void LD2410_handleEnableConfigAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  uart2_write_string("[LD2410] ACK: Enable Configuration Mode\r\n");
  uart2_printf("  Result: 0x%04X %s\r\n", result,
               (result == 0x0000) ? "(SUCCESS)" : "(FAILED)");

  if (dataLen > 4) {
    uart2_printf("  Protocol Version: 0x%02X%02X\r\n", pData[5], pData[4]);
    uart2_printf("  Buffer Length: 0x%02X%02X\r\n", pData[7], pData[6]);
  }

  // Progress calibration state machine if active
  if (calibrationState == LD2410_CALIB_STATE_ENABLE_CONFIG && result == 0x0000) {
    calibrationState = LD2410_CALIB_STATE_START_CALIBRATION;
    uart2_write_string("[LD2410] Step 2/6: Starting calibration...\r\n");
    LD2410_sendEnableEngineeringMode();
  }
}

static void LD2410_handleEndConfigAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  uart2_write_string("[LD2410] ACK: End Configuration Mode\r\n");
  uart2_printf("  Result: 0x%04X %s\r\n", result,
               (result == 0x0000) ? "(SUCCESS)" : "(FAILED)");

  // Complete calibration sequence if active
  if (calibrationState == LD2410_CALIB_STATE_END_CONFIG && result == 0x0000) {
    calibrationState = LD2410_CALIB_STATE_COMPLETE;
    uart2_write_string("\r\n[LD2410] ====================================\r\n");
    uart2_write_string("[LD2410] CALIBRATION SEQUENCE COMPLETE!\r\n");
    uart2_write_string("[LD2410] Parameters saved to NV flash\r\n");
    uart2_write_string("[LD2410] ====================================\r\n\r\n");
    calibrationState = LD2410_CALIB_STATE_IDLE;
  }
}

static void LD2410_handleMaxDistanceConfigAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  uart2_write_string("[LD2410] ACK: Max Distance Configuration\r\n");
  uart2_printf("  Result: 0x%04X %s\r\n", result,
               (result == 0x0000) ? "(SUCCESS)" : "(FAILED)");

  if (result == 0x0000 && dataLen > 4) {
    uart2_write_string("  Configuration applied successfully\r\n");
  }
}

static void LD2410_handleReadParamsAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  uart2_write_string("[LD2410] ACK: Read Parameters\r\n");
  uart2_printf("  Result: 0x%04X %s\r\n", result,
               (result == 0x0000) ? "(SUCCESS)" : "(FAILED)");

  if (result == 0x0000 && dataLen >= 27) {
    uint8_t header = pData[4];
    uint8_t maxMotionGate = pData[5];
    uint8_t maxStaticGate = pData[6];
    uint16_t timeout = pData[25] | (pData[26] << 8);

    uart2_printf("  Header: 0x%02X\r\n", header);
    uart2_printf("  Max Motion Gate: %d (%.2f meters)\r\n", maxMotionGate, maxMotionGate * 0.75);
    uart2_printf("  Max Static Gate: %d (%.2f meters)\r\n", maxStaticGate, maxStaticGate * 0.75);
    uart2_printf("  No-People Timeout: %d seconds\r\n", timeout);

    // Log sensitivity values for all gates
    uart2_write_string("  Sensitivity (Motion/Static):\r\n");
    for (int gate = 0; gate < 9; gate++) {
      uint8_t motionSens = pData[7 + gate * 2];
      uint8_t staticSens = pData[8 + gate * 2];
      uart2_printf("    Gate %d: %d / %d\r\n", gate, motionSens, staticSens);
    }

    // Update Zigbee attributes
    zclSampleLight_updateOccupancyConfig(maxMotionGate, maxStaticGate, timeout);

    // Update sensitivity arrays in ZCL attributes
    for (int gate = 0; gate < 9; gate++) {
      zclSampleLight_OccupancyMotionSensitivity[gate] = pData[7 + gate * 2];
      zclSampleLight_OccupancyStaticSensitivity[gate] = pData[8 + gate * 2];
    }

    // If in calibration sequence, save parameters and progress state
    if (calibrationState == LD2410_CALIB_STATE_READ_PARAMS) {
      uart2_write_string("[LD2410] Step 5/6: Saving parameters to NV flash...\r\n");

      // Save all parameters to NVS flash
      if (LD2410_saveParamsToNVS()) {
        uart2_write_string("[LD2410] Parameters saved to flash successfully\r\n");
      } else {
        uart2_write_string("[LD2410] WARNING: Failed to save parameters to flash\r\n");
      }

      // Progress to end config state
      calibrationState = LD2410_CALIB_STATE_END_CONFIG;
      uart2_write_string("[LD2410] Step 6/6: Ending configuration mode...\r\n");
      LD2410_sendEndConfig();
    }
  } else {
    uart2_printf("  Data length: %d (expected >= 27)\r\n", dataLen);

    // If in calibration, abort
    if (calibrationState == LD2410_CALIB_STATE_READ_PARAMS) {
      uart2_write_string("[LD2410] ERROR: Failed to read parameters - aborting calibration\r\n");
      calibrationState = LD2410_CALIB_STATE_IDLE;
    }
  }
}

static void LD2410_handleEnableEngModeAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  uart2_write_string("[LD2410] ACK: Enable Engineering Mode\r\n");
  uart2_printf("  Result: 0x%04X %s\r\n", result,
               (result == 0x0000) ? "(SUCCESS)" : "(FAILED)");

  if (result == 0x0000) {
    uart2_write_string("  Engineering mode enabled - detailed data will be sent\r\n");
    if (calibrationState == LD2410_CALIB_STATE_START_CALIBRATION ){
      calibrationState = LD2410_CALIB_STATE_CALIBRATING;
      LD2410_sendEndConfig();
    }
  }
}

static void LD2410_handleEndEngModeAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  uart2_write_string("[LD2410] ACK: End Engineering Mode\r\n");
  uart2_printf("  Result: 0x%04X %s\r\n", result,
               (result == 0x0000) ? "(SUCCESS)" : "(FAILED)");

  if (result == 0x0000) {
    uart2_write_string("  Engineering mode disabled - basic data will be sent\r\n");
  }
}

static void LD2410_handleSensitivityConfigAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  uart2_write_string("[LD2410] ACK: Sensitivity Configuration\r\n");
  uart2_printf("  Result: 0x%04X %s\r\n", result,
               (result == 0x0000) ? "(SUCCESS)" : "(FAILED)");

  if (result == 0x0000 && dataLen > 4) {
    uart2_write_string("  Sensitivity configuration applied successfully\r\n");
  }
}

static void LD2410_handleReadVersionAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  uart2_write_string("[LD2410] ACK: Read Version\r\n");
  uart2_printf("  Result: 0x%04X %s\r\n", result,
               (result == 0x0000) ? "(SUCCESS)" : "(FAILED)");

  if (result == 0x0000 && dataLen >= 10) {
    // Version info format (based on typical LD2410 protocol):
    // Bytes 4-5: Firmware type
    // Bytes 6-9: Firmware version (major.minor.patch)
    uint8_t fwType = pData[4];
    uint8_t fwMajor = pData[5];
    uint8_t fwMinor = pData[7];
    uint32_t fwPatch = pData[8] | (pData[9] << 8);

    uart2_printf("  Firmware Type: 0x%02X\r\n", fwType);
    uart2_printf("  Firmware Version: v%d.%02d.%08X\r\n", fwMajor, fwMinor, fwPatch);
  } else {
    uart2_printf("  Data length: %d (expected >= 10)\r\n", dataLen);
  }
}

static void LD2410_handleSetBaudAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  uart2_write_string("[LD2410] ACK: Set Baud Rate\r\n");
  uart2_printf("  Result: 0x%04X %s\r\n", result,
               (result == 0x0000) ? "(SUCCESS)" : "(FAILED)");

  if (result == 0x0000 && dataLen > 4) {
    uart2_write_string("  WARNING: Baud rate changed - UART reinitialization required!\r\n");
  }
}

static void LD2410_handleFactoryResetAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  uart2_write_string("[LD2410] ACK: Factory Reset\r\n");
  uart2_printf("  Result: 0x%04X %s\r\n", result,
               (result == 0x0000) ? "(SUCCESS)" : "(FAILED)");

  if (result == 0x0000) {
    uart2_write_string("  Device reset to factory defaults\r\n");
    uart2_write_string("  All custom configurations cleared\r\n");
  }
}

static void LD2410_handleRestartAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  uart2_write_string("[LD2410] ACK: Restart Module\r\n");
  uart2_printf("  Result: 0x%04X %s\r\n", result,
               (result == 0x0000) ? "(SUCCESS)" : "(FAILED)");

  if (result == 0x0000) {
    uart2_write_string("  Module will restart now\r\n");
  }
}

LD2410_TargetData_t LD2410_getTargetData(void) { return currentTargetData; }



void LD2410_sendEnableEngineeringMode(void) {
  uart2_write_string("[LD2410] Sending Enable Engineering mode...\r\n");
  if (ld2410Handle == NULL) {
    uart2_write_string("[LD2410] ERR: HANDLE NULL\r\n");
    return;
  }
  uint8_t cmd[] = {0xFD, 0xFC, 0xFB, 0xFA, 0x02, 0x00,
                   0x62, 0x00, 0x04, 0x03, 0x02, 0x01};
  size_t bw;
  UART2_write(ld2410Handle, cmd, sizeof(cmd), &bw);
}


void LD2410_sendDisableEngineeringMode(void) {
  uart2_write_string("[LD2410] Sending Enable Engineering mode...\r\n");
  if (ld2410Handle == NULL) {
    uart2_write_string("[LD2410] ERR: HANDLE NULL\r\n");
    return;
  }
  uint8_t cmd[] = {0xFD, 0xFC, 0xFB, 0xFA, 0x02, 0x00,
                   0x63, 0x00, 0x04, 0x03, 0x02, 0x01};
  size_t bw;
  UART2_write(ld2410Handle, cmd, sizeof(cmd), &bw);
}

void LD2410_sendReadParams(void) {
  uart2_write_string("[LD2410] Sending ReadParams request...\r\n");
  if (ld2410Handle == NULL) {
    uart2_write_string("[LD2410] ERR: HANDLE NULL\r\n");
    return;
  }
  uint8_t cmd[] = {0xFD, 0xFC, 0xFB, 0xFA, 0x02, 0x00,
                   0x61, 0x00, 0x04, 0x03, 0x02, 0x01};
  size_t bw;
  UART2_write(ld2410Handle, cmd, sizeof(cmd), &bw);
}

void LD2410_sendEnableConfig(void) {
  if (ld2410Handle == NULL)
    return;
  uint8_t cmd[] = {0xFD, 0xFC, 0xFB, 0xFA, 0x04, 0x00, 0xFF,
                   0x00, 0x01, 0x00, 0x04, 0x03, 0x02, 0x01};
  size_t bw;
  UART2_write(ld2410Handle, cmd, sizeof(cmd), &bw);
}

void LD2410_sendEndConfig(void) {
  if (ld2410Handle == NULL)
    return;
  uint8_t cmd[] = {0xFD, 0xFC, 0xFB, 0xFA, 0x02, 0x00,
                   0xFE, 0x00, 0x04, 0x03, 0x02, 0x01};
  size_t bw;
  UART2_write(ld2410Handle, cmd, sizeof(cmd), &bw);
}

void LD2410_sendMaxDistanceConfig(uint8_t maxMotionGate, uint8_t maxStaticGate,
                                  uint16_t noPeopleDuration) {
  if (ld2410Handle == NULL)
    return;
  uint8_t cmd[] = {0xFD,
                   0xFC,
                   0xFB,
                   0xFA,
                   0x14,
                   0x00,
                   0x60,
                   0x00,
                   0x00,
                   0x00,
                   maxMotionGate,
                   0x00,
                   0x00,
                   0x00,
                   0x01,
                   0x00,
                   maxStaticGate,
                   0x00,
                   0x00,
                   0x00,
                   0x02,
                   0x00,
                   (uint8_t)(noPeopleDuration & 0xFF),
                   (uint8_t)(noPeopleDuration >> 8),
                   0x00,
                   0x00,
                   0x04,
                   0x03,
                   0x02,
                   0x01};
  size_t bw;
  UART2_write(ld2410Handle, cmd, sizeof(cmd), &bw);
}

void LD2410_sendSensitivityConfig(uint8_t gate, uint8_t motionSensitivity,
                                  uint8_t staticSensitivity) {
  if (ld2410Handle == NULL)
    return;
  uint16_t g = (gate == 0xFF) ? 0xFFFF : gate;
  uint8_t cmd[] = {0xFD,
                   0xFC,
                   0xFB,
                   0xFA,
                   0x14,
                   0x00,
                   0x64,
                   0x00,
                   0x00,
                   0x00,
                   (uint8_t)(g & 0xFF),
                   (uint8_t)(g >> 8),
                   0x00,
                   0x00,
                   0x01,
                   0x00,
                   motionSensitivity,
                   0x00,
                   0x00,
                   0x00,
                   0x02,
                   0x00,
                   staticSensitivity,
                   0x00,
                   0x00,
                   0x00,
                   0x04,
                   0x03,
                   0x02,
                   0x01};
  size_t bw;
  UART2_write(ld2410Handle, cmd, sizeof(cmd), &bw);
}

// ====================================================================
// Calibration Command Implementations
// ====================================================================

void LD2410_sendStartCalibration(uint16_t durationSeconds) {
  uart2_printf("[LD2410] Starting calibration (%d seconds)...\r\n", durationSeconds);
  if (ld2410Handle == NULL) {
    uart2_write_string("[LD2410] ERR: HANDLE NULL\r\n");
    return;
  }

  // Frame: FD FC FB FA | 04 00 | 0B 00 | duration_LSB duration_MSB | 04 03 02 01
  uint8_t cmd[] = {0xFD, 0xFC, 0xFB, 0xFA,
                   0x04, 0x00, // Data length = 4 bytes
                   0x0B, 0x00, // Command word 0x000B
                   (uint8_t)(durationSeconds & 0xFF),  // Duration LSB
                   (uint8_t)(durationSeconds >> 8),     // Duration MSB
                   0x04, 0x03, 0x02, 0x01}; // Footer
  size_t bw;
  UART2_write(ld2410Handle, cmd, sizeof(cmd), &bw);
}

void LD2410_sendQueryCalibration(void) {
  if (ld2410Handle == NULL) {
    uart2_write_string("[LD2410] ERR: HANDLE NULL\r\n");
    return;
  }

  // Frame: FD FC FB FA | 02 00 | 1B 00 | 04 03 02 01
  uint8_t cmd[] = {0xFD, 0xFC, 0xFB, 0xFA,
                   0x02, 0x00, // Data length = 2 bytes
                   0x1B, 0x00, // Command word 0x001B
                   0x04, 0x03, 0x02, 0x01}; // Footer
  size_t bw;
  UART2_write(ld2410Handle, cmd, sizeof(cmd), &bw);
}

static void LD2410_handleStartCalibrationAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  uart2_write_string("[LD2410] ACK: Start Calibration\r\n");
  uart2_printf("  Result: 0x%04X %s\r\n", result,
               (result == 0x0000) ? "(SUCCESS)" : "(FAILED)");

  if (result == 0x0000) {
    uart2_write_string("  Calibration started - waiting for completion...\r\n");
    uart2_write_string("  IMPORTANT: Ensure no one is in detection range!\r\n");
  } else {
    uart2_write_string("  Calibration failed to start - resetting state\r\n");
    calibrationState = LD2410_CALIB_STATE_IDLE;
  }
}

static void LD2410_handleQueryCalibrationAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  if (result != 0x0000 || dataLen < 6) {
    uart2_printf("[LD2410] ACK Query Calib: Failed (result=0x%04X, len=%d)\r\n",
                 result, dataLen);
    return;
  }

  // Extract status value (bytes 4-5)
  uint16_t status = pData[4] | (pData[5] << 8);

  uart2_printf("[LD2410] Calibration Status: 0x%04X ", status);

  if (status == LD2410_CALIB_NOT_IN_PROGRESS) {
    uart2_write_string("(Not in progress)\r\n");
  } else if (status == LD2410_CALIB_IN_PROGRESS) {
    uart2_write_string("(In progress)\r\n");
    calibrationPollCount++;
  } else if (status == LD2410_CALIB_COMPLETED) {
    uart2_write_string("(Completed!)\r\n");

    // Calibration completed - move to read params state
    if (calibrationState == LD2410_CALIB_STATE_WAIT_COMPLETION) {
      calibrationState = LD2410_CALIB_STATE_READ_PARAMS;
      uart2_write_string("[LD2410] Calibration complete - reading parameters...\r\n");
      LD2410_sendReadParams();
    }
  } else {
    uart2_printf("(Unknown: 0x%04X)\r\n", status);
  }
}

void LD2410_startCalibrationSequence() {
  if (calibrationState != LD2410_CALIB_STATE_IDLE) {
    uart2_write_string("[LD2410] Calibration already in progress!\r\n");
    return;
  }

  uart2_write_string("[LD2410] STARTING CALIBRATION SEQUENCE\r\n");
  
  calibrationState = LD2410_CALIB_STATE_ENABLE_CONFIG;
  calibrationPollCount = 0;

  // Step 1: Enable configuration mode
  LD2410_sendEnableConfig();
  

}

/*********************************************************************
 * @fn      LD2410_calculateCRC16
 *
 * @brief   Calculate CRC-16 checksum
 *
 * @param   pData - pointer to data buffer
 * @param   length - data length in bytes
 *
 * @return  CRC-16 checksum value
 */
static uint16_t LD2410_calculateCRC16(const uint8_t *pData, uint16_t length) {
  uint16_t crc = 0xFFFF;

  for (uint16_t i = 0; i < length; i++) {
    crc ^= pData[i];
    for (uint8_t j = 0; j < 8; j++) {
      if (crc & 0x0001) {
        crc = (crc >> 1) ^ 0xA001;
      } else {
        crc = crc >> 1;
      }
    }
  }

  return crc;
}

bool LD2410_loadParamsFromNVS(void) {
  NVS_Handle nvsHandle;
  LD2410_CalibParams_t params;
  int_fast16_t status;
  uint16_t calculatedCRC;

  uart2_write_string("\r\n========================================\r\n");
  uart2_write_string("[LD2410 NVS] Loading params from flash...\r\n");
  uart2_printf("[LD2410 NVS] Region: CONFIG_INTERNAL1, Offset: %d, Size: %d bytes\r\n",
               LD2410_NVS_OFFSET, sizeof(params));

  // Zero the structure before reading (ensures padding bytes are deterministic)
  memset(&params, 0, sizeof(params));

  // Open NVS region
  nvsHandle = NVS_open(CONFIG_INTERNAL1, NULL);
  if (nvsHandle == NULL) {
    uart2_write_string("[LD2410 NVS] ERROR: Failed to open NVS region\r\n");
    uart2_write_string("========================================\r\n\r\n");
    return false;
  }

  // Read parameters structure
  status = NVS_read(nvsHandle, LD2410_NVS_OFFSET, &params, sizeof(params));
  NVS_close(nvsHandle);

  uart2_printf("[LD2410 NVS] NVS_read status: %d (0=SUCCESS)\r\n", status);

  if (status != NVS_STATUS_SUCCESS) {
    uart2_write_string("[LD2410 NVS] Read FAILED - using factory defaults\r\n");
    uart2_write_string("========================================\r\n\r\n");
    return false;
  }

  // Debug: print raw bytes read from flash
  uart2_write_string("[LD2410 NVS] Raw bytes read:\r\n  ");
  uint8_t *rawPtr = (uint8_t*)&params;
  for (int i = 0; i < (int)sizeof(params); i++) {
    uart2_printf("%02X ", rawPtr[i]);
    if ((i + 1) % 16 == 0) uart2_write_string("\r\n  ");
  }
  uart2_write_string("\r\n");

  uart2_printf("[LD2410 NVS] Signature: 0x%08X (expected: 0x%08X)\r\n",
               params.signature, LD2410_NVS_SIGNATURE);

  // Validate signature
  if (params.signature != LD2410_NVS_SIGNATURE) {
    uart2_write_string("[LD2410 NVS] INVALID signature - flash empty or corrupted\r\n");
    uart2_write_string("[LD2410 NVS] Using factory defaults\r\n");
    uart2_write_string("========================================\r\n\r\n");
    return false;
  }

  uart2_printf("[LD2410 NVS] Version: 0x%02X (expected: 0x%02X)\r\n",
               params.version, LD2410_NVS_VERSION);

  // Validate version
  if (params.version != LD2410_NVS_VERSION) {
    uart2_write_string("[LD2410 NVS] VERSION mismatch\r\n");
    uart2_write_string("[LD2410 NVS] Using factory defaults\r\n");
    uart2_write_string("========================================\r\n\r\n");
    return false;
  }

  // Validate CRC - calculate over data bytes only (excluding crc16 field)
  size_t crcDataLen = offsetof(LD2410_CalibParams_t, crc16);
  calculatedCRC = LD2410_calculateCRC16((const uint8_t*)&params, crcDataLen);
  uart2_printf("[LD2410 NVS] CRC16 over %d bytes: stored=0x%04X, calculated=0x%04X\r\n",
               (int)crcDataLen, params.crc16, calculatedCRC);

  if (calculatedCRC != params.crc16) {
    uart2_write_string("[LD2410 NVS] CRC MISMATCH - data corrupted\r\n");
    uart2_write_string("[LD2410 NVS] Using factory defaults\r\n");
    uart2_write_string("========================================\r\n\r\n");
    return false;
  }

  // Parameters valid - load into ZCL attributes
  uart2_write_string("[LD2410 NVS] Validation OK! Loading into ZCL attributes:\r\n");

  zclSampleLight_OccupancyMaxMotionGate = params.maxMotionGate;
  zclSampleLight_OccupancyMaxStaticGate = params.maxStaticGate;
  zclSampleLight_OccupancyNoPeopleDuration = params.noPeopleDuration;

  uart2_printf("  MaxMotion: %d (%.2fm), MaxStatic: %d (%.2fm), Timeout: %ds\r\n",
               params.maxMotionGate, params.maxMotionGate * 0.75,
               params.maxStaticGate, params.maxStaticGate * 0.75,
               params.noPeopleDuration);

  uart2_write_string("  Sensitivity (Motion/Static):\r\n");
  for (int i = 0; i < 9; i++) {
    zclSampleLight_OccupancyMotionSensitivity[i] = params.motionSensitivity[i];
    zclSampleLight_OccupancyStaticSensitivity[i] = params.staticSensitivity[i];
    uart2_printf("    Gate%d: %3d/%3d ", i,
                 params.motionSensitivity[i], params.staticSensitivity[i]);
    if ((i + 1) % 3 == 0) uart2_write_string("\r\n");
  }

  uart2_write_string("[LD2410 NVS] SUCCESS - Parameters restored from flash!\r\n");
  uart2_write_string("========================================\r\n\r\n");

  return true;
}

bool LD2410_saveParamsToNVS(void) {
  NVS_Handle nvsHandle;
  LD2410_CalibParams_t params;
  int_fast16_t status;

  uart2_write_string("\r\n========================================\r\n");
  uart2_write_string("[LD2410 NVS] Saving params to flash...\r\n");

  // Zero the entire structure to ensure padding bytes are initialized
  // This is critical for CRC consistency - padding bytes must be deterministic
  memset(&params, 0, sizeof(params));

  // Populate structure from ZCL attributes
  params.signature = LD2410_NVS_SIGNATURE;
  params.version = LD2410_NVS_VERSION;
  params.maxMotionGate = zclSampleLight_OccupancyMaxMotionGate;
  params.maxStaticGate = zclSampleLight_OccupancyMaxStaticGate;
  params.noPeopleDuration = zclSampleLight_OccupancyNoPeopleDuration;

  uart2_write_string("[LD2410 NVS] Preparing data structure:\r\n");
  uart2_printf("  Signature: 0x%08X\r\n", params.signature);
  uart2_printf("  Version: 0x%02X\r\n", params.version);
  uart2_printf("  MaxMotion: %d (%.2fm), MaxStatic: %d (%.2fm), Timeout: %ds\r\n",
               params.maxMotionGate, params.maxMotionGate * 0.75,
               params.maxStaticGate, params.maxStaticGate * 0.75,
               params.noPeopleDuration);

  uart2_write_string("  Sensitivity (Motion/Static):\r\n");
  for (int i = 0; i < 9; i++) {
    params.motionSensitivity[i] = zclSampleLight_OccupancyMotionSensitivity[i];
    params.staticSensitivity[i] = zclSampleLight_OccupancyStaticSensitivity[i];
    uart2_printf("    Gate%d: %3d/%3d ", i,
                 params.motionSensitivity[i], params.staticSensitivity[i]);
    if ((i + 1) % 3 == 0) uart2_write_string("\r\n");
  }

  // Calculate CRC over data bytes only (excluding crc16 field and end padding)
  // Use offsetof to get exact size of data before crc16 field
  size_t crcDataLen = offsetof(LD2410_CalibParams_t, crc16);
  params.crc16 = LD2410_calculateCRC16((const uint8_t*)&params, crcDataLen);
  uart2_printf("[LD2410 NVS] CRC16 calculated over %d bytes: 0x%04X\r\n",
               (int)crcDataLen, params.crc16);

  // Debug: print raw bytes being saved
  uart2_write_string("[LD2410 NVS] Raw bytes to save:\r\n  ");
  uint8_t *rawPtr = (uint8_t*)&params;
  for (int i = 0; i < (int)sizeof(params); i++) {
    uart2_printf("%02X ", rawPtr[i]);
    if ((i + 1) % 16 == 0) uart2_write_string("\r\n  ");
  }
  uart2_write_string("\r\n");

  // Open NVS region
  uart2_write_string("[LD2410 NVS] Opening NVS region CONFIG_INTERNAL1...\r\n");
  nvsHandle = NVS_open(CONFIG_INTERNAL1, NULL);
  if (nvsHandle == NULL) {
    uart2_write_string("[LD2410 NVS] ERROR: Failed to open NVS for write\r\n");
    uart2_write_string("========================================\r\n\r\n");
    return false;
  }

  // Write parameters (with erase to ensure clean write - flash can only change 1→0 without erase)
  uart2_printf("[LD2410 NVS] Writing %d bytes to offset %d...\r\n",
               sizeof(params), LD2410_NVS_OFFSET);
  status = NVS_write(nvsHandle, LD2410_NVS_OFFSET, &params, sizeof(params),
                     NVS_WRITE_ERASE | NVS_WRITE_POST_VERIFY);
  NVS_close(nvsHandle);

  uart2_printf("[LD2410 NVS] NVS_write status: %d (0=SUCCESS)\r\n", status);

  if (status != NVS_STATUS_SUCCESS) {
    uart2_printf("[LD2410 NVS] ERROR: Write FAILED (status=%d)\r\n", status);
    uart2_write_string("========================================\r\n\r\n");
    return false;
  }

  uart2_write_string("[LD2410 NVS] SUCCESS - Parameters saved to flash!\r\n");
  uart2_write_string("========================================\r\n\r\n");
  return true;
}

void LD2410_sendParamsToSensor(void) {
  uart2_write_string("\r\n========================================\r\n");
  uart2_write_string("[LD2410 SENSOR] Configuring sensor with current ZCL attributes...\r\n");

  uart2_printf("[LD2410 SENSOR] Parameters to send:\r\n");
  uart2_printf("  MaxMotion: %d (%.2fm)\r\n",
               zclSampleLight_OccupancyMaxMotionGate,
               zclSampleLight_OccupancyMaxMotionGate * 0.75);
  uart2_printf("  MaxStatic: %d (%.2fm)\r\n",
               zclSampleLight_OccupancyMaxStaticGate,
               zclSampleLight_OccupancyMaxStaticGate * 0.75);
  uart2_printf("  Timeout: %d seconds\r\n", zclSampleLight_OccupancyNoPeopleDuration);

  // Enable configuration mode
  uart2_write_string("[LD2410 SENSOR] Step 1: Enable config mode\r\n");
  LD2410_sendEnableConfig();

  // Small delay to ensure sensor processes enable config
  Task_sleep(100000 / ClockP_getSystemTickPeriod()); // 100ms

  // Send max distance configuration
  uart2_write_string("[LD2410 SENSOR] Step 2: Send distance config\r\n");
  LD2410_sendMaxDistanceConfig(zclSampleLight_OccupancyMaxMotionGate,
                               zclSampleLight_OccupancyMaxStaticGate,
                               zclSampleLight_OccupancyNoPeopleDuration);

  // Small delay between commands
  Task_sleep(50000 / ClockP_getSystemTickPeriod()); // 50ms

  // Send sensitivity for each gate
  uart2_write_string("[LD2410 SENSOR] Step 3: Send sensitivity for 9 gates\r\n");
  for (int gate = 0; gate < 9; gate++) {
    uart2_printf("  Gate %d: M=%d, S=%d\r\n", gate,
                 zclSampleLight_OccupancyMotionSensitivity[gate],
                 zclSampleLight_OccupancyStaticSensitivity[gate]);
    LD2410_sendSensitivityConfig(gate,
                                 zclSampleLight_OccupancyMotionSensitivity[gate],
                                 zclSampleLight_OccupancyStaticSensitivity[gate]);
    Task_sleep(50000 / ClockP_getSystemTickPeriod()); // 50ms between gates
  }

  // End configuration mode
  uart2_write_string("[LD2410 SENSOR] Step 4: End config mode\r\n");
  LD2410_sendEndConfig();

  uart2_write_string("[LD2410 SENSOR] SUCCESS - Sensor configured!\r\n");
  uart2_write_string("========================================\r\n\r\n");
}

/**
 * @brief   Timer callback for LD2410 read params after network join
 *          Posts event to main loop - NEVER call LD2410_sendReadParams directly from here!
 *
 * @param   a0 - ignored
 * @return  none
 */
void LD2410_processReadParamsTimeoutCallback(UArg a0) {
  (void)a0; // Parameter is not used

  // Post event to main loop - do NOT call any UART/LD2410 functions here!
  appServiceTaskEvents |= SAMPLEAPP_LD2410_READ_PARAMS_EVT;

  // Wake up the application thread
  Semaphore_post(appSemHandle);
}
