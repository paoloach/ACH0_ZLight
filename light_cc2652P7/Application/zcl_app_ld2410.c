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
#include <ti/drivers/UART2.h>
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

#if defined(__TI_COMPILER_VERSION__) || defined(__clang__)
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
  static bool firstDataReceived = false;

  if (dataLen == 13 && pData[1] == 0xAA) {
    currentTargetData.targetState = pData[2];
    currentTargetData.movingTargetDistance = pData[3] | (pData[4] << 8);
    currentTargetData.movingTargetEnergy = pData[5];
    currentTargetData.stationaryTargetDistance = pData[6] | (pData[7] << 8);
    currentTargetData.stationaryTargetEnergy = pData[8];
    currentTargetData.detectionDistance = pData[9] | (pData[10] << 8);
    zclSampleLight_updateOccupancyAttribute(currentTargetData.targetState != 0);
    zclSampleLight_updateOccupancyTargetData(
        currentTargetData.movingTargetDistance,
        currentTargetData.stationaryTargetDistance,
        currentTargetData.movingTargetEnergy,
        currentTargetData.stationaryTargetEnergy);

    // On first data reception, read sensor configuration
    if (!firstDataReceived) {
      firstDataReceived = true;
      uart2_write_string("[LD2410] First data received - reading sensor configuration\r\n");

      // Send command sequence: EnableConfig -> ReadParams -> EndConfig
      // Per protocol section 2.4.1: must enable config before any command
      LD2410_sendEnableConfig();
      LD2410_sendReadParams();
      LD2410_sendEndConfig();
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
  zclSampleLight_updateOccupancyTargetData(
      currentTargetData.movingTargetDistance,
      currentTargetData.stationaryTargetDistance,
      currentTargetData.movingTargetEnergy,
      currentTargetData.stationaryTargetEnergy);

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
}

static void LD2410_handleEndConfigAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  uart2_write_string("[LD2410] ACK: End Configuration Mode\r\n");
  uart2_printf("  Result: 0x%04X %s\r\n", result,
               (result == 0x0000) ? "(SUCCESS)" : "(FAILED)");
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
  } else {
    uart2_printf("  Data length: %d (expected >= 27)\r\n", dataLen);
  }
}

static void LD2410_handleEnableEngModeAck(uint16_t result, uint8_t *pData, uint16_t dataLen) {
  uart2_write_string("[LD2410] ACK: Enable Engineering Mode\r\n");
  uart2_printf("  Result: 0x%04X %s\r\n", result,
               (result == 0x0000) ? "(SUCCESS)" : "(FAILED)");

  if (result == 0x0000) {
    uart2_write_string("  Engineering mode enabled - detailed data will be sent\r\n");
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
