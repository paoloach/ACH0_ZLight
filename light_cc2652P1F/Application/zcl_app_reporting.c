/**************************************************************************************************
  Filename:       zcl_app_reporting.c
  Revised:        $Date: 2026-01-03 $
  Revision:       $Revision: 1.0 $

  Description:    Zigbee attribute reporting functionality for Light application.

**************************************************************************************************/

/*********************************************************************
 * INCLUDES
 */
#include "zcl_app_reporting.h"
#include "zcl_app_internal.h"
#include "zcl_app.h"
#include "zcl_app_uart.h"

#include <ti/sysbios/knl/Semaphore.h>
#include "osal_port.h"
#include "zcl.h"
#include "zcl_general.h"
#include "af.h"

/*********************************************************************
 * EXTERNAL VARIABLES
 */
extern uint32_t appServiceTaskEvents;
extern Semaphore_Handle appSemHandle;

/*********************************************************************
 * EXTERNAL FUNCTIONS
 */
extern uint8_t zclSampleLight_getOnOffAttribute(void);
extern uint8_t zclSampleLight_getCurrentLevelAttribute(void);

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

/**
 * @fn      zclSampleLight_processReportDelayTimeoutCallback
 *
 * @brief   Timer callback for delayed attribute report sending
 *
 * @param   a0 - ignored
 * @return  none
 */
void zclSampleLight_processReportDelayTimeoutCallback(UArg a0) {
  (void)a0; // Parameter is not used

  // Set event flag to send reports in main task context
  appServiceTaskEvents |= SAMPLEAPP_SEND_REPORTS_EVT;

  // Wake up the application thread when it waits for clock event
  Semaphore_post(appSemHandle);
}

/**
 * @fn      zclSampleLight_SendAttributeReports
 *
 * @brief   Send attribute reports to coordinator
 *          Sends OnOff and Level Control attribute reports
 *
 * @param   none
 * @return  none
 */
void zclSampleLight_SendAttributeReports(void) {
  // Static variables to ensure data persists until message is sent
  static uint8_t reportOnOff;
  static uint8_t reportLevel;

  // Read current attribute values
  reportOnOff = zclSampleLight_getOnOffAttribute();

  uart2_printf("Preparing OnOff report: %s\r\n", reportOnOff ? "ON" : "OFF");

  zclReportCmd_t *pReportCmd;
  pReportCmd = (zclReportCmd_t *)OsalPort_malloc(sizeof(zclReportCmd_t) + sizeof(zclReport_t));

  if (pReportCmd != NULL) {
    // Setup report command for OnOff attribute
    pReportCmd->numAttr = 1;
    pReportCmd->attrList[0].attrID = ATTRID_ON_OFF_ON_OFF;
    pReportCmd->attrList[0].dataType = ZCL_DATATYPE_BOOLEAN;
    pReportCmd->attrList[0].attrData = (uint8_t *)&reportOnOff;

    // Send to coordinator (address 0x0000)
    afAddrType_t dstAddr;
    dstAddr.addrMode = afAddr16Bit;
    dstAddr.addr.shortAddr = 0x0000; // Coordinator address
    dstAddr.endPoint = 1; // Coordinator endpoint

    ZStatus_t status = zcl_SendReportCmd(SAMPLELIGHT_ENDPOINT, &dstAddr,
                                         ZCL_CLUSTER_ID_GENERAL_ON_OFF,
                                         pReportCmd, ZCL_FRAME_SERVER_CLIENT_DIR,
                                         TRUE, 0);

    uart2_printf("OnOff report sent, status: 0x%02X\r\n", status);

    OsalPort_free(pReportCmd);
  }

#ifdef ZCL_LEVEL_CTRL
  // Read Level attribute
  reportLevel = zclSampleLight_getCurrentLevelAttribute();

  uart2_printf("Preparing Level report: %d\r\n", reportLevel);

  pReportCmd = (zclReportCmd_t *)OsalPort_malloc(sizeof(zclReportCmd_t) + sizeof(zclReport_t));

  if (pReportCmd != NULL) {
    // Setup report command for CurrentLevel attribute
    pReportCmd->numAttr = 1;
    pReportCmd->attrList[0].attrID = ATTRID_LEVEL_CURRENT_LEVEL;
    pReportCmd->attrList[0].dataType = ZCL_DATATYPE_UINT8;
    pReportCmd->attrList[0].attrData = (uint8_t *)&reportLevel;

    // Send to coordinator
    afAddrType_t dstAddr;
    dstAddr.addrMode = afAddr16Bit;
    dstAddr.addr.shortAddr = 0x0000;
    dstAddr.endPoint = 1;

    ZStatus_t status = zcl_SendReportCmd(SAMPLELIGHT_ENDPOINT, &dstAddr,
                                         ZCL_CLUSTER_ID_GENERAL_LEVEL_CONTROL,
                                         pReportCmd, ZCL_FRAME_SERVER_CLIENT_DIR,
                                         TRUE, 0);

    uart2_printf("Level report sent, status: 0x%02X\r\n", status);

    OsalPort_free(pReportCmd);
  }
#endif
}
