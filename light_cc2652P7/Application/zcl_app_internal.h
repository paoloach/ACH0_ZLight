/**************************************************************************************************
  Filename:       zcl_app_internal.h
  Revised:        $Date: 2026-01-03 $
  Revision:       $Revision: 1.0 $

  Description:    Internal shared declarations between zcl_app modules.
                  This header contains variables and functions that are shared
                  between the main zcl_app.c and the separated modules.

**************************************************************************************************/

#ifndef ZCL_APP_INTERNAL_H
#define ZCL_APP_INTERNAL_H

// Discovery endpoint
extern uint8_t endPointDiscovered;

#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************
 * INCLUDES
 */
#include <stdint.h>
#include <stdbool.h>
#include <ti/drivers/apps/LED.h>
#include <ti/drivers/apps/Button.h>
#include <ti/sysbios/knl/Clock.h>
#include <ti/sysbios/knl/Semaphore.h>
#include "util_timer.h"

/*********************************************************************
 * CONSTANTS
 */
#define DISCOVERY_IN_PROGRESS_TIMEOUT 30000


#define LEVEL_CHANGED_BY_LEVEL_CMD 0
#define LEVEL_CHANGED_BY_ON_CMD 1
#define LEVEL_CHANGED_BY_OFF_CMD 2

/*********************************************************************
 * GLOBAL VARIABLES
 */
// Application task variables
extern uint32_t appServiceTaskEvents;
extern Semaphore_Handle appSemHandle;
extern uint8_t appServiceTaskId;

// LED handles
extern LED_Handle gLightLedHandle;
extern LED_Handle gRedLedHandle_NwkSearch;
extern LED_Handle gGreenLedHandle_NwkSearch;

// Button handles
extern Button_Handle gLeftButtonHandle;

// Clock handles
extern ClockP_Handle DiscoveryClkHandle;
extern ClockP_Struct DiscoveryClkStruct;
extern ClockP_Handle NwkSearchLedClkHandle;
extern ClockP_Struct NwkSearchLedClkStruct;
extern ClockP_Handle RetrySteeringClkHandle;
extern ClockP_Struct RetrySteeringClkStruct;
extern ClockP_Handle ButtonHoldClkHandle;
extern ClockP_Struct ButtonHoldClkStruct;
extern ClockP_Handle SystemResetClkHandle;
extern ClockP_Struct SystemResetClkStruct;
extern ClockP_Handle ReportDelayClkHandle;
extern ClockP_Struct ReportDelayClkStruct;
extern ClockP_Handle LD2410ReadParamsClkHandle;
extern ClockP_Struct LD2410ReadParamsClkStruct;
extern ClockP_Handle LevelControlClkHandle;
extern ClockP_Struct LevelControlClkStruct;

#if ZG_BUILD_ENDDEVICE_TYPE
extern ClockP_Handle EndDeviceRejoinClkHandle;
extern ClockP_Struct EndDeviceRejoinClkStruct;
#endif

// Network state variables
extern bool isSearchingForNetwork;
extern bool ledBlinkState;
extern uint8_t discoveryInprogress;

// Level control variables
#ifdef ZCL_LEVEL_CTRL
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
extern int32_t zclSampleLight_Rate32;  
#endif

// OnOff attribute
extern uint8_t zclSampleLight_OnOff;

// Occupancy Sensing attributes (for cross-module access)
extern uint8_t  zclSampleLight_OccupancyMaxMotionGate;
extern uint8_t  zclSampleLight_OccupancyMaxStaticGate;
extern uint16_t zclSampleLight_OccupancyNoPeopleDuration;
extern uint8_t  zclSampleLight_OccupancyMotionSensitivity[9];
extern uint8_t  zclSampleLight_OccupancyStaticSensitivity[9];

// Discovery endpoint
extern uint8_t endPointDiscovered;

uint32_t zclSampleLight_TimeRateHelper(uint8_t newLevel);
uint16_t zclSampleLight_GetTime(uint8_t newLevel, uint16_t time);
#ifdef __cplusplus
}
#endif

#endif /* ZCL_APP_INTERNAL_H */
