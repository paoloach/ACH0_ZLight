
/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    App/app_zigbee.c
  * @author  MCD Application Team
  * @brief   Zigbee Application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "app_common.h"
#include "app_entry.h"
#include "dbg_trace.h"
#include "app_zigbee.h"
#include "zigbee_interface.h"
#include "shci.h"
#include "stm_logging.h"
#include "app_conf.h"
#include "stm32wbxx_core_interface_def.h"
#include "zigbee_types.h"
#include "stm32_seq.h"

/* Private includes -----------------------------------------------------------*/
#include <assert.h>
#include "zcl/zcl.h"
#include "zcl/general/zcl.identify.h"
#include "zcl/general/zcl.groups.h"
#include "zcl/general/zcl.scenes.h"
#include "zcl/general/zcl.diagnostics.h"
#include "zcl/general/zcl.onoff.h"
#include "zcl/general/zcl.level.h"

/* USER CODE BEGIN Includes */
#include "main.h"
#include "hw_if.h"
#include "dbg_uart.h"
#include "zcl/general/zcl.basic.h"
#include "ee.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE END PTD */

/* Private defines -----------------------------------------------------------*/
#define APP_ZIGBEE_STARTUP_FAIL_DELAY               500U
#define CHANNEL                                     15

#define SW1_ENDPOINT                                1

/* Scenes (endpoint 1) specific defines ------------------------------------------------*/
#define ZCL_SCENES_MAX_SCENES_1                      10
/* USER CODE BEGIN Scenes (endpoint 1) defines */
/* USER CODE END Scenes (endpoint 1) defines */

/* Diagnostics (endpoint 1) specific defines ------------------------------------------------*/
#define MIN_SECURITY_1                      ZB_APS_STATUS_UNSECURED
/* USER CODE BEGIN Diagnostics (endpoint 1) defines */
/* USER CODE END Diagnostics (endpoint 1) defines */

/* USER CODE BEGIN PD */
#define APP_ZIGBEE_JOIN_LED_PERIOD_MS    500U
#define APP_ZIGBEE_JOIN_LED_PERIOD_TICKS ((APP_ZIGBEE_JOIN_LED_PERIOD_MS * 1000U) / CFG_TS_TICK_VAL)
/* USER CODE END PD */

/* Private macros ------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* External definition -------------------------------------------------------*/
enum ZbStatusCodeT ZbStartupWait(struct ZigBeeT *zb, struct ZbStartupT *config);

/* USER CODE BEGIN ED */
/* USER CODE END ED */

/* Private function prototypes -----------------------------------------------*/
static void APP_ZIGBEE_StackLayersInit(void);
static void APP_ZIGBEE_ConfigEndpoints(void);
static void APP_ZIGBEE_NwkForm(void);

static void APP_ZIGBEE_TraceError(const char *pMess, uint32_t ErrCode);
static void APP_ZIGBEE_CheckWirelessFirmwareInfo(void);

static void Wait_Getting_Ack_From_M0(void);
static void Receive_Ack_From_M0(void);
static void Receive_Notification_From_M0(void);

static void APP_ZIGBEE_ProcessNotifyM0ToM4(void);
static void APP_ZIGBEE_ProcessRequestM0ToM4(void);

/* USER CODE BEGIN PFP */
static void APP_ZIGBEE_JoinLedToggle(void);
static void APP_ZIGBEE_JoinLedStart(void);
static void APP_ZIGBEE_JoinLedStop(void);
static void APP_ZIGBEE_DumpDiscoveryTable(const char *tag);
static void APP_LIGHT_ApplyPwm(uint8_t level);
static void APP_LIGHT_Refresh(void);

/* NVM persistence helpers --------------------------------------------------- */
static void APP_ZIGBEE_NvmInit(void);
static bool APP_ZIGBEE_PersistLoad(void);
static void APP_ZIGBEE_PersistSaveTask(void);
static void APP_ZIGBEE_PersistNotifyCb(struct ZigBeeT *zb, void *cbarg);
static void APP_ZIGBEE_PersistStartedCb(enum ZbStatusCodeT status, void *arg);

/* Factory-reset button (BTN_LEFT / PA2, active LOW) ------------------------- */
static void APP_ZIGBEE_FactoryResetArm(void);
static void APP_ZIGBEE_FactoryResetPoll(void);
static void APP_ZIGBEE_FactoryResetTask(void);
/* USER CODE END PFP */

/* Private variables ---------------------------------------------------------*/
static TL_CmdPacket_t   *p_ZIGBEE_otcmdbuffer;
static TL_EvtPacket_t   *p_ZIGBEE_notif_M0_to_M4;
static TL_EvtPacket_t   *p_ZIGBEE_request_M0_to_M4;
static __IO uint32_t    CptReceiveNotifyFromM0 = 0;
static __IO uint32_t    CptReceiveRequestFromM0 = 0;

PLACE_IN_SECTION("MB_MEM1") ALIGN(4) static TL_ZIGBEE_Config_t ZigbeeConfigBuffer;
PLACE_IN_SECTION("MB_MEM2") ALIGN(4) static TL_CmdPacket_t ZigbeeOtCmdBuffer;
PLACE_IN_SECTION("MB_MEM2") ALIGN(4) static uint8_t ZigbeeNotifRspEvtBuffer[sizeof(TL_PacketHeader_t) + TL_EVT_HDR_SIZE + 255U];
PLACE_IN_SECTION("MB_MEM2") ALIGN(4) static uint8_t ZigbeeNotifRequestBuffer[sizeof(TL_PacketHeader_t) + TL_EVT_HDR_SIZE + 255U];
uint8_t g_ot_notification_allowed = 0U;

struct zigbee_app_info
{
  bool has_init;
  struct ZigBeeT *zb;
  enum ZbStartType startupControl;
  enum ZbStatusCodeT join_status;
  uint32_t join_delay;
  bool init_after_join;

  struct ZbZclClusterT *identify_server_1;
  struct ZbZclClusterT *groups_server_1;
  struct ZbZclClusterT *scenes_server_1;
  bool diagnostics_server_1;
  struct ZbZclClusterT *onOff_server_1;
  struct ZbZclClusterT *levelControl_server_1;
};
static struct zigbee_app_info zigbee_app_info;

/* OnOff server 1 custom callbacks */
static enum ZclStatusCodeT onOff_server_1_off(struct ZbZclClusterT *cluster, struct ZbZclAddrInfoT *srcInfo, void *arg);
static enum ZclStatusCodeT onOff_server_1_on(struct ZbZclClusterT *cluster, struct ZbZclAddrInfoT *srcInfo, void *arg);
static enum ZclStatusCodeT onOff_server_1_toggle(struct ZbZclClusterT *cluster, struct ZbZclAddrInfoT *srcInfo, void *arg);

static struct ZbZclOnOffServerCallbacksT OnOffServerCallbacks_1 =
{
  .off = onOff_server_1_off,
  .on = onOff_server_1_on,
  .toggle = onOff_server_1_toggle,
};

/* LevelControl server 1 custom callbacks */
static enum ZclStatusCodeT levelControl_server_1_move_to_level(struct ZbZclClusterT *cluster, struct ZbZclLevelClientMoveToLevelReqT *req, struct ZbZclAddrInfoT *srcInfo, void *arg);
static enum ZclStatusCodeT levelControl_server_1_move(struct ZbZclClusterT *cluster, struct ZbZclLevelClientMoveReqT *req, struct ZbZclAddrInfoT *srcInfo, void *arg);
static enum ZclStatusCodeT levelControl_server_1_step(struct ZbZclClusterT *cluster, struct ZbZclLevelClientStepReqT *req, struct ZbZclAddrInfoT *srcInfo, void *arg);
static enum ZclStatusCodeT levelControl_server_1_stop(struct ZbZclClusterT *cluster, struct ZbZclLevelClientStopReqT *req, struct ZbZclAddrInfoT *srcInfo, void *arg);

static struct ZbZclLevelServerCallbacksT LevelServerCallbacks_1 =
{
  .move_to_level = levelControl_server_1_move_to_level,
  .move = levelControl_server_1_move,
  .step = levelControl_server_1_step,
  .stop = levelControl_server_1_stop,
};

/* USER CODE BEGIN PV */
static uint8_t JoinLedTimerId;
static bool    JoinLedTimerActive = false;

extern TIM_HandleTypeDef htim16;
#define DIM_PWM_ARR       65535U
#define DIM_LEVEL_MAX     254U

/* Persistence buffer: 4-byte aligned, with a 4-byte length tag at offset 0
 * (ST_PERSIST_FLASH_DATA_OFFSET) so that EE virtual address 0 carries the
 * blob length, and addresses 1..N carry the blob payload as uint32 words.
 * See AN5492 §8 for the storage layout. */
static union {
  uint32_t words[(ST_PERSIST_MAX_ALLOC_SZ + ST_PERSIST_FLASH_DATA_OFFSET) / 4U];
  uint8_t  bytes[ST_PERSIST_MAX_ALLOC_SZ + ST_PERSIST_FLASH_DATA_OFFSET];
} s_persist_buf;
static unsigned int s_persist_len = 0U;
static bool s_persist_restored = false;

/* Snapshot of the last blob actually committed to EE. The stack fires a
 * persist-notify on many events, but the blob only changes when network state
 * (keys, frame counters, bindings) really moves. Saving only on change cuts
 * EE wear and the page-pool churn that otherwise ends in EE_STATE_ERROR. */
static uint8_t      s_last_saved[ST_PERSIST_MAX_ALLOC_SZ];
static unsigned int s_last_saved_len = 0U;

/* Factory-reset button state.
 * Hold BTN_LEFT (PA2) low for 3 s → wipe EE and reboot. */
#define BTN_POLL_PERIOD_MS       100U
#define BTN_POLL_PERIOD_TICKS    ((BTN_POLL_PERIOD_MS * 1000U) / CFG_TS_TICK_VAL)
#define BTN_HOLD_FOR_RESET_MS    3000U
#define BTN_HOLD_FOR_RESET_TICKS (BTN_HOLD_FOR_RESET_MS / BTN_POLL_PERIOD_MS)
static uint8_t  s_btn_timer_id;
static uint32_t s_btn_hold_count = 0U;
static bool     s_btn_reset_pending = false;
/* USER CODE END PV */
/* Functions Definition ------------------------------------------------------*/

/* OnOff server off 1 command callback */
static enum ZclStatusCodeT onOff_server_1_off(struct ZbZclClusterT *cluster, struct ZbZclAddrInfoT *srcInfo, void *arg)
{
  /* USER CODE BEGIN 0 OnOff server 1 off 1 */
  (void)ZbZclAttrIntegerWrite(cluster, ZCL_ONOFF_ATTR_ONOFF, 0);
  APP_LIGHT_ApplyPwm(0);
  return ZCL_STATUS_SUCCESS;
  /* USER CODE END 0 OnOff server 1 off 1 */
}

/* OnOff server on 1 command callback */
static enum ZclStatusCodeT onOff_server_1_on(struct ZbZclClusterT *cluster, struct ZbZclAddrInfoT *srcInfo, void *arg)
{
  /* USER CODE BEGIN 1 OnOff server 1 on 1 */
  (void)ZbZclAttrIntegerWrite(cluster, ZCL_ONOFF_ATTR_ONOFF, 1);
  APP_LIGHT_Refresh();
  return ZCL_STATUS_SUCCESS;
  /* USER CODE END 1 OnOff server 1 on 1 */
}

/* OnOff server toggle 1 command callback */
static enum ZclStatusCodeT onOff_server_1_toggle(struct ZbZclClusterT *cluster, struct ZbZclAddrInfoT *srcInfo, void *arg)
{
  /* USER CODE BEGIN 2 OnOff server 1 toggle 1 */
  long long current = ZbZclAttrIntegerRead(cluster, ZCL_ONOFF_ATTR_ONOFF, NULL, NULL);
  long long next = (current > 0) ? 0 : 1;
  (void)ZbZclAttrIntegerWrite(cluster, ZCL_ONOFF_ATTR_ONOFF, next);
  if (next == 0) {
    APP_LIGHT_ApplyPwm(0);
  } else {
    APP_LIGHT_Refresh();
  }
  return ZCL_STATUS_SUCCESS;
  /* USER CODE END 2 OnOff server 1 toggle 1 */
}

/* LevelControl server move_to_level 1 command callback */
static enum ZclStatusCodeT levelControl_server_1_move_to_level(struct ZbZclClusterT *cluster, struct ZbZclLevelClientMoveToLevelReqT *req, struct ZbZclAddrInfoT *srcInfo, void *arg)
{
  /* USER CODE BEGIN 3 LevelControl server 1 move_to_level 1 */
  uint8_t level = (req->level > DIM_LEVEL_MAX) ? DIM_LEVEL_MAX : req->level;
  (void)ZbZclAttrIntegerWrite(cluster, ZCL_LEVEL_ATTR_CURRLEVEL, level);
  if (req->with_onoff && zigbee_app_info.onOff_server_1 != NULL) {
    (void)ZbZclAttrIntegerWrite(zigbee_app_info.onOff_server_1,
                                ZCL_ONOFF_ATTR_ONOFF, (level > 0) ? 1 : 0);
  }
  APP_LIGHT_Refresh();
  return ZCL_STATUS_SUCCESS;
  /* USER CODE END 3 LevelControl server 1 move_to_level 1 */
}

/* LevelControl server move 1 command callback */
static enum ZclStatusCodeT levelControl_server_1_move(struct ZbZclClusterT *cluster, struct ZbZclLevelClientMoveReqT *req, struct ZbZclAddrInfoT *srcInfo, void *arg)
{
  /* USER CODE BEGIN 4 LevelControl server 1 move 1 */
  /* Non-time-based: snap to extreme for the requested direction. */
  uint8_t level = (req->mode == ZCL_LEVEL_MODE_DOWN) ? 0U : DIM_LEVEL_MAX;
  (void)ZbZclAttrIntegerWrite(cluster, ZCL_LEVEL_ATTR_CURRLEVEL, level);
  if (req->with_onoff && zigbee_app_info.onOff_server_1 != NULL) {
    (void)ZbZclAttrIntegerWrite(zigbee_app_info.onOff_server_1,
                                ZCL_ONOFF_ATTR_ONOFF, (level > 0) ? 1 : 0);
  }
  APP_LIGHT_Refresh();
  return ZCL_STATUS_SUCCESS;
  /* USER CODE END 4 LevelControl server 1 move 1 */
}

/* LevelControl server step 1 command callback */
static enum ZclStatusCodeT levelControl_server_1_step(struct ZbZclClusterT *cluster, struct ZbZclLevelClientStepReqT *req, struct ZbZclAddrInfoT *srcInfo, void *arg)
{
  /* USER CODE BEGIN 5 LevelControl server 1 step 1 */
  long long current = ZbZclAttrIntegerRead(cluster, ZCL_LEVEL_ATTR_CURRLEVEL, NULL, NULL);
  if (current < 0) current = 0;
  int32_t next = (int32_t)current;
  if (req->mode == ZCL_LEVEL_MODE_DOWN) {
    next -= req->size;
  } else {
    next += req->size;
  }
  if (next < 0) next = 0;
  if (next > (int32_t)DIM_LEVEL_MAX) next = DIM_LEVEL_MAX;
  (void)ZbZclAttrIntegerWrite(cluster, ZCL_LEVEL_ATTR_CURRLEVEL, next);
  if (req->with_onoff && zigbee_app_info.onOff_server_1 != NULL) {
    (void)ZbZclAttrIntegerWrite(zigbee_app_info.onOff_server_1,
                                ZCL_ONOFF_ATTR_ONOFF, (next > 0) ? 1 : 0);
  }
  APP_LIGHT_Refresh();
  return ZCL_STATUS_SUCCESS;
  /* USER CODE END 5 LevelControl server 1 step 1 */
}

/* LevelControl server stop 1 command callback */
static enum ZclStatusCodeT levelControl_server_1_stop(struct ZbZclClusterT *cluster, struct ZbZclLevelClientStopReqT *req, struct ZbZclAddrInfoT *srcInfo, void *arg)
{
  /* USER CODE BEGIN 6 LevelControl server 1 stop 1 */
  return ZCL_STATUS_SUCCESS;
  /* USER CODE END 6 LevelControl server 1 stop 1 */
}

/**
 * @brief  Zigbee application initialization
 * @param  None
 * @retval None
 */
void APP_ZIGBEE_Init(void)
{
  SHCI_CmdStatus_t ZigbeeInitStatus;

  APP_DBG("APP_ZIGBEE_Init");

  /* Check the compatibility with the Coprocessor Wireless Firmware loaded */
  APP_ZIGBEE_CheckWirelessFirmwareInfo();

  /* Register cmdbuffer */
  APP_ZIGBEE_RegisterCmdBuffer(&ZigbeeOtCmdBuffer);

  /* Init config buffer and call TL_ZIGBEE_Init */
  APP_ZIGBEE_TL_INIT();

  /* Register task */
  /* Create the different tasks */
  UTIL_SEQ_RegTask(1U << (uint32_t)CFG_TASK_NOTIFY_FROM_M0_TO_M4, UTIL_SEQ_RFU, APP_ZIGBEE_ProcessNotifyM0ToM4);
  UTIL_SEQ_RegTask(1U << (uint32_t)CFG_TASK_REQUEST_FROM_M0_TO_M4, UTIL_SEQ_RFU, APP_ZIGBEE_ProcessRequestM0ToM4);

  /* Task associated with network creation process */
  UTIL_SEQ_RegTask(1U << CFG_TASK_ZIGBEE_NETWORK_FORM, UTIL_SEQ_RFU, APP_ZIGBEE_NwkForm);

  /* USER CODE BEGIN APP_ZIGBEE_INIT */
  DBG_UART("[init] APP_ZIGBEE_Init: CPU2 ready, wireless FW OK, starting Zigbee stack on M0\r\n");
  APP_ZIGBEE_NvmInit();
  UTIL_SEQ_RegTask(1U << CFG_TASK_ZIGBEE_PERSIST_SAVE, UTIL_SEQ_RFU, APP_ZIGBEE_PersistSaveTask);
  UTIL_SEQ_RegTask(1U << CFG_TASK_ZIGBEE_FACTORY_RESET, UTIL_SEQ_RFU, APP_ZIGBEE_FactoryResetTask);
  APP_ZIGBEE_FactoryResetArm();
  /* USER CODE END APP_ZIGBEE_INIT */

  /* Start the Zigbee on the CPU2 side */
  ZigbeeInitStatus = SHCI_C2_ZIGBEE_Init();
  /* Prevent unused argument(s) compilation warning */
  UNUSED(ZigbeeInitStatus);

  /* Initialize Zigbee stack layers */
  APP_ZIGBEE_StackLayersInit();

}

/**
 * @brief  Initialize Zigbee stack layers
 * @param  None
 * @retval None
 */
static void APP_ZIGBEE_StackLayersInit(void)
{
  APP_DBG("APP_ZIGBEE_StackLayersInit");

  zigbee_app_info.zb = ZbInit(0U, NULL, NULL);
  assert(zigbee_app_info.zb != NULL);

  /* Create the endpoint and cluster(s) */
  APP_ZIGBEE_ConfigEndpoints();

  /* USER CODE BEGIN APP_ZIGBEE_StackLayersInit */
  DBG_UART("[init] StackLayersInit: ZbInit + endpoints OK, arming join-LED\r\n");

  /* Register the persist-notify callback BEFORE attempting startup so that
   * the very first attribute writes that happen during ZbStartupPersist /
   * ZbStartup also schedule a save. */
  (void)ZbPersistNotifyRegister(zigbee_app_info.zb, APP_ZIGBEE_PersistNotifyCb, NULL);

  /* If valid persisted data is in EE, re-enter the network without rejoining. */
  if (APP_ZIGBEE_PersistLoad()) {
    static volatile enum ZbStatusCodeT s_persist_start_status;
    s_persist_start_status = ZB_NWK_STATUS_INVALID_REQUEST;
    enum ZbStatusCodeT st = ZbStartupPersist(
        zigbee_app_info.zb,
        &s_persist_buf.bytes[ST_PERSIST_FLASH_DATA_OFFSET],
        s_persist_len, NULL,
        APP_ZIGBEE_PersistStartedCb, (void *)&s_persist_start_status);
    if (st == ZB_STATUS_SUCCESS) {
      UTIL_SEQ_WaitEvt(EVENT_ZIGBEE_STARTUP_ENDED);
      st = s_persist_start_status;
    }
    if (st == ZB_STATUS_SUCCESS) {
      DBG_UART_Printf("[persist] warm start OK (blob=%u bytes)\r\n",
                      (unsigned)s_persist_len);
      s_persist_restored = true;
      /* Replay the restored attribute values onto the PWM hardware. */
      APP_LIGHT_Refresh();
    } else {
      DBG_UART_Printf("[persist] ZbStartupPersist failed (0x%02x), falling back to join\r\n",
                      (unsigned)st);
    }
  } else {
    DBG_UART("[persist] no valid blob in EE, cold start\r\n");
  }

  if (!s_persist_restored) {
    APP_ZIGBEE_JoinLedStart();
  }
  /* USER CODE END APP_ZIGBEE_StackLayersInit */

  /* Configure the joining parameters */
  zigbee_app_info.join_status = (enum ZbStatusCodeT) 0x01; /* init to error status */
  zigbee_app_info.join_delay = HAL_GetTick(); /* now */
  zigbee_app_info.startupControl = ZbStartTypeJoin;

  /* Initialization Complete */
  zigbee_app_info.has_init = true;

  /* run the task */
  UTIL_SEQ_SetTask(1U << CFG_TASK_ZIGBEE_NETWORK_FORM, CFG_SCH_PRIO_0);
}

/**
 * @brief  Configure Zigbee application endpoints
 * @param  None
 * @retval None
 */
static void APP_ZIGBEE_ConfigEndpoints(void)
{
  struct ZbApsmeAddEndpointReqT req;
  struct ZbApsmeAddEndpointConfT conf;

  memset(&req, 0, sizeof(req));

  /* Endpoint: SW1_ENDPOINT */
  req.profileId = ZCL_PROFILE_HOME_AUTOMATION;
  req.deviceId = ZCL_DEVICE_DIMMABLE_LIGHT;
  req.endpoint = SW1_ENDPOINT;
  ZbZclAddEndpoint(zigbee_app_info.zb, &req, &conf);
  assert(conf.status == ZB_STATUS_SUCCESS);

  /* Identify server */
  zigbee_app_info.identify_server_1 = ZbZclIdentifyServerAlloc(zigbee_app_info.zb, SW1_ENDPOINT, NULL);
  assert(zigbee_app_info.identify_server_1 != NULL);
  ZbZclClusterEndpointRegister(zigbee_app_info.identify_server_1);
  /* Groups server */
  zigbee_app_info.groups_server_1 = ZbZclGroupsServerAlloc(zigbee_app_info.zb, SW1_ENDPOINT);
  assert(zigbee_app_info.groups_server_1 != NULL);
  ZbZclClusterEndpointRegister(zigbee_app_info.groups_server_1);
  /* Scenes server */
  zigbee_app_info.scenes_server_1 = ZbZclScenesServerAlloc(zigbee_app_info.zb, SW1_ENDPOINT, ZCL_SCENES_MAX_SCENES_1);
  assert(zigbee_app_info.scenes_server_1 != NULL);
  ZbZclClusterEndpointRegister(zigbee_app_info.scenes_server_1);
  /* Diagnostics server */
  zigbee_app_info.diagnostics_server_1 = ZbZclDiagServerAlloc(zigbee_app_info.zb, SW1_ENDPOINT, ZCL_PROFILE_HOME_AUTOMATION, MIN_SECURITY_1);
  assert(zigbee_app_info.diagnostics_server_1 != NULL);
  /* OnOff server */
  zigbee_app_info.onOff_server_1 = ZbZclOnOffServerAlloc(zigbee_app_info.zb, SW1_ENDPOINT, &OnOffServerCallbacks_1, NULL);
  assert(zigbee_app_info.onOff_server_1 != NULL);
  ZbZclClusterEndpointRegister(zigbee_app_info.onOff_server_1);
  /* LevelControl server */
  zigbee_app_info.levelControl_server_1 = ZbZclLevelServerAlloc(zigbee_app_info.zb, SW1_ENDPOINT, zigbee_app_info.onOff_server_1, &LevelServerCallbacks_1, NULL);
  assert(zigbee_app_info.levelControl_server_1 != NULL);
  ZbZclClusterEndpointRegister(zigbee_app_info.levelControl_server_1);

  /* USER CODE BEGIN CONFIG_ENDPOINT */
  /* Mark OnOff.OnOff and Level.CurrentLevel as persistable so that the stack
   * notifies us (via ZbPersistNotifyRegister) on every value change and so
   * that ZbStartupPersist restores them on warm boot. */
  (void)ZbZclAttrPersist(zigbee_app_info.onOff_server_1, ZCL_ONOFF_ATTR_ONOFF);
  (void)ZbZclAttrPersist(zigbee_app_info.levelControl_server_1, ZCL_LEVEL_ATTR_CURRLEVEL);

  /* Basic server: set the ModelIdentifier (ZCL string: length byte + chars) */
  static const uint8_t model_identifier[] = {
    11, 'Z', 'L', 'i', 'g', 'h', 't', '_', 'W', 'B', '5', '5'
  };
  (void)ZbZclBasicWriteDirect(zigbee_app_info.zb, SW1_ENDPOINT,
                              ZCL_BASIC_ATTR_MODEL_NAME,
                              model_identifier, sizeof(model_identifier));
  /* Basic server: set the ManufacturerName (ZCL string: length byte + chars) */
  static const uint8_t manufacturer_name[] = {
    20, 'A', 'c', 'h', 'd', 'j', 'i', 'a', 'n', ' ',
        'E', 'l', 'e', 'c', 't', 'r', 'o', 'n', 'i', 'c', 's'
  };
  (void)ZbZclBasicWriteDirect(zigbee_app_info.zb, SW1_ENDPOINT,
                              ZCL_BASIC_ATTR_MFR_NAME,
                              manufacturer_name, sizeof(manufacturer_name));
  /* USER CODE END CONFIG_ENDPOINT */
}

/**
 * @brief  Handle Zigbee network forming and joining
 * @param  None
 * @retval None
 */
static void APP_ZIGBEE_NwkForm(void)
{
  if ((zigbee_app_info.join_status != ZB_STATUS_SUCCESS) && (HAL_GetTick() >= zigbee_app_info.join_delay))
  {
    struct ZbStartupT config;
    enum ZbStatusCodeT status;

    /* Configure Zigbee Logging */
    ZbSetLogging(zigbee_app_info.zb, ZB_LOG_MASK_LEVEL_5, NULL);

    /* Attempt to join a zigbee network */
    ZbStartupConfigGetProDefaults(&config);

    /* Set the centralized network */
    APP_DBG("Network config : APP_STARTUP_CENTRALIZED_ROUTER");
    config.startupControl = zigbee_app_info.startupControl;

    /* Using the default HA preconfigured Link Key */
    memcpy(config.security.preconfiguredLinkKey, sec_key_ha, ZB_SEC_KEYSIZE);

    config.channelList.count = 1;
    config.channelList.list[0].page = 0;
    config.channelList.list[0].channelMask = 1 << CHANNEL; /*Channel in use */

    /* Using ZbStartupWait (blocking) */
    status = ZbStartupWait(zigbee_app_info.zb, &config);

    APP_DBG("ZbStartup Callback (status = 0x%02x)", status);
    zigbee_app_info.join_status = status;

    if (status == ZB_STATUS_SUCCESS)
    {
      zigbee_app_info.join_delay = 0U;
      zigbee_app_info.init_after_join = true;
      APP_DBG("Startup done !\n");
      /* USER CODE BEGIN 7 */
      DBG_UART("[join] join OK, scheduling first persistence save\r\n");
      APP_ZIGBEE_JoinLedStop();
      /* Force a save so the network credentials land in EE even if the
       * stack-side persist notify did not (yet) fire during this join. */
      UTIL_SEQ_SetTask(1U << CFG_TASK_ZIGBEE_PERSIST_SAVE, CFG_SCH_PRIO_0);
      /* USER CODE END 7 */
    }
    else
    {
      APP_DBG("Startup failed, attempting again after a short delay (%d ms)", APP_ZIGBEE_STARTUP_FAIL_DELAY);
      zigbee_app_info.join_delay = HAL_GetTick() + APP_ZIGBEE_STARTUP_FAIL_DELAY;
      /* USER CODE BEGIN 8 */
      /* Warm-start case: ZbStartupPersist already restored the network
       * state in APP_ZIGBEE_StackLayersInit. The redundant ZbStartupWait
       * the generated code just executed is rejected by M0 with 0xc2
       * INVALID_REQUEST — that's expected, swallow it and stop retrying. */
      if (s_persist_restored) {
        DBG_UART("[join] warm-start active — ignoring spurious ZbStartupWait failure and halting retries\r\n");
        zigbee_app_info.join_status = ZB_STATUS_SUCCESS;
        zigbee_app_info.join_delay = 0U;
        zigbee_app_info.init_after_join = true;
        APP_ZIGBEE_JoinLedStop();
        return;
      }
      DBG_UART_Printf("[join] startup attempt failed (status=0x%02x), retrying in %u ms\r\n",
                      (unsigned)status, (unsigned)APP_ZIGBEE_STARTUP_FAIL_DELAY);
      APP_ZIGBEE_DumpDiscoveryTable("scan");
      /* USER CODE END 8 */
    }
  }

  /* If Network forming/joining was not successful reschedule the current task to retry the process */
  if (zigbee_app_info.join_status != ZB_STATUS_SUCCESS)
  {
    UTIL_SEQ_SetTask(1U << CFG_TASK_ZIGBEE_NETWORK_FORM, CFG_SCH_PRIO_0);
  }
  /* USER CODE BEGIN NW_FORM */
  /* USER CODE END NW_FORM */
}

/*************************************************************
 * ZbStartupWait Blocking Call
 *************************************************************/
struct ZbStartupWaitInfo
{
  bool active;
  enum ZbStatusCodeT status;
};

static void ZbStartupWaitCb(enum ZbStatusCodeT status, void *cb_arg)
{
  struct ZbStartupWaitInfo *info = cb_arg;

  info->status = status;
  info->active = false;
  UTIL_SEQ_SetEvt(EVENT_ZIGBEE_STARTUP_ENDED);
}

enum ZbStatusCodeT ZbStartupWait(struct ZigBeeT *zb, struct ZbStartupT *config)
{
  struct ZbStartupWaitInfo *info;
  enum ZbStatusCodeT status;

  info = malloc(sizeof(struct ZbStartupWaitInfo));
  if (info == NULL)
  {
    return ZB_STATUS_ALLOC_FAIL;
  }
  memset(info, 0, sizeof(struct ZbStartupWaitInfo));

  info->active = true;
  status = ZbStartup(zb, config, ZbStartupWaitCb, info);
  if (status != ZB_STATUS_SUCCESS)
  {
    free(info);
    return status;
  }

  UTIL_SEQ_WaitEvt(EVENT_ZIGBEE_STARTUP_ENDED);
  status = info->status;
  free(info);
  return status;
}

/**
 * @brief  Trace the error or the warning reported.
 * @param  ErrId :
 * @param  ErrCode
 * @retval None
 */
void APP_ZIGBEE_Error(uint32_t ErrId, uint32_t ErrCode)
{
  switch (ErrId)
  {
    default:
      APP_ZIGBEE_TraceError("ERROR Unknown ", 0);
      break;
  }
}

/*************************************************************
 *
 * LOCAL FUNCTIONS
 *
 *************************************************************/

/**
 * @brief  Warn the user that an error has occurred.
 *
 * @param  pMess  : Message associated to the error.
 * @param  ErrCode: Error code associated to the module (Zigbee or other module if any)
 * @retval None
 */
static void APP_ZIGBEE_TraceError(const char *pMess, uint32_t ErrCode)
{
  APP_DBG("**** Fatal error = %s (Err = %d)", pMess, ErrCode);
  /* USER CODE BEGIN TRACE_ERROR */
  DBG_UART("[FATAL] APP_ZIGBEE_TraceError fired (likely missing/incompatible CPU2 wireless FW)\r\n");
  (void)pMess;
  (void)ErrCode;
  /* USER CODE END TRACE_ERROR */

}

/**
 * @brief Check if the Coprocessor Wireless Firmware loaded supports Zigbee
 *        and display associated information
 * @param  None
 * @retval None
 */
static void APP_ZIGBEE_CheckWirelessFirmwareInfo(void)
{
  WirelessFwInfo_t wireless_info_instance;
  WirelessFwInfo_t *p_wireless_info = &wireless_info_instance;

  if (SHCI_GetWirelessFwInfo(p_wireless_info) != SHCI_Success)
  {
    APP_ZIGBEE_Error((uint32_t)ERR_ZIGBEE_CHECK_WIRELESS, (uint32_t)ERR_INTERFACE_FATAL);
  }
  else
  {
    APP_DBG("**********************************************************");
    APP_DBG("WIRELESS COPROCESSOR FW:");
    /* Print version */
    APP_DBG("VERSION ID = %d.%d.%d", p_wireless_info->VersionMajor, p_wireless_info->VersionMinor, p_wireless_info->VersionSub);

    switch (p_wireless_info->StackType)
    {
      case INFO_STACK_TYPE_ZIGBEE_FFD:
        APP_DBG("FW Type : FFD Zigbee stack");
        break;

      case INFO_STACK_TYPE_ZIGBEE_RFD:
        APP_DBG("FW Type : RFD Zigbee stack");
        break;

      default:
        /* No Zigbee device supported ! */
        APP_ZIGBEE_Error((uint32_t)ERR_ZIGBEE_CHECK_WIRELESS, (uint32_t)ERR_INTERFACE_FATAL);
        break;
    }

    /* print the application name */
    char *__PathProject__ = (strstr(__FILE__, "Zigbee") ? strstr(__FILE__, "Zigbee") + 7 : __FILE__);
    char *pdel = NULL;
    if((strchr(__FILE__, '/')) == NULL)
    {
      pdel = strchr(__PathProject__, '\\');
    }
    else
    {
      pdel = strchr(__PathProject__, '/');
    }

    int index = (int)(pdel - __PathProject__);
    APP_DBG("Application flashed: %*.*s", index, index, __PathProject__);

    /* print channel */
    APP_DBG("Channel used: %d", CHANNEL);
    /* print Link Key */
    APP_DBG("Link Key: %.16s", sec_key_ha);
    /* print Link Key value hex */
    char Z09_LL_string[ZB_SEC_KEYSIZE*3+1];
    Z09_LL_string[0] = 0;
    for (int str_index = 0; str_index < ZB_SEC_KEYSIZE; str_index++)
    {
      sprintf(&Z09_LL_string[str_index*3], "%02x ", sec_key_ha[str_index]);
    }

    APP_DBG("Link Key value: %s", Z09_LL_string);
    /* print clusters allocated */
    APP_DBG("Clusters allocated are:");
    APP_DBG("identify Server on Endpoint %d", SW1_ENDPOINT);
    APP_DBG("groups Server on Endpoint %d", SW1_ENDPOINT);
    APP_DBG("scenes Server on Endpoint %d", SW1_ENDPOINT);
    APP_DBG("diagnostics Server on Endpoint %d", SW1_ENDPOINT);
    APP_DBG("onOff Server on Endpoint %d", SW1_ENDPOINT);
    APP_DBG("levelControl Server on Endpoint %d", SW1_ENDPOINT);
    APP_DBG("**********************************************************");
  }
}

/*************************************************************
 *
 * WRAP FUNCTIONS
 *
 *************************************************************/

void APP_ZIGBEE_RegisterCmdBuffer(TL_CmdPacket_t *p_buffer)
{
  p_ZIGBEE_otcmdbuffer = p_buffer;
}

Zigbee_Cmd_Request_t * ZIGBEE_Get_OTCmdPayloadBuffer(void)
{
  return (Zigbee_Cmd_Request_t *)p_ZIGBEE_otcmdbuffer->cmdserial.cmd.payload;
}

Zigbee_Cmd_Request_t * ZIGBEE_Get_OTCmdRspPayloadBuffer(void)
{
  return (Zigbee_Cmd_Request_t *)((TL_EvtPacket_t *)p_ZIGBEE_otcmdbuffer)->evtserial.evt.payload;
}

Zigbee_Cmd_Request_t * ZIGBEE_Get_NotificationPayloadBuffer(void)
{
  return (Zigbee_Cmd_Request_t *)(p_ZIGBEE_notif_M0_to_M4)->evtserial.evt.payload;
}

Zigbee_Cmd_Request_t * ZIGBEE_Get_M0RequestPayloadBuffer(void)
{
  return (Zigbee_Cmd_Request_t *)(p_ZIGBEE_request_M0_to_M4)->evtserial.evt.payload;
}

/**
 * @brief  This function is used to transfer the commands from the M4 to the M0.
 *
 * @param   None
 * @return  None
 */
void ZIGBEE_CmdTransfer(void)
{
  Zigbee_Cmd_Request_t *cmd_req = (Zigbee_Cmd_Request_t *)p_ZIGBEE_otcmdbuffer->cmdserial.cmd.payload;

  /* Zigbee OT command cmdcode range 0x280 .. 0x3DF = 352 */
  p_ZIGBEE_otcmdbuffer->cmdserial.cmd.cmdcode = 0x280U;
  /* Size = otCmdBuffer->Size (Number of OT cmd arguments : 1 arg = 32bits so multiply by 4 to get size in bytes)
   * + ID (4 bytes) + Size (4 bytes) */
  p_ZIGBEE_otcmdbuffer->cmdserial.cmd.plen = 8U + (cmd_req->Size * 4U);

  TL_ZIGBEE_SendM4RequestToM0();

  /* Wait completion of cmd */
  Wait_Getting_Ack_From_M0();
}

/**
 * @brief  This function is used to transfer the commands from the M4 to the M0 with notification
 *
 * @param   None
 * @return  None
 */
void ZIGBEE_CmdTransferWithNotif(void)
{
        g_ot_notification_allowed = 1;
        ZIGBEE_CmdTransfer();
}

/**
 * @brief  This function is called when the M0+ acknowledge the fact that it has received a Cmd
 *
 *
 * @param   Otbuffer : a pointer to TL_EvtPacket_t
 * @return  None
 */
void TL_ZIGBEE_CmdEvtReceived(TL_EvtPacket_t *Otbuffer)
{
  /* Prevent unused argument(s) compilation warning */
  UNUSED(Otbuffer);

  Receive_Ack_From_M0();
}

/**
 * @brief  This function is called when notification from M0+ is received.
 *
 * @param   Notbuffer : a pointer to TL_EvtPacket_t
 * @return  None
 */
void TL_ZIGBEE_NotReceived(TL_EvtPacket_t *Notbuffer)
{
  p_ZIGBEE_notif_M0_to_M4 = Notbuffer;

  Receive_Notification_From_M0();
}

/**
 * @brief  This function is called before sending any ot command to the M0
 *         core. The purpose of this function is to be able to check if
 *         there are no notifications coming from the M0 core which are
 *         pending before sending a new ot command.
 * @param  None
 * @retval None
 */
void Pre_ZigbeeCmdProcessing(void)
{
  UTIL_SEQ_WaitEvt(EVENT_SYNCHRO_BYPASS_IDLE);
}

/**
 * @brief  This function waits for getting an acknowledgment from the M0.
 *
 * @param  None
 * @retval None
 */
static void Wait_Getting_Ack_From_M0(void)
{
  UTIL_SEQ_WaitEvt(EVENT_ACK_FROM_M0_EVT);
}

/**
 * @brief  Receive an acknowledgment from the M0+ core.
 *         Each command send by the M4 to the M0 are acknowledged.
 *         This function is called under interrupt.
 * @param  None
 * @retval None
 */
static void Receive_Ack_From_M0(void)
{
  UTIL_SEQ_SetEvt(EVENT_ACK_FROM_M0_EVT);
}

/**
 * @brief  Receive a notification from the M0+ through the IPCC.
 *         This function is called under interrupt.
 * @param  None
 * @retval None
 */
static void Receive_Notification_From_M0(void)
{
  CptReceiveNotifyFromM0++;
  UTIL_SEQ_SetTask(1U << (uint32_t)CFG_TASK_NOTIFY_FROM_M0_TO_M4, CFG_SCH_PRIO_0);
}

/**
 * @brief  This function is called when a request from M0+ is received.
 *
 * @param   Notbuffer : a pointer to TL_EvtPacket_t
 * @return  None
 */
void TL_ZIGBEE_M0RequestReceived(TL_EvtPacket_t *Reqbuffer)
{
  p_ZIGBEE_request_M0_to_M4 = Reqbuffer;

  CptReceiveRequestFromM0++;
  UTIL_SEQ_SetTask(1U << (uint32_t)CFG_TASK_REQUEST_FROM_M0_TO_M4, CFG_SCH_PRIO_0);
}

/**
 * @brief Perform initialization of TL for Zigbee.
 * @param  None
 * @retval None
 */
void APP_ZIGBEE_TL_INIT(void)
{
  ZigbeeConfigBuffer.p_ZigbeeOtCmdRspBuffer = (uint8_t *)&ZigbeeOtCmdBuffer;
  ZigbeeConfigBuffer.p_ZigbeeNotAckBuffer = (uint8_t *)ZigbeeNotifRspEvtBuffer;
  ZigbeeConfigBuffer.p_ZigbeeNotifRequestBuffer = (uint8_t *)ZigbeeNotifRequestBuffer;
  TL_ZIGBEE_Init(&ZigbeeConfigBuffer);
}

/**
 * @brief Process the messages coming from the M0.
 * @param  None
 * @retval None
 */
static void APP_ZIGBEE_ProcessNotifyM0ToM4(void)
{
  if (CptReceiveNotifyFromM0 != 0)
  {
    /* Reset counter */
    CptReceiveNotifyFromM0 = 0;
    Zigbee_CallBackProcessing();
  }
}

/**
 * @brief Process the requests coming from the M0.
 * @param  None
 * @retval None
 */
static void APP_ZIGBEE_ProcessRequestM0ToM4(void)
{
  if (CptReceiveRequestFromM0 != 0)
  {
    CptReceiveRequestFromM0 = 0;
    Zigbee_M0RequestProcessing();
  }
}

/* USER CODE BEGIN FD_LOCAL_FUNCTIONS */
static void APP_ZIGBEE_JoinLedToggle(void)
{
  HAL_GPIO_TogglePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin);
  HAL_GPIO_TogglePin(LED_RED_GPIO_Port, LED_RED_Pin);
}

static void APP_ZIGBEE_JoinLedStart(void)
{
  if (JoinLedTimerActive)
  {
    return;
  }

  HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin, GPIO_PIN_RESET);

  if (HW_TS_Create(CFG_TIM_PROC_ID_ISR, &JoinLedTimerId, hw_ts_Repeated,
                   APP_ZIGBEE_JoinLedToggle) != hw_ts_Successful)
  {
    DBG_UART("[join] LED blink: timer create FAILED\r\n");
    return;
  }
  HW_TS_Start(JoinLedTimerId, APP_ZIGBEE_JOIN_LED_PERIOD_TICKS);
  JoinLedTimerActive = true;
  DBG_UART("[join] LED blink START (joining in progress)\r\n");
}

static void APP_ZIGBEE_JoinLedStop(void)
{
  if (!JoinLedTimerActive)
  {
    return;
  }
  HW_TS_Stop(JoinLedTimerId);
  HW_TS_Delete(JoinLedTimerId);
  JoinLedTimerActive = false;

  HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin, GPIO_PIN_RESET);
  DBG_UART("[join] LED blink STOP (joining phase ended)\r\n");
}

static void APP_ZIGBEE_DumpDiscoveryTable(const char *tag)
{
  struct ZbNwkDiscoveryInfoT entry;
  unsigned int found = 0;

  if (zigbee_app_info.zb == NULL) {
    return;
  }

  for (unsigned int i = 0; i < 16U; i++) {
    enum ZbStatusCodeT s = ZbNwkGetIndex(zigbee_app_info.zb, ZB_NWK_NIB_ID_DiscoveryTable,
                                         &entry, sizeof(entry), i);
    if (s != ZB_STATUS_SUCCESS) {
      break;
    }
    if (entry.nwkAddr == ZB_NWK_ADDR_UNDEFINED) {
      continue;
    }

    uint32_t epid_hi = (uint32_t)(entry.epid >> 32);
    uint32_t epid_lo = (uint32_t)(entry.epid & 0xFFFFFFFFU);

    DBG_UART_Printf("[%s] net#%u PAN=0x%04X EPID=%08lX%08lX ch=%u lqi=%u depth=%u "
                    "permitJoin=%d router=%d endDev=%d stackProf=%u\r\n",
                    tag, found, (unsigned)entry.panId,
                    (unsigned long)epid_hi, (unsigned long)epid_lo,
                    (unsigned)entry.logicalChannel, (unsigned)entry.lqi,
                    (unsigned)entry.nwkDepth,
                    (int)entry.permitJoin, (int)entry.routerCapacity,
                    (int)entry.endDevCapacity, (unsigned)entry.stackProfile);
    found++;
  }

  if (found == 0) {
    DBG_UART_Printf("[%s] no networks in NWK discovery table (channel %u silent or scan empty)\r\n",
                    tag, (unsigned)CHANNEL);
  } else {
    DBG_UART_Printf("[%s] %u network(s) total\r\n", tag, found);
  }
}

static void APP_LIGHT_ApplyPwm(uint8_t level)
{
  uint32_t ccr = ((uint32_t)level * DIM_PWM_ARR) / DIM_LEVEL_MAX;
  if (ccr > DIM_PWM_ARR) {
    ccr = DIM_PWM_ARR;
  }
  __HAL_TIM_SET_COMPARE(&htim16, TIM_CHANNEL_1, ccr);
}

static void APP_LIGHT_Refresh(void)
{
  if (zigbee_app_info.onOff_server_1 == NULL || zigbee_app_info.levelControl_server_1 == NULL) {
    return;
  }
  long long onoff = ZbZclAttrIntegerRead(zigbee_app_info.onOff_server_1,
                                         ZCL_ONOFF_ATTR_ONOFF, NULL, NULL);
  if (onoff <= 0) {
    APP_LIGHT_ApplyPwm(0);
    return;
  }
  long long level = ZbZclAttrIntegerRead(zigbee_app_info.levelControl_server_1,
                                         ZCL_LEVEL_ATTR_CURRLEVEL, NULL, NULL);
  if (level < 0) level = 0;
  if (level > (long long)DIM_LEVEL_MAX) level = DIM_LEVEL_MAX;
  APP_LIGHT_ApplyPwm((uint8_t)level);
}

/*--------------------------------------------------------------------------
 * NVM persistence layer
 *
 * Storage layout in EE (bank 0):
 *   addr 0      → uint32 length (= bytes of persist blob)
 *   addr 1..N   → blob payload, packed 4 bytes per record
 *
 * APP_ZIGBEE_NvmInit         : EE_Init at boot
 * APP_ZIGBEE_PersistLoad     : restore blob from EE into s_persist_buf
 * APP_ZIGBEE_PersistSaveTask : ZbPersistGet + EE_Write loop (sequencer task)
 * APP_ZIGBEE_PersistNotifyCb : stack callback → schedules the save task
 *--------------------------------------------------------------------------*/

static void APP_ZIGBEE_NvmInit(void)
{
  DBG_UART_Printf("[persist] EE base=0x%08lX size=%u bytes (bank0 max_nb=%u, max_blob=%u)\r\n",
                  (unsigned long)(FLASH_BASE + CFG_NVM_BASE_ADDRESS),
                  (unsigned)CFG_EE_BANK0_SIZE,
                  (unsigned)CFG_EE_BANK0_MAX_NB,
                  (unsigned)ST_PERSIST_MAX_ALLOC_SZ);
  int rc = EE_Init(0 /* recover, don't reformat */,
                   FLASH_BASE + CFG_NVM_BASE_ADDRESS);
  if (rc != EE_OK) {
    /* Cold-start with corrupted EE: force a format. */
    DBG_UART_Printf("[persist] EE_Init recover failed (%d), reformatting\r\n", rc);
    rc = EE_Init(1, FLASH_BASE + CFG_NVM_BASE_ADDRESS);
    DBG_UART_Printf("[persist] EE_Init format result rc=%d\r\n", rc);
  } else {
    DBG_UART("[persist] EE_Init recover OK\r\n");
  }
}

static bool APP_ZIGBEE_PersistLoad(void)
{
  uint32_t len_word = 0U;
  int rc = EE_Read(0 /* bank */, 0 /* len tag addr */, &len_word);
  if (rc != EE_OK) {
    return false; /* never written */
  }
  if (len_word == 0U || len_word > ST_PERSIST_MAX_ALLOC_SZ) {
    DBG_UART_Printf("[persist] EE length tag invalid (%lu)\r\n", (unsigned long)len_word);
    return false;
  }
  unsigned int nwords = (len_word + 3U) / 4U;
  for (unsigned int i = 0; i < nwords; i++) {
    uint32_t w = 0U;
    if (EE_Read(0, (uint16_t)(i + 1U), &w) != EE_OK) {
      DBG_UART_Printf("[persist] EE_Read word %u failed\r\n", i);
      return false;
    }
    s_persist_buf.words[i + (ST_PERSIST_FLASH_DATA_OFFSET / 4U)] = w;
  }
  s_persist_len = (unsigned int)len_word;
  /* Seed the dedup cache: a warm-start re-save of this identical blob is then
   * skipped instead of needlessly burning an EE write cycle. */
  memcpy(s_last_saved, &s_persist_buf.bytes[ST_PERSIST_FLASH_DATA_OFFSET], s_persist_len);
  s_last_saved_len = s_persist_len;
  return true;
}

static void APP_ZIGBEE_PersistSaveTask(void)
{
  DBG_UART("[persist] save task entered\r\n");
  if (zigbee_app_info.zb == NULL) {
    DBG_UART("[persist] save aborted: zb is NULL\r\n");
    return;
  }
  unsigned int blob_len = ZbPersistGet(zigbee_app_info.zb,
                                       &s_persist_buf.bytes[ST_PERSIST_FLASH_DATA_OFFSET],
                                       ST_PERSIST_MAX_ALLOC_SZ);
  DBG_UART_Printf("[persist] ZbPersistGet returned %u bytes (max=%u)\r\n",
                  blob_len, (unsigned)ST_PERSIST_MAX_ALLOC_SZ);
  if (blob_len == 0U || blob_len > ST_PERSIST_MAX_ALLOC_SZ) {
    DBG_UART("[persist] blob length out of range, skipping save\r\n");
    return;
  }
  s_persist_len = blob_len;

  /* Dedup: skip the write entirely when the blob is byte-identical to what we
   * last committed. This is what keeps the persist-notify storm from churning
   * the EE page pool. */
  if (blob_len == s_last_saved_len &&
      memcmp(&s_persist_buf.bytes[ST_PERSIST_FLASH_DATA_OFFSET],
             s_last_saved, blob_len) == 0) {
    DBG_UART_Printf("[persist] blob unchanged (%u bytes), skipping save\r\n", blob_len);
    return;
  }

  bool clean_needed = false;

  /* Write length tag first so a half-finished write is detected on next load. */
  int rc = EE_Write(0, 0, (uint32_t)blob_len);
  if (rc == EE_CLEAN_NEEDED) {
    clean_needed = true;
  } else if (rc != EE_OK) {
    DBG_UART_Printf("[persist] EE_Write(len=%u) failed rc=%d\r\n", blob_len, rc);
    return;
  }
  unsigned int nwords = (blob_len + 3U) / 4U;
  for (unsigned int i = 0; i < nwords; i++) {
    uint32_t w = s_persist_buf.words[i + (ST_PERSIST_FLASH_DATA_OFFSET / 4U)];
    rc = EE_Write(0, (uint16_t)(i + 1U), w);
    if (rc == EE_CLEAN_NEEDED) {
      clean_needed = true;
    } else if (rc != EE_OK) {
      DBG_UART_Printf("[persist] EE_Write word %u (val=0x%08lX) failed rc=%d\r\n",
                      i, (unsigned long)w, rc);
      return;
    }
  }

  /* Cache the committed blob for the next dedup comparison. */
  memcpy(s_last_saved, &s_persist_buf.bytes[ST_PERSIST_FLASH_DATA_OFFSET], blob_len);
  s_last_saved_len = blob_len;

  DBG_UART_Printf("[persist] saved %u bytes to EE (%u words)\r\n", blob_len, nwords);

  /* The EE driver mandates EE_Clean() after (and only after) a write returned
   * EE_CLEAN_NEEDED. Skipping it leaves the obsolete page pool unreclaimed
   * until writes fail with EE_STATE_ERROR (rc=5) — the bug this fixes. */
  if (clean_needed) {
    int crc = EE_Clean(0 /* bank */, 0 /* polling mode */);
    DBG_UART_Printf("[persist] EE_Clean done rc=%d\r\n", crc);
  }
}

static void APP_ZIGBEE_PersistNotifyCb(struct ZigBeeT *zb, void *cbarg)
{
  (void)zb;
  (void)cbarg;
  static uint32_t s_notify_count = 0U;
  s_notify_count++;
  /* Note: this runs in stack context (ISR or task) — avoid heavy logging. */
  DBG_UART_Printf("[persist] notify #%lu (scheduling save)\r\n",
                  (unsigned long)s_notify_count);
  UTIL_SEQ_SetTask(1U << CFG_TASK_ZIGBEE_PERSIST_SAVE, CFG_SCH_PRIO_0);
}

static void APP_ZIGBEE_PersistStartedCb(enum ZbStatusCodeT status, void *arg)
{
  volatile enum ZbStatusCodeT *out = (volatile enum ZbStatusCodeT *)arg;
  if (out != NULL) {
    *out = status;
  }
  UTIL_SEQ_SetEvt(EVENT_ZIGBEE_STARTUP_ENDED);
}

/*--------------------------------------------------------------------------
 * Factory-reset button
 *
 * BTN_LEFT (PA2, active LOW) is polled every 100 ms from a hw_ts repeated
 * timer that fires in ISR context. The ISR cannot do flash erase or system
 * reset directly, so when the hold reaches 3 s it sets a flag and posts
 * CFG_TASK_ZIGBEE_FACTORY_RESET to the sequencer; the task then formats
 * the EE bank and triggers NVIC_SystemReset.
 *--------------------------------------------------------------------------*/

static void APP_ZIGBEE_FactoryResetArm(void)
{
  s_btn_hold_count = 0U;
  s_btn_reset_pending = false;
  if (HW_TS_Create(CFG_TIM_PROC_ID_ISR, &s_btn_timer_id, hw_ts_Repeated,
                   APP_ZIGBEE_FactoryResetPoll) != hw_ts_Successful) {
    DBG_UART("[reset] FactoryResetArm: HW_TS_Create FAILED\r\n");
    return;
  }
  HW_TS_Start(s_btn_timer_id, BTN_POLL_PERIOD_TICKS);
}

static void APP_ZIGBEE_FactoryResetPoll(void)
{
  if (s_btn_reset_pending) {
    return; /* task already scheduled, nothing more to do */
  }
  GPIO_PinState pin = HAL_GPIO_ReadPin(BTN_LEFT_GPIO_Port, BTN_LEFT_Pin);
  if (pin == GPIO_PIN_RESET) {
    s_btn_hold_count++;
    /* Visual feedback while the user keeps holding. */
    if (s_btn_hold_count == 10U) {
      HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin, GPIO_PIN_SET);
    }
    if (s_btn_hold_count >= BTN_HOLD_FOR_RESET_TICKS) {
      s_btn_reset_pending = true;
      UTIL_SEQ_SetTask(1U << CFG_TASK_ZIGBEE_FACTORY_RESET, CFG_SCH_PRIO_0);
    }
  } else {
    if (s_btn_hold_count >= 10U) {
      /* User released before the 3 s threshold — turn off feedback LED. */
      HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin, GPIO_PIN_RESET);
    }
    s_btn_hold_count = 0U;
  }
}

static void APP_ZIGBEE_FactoryResetTask(void)
{
  DBG_UART("[reset] FACTORY RESET triggered — wiping EE and rebooting\r\n");
  HW_TS_Stop(s_btn_timer_id);

  /* Wipe persistence: format=1 erases both EE pages. */
  int rc = EE_Init(1, FLASH_BASE + CFG_NVM_BASE_ADDRESS);
  if (rc != EE_OK) {
    DBG_UART_Printf("[reset] EE format failed (%d) — rebooting anyway\r\n", rc);
  } else {
    DBG_UART("[reset] EE cleared, rebooting\r\n");
  }

  /* Light up both LEDs as final feedback. */
  HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, GPIO_PIN_SET);
  HAL_Delay(200);
  NVIC_SystemReset();
}
/* USER CODE END FD_LOCAL_FUNCTIONS */
