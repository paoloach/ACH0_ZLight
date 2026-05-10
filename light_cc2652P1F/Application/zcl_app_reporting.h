/**************************************************************************************************
  Filename:       zcl_app_reporting.h
  Revised:        $Date: 2026-01-03 $
  Revision:       $Revision: 1.0 $

  Description:    Zigbee attribute reporting functionality for Light application.

**************************************************************************************************/

#ifndef ZCL_APP_REPORTING_H
#define ZCL_APP_REPORTING_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************
 * INCLUDES
 */
#include <stdint.h>
#include <ti/sysbios/knl/Clock.h>

/*********************************************************************
 * FUNCTIONS
 */

/**
 * @brief   Timer callback for delayed attribute report sending
 *
 * @param   a0 - ignored
 * @return  none
 */
extern void zclSampleLight_processReportDelayTimeoutCallback(UArg a0);

/**
 * @brief   Send attribute reports to coordinator
 *          Sends OnOff and Level Control attribute reports
 *
 * @param   none
 * @return  none
 */
extern void zclSampleLight_SendAttributeReports(void);

#ifdef __cplusplus
}
#endif

#endif /* ZCL_APP_REPORTING_H */
