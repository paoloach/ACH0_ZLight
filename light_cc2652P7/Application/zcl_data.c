/**************************************************************************************************
  Filename:       zcl_samplelight_data.c
  Revised:        $Date: 2014-05-12 13:14:02 -0700 (Mon, 12 May 2014) $
  Revision:       $Revision: 38502 $


  Description:    Zigbee Cluster Library - sample device application.


  Copyright 2006-2014 Texas Instruments Incorporated. All rights reserved.

  IMPORTANT: Your use of this Software is limited to those specific rights
  granted under the terms of a software license agreement between the user
  who downloaded the software, his/her employer (which must be your employer)
  and Texas Instruments Incorporated (the "License").  You may not use this
  Software unless you agree to abide by the terms of the License. The License
  limits your use, and you acknowledge, that the Software may not be modified,
  copied or distributed unless embedded on a Texas Instruments microcontroller
  or used solely and exclusively in conjunction with a Texas Instruments radio
  frequency transceiver, which is integrated into your product.  Other than for
  the foregoing purpose, you may not use, reproduce, copy, prepare derivative
  works of, modify, distribute, perform, display or sell this Software and/or
  its documentation for any purpose.

  YOU FURTHER ACKNOWLEDGE AND AGREE THAT THE SOFTWARE AND DOCUMENTATION ARE
  PROVIDED "AS IS" WITHOUT WARRANTY OF ANY KIND, EITHER EXPRESS OR IMPLIED,
  INCLUDING WITHOUT LIMITATION, ANY WARRANTY OF MERCHANTABILITY, TITLE,
  NON-INFRINGEMENT AND FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT SHALL
  TEXAS INSTRUMENTS OR ITS LICENSORS BE LIABLE OR OBLIGATED UNDER CONTRACT,
  NEGLIGENCE, STRICT LIABILITY, CONTRIBUTION, BREACH OF WARRANTY, OR OTHER
  LEGAL EQUITABLE THEORY ANY DIRECT OR INDIRECT DAMAGES OR EXPENSES
  INCLUDING BUT NOT LIMITED TO ANY INCIDENTAL, SPECIAL, INDIRECT, PUNITIVE
  OR CONSEQUENTIAL DAMAGES, LOST PROFITS OR LOST DATA, COST OF PROCUREMENT
  OF SUBSTITUTE GOODS, TECHNOLOGY, SERVICES, OR ANY CLAIMS BY THIRD PARTIES
  (INCLUDING BUT NOT LIMITED TO ANY DEFENSE THEREOF), OR OTHER SIMILAR COSTS.

  Should you have any questions regarding your right to use this Software,
  contact Texas Instruments Incorporated at www.TI.com.
**************************************************************************************************/

/*********************************************************************
 * INCLUDES
 */
#include <stdbool.h>
#include "zcl.h"
#include "zcl_appliance_control.h"
#include "zcl_appliance_events_alerts.h"
#include "zcl_appliance_identification.h"
#include "zcl_appliance_statistics.h"
#include "zcl_electrical_measurement.h"
#include "zcl_general.h"
#include "zcl_ha.h"
#include "zcl_hvac.h"
#include "zcl_meter_identification.h"
#include "zcl_ms.h"
#include "zcl_poll_control.h"
#include "zcl_power_profile.h"
#include "zcomdef.h"

#include "zcl_app.h"
#include "zcl_app_uart.h"
#include "zstackapi.h"
/*********************************************************************
 * CONSTANTS
 */

#define SAMPLELIGHT_DEVICE_VERSION 1
#define SAMPLELIGHT_FLAGS 0

#define SAMPLELIGHT_HWVERSION 1
#define SAMPLELIGHT_ZCLVERSION BASIC_ZCL_VERSION

#define DEFAULT_IDENTIFY_TIME 0
#define DEFAULT_ON_OFF_TRANSITION_TIME 20
#define DEFAULT_ON_LEVEL ATTR_LEVEL_ON_LEVEL_NO_EFFECT
#define DEFAULT_ON_TRANSITION_TIME 20
#define DEFAULT_OFF_TRANSITION_TIME 20
#define DEFAULT_MOVE_RATE 0 // as fast as possible

#define DEFAULT_ON_OFF_STATE LIGHT_OFF
// Start with level at mid-brightness (127) - light is OFF but ready at 50% when
// turned ON This ensures Home Assistant correctly interprets the state based on
// OnOff attribute
#define DEFAULT_LEVEL 127

/*********************************************************************
 * TYPEDEFS
 */

/*********************************************************************
 * MACROS
 */

/*********************************************************************
 * EXTERNAL VARIABLES
 */
extern uint8_t appServiceTaskId;

/*********************************************************************
 * GLOBAL VARIABLES
 */

// global attributes
const uint16_t zclSampleLight_basic_clusterRevision = 0x0002;
const uint16_t zclSampleLight_identify_clusterRevision = 0x0001;
const uint16_t zclSampleLight_groups_clusterRevision = 0x0001;
const uint16_t zclSampleLight_scenes_clusterRevision = 0x0001;
const uint16_t zclSampleLight_onoff_clusterRevision = 0x0001;
const uint16_t zclSampleLight_level_clusterRevision = 0x0001;
const uint16_t zclSampleLight_occupancy_clusterRevision = 0x0003;

// Basic Cluster
const uint8_t zclSampleLight_HWRevision = SAMPLELIGHT_HWVERSION;
const uint8_t zclSampleLight_ZCLVersion = SAMPLELIGHT_ZCLVERSION;
const uint8_t zclSampleLight_ManufacturerName[] = "\x14"
                                                  "Achdjian Electronics";
const uint8_t zclSampleLight_ModelID[] = "\x08"
                                         "ZLightP7";
const uint8_t zclSampleLight_DateCode[] = "\x0B" __DATE__;
const uint8_t zclSampleLight_PowerSource = POWER_SOURCE_MAINS_1_PHASE;
uint8_t zclSampleLight_PhysicalEnvironment = PHY_UNSPECIFIED_ENV;

// Identify Cluster
uint16_t zclSampleLight_IdentifyTime;

// Groups Cluster
uint8_t zclSampleLight_GroupsNameSupport = 0;

// On/Off Cluster
static uint8_t zclSampleLight_OnOff;

// Level Control Cluster
#ifdef ZCL_LEVEL_CTRL
static uint8_t zclSampleLight_LevelCurrentLevel;
uint16_t zclSampleLight_LevelRemainingTime;
uint16_t zclSampleLight_LevelOnOffTransitionTime;
uint8_t zclSampleLight_LevelOnLevel;
uint16_t zclSampleLight_LevelOnTransitionTime;
uint16_t zclSampleLight_LevelOffTransitionTime;
uint8_t zclSampleLight_LevelDefaultMoveRate;
#endif

// Occupancy Sensing Cluster (0x0406) - Standard + Custom Attributes
// Standard attributes (mandatory)
static uint8_t zclSampleLight_Occupancy = 0x00; // Bitmap8: bit 0 = occupied
static uint8_t zclSampleLight_OccupancySensorType = 0x00; // 0x00 = PIR

// Custom manufacturer attributes (0x8000+) - LD2410 sensor data
static uint16_t zclSampleLight_OccupancyMovingDistance = 0;     // cm
static uint16_t zclSampleLight_OccupancyStationaryDistance = 0; // cm
static uint8_t zclSampleLight_OccupancyMovingEnergy = 0;        // 0-100
static uint8_t zclSampleLight_OccupancyStationaryEnergy = 0;    // 0-100

// Configuration attributes (0x8010-0x8012)
uint8_t zclSampleLight_OccupancyMaxMotionGate = 8;     // 2-8 (default 8 = 6m)
uint8_t zclSampleLight_OccupancyMaxStaticGate = 8;     // 2-8 (default 8 = 6m)
uint16_t zclSampleLight_OccupancyNoPeopleDuration = 5; // seconds (default 5s)

// Sensitivity arrays for distance gates 0-8 (factory defaults from Table 7)
uint8_t zclSampleLight_OccupancyMotionSensitivity[9] = {50, 50, 40, 40, 30,
                                                        30, 20, 20, 20};
uint8_t zclSampleLight_OccupancyStaticSensitivity[9] = {
    0, 0, 40, 40, 40, 40, 30, 30, 30 // Gates 0-1: 0 = not settable
};

uint8_t zclSampleLight_ScenesCurrentScene = 0;
uint16_t zclSampleLight_ScenesCurrentGroup = 0;
uint8_t zclSampleLight_ScenesValid = 0;
uint8_t zclSampleLight_ScenesNameSupport = 0;

#if ZCL_DISCOVER
CONST zclCommandRec_t zclSampleLight_Cmds[] = {
    {ZCL_CLUSTER_ID_GENERAL_BASIC, COMMAND_BASIC_RESET_TO_FACTORY_DEFAULTS,
     CMD_DIR_SERVER_RECEIVED},
    {ZCL_CLUSTER_ID_GENERAL_ON_OFF, COMMAND_ON_OFF_OFF,
     CMD_DIR_SERVER_RECEIVED},
    {ZCL_CLUSTER_ID_GENERAL_ON_OFF, COMMAND_ON_OFF_ON, CMD_DIR_SERVER_RECEIVED},
    {ZCL_CLUSTER_ID_GENERAL_ON_OFF, COMMAND_ON_OFF_TOGGLE,
     CMD_DIR_SERVER_RECEIVED},
#ifdef ZCL_LEVEL_CTRL
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL, COMMAND_LEVEL_MOVE_TO_LEVEL,
     CMD_DIR_SERVER_RECEIVED},
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL, COMMAND_LEVEL_MOVE,
     CMD_DIR_SERVER_RECEIVED},
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL, COMMAND_LEVEL_STEP,
     CMD_DIR_SERVER_RECEIVED},
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL, COMMAND_LEVEL_STOP,
     CMD_DIR_SERVER_RECEIVED},
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL,
     COMMAND_LEVEL_MOVE_TO_LEVEL_WITH_ON_OFF, CMD_DIR_SERVER_RECEIVED},
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL, COMMAND_LEVEL_MOVE_WITH_ON_OFF,
     CMD_DIR_SERVER_RECEIVED},
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL, COMMAND_LEVEL_STEP_WITH_ON_OFF,
     CMD_DIR_SERVER_RECEIVED},
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL, COMMAND_LEVEL_STOP_WITH_ON_OFF,
     CMD_DIR_SERVER_RECEIVED}
#endif // ZCL_LEVEL_CTRL
};

CONST uint8_t zclCmdsArraySize =
    (sizeof(zclSampleLight_Cmds) / sizeof(zclSampleLight_Cmds[0]));
#endif // ZCL_DISCOVER

/*********************************************************************
 * ATTRIBUTE DEFINITIONS - Uses REAL cluster IDs
 */

// NOTE: The attributes listed in the AttrRec must be in ascending order
// per cluster to allow right function of the Foundation discovery commands

CONST zclAttrRec_t zclSampleLight_Attrs[] = {
    // *** General Basic Cluster Attributes ***
    {ZCL_CLUSTER_ID_GENERAL_BASIC,
     {// Attribute record
      ATTRID_BASIC_ZCL_VERSION, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_ZCLVersion}},
    {ZCL_CLUSTER_ID_GENERAL_BASIC, // Cluster IDs - defined in the foundation
                                   // (ie. zcl.h)
     {
         // Attribute record
         ATTRID_BASIC_HW_VERSION, // Attribute ID - Found in Cluster Library
                                  // header (ie. zcl_general.h)
         ZCL_DATATYPE_UINT8,      // Data Type - found in zcl.h
         ACCESS_CONTROL_READ,     // Variable access control - found in zcl.h
         (void *)&zclSampleLight_HWRevision // Pointer to attribute variable
     }},
    {ZCL_CLUSTER_ID_GENERAL_BASIC,
     {// Attribute record
      ATTRID_BASIC_MANUFACTURER_NAME, ZCL_DATATYPE_CHAR_STR,
      ACCESS_CONTROL_READ, (void *)zclSampleLight_ManufacturerName}},
    {ZCL_CLUSTER_ID_GENERAL_BASIC,
     {// Attribute record
      ATTRID_BASIC_MODEL_IDENTIFIER, ZCL_DATATYPE_CHAR_STR, ACCESS_CONTROL_READ,
      (void *)zclSampleLight_ModelID}},
    {ZCL_CLUSTER_ID_GENERAL_BASIC,
     {// Attribute record
      ATTRID_BASIC_DATE_CODE, ZCL_DATATYPE_CHAR_STR, ACCESS_CONTROL_READ,
      (void *)zclSampleLight_DateCode}},
    {ZCL_CLUSTER_ID_GENERAL_BASIC,
     {// Attribute record
      ATTRID_BASIC_POWER_SOURCE, ZCL_DATATYPE_ENUM8, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_PowerSource}},
    {ZCL_CLUSTER_ID_GENERAL_BASIC,
     {// Attribute record
      ATTRID_BASIC_PHYSICAL_ENVIRONMENT, ZCL_DATATYPE_ENUM8,
      (ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE),
      (void *)&zclSampleLight_PhysicalEnvironment}},
    {ZCL_CLUSTER_ID_GENERAL_BASIC,
     {// Attribute record
      ATTRID_CLUSTER_REVISION, ZCL_DATATYPE_UINT16, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_basic_clusterRevision}},
#ifdef ZCL_IDENTIFY
    // *** Identify Cluster Attribute ***
    {ZCL_CLUSTER_ID_GENERAL_IDENTIFY,
     {// Attribute record
      ATTRID_IDENTIFY_IDENTIFY_TIME, ZCL_DATATYPE_UINT16,
      (ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE),
      (void *)&zclSampleLight_IdentifyTime}},
    {ZCL_CLUSTER_ID_GENERAL_IDENTIFY,
     {// Attribute record
      ATTRID_CLUSTER_REVISION, ZCL_DATATYPE_UINT16, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_identify_clusterRevision}},
#endif

    // *** On/Off Cluster Attributes ***
    {ZCL_CLUSTER_ID_GENERAL_ON_OFF,
     {// Attribute record
      ATTRID_ON_OFF_ON_OFF, ZCL_DATATYPE_BOOLEAN,
      ACCESS_CONTROL_READ | ACCESS_REPORTABLE, (void *)&zclSampleLight_OnOff}},
    {ZCL_CLUSTER_ID_GENERAL_ON_OFF,
     {// Attribute record
      ATTRID_CLUSTER_REVISION, ZCL_DATATYPE_UINT16, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_onoff_clusterRevision}},

#ifdef ZCL_LEVEL_CTRL
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL,
     {// Attribute record
      ATTRID_LEVEL_CURRENT_LEVEL, ZCL_DATATYPE_UINT8,
      ACCESS_CONTROL_READ | ACCESS_REPORTABLE,
      (void *)&zclSampleLight_LevelCurrentLevel}},
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL,
     {// Attribute record
      ATTRID_LEVEL_REMAINING_TIME, ZCL_DATATYPE_UINT16, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_LevelRemainingTime}},
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL,
     {// Attribute record
      ATTRID_LEVEL_ON_OFF_TRANSITION_TIME, ZCL_DATATYPE_UINT16,
      ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_LevelOnOffTransitionTime}},
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL,
     {// Attribute record
      ATTRID_LEVEL_ON_LEVEL, ZCL_DATATYPE_UINT8,
      ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_LevelOnLevel}},
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL,
     {// Attribute record
      ATTRID_LEVEL_ON_TRANSITION_TIME, ZCL_DATATYPE_UINT16,
      ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_LevelOnTransitionTime}},
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL,
     {// Attribute record
      ATTRID_LEVEL_OFF_TRANSITION_TIME, ZCL_DATATYPE_UINT16,
      ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_LevelOffTransitionTime}},
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL,
     {// Attribute record
      ATTRID_LEVEL_DEFAULT_MOVE_RATE, ZCL_DATATYPE_UINT16,
      ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_LevelDefaultMoveRate}},
    {ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL,
     {// Attribute record
      ATTRID_CLUSTER_REVISION, ZCL_DATATYPE_UINT16, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_level_clusterRevision}},
#endif
#ifdef ZCL_GROUPS
    {ZCL_CLUSTER_ID_GENERAL_GROUPS,
     {ATTRID_GROUPS_NAME_SUPPORT, ZCL_DATATYPE_BITMAP8, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_GroupsNameSupport}},

    {ZCL_CLUSTER_ID_GENERAL_GROUPS,
     {// Attribute record
      ATTRID_CLUSTER_REVISION, ZCL_DATATYPE_UINT16, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_groups_clusterRevision}},
#endif
    // *** Scene Cluster Attributes ***
    {ZCL_CLUSTER_ID_GENERAL_SCENES,
     {
         // Attribute record
         ATTRID_SCENES_SCENE_COUNT, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ,
         NULL // Use application's callback to Read this attribute
     }},
    {ZCL_CLUSTER_ID_GENERAL_SCENES,
     {// Attribute record
      ATTRID_SCENES_CURRENT_SCENE, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_ScenesCurrentScene}},
    {ZCL_CLUSTER_ID_GENERAL_SCENES,
     {// Attribute record
      ATTRID_SCENES_CURRENT_GROUP, ZCL_DATATYPE_UINT16, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_ScenesCurrentGroup}},
    {ZCL_CLUSTER_ID_GENERAL_SCENES,
     {// Attribute record
      ATTRID_SCENES_SCENE_VALID, ZCL_DATATYPE_BOOLEAN, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_ScenesValid}},
    {ZCL_CLUSTER_ID_GENERAL_SCENES,
     {// Attribute record
      ATTRID_SCENES_NAME_SUPPORT, ZCL_DATATYPE_BITMAP8, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_ScenesNameSupport}},
    {ZCL_CLUSTER_ID_GENERAL_SCENES,
     {// Attribute record
      ATTRID_CLUSTER_REVISION, ZCL_DATATYPE_UINT16, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_scenes_clusterRevision}},

    // *** Occupancy Sensing Cluster (0x0406) Attributes ***
    // Standard mandatory attributes
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x0000, // ATTRID_OCCUPANCY_SENSING_OCCUPANCY
      ZCL_DATATYPE_BITMAP8, ACCESS_CONTROL_READ | ACCESS_REPORTABLE,
      (void *)&zclSampleLight_Occupancy}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x0001, // ATTRID_OCCUPANCY_SENSING_OCCUPANCY_SENSOR_TYPE
      ZCL_DATATYPE_ENUM8, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_OccupancySensorType}},

    // Custom manufacturer attributes (0x8000+) - LD2410 sensor data
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8000, // Moving target distance (cm)
      ZCL_DATATYPE_UINT16, ACCESS_CONTROL_READ | ACCESS_REPORTABLE,
      (void *)&zclSampleLight_OccupancyMovingDistance}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8001, // Stationary target distance (cm)
      ZCL_DATATYPE_UINT16, ACCESS_CONTROL_READ | ACCESS_REPORTABLE,
      (void *)&zclSampleLight_OccupancyStationaryDistance}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8002, // Moving target energy (0-100)
      ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_REPORTABLE,
      (void *)&zclSampleLight_OccupancyMovingEnergy}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8003, // Stationary target energy (0-100)
      ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_REPORTABLE,
      (void *)&zclSampleLight_OccupancyStationaryEnergy}},

    // Configuration attributes (0x8010-0x8012)
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8010, // Max motion gate (2-8)
      ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyMaxMotionGate}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8011, // Max static gate (2-8)
      ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyMaxStaticGate}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8012, // No-people duration (seconds)
      ZCL_DATATYPE_UINT16, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyNoPeopleDuration}},

    // Sensitivity attributes for distance gates 0-8 (0x8020-0x8031)
    // Gate 0
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8020, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyMotionSensitivity[0]}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8021, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyStaticSensitivity[0]}},
    // Gate 1
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8022, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyMotionSensitivity[1]}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8023, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyStaticSensitivity[1]}},
    // Gate 2
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8024, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyMotionSensitivity[2]}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8025, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyStaticSensitivity[2]}},
    // Gate 3
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8026, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyMotionSensitivity[3]}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8027, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyStaticSensitivity[3]}},
    // Gate 4
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8028, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyMotionSensitivity[4]}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8029, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyStaticSensitivity[4]}},
    // Gate 5
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x802A, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyMotionSensitivity[5]}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x802B, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyStaticSensitivity[5]}},
    // Gate 6
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x802C, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyMotionSensitivity[6]}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x802D, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyStaticSensitivity[6]}},
    // Gate 7
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x802E, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyMotionSensitivity[7]}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x802F, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyStaticSensitivity[7]}},
    // Gate 8
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8030, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyMotionSensitivity[8]}},
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {0x8031, ZCL_DATATYPE_UINT8, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE,
      (void *)&zclSampleLight_OccupancyStaticSensitivity[8]}},

    // Cluster revision (always last attribute for this cluster)
    {ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING,
     {ATTRID_CLUSTER_REVISION, ZCL_DATATYPE_UINT16, ACCESS_CONTROL_READ,
      (void *)&zclSampleLight_occupancy_clusterRevision}},

};

uint8_t CONST zclSampleLight_NumAttributes =
    (sizeof(zclSampleLight_Attrs) / sizeof(zclSampleLight_Attrs[0]));

/*********************************************************************
 * SIMPLE DESCRIPTOR
 */
// Global flag to indicate if LD2410 sensor is present
// Set by LD2410_detect() before Zigbee stack initialization
bool zclSampleLight_LD2410_Present = false;

// Cluster ID List WITH Occupancy Sensing (when LD2410 is present)
static const cId_t zclSampleLight_InClusterList_WithOccupancy[] = {
    ZCL_CLUSTER_ID_GENERAL_BASIC,         ZCL_CLUSTER_ID_GENERAL_IDENTIFY,
    ZCL_CLUSTER_ID_GENERAL_GROUPS,        ZCL_CLUSTER_ID_GENERAL_SCENES,
    ZCL_CLUSTER_ID_GENERAL_ON_OFF,
#ifdef ZCL_LEVEL_CTRL
    ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL,
#endif
    ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING // LD2410 radar sensor
};

// Cluster ID List WITHOUT Occupancy Sensing (when LD2410 is not present)
static const cId_t zclSampleLight_InClusterList_NoOccupancy[] = {
    ZCL_CLUSTER_ID_GENERAL_BASIC,         ZCL_CLUSTER_ID_GENERAL_IDENTIFY,
    ZCL_CLUSTER_ID_GENERAL_GROUPS,        ZCL_CLUSTER_ID_GENERAL_SCENES,
    ZCL_CLUSTER_ID_GENERAL_ON_OFF,
#ifdef ZCL_LEVEL_CTRL
    ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL,
#endif
};

#define ZCLSAMPLELIGHT_CLUSTERS_WITH_OCCUPANCY                                 \
  (sizeof(zclSampleLight_InClusterList_WithOccupancy) /                        \
   sizeof(zclSampleLight_InClusterList_WithOccupancy[0]))

#define ZCLSAMPLELIGHT_CLUSTERS_NO_OCCUPANCY                                   \
  (sizeof(zclSampleLight_InClusterList_NoOccupancy) /                          \
   sizeof(zclSampleLight_InClusterList_NoOccupancy[0]))

// SimpleDescriptor - initialized with Occupancy, can be modified at runtime
SimpleDescriptionFormat_t zclSampleLight_SimpleDesc = {
    SAMPLELIGHT_ENDPOINT, //  int Endpoint;
    ZCL_HA_PROFILE_ID,    //  uint16_t AppProfId;
#ifdef ZCL_LEVEL_CTRL
    ZCL_DEVICEID_DIMMABLE_LIGHT, //  uint16_t AppDeviceId;
#else
    ZCL_DEVICEID_ON_OFF_LIGHT, //  uint16_t AppDeviceId;
#endif
    SAMPLELIGHT_DEVICE_VERSION,            //  int   AppDevVer:4;
    SAMPLELIGHT_FLAGS,                     //  int   AppFlags:4;
    ZCLSAMPLELIGHT_CLUSTERS_WITH_OCCUPANCY,         //  byte  AppNumInClusters;
    (cId_t *)zclSampleLight_InClusterList_WithOccupancy, //  byte *pAppInClusterList;
    0,                                     //  byte  AppNumInClusters;
    NULL                                   //  byte *pAppInClusterList;
};

/*********************************************************************
 * @fn      zclSampleLight_ConfigureSimpleDescriptor
 *
 * @brief   Configure SimpleDescriptor based on LD2410 presence.
 *          Call this BEFORE registering the Zigbee endpoint.
 *
 * @param   ld2410Present - true if LD2410 sensor is connected
 *
 * @return  none
 */
void zclSampleLight_ConfigureSimpleDescriptor(bool ld2410Present) {
  zclSampleLight_LD2410_Present = ld2410Present;

  if (ld2410Present) {
    // Use cluster list WITH Occupancy Sensing
    zclSampleLight_SimpleDesc.AppNumInClusters = ZCLSAMPLELIGHT_CLUSTERS_WITH_OCCUPANCY;
    zclSampleLight_SimpleDesc.pAppInClusterList = (cId_t *)zclSampleLight_InClusterList_WithOccupancy;
  } else {
    // Use cluster list WITHOUT Occupancy Sensing
    zclSampleLight_SimpleDesc.AppNumInClusters = ZCLSAMPLELIGHT_CLUSTERS_NO_OCCUPANCY;
    zclSampleLight_SimpleDesc.pAppInClusterList = (cId_t *)zclSampleLight_InClusterList_NoOccupancy;
  }
}

// Added to include Touchlink Target functionality
#if defined(BDB_TL_INITIATOR) || defined(BDB_TL_TARGET)
bdbTLDeviceInfo_t tlSampleLight_DeviceInfo = {
    ZCL_HA_PROFILE_ID, // uint16_t profileID;
#ifdef ZCL_LEVEL_CTRL
    ZCL_DEVICEID_DIMMABLE_LIGHT, //  uint16_t AppDeviceId;
#else
    ZCL_DEVICEID_ON_OFF_LIGHT, //  uint16_t AppDeviceId;
#endif
    SAMPLELIGHT_ENDPOINT,       // uint8_t endpoint;
    SAMPLELIGHT_DEVICE_VERSION, // uint8_t version;
    SAMPLELIGHT_NUM_GRPS        // uint8_t grpIdCnt;
};
#endif
/*********************************************************************
 * GLOBAL FUNCTIONS
 */

/*********************************************************************
 * @fn      zclSampleLight_updateOnOffAttribute
 *
 * @brief   Function that updates the OnOff attribute, this will also update
 * scene attribute.
 *
 * @param   OnOff state
 *
 * @return  none
 */
void zclSampleLight_updateOnOffAttribute(uint8_t OnOff) {
  if (zclSampleLight_OnOff != OnOff) {
    zclSampleLight_OnOff = OnOff;
    zclSampleLight_ScenesValid = FALSE;

    zstack_bdbRepChangedAttrValueReq_t Req;

    Req.attrID = ATTRID_ON_OFF_ON_OFF;
    Req.cluster = ZCL_CLUSTER_ID_GENERAL_ON_OFF;
    Req.endpoint = SAMPLELIGHT_ENDPOINT;

    Zstackapi_bdbRepChangedAttrValueReq(appServiceTaskId, &Req);
  }
}

/*********************************************************************
 * @fn      zclSampleLight_getOnOffAttribute
 *
 * @brief   Function to get the state of the OnOff attribute.
 *
 * @param   none
 *
 * @return  OnOff attribute state (True if on, False if Off)
 */
uint8_t zclSampleLight_getOnOffAttribute(void) { return zclSampleLight_OnOff; }

#ifdef ZCL_LEVEL_CTRL
/*********************************************************************
 * @fn      zclSampleLight_updateCurrentLevelAttribute
 *
 * @brief   Function that updates the OnOff attribute, this will also update
 * scene attribute.
 *
 * @param   Current Level state
 *
 * @return  none
 */
void zclSampleLight_updateCurrentLevelAttribute(uint8_t CurrentLevel) {
  if (zclSampleLight_LevelCurrentLevel != CurrentLevel) {
    zclSampleLight_LevelCurrentLevel = CurrentLevel;
    zclSampleLight_ScenesValid = FALSE;

    zstack_bdbRepChangedAttrValueReq_t Req;

    Req.attrID = ATTRID_LEVEL_CURRENT_LEVEL;
    Req.cluster = ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL;
    Req.endpoint = SAMPLELIGHT_ENDPOINT;

    Zstackapi_bdbRepChangedAttrValueReq(appServiceTaskId, &Req);
  }
}

/*********************************************************************
 * @fn      zclSampleLight_getCurrentLevelAttribute
 *
 * @brief   Function to get the state of the OnOff attribute.
 *
 * @param   none
 *
 * @return  Current Level attribute state
 */
uint8_t zclSampleLight_getCurrentLevelAttribute(void) {
  return zclSampleLight_LevelCurrentLevel;
}
#endif

/*********************************************************************
 * Occupancy Sensing Attribute Functions
 */

/*********************************************************************
 * @fn      zclSampleLight_updateOccupancyAttribute
 *
 * @brief   Update occupancy attribute and trigger BDB report
 *
 * @param   occupied - true if target detected, false if no target
 *
 * @return  none
 */
void zclSampleLight_updateOccupancyAttribute(bool occupied) {
  uint8_t newOccupancy = occupied ? 0x01 : 0x00;

  if (zclSampleLight_Occupancy != newOccupancy) {
    zclSampleLight_Occupancy = newOccupancy;

    zstack_bdbRepChangedAttrValueReq_t Req;
    Req.attrID = 0x0000; // ATTRID_OCCUPANCY_SENSING_OCCUPANCY
    Req.cluster = ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING;
    Req.endpoint = SAMPLELIGHT_ENDPOINT;
    Zstackapi_bdbRepChangedAttrValueReq(appServiceTaskId, &Req);
  }
}

/*********************************************************************
 * @fn      zclSampleLight_updateOccupancyTargetData
 *
 * @brief   Update LD2410 target data attributes and trigger BDB reports
 *
 * @param   movingDist - moving target distance in cm
 * @param   stationaryDist - stationary target distance in cm
 * @param   movingEnergy - moving target energy (0-100)
 * @param   stationaryEnergy - stationary target energy (0-100)
 *
 * @return  none
 */
void zclSampleLight_updateOccupancyTargetData(uint16_t movingDist,
                                              uint16_t stationaryDist,
                                              uint8_t movingEnergy,
                                              uint8_t stationaryEnergy) {
  zstack_bdbRepChangedAttrValueReq_t Req;
  Req.cluster = ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING;
  Req.endpoint = SAMPLELIGHT_ENDPOINT;

  bool changed = false;
  const uint16_t MIN_ERROR_ALLOWED=3;  // change under this value is noise and should not bee sent

  if (abs(zclSampleLight_OccupancyMovingDistance- movingDist) > MIN_ERROR_ALLOWED) {
    zclSampleLight_OccupancyMovingDistance = movingDist;
    Req.attrID = 0x8000; // Moving distance
    Zstackapi_bdbRepChangedAttrValueReq(appServiceTaskId, &Req);
  }
  if (abs(zclSampleLight_OccupancyStationaryDistance - stationaryDist) > MIN_ERROR_ALLOWED) {
    zclSampleLight_OccupancyStationaryDistance = stationaryDist;
    Req.attrID = 0x8001; // Stationary distance
    Zstackapi_bdbRepChangedAttrValueReq(appServiceTaskId, &Req);
  }
  if (abs(zclSampleLight_OccupancyMovingEnergy - movingEnergy) > MIN_ERROR_ALLOWED) {
    zclSampleLight_OccupancyMovingEnergy = movingEnergy;
    Req.attrID = 0x8002; // Moving energy
    Zstackapi_bdbRepChangedAttrValueReq(appServiceTaskId, &Req);
  }
  if (abs(zclSampleLight_OccupancyStationaryEnergy - stationaryEnergy) > MIN_ERROR_ALLOWED) {
    zclSampleLight_OccupancyStationaryEnergy = stationaryEnergy;
    Req.attrID = 0x8003; // Stationary energy
    Zstackapi_bdbRepChangedAttrValueReq(appServiceTaskId, &Req);
  }

}


/*********************************************************************
 * @fn      zclSampleLight_updateOccupancyConfig
 *
 * @brief   Update LD2410 configuration attributes and trigger BDB reports
 *
 * @param   maxMotion - max motion gate (2-8)
 * @param   maxStatic - max static gate (2-8)
 * @param   timeout - no-people duration in seconds
 *
 * @return  none
 */
void zclSampleLight_updateOccupancyConfig(uint8_t maxMotion, uint8_t maxStatic,
                                          uint16_t timeout) {
  zclSampleLight_OccupancyMaxMotionGate = maxMotion;
  zclSampleLight_OccupancyMaxStaticGate = maxStatic;
  zclSampleLight_OccupancyNoPeopleDuration = timeout;

  zstack_bdbRepChangedAttrValueReq_t Req;
  Req.cluster = ZCL_CLUSTER_ID_MS_OCCUPANCY_SENSING;
  Req.endpoint = SAMPLELIGHT_ENDPOINT;

  Req.attrID = 0x8010; // Max motion gate
  Zstackapi_bdbRepChangedAttrValueReq(appServiceTaskId, &Req);
  Req.attrID = 0x8011; // Max static gate
  Zstackapi_bdbRepChangedAttrValueReq(appServiceTaskId, &Req);
  Req.attrID = 0x8012; // No-people duration
  Zstackapi_bdbRepChangedAttrValueReq(appServiceTaskId, &Req);
}

/*********************************************************************
 * @fn      zclSampleLight_getOccupancyAttribute
 *
 * @brief   Get current occupancy attribute value
 *
 * @param   none
 *
 * @return  Current occupancy value (0x00 = unoccupied, 0x01 = occupied)
 */
uint8_t zclSampleLight_getOccupancyAttribute(void) {
  return zclSampleLight_Occupancy;
}

/*********************************************************************
 * LOCAL FUNCTIONS
 */

/*********************************************************************
 * @fn      zclSampleLight_ResetAttributesToDefaultValues
 *
 * @brief   Reset all writable attributes to their default values.
 *
 * @param   none
 *
 * @return  none
 */
void zclSampleLight_ResetAttributesToDefaultValues(void) {
  zclSampleLight_PhysicalEnvironment = PHY_UNSPECIFIED_ENV;

#ifdef ZCL_IDENTIFY
  zclSampleLight_IdentifyTime = DEFAULT_IDENTIFY_TIME;
#endif
#ifdef ZCL_LEVEL_CTRL
  zclSampleLight_LevelRemainingTime = 0;
  zclSampleLight_LevelOnOffTransitionTime = DEFAULT_ON_OFF_TRANSITION_TIME;
  zclSampleLight_LevelOnLevel = DEFAULT_ON_LEVEL;
  zclSampleLight_LevelOnTransitionTime = DEFAULT_ON_TRANSITION_TIME;
  zclSampleLight_LevelOffTransitionTime = DEFAULT_OFF_TRANSITION_TIME;
  zclSampleLight_LevelDefaultMoveRate = DEFAULT_MOVE_RATE;

  zclSampleLight_updateCurrentLevelAttribute(DEFAULT_LEVEL);
#endif

  zclSampleLight_updateOnOffAttribute(DEFAULT_ON_OFF_STATE);

  zclSampleLight_IdentifyTime = 0;
}

/****************************************************************************
****************************************************************************/
