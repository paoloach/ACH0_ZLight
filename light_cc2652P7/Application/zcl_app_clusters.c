/**************************************************************************************************
  Filename:       zcl_app_clusters.c
  Revised:        $Date: 2026-01-03 $
  Revision:       $Revision: 1.0 $

  Description:    ZCL cluster handlers for Light application (OnOff, Level Control, Scenes).

**************************************************************************************************/

/*********************************************************************
 * INCLUDES
 */
#include "zcl_app_clusters.h"
#include "zcl_app_internal.h"
#include "zcl_app.h"
#include "zcl_app_ui.h"
#include "zcl_app_uart.h"
#include "zstackapi.h"

#include "zcl.h"
#include "zcl_general.h"
#include "zcl_ha.h"
#include "bdb_interface.h"
#include <ti/sysbios/knl/Clock.h>
#include "util_timer.h"

/*********************************************************************
 * EXTERNAL VARIABLES
 */
extern uint8_t zclSampleLight_OnOff;
extern uint8_t zclSampleLight_LevelCurrentLevel;
extern uint8_t zclSampleLight_LevelLastLevel;
extern uint8_t zclSampleLight_LevelOnLevel;
extern uint16_t zclSampleLight_LevelOnOffTransitionTime;
extern uint16_t zclSampleLight_LevelOnTransitionTime;
extern uint16_t zclSampleLight_LevelOffTransitionTime;
extern uint8_t zclSampleLight_LevelChangeCmd;
extern uint8_t zclSampleLight_NewLevel;
extern int32_t zclSampleLight_CurrentLevel32;
extern bool zclSampleLight_NewLevelUp;
extern uint32_t zclSampleLight_TimeInterval;
extern bool zclSampleLight_WithOnOff;

extern ClockP_Handle LevelControlClkHandle;
extern ClockP_Struct LevelControlClkStruct;

// For posting events
extern uint32_t appServiceTaskEvents;
extern Semaphore_Handle appSemHandle;

/*********************************************************************
 * EXTERNAL FUNCTIONS
 */
extern void zclSampleLight_updateOnOffAttribute(uint8_t OnOff);
extern void zclSampleLight_updateCurrentLevelAttribute(uint8_t CurrentLevel);
extern uint8_t zclSampleLight_getOnOffAttribute(void);
extern uint8_t zclSampleLight_getCurrentLevelAttribute(void);
extern void zclSampleLight_UpdateLedState(void);

/*********************************************************************
 * LOCAL FUNCTIONS
 */

 
void zclSampleLight_OnOffCB(uint8_t cmd) {
  afIncomingMSGPacket_t *pPtr = zcl_getRawAFMsg();

  uint8_t OnOff = 0xFE; // initialize to invalid

  zclSampleLight_DstAddr.addr.shortAddr = pPtr->srcAddr.addr.shortAddr;

  // Turn on the light
  if (cmd == COMMAND_ON_OFF_ON) {
    OnOff = LIGHT_ON;
  }
  // Turn off the light
  else if (cmd == COMMAND_ON_OFF_OFF) {
    OnOff = LIGHT_OFF;
  }
  // Toggle the light
  else if (cmd == COMMAND_ON_OFF_TOGGLE) {
#ifdef ZCL_LEVEL_CTRL
    if (zclSampleLight_LevelRemainingTime > 0) {
      if (zclSampleLight_NewLevelUp) {
        OnOff = LIGHT_OFF;
      } else {
        OnOff = LIGHT_ON;
      }
    } else
#endif
    {
      if (zclSampleLight_getOnOffAttribute() == LIGHT_ON) {
        OnOff = LIGHT_OFF;
      } else {
        OnOff = LIGHT_ON;
      }
    }
  }

  if (((zclSampleLight_getOnOffAttribute() == LIGHT_ON) &&
       (OnOff == LIGHT_ON)) ||
      ((zclSampleLight_getOnOffAttribute() == LIGHT_OFF) &&
       (OnOff == LIGHT_OFF))) {
    // if light is on and received an on command, ignore it.
    // if light is off and received an off command, ignore it.
    return;
  }

#ifdef ZCL_LEVEL_CTRL
  zclSampleLight_LevelChangeCmd =
      (OnOff == LIGHT_ON ? LEVEL_CHANGED_BY_ON_CMD : LEVEL_CHANGED_BY_OFF_CMD);
  zclSampleLight_DefaultMove(OnOff);
#else
  zclSampleLight_updateOnOffAttribute(OnOff);
#endif

  zclSampleLight_UpdateLedState();

#if defined(USE_DMM) && defined(BLE_START)
  // update BLE application
  RemoteDisplay_updateLightProfData();
#endif // defined(USE_DMM) && defined(BLE_START)


}


void zclSampleLight_DefaultMove(uint8_t OnOff) {
  uint8_t newLevel;
  uint32_t rate; // fixed point decimal (3 places, eg. 16.345)
  uint16_t time;

  // if moving to on position, move to on level
  if (OnOff) {
    if (zclSampleLight_getOnOffAttribute() == LIGHT_OFF) {
      zclSampleLight_updateCurrentLevelAttribute(ATTR_LEVEL_MIN_LEVEL);
    }

    if (zclSampleLight_LevelOnLevel == ATTR_LEVEL_ON_LEVEL_NO_EFFECT) {
      // The last Level (before going OFF) should be used)
      newLevel = zclSampleLight_LevelLastLevel;
    } else {
      newLevel = zclSampleLight_LevelOnLevel;
    }

    time = zclSampleLight_LevelOnTransitionTime;

  } else {
    newLevel = ATTR_LEVEL_MIN_LEVEL;

    time = zclSampleLight_LevelOffTransitionTime;
  }

  // else use OnOffTransitionTime if set (not 0xffff)
  if (time == 0xFFFF) {
    time = zclSampleLight_LevelOnOffTransitionTime;
  }

  // else as fast as possible
  if (time == 0xFFFF) {
    time = 1;
  }

  // calculate rate based on time (int 10ths) for full transition (1-254)
  rate = 255000 / time; // units per tick, fixed point, 3 decimal places (e.g.
                        // 8500 = 8.5 units per tick)

  // start up state machine.
  zclSampleLight_WithOnOff = TRUE;
  zclSampleLight_MoveBasedOnRate(newLevel, rate);
}


void zclSampleLight_LevelControlMoveToLevelCB(zclLCMoveToLevel_t *pCmd) {
  zclSampleLight_LevelChangeCmd = LEVEL_CHANGED_BY_LEVEL_CMD;

  zclSampleLight_WithOnOff = pCmd->withOnOff;
  zclSampleLight_MoveBasedOnTime(pCmd->level, pCmd->transitionTime);
}


void zclSampleLight_LevelControlMoveCB(zclLCMove_t *pCmd) {
  uint8_t newLevel;
  uint32_t rate;

  // convert rate from units per second to units per tick (10ths of seconds)
  // and move at that right up or down
  zclSampleLight_WithOnOff = pCmd->withOnOff;

  if (pCmd->moveMode == LEVEL_MOVE_UP) {
    newLevel = ATTR_LEVEL_MAX_LEVEL; // fully on
  } else {
    newLevel = ATTR_LEVEL_MIN_LEVEL; // fully off
  }

  zclSampleLight_LevelChangeCmd = LEVEL_CHANGED_BY_LEVEL_CMD;

  rate = (uint32_t)100 * pCmd->rate;
  zclSampleLight_MoveBasedOnRate(newLevel, rate);
}


void zclSampleLight_LevelControlStepCB(zclLCStep_t *pCmd) {
  uint8_t newLevel;

  // determine new level, but don't exceed boundaries
  if (pCmd->stepMode == LEVEL_MOVE_UP) {
    if ((uint16_t)zclSampleLight_getCurrentLevelAttribute() + pCmd->amount >
        ATTR_LEVEL_MAX_LEVEL) {
      newLevel = ATTR_LEVEL_MAX_LEVEL;
    } else {
      newLevel = zclSampleLight_getCurrentLevelAttribute() + pCmd->amount;
    }
  } else {
    if (pCmd->amount >= zclSampleLight_getCurrentLevelAttribute()) {
      newLevel = ATTR_LEVEL_MIN_LEVEL;
    } else {
      newLevel = zclSampleLight_getCurrentLevelAttribute() - pCmd->amount;
    }
  }

  zclSampleLight_LevelChangeCmd = LEVEL_CHANGED_BY_LEVEL_CMD;

  // move to the new level
  zclSampleLight_WithOnOff = pCmd->withOnOff;
  zclSampleLight_MoveBasedOnTime(newLevel, pCmd->transitionTime);
}


void zclSampleLight_LevelControlStopCB(zclLCStop_t *pCmd) {
  // TODO: process pCmd

  // stop immediately
  if (UtilTimer_isActive(&LevelControlClkStruct) == true) {
    UtilTimer_stop(&LevelControlClkStruct);
  }

  zclSampleLight_LevelRemainingTime = 0;
}


void zclSampleLight_MoveBasedOnRate(uint8_t newLevel, uint32_t rate) {
  uint32_t diff;

  // determine how much time (in 10ths of seconds) based on the difference and
  // rate
  zclSampleLight_Rate32 = rate;
  diff = zclSampleLight_TimeRateHelper(newLevel);
  zclSampleLight_LevelRemainingTime = diff / rate;
  if (!zclSampleLight_LevelRemainingTime) {
    zclSampleLight_LevelRemainingTime = 1;
  }

  UtilTimer_setTimeout(LevelControlClkHandle, 100);
  UtilTimer_start(&LevelControlClkStruct);
}


void zclSampleLight_MoveBasedOnTime(uint8_t newLevel, uint16_t time) {
  uint32_t diff;

  // determine rate (in units) based on difference and time
  diff = zclSampleLight_TimeRateHelper(newLevel);
  zclSampleLight_LevelRemainingTime = zclSampleLight_GetTime(newLevel, time);
  zclSampleLight_Rate32 = diff / time;

  UtilTimer_setTimeout(LevelControlClkHandle, 100);
  UtilTimer_start(&LevelControlClkStruct);
}


void zclSampleLight_AdjustLightLevel(void) {
  // one tick (10th of a second) less
  if (zclSampleLight_LevelRemainingTime) {
    --zclSampleLight_LevelRemainingTime;
  }

  // no time left, done
  if (zclSampleLight_LevelRemainingTime == 0) {
    zclSampleLight_updateCurrentLevelAttribute(zclSampleLight_NewLevel);
  }

  // still time left, keep increment/decrementing
  else {
    if (zclSampleLight_NewLevelUp) {
      zclSampleLight_CurrentLevel32 += zclSampleLight_Rate32;
    } else {
      zclSampleLight_CurrentLevel32 -= zclSampleLight_Rate32;
    }

    zclSampleLight_updateCurrentLevelAttribute(zclSampleLight_CurrentLevel32 /
                                               1000);
  }

  if ((zclSampleLight_LevelChangeCmd == LEVEL_CHANGED_BY_LEVEL_CMD) &&
      (zclSampleLight_LevelOnLevel == ATTR_LEVEL_ON_LEVEL_NO_EFFECT)) {
    zclSampleLight_LevelLastLevel = zclSampleLight_getCurrentLevelAttribute();
  }

  // also affect on/off
  if (zclSampleLight_WithOnOff) {
    uint8_t OnOffTempState;
    if (zclSampleLight_getCurrentLevelAttribute() > ATTR_LEVEL_MIN_LEVEL) {
      OnOffTempState = LIGHT_ON;
    } else {
      if (zclSampleLight_LevelChangeCmd != LEVEL_CHANGED_BY_ON_CMD) {
        OnOffTempState = LIGHT_OFF;
      } else {
        OnOffTempState = LIGHT_ON;
      }

      if ((zclSampleLight_LevelChangeCmd != LEVEL_CHANGED_BY_LEVEL_CMD) &&
          (zclSampleLight_LevelOnLevel == ATTR_LEVEL_ON_LEVEL_NO_EFFECT)) {
        zclSampleLight_updateCurrentLevelAttribute(
            zclSampleLight_LevelLastLevel);
      }
    }
    zclSampleLight_updateOnOffAttribute(OnOffTempState);
  }

  zclSampleLight_UpdateLedState();


  // keep ticking away
  if (zclSampleLight_LevelRemainingTime) {
    UtilTimer_setTimeout(LevelControlClkHandle, 100);
    UtilTimer_start(&LevelControlClkStruct);
  }
}


void zclSampleLight_processLevelControlTimeoutCallback(UArg a0) {
  (void)a0; // Parameter is not used

  appServiceTaskEvents |= SAMPLELIGHT_LEVEL_CTRL_EVT;

  // Wake up the application thread when it waits for clock event
  Semaphore_post(appSemHandle);
}


uint8_t zclSampleLight_SceneStoreCB(zclSceneReq_t *pReq) {
  zclGeneral_Scene_extField_t extField;
  uint8_t *pBuf;
  uint8_t extLen = 0;
  uint8_t sceneChanged = FALSE;

  pBuf = pReq->scene->extField;
  extField.AttrLen = pBuf[2];

  while (extLen < ZCL_GENERAL_SCENE_EXT_LEN) {
    // Parse ExtField
    extField.ClusterID = BUILD_UINT16(pBuf[0], pBuf[1]);
    extField.AttrLen = pBuf[2];
    extField.AttrBuf = &pBuf[3];

    if (extField.AttrLen == 0xFF || extField.ClusterID == 0xFFFF) {
      break;
    }

    // If On/Off then store attribute
    if (extField.ClusterID == ZCL_CLUSTER_ID_GENERAL_ON_OFF) {
      uint8_t tempState = zclSampleLight_getOnOffAttribute();
      if (*extField.AttrBuf != tempState) {
        sceneChanged = TRUE;
      }
      *extField.AttrBuf = tempState;
    }
#ifdef ZCL_LEVEL_CTRL
    // If Level Control then store attribute
    else if (extField.ClusterID == ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL) {
      uint8_t tempState = zclSampleLight_getCurrentLevelAttribute();
      if (*extField.AttrBuf != tempState) {
        sceneChanged = TRUE;
      }
      *extField.AttrBuf = tempState;
    }
#endif
    // Move to the next extension field (increase pointer by clusterId,
    // Attribute len field, and attribute)
    pBuf += sizeof(uint16_t) + sizeof(uint8_t) + extField.AttrLen;
    extLen += sizeof(uint16_t) + sizeof(uint8_t) +
              extField.AttrLen; // increase ExtField
  }

  // Update scene attributes
  zclSampleLight_ScenesValid = TRUE;
  zclSampleLight_ScenesCurrentGroup = pReq->scene->groupID;
  zclSampleLight_ScenesCurrentScene = pReq->scene->ID;

  return sceneChanged;
}


void zclSampleLight_SceneRecallCB(zclSceneReq_t *pReq) {
  zclGeneral_Scene_extField_t extField;
  uint8_t *pBuf;
  uint8_t extLen = 0;

  pBuf = pReq->scene->extField;
  extField.AttrLen = pBuf[2];

  while (extLen < ZCL_GENERAL_SCENE_EXT_LEN) {
    // Parse ExtField
    extField.ClusterID = BUILD_UINT16(pBuf[0], pBuf[1]);
    extField.AttrLen = pBuf[2];
    extField.AttrBuf = &pBuf[3];

    if (extField.AttrLen == 0xFF || extField.ClusterID == 0xFFFF) {
      break;
    }

    // If On/Off then retrieve the attribute
    if (extField.ClusterID == ZCL_CLUSTER_ID_GENERAL_ON_OFF) {
      uint8_t tempState = *extField.AttrBuf;
      zclSampleLight_updateOnOffAttribute(tempState);
    }
#ifdef ZCL_LEVEL_CTRL
    // If Level Control then retrieve the attribute
    else if (extField.ClusterID == ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL) {
      uint8_t tempState = *extField.AttrBuf;
      zclSampleLight_updateCurrentLevelAttribute(tempState);
    }
#endif
    // Move to the next extension field (increase pointer by clusterId,
    // Attribute len field, and attribute)
    pBuf += sizeof(uint16_t) + sizeof(uint8_t) + extField.AttrLen;
    extLen += sizeof(uint16_t) + sizeof(uint8_t) +
              extField.AttrLen; // increase ExtField
  }

  // Update scene attributes
  zclSampleLight_ScenesValid = TRUE;
  zclSampleLight_ScenesCurrentGroup = pReq->scene->groupID;
  zclSampleLight_ScenesCurrentScene = pReq->scene->ID;

  zclSampleLight_UpdateLedState();
}

 
void zclSampleLight_BasicResetCB(void) {
  // Reset every attribute in all supported cluster to their default value.

  zclSampleLight_ResetAttributesToDefaultValues();

  zclSampleLight_UpdateLedState();

}

 
void zclSampleLight_IdentifyQueryRspCB(zclIdentifyQueryRsp_t *pRsp) {
  zstack_zdoMatchDescReq_t Req;
  uint16_t OnOffCluster = ZCL_CLUSTER_ID_GENERAL_ON_OFF;

  if (discoveryInprogress) {
    Req.dstAddr = pRsp->srcAddr->addr.shortAddr;
    Req.nwkAddrOfInterest = pRsp->srcAddr->addr.shortAddr;
    Req.profileID = ZCL_HA_PROFILE_ID;

    endPointDiscovered = pRsp->srcAddr->endPoint;

    Req.n_inputClusters = 0;
    Req.n_outputClusters = 1;

    Req.pOutputClusters = &OnOffCluster;

    Zstackapi_ZdoMatchDescReq(appServiceTaskId, &Req);
  }
}

/*********************************************************************
 * @fn      zclSampleLight_OccupancyAttrWriteCB
 *
 * @brief   Callback from ZCL when occupancy config attributes are written
 *
 *          Handles writes to LD2410 configuration attributes and sends
 *          corresponding commands to the sensor over UART.
 *
 * @param   attrId - attribute ID being written
 * @param   pValue - pointer to attribute data
 * @param   len - length of data
 *
 * @return  ZCL_STATUS_SUCCESS or error code
 */
uint8_t zclSampleLight_OccupancyAttrWriteCB(uint16_t attrId,
                                            uint8_t *pValue,
                                            uint16_t len) {
    // Log ALL write attempts
    uart2_write_string("\r\n>>> OCCUPANCY WRITE CALLBACK <<<\r\n");
    uart2_printf("AttrID: 0x%04X, Len: %d\r\n", attrId, len);

    if (pValue == NULL) {
        uart2_write_string("ERROR: pValue is NULL!\r\n");
        uart2_printf("RETURN: ZCL_STATUS_INVALID_VALUE (0x%02X)\r\n", ZCL_STATUS_INVALID_VALUE);
        return ZCL_STATUS_INVALID_VALUE;
    }

    // Log the value being written
    if (len == 1) {
        uart2_printf("Value: %d (0x%02X)\r\n", *pValue, *pValue);
    } else if (len == 2) {
        uint16_t val = BUILD_UINT16(pValue[0], pValue[1]);
        uart2_printf("Value: %d (0x%04X)\r\n", val, val);
    }

    // Max motion gate (0x0020)
    if (attrId == 0x0020) {
        uint8_t gate = *pValue;
        uart2_printf(">>> MaxMotionGate write: %d\r\n", gate);

        if (gate < 2 || gate > 8) {
            uart2_printf("ERROR: Value %d out of range (2-8)\r\n", gate);
            uart2_printf("RETURN: ZCL_STATUS_INVALID_VALUE (0x%02X)\r\n", ZCL_STATUS_INVALID_VALUE);
            return ZCL_STATUS_INVALID_VALUE;
        }

        uart2_printf("OK: MaxMotionGate accepted, posting event\r\n");

        // Post event to save to NVS and update sensor
        appServiceTaskEvents |= SAMPLEAPP_LD2410_CONFIG_CHANGED_EVT;
        Semaphore_post(appSemHandle);

        uart2_printf("RETURN: ZCL_STATUS_SUCCESS (0x%02X)\r\n", ZCL_STATUS_SUCCESS);
        return ZCL_STATUS_SUCCESS;
    }

    // Max static gate (0x0021)
    if (attrId == 0x0021) {
        uint8_t gate = *pValue;
        uart2_printf(">>> MaxStaticGate write: %d\r\n", gate);

        if (gate < 2 || gate > 8) {
            uart2_printf("ERROR: Value %d out of range (2-8)\r\n", gate);
            uart2_printf("RETURN: ZCL_STATUS_INVALID_VALUE (0x%02X)\r\n", ZCL_STATUS_INVALID_VALUE);
            return ZCL_STATUS_INVALID_VALUE;
        }

        uart2_printf("OK: MaxStaticGate accepted, posting event\r\n");

        // Post event to save to NVS and update sensor
        appServiceTaskEvents |= SAMPLEAPP_LD2410_CONFIG_CHANGED_EVT;
        Semaphore_post(appSemHandle);

        uart2_printf("RETURN: ZCL_STATUS_SUCCESS (0x%02X)\r\n", ZCL_STATUS_SUCCESS);
        return ZCL_STATUS_SUCCESS;
    }

    // No-people duration (0x0022)
    if (attrId == 0x0022) {
        if (len != 2) {
            uart2_printf("ERROR: Expected len=2, got len=%d\r\n", len);
            uart2_printf("RETURN: ZCL_STATUS_INVALID_VALUE (0x%02X)\r\n", ZCL_STATUS_INVALID_VALUE);
            return ZCL_STATUS_INVALID_VALUE;
        }
        uint16_t duration = BUILD_UINT16(pValue[0], pValue[1]);
        uart2_printf(">>> NoPeopleDuration write: %d sec\r\n", duration);
        uart2_printf("OK: NoPeopleDuration accepted, posting event\r\n");

        // Post event to save to NVS and update sensor
        appServiceTaskEvents |= SAMPLEAPP_LD2410_CONFIG_CHANGED_EVT;
        Semaphore_post(appSemHandle);

        uart2_printf("RETURN: ZCL_STATUS_SUCCESS (0x%02X)\r\n", ZCL_STATUS_SUCCESS);
        return ZCL_STATUS_SUCCESS;
    }

    // Sensitivity attributes (0x0030-0x0041)
    if (attrId >= 0x0030 && attrId <= 0x0041) {
        uint8_t sensitivity = *pValue;
        uint8_t gate = (attrId - 0x0030) / 2;  // Gate 0-8
        bool isMotion = ((attrId - 0x0030) % 2 == 0);  // Even = motion, odd = static

        uart2_printf(">>> Gate %d %s sensitivity write: %d\r\n",
                    gate, isMotion ? "MOTION" : "STATIC", sensitivity);

        if (sensitivity > 100) {
            uart2_printf("ERROR: Sensitivity %d > 100\r\n", sensitivity);
            uart2_printf("RETURN: ZCL_STATUS_INVALID_VALUE (0x%02X)\r\n", ZCL_STATUS_INVALID_VALUE);
            return ZCL_STATUS_INVALID_VALUE;
        }

        uart2_printf("OK: Sensitivity accepted, posting event\r\n");

        // Post event to save to NVS and update sensor
        appServiceTaskEvents |= SAMPLEAPP_LD2410_CONFIG_CHANGED_EVT;
        Semaphore_post(appSemHandle);

        uart2_printf("RETURN: ZCL_STATUS_SUCCESS (0x%02X)\r\n", ZCL_STATUS_SUCCESS);
        return ZCL_STATUS_SUCCESS;
    }

    uart2_printf("ERROR: Unsupported attribute 0x%04X\r\n", attrId);
    uart2_printf("RETURN: ZCL_STATUS_UNSUPPORTED_ATTRIBUTE (0x%02X)\r\n",
                 ZCL_STATUS_UNSUPPORTED_ATTRIBUTE);
    return ZCL_STATUS_UNSUPPORTED_ATTRIBUTE;
}

