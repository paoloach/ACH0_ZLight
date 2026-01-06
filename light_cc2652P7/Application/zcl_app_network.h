/**************************************************************************************************
  Filename:       zcl_app_network.h
  Revised:        $Date: 2026-01-03 $
  Revision:       $Revision: 1.0 $

  Description:    Network management and commissioning for Light application.

**************************************************************************************************/

#ifndef ZCL_APP_NETWORK_H
#define ZCL_APP_NETWORK_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************
 * INCLUDES
 */
#include <stdint.h>
#include <ti/sysbios/knl/Clock.h>
#include "bdb_interface.h"

/*********************************************************************
 * FUNCTIONS - Commissioning
 */
extern void zclSampleLight_ProcessCommissioningStatus(bdbCommissioningModeMsg_t *bdbCommissioningModeMsg);

/*********************************************************************
 * FUNCTIONS - Network Management
 */
#if ZG_BUILD_ENDDEVICE_TYPE
extern void zclSampleLight_processEndDeviceRejoinTimeoutCallback(UArg a0);
#endif
extern void zclSampleLight_processDiscoveryTimeoutCallback(UArg a0);
extern void zclSampleLight_processRetrySteeringTimeoutCallback(UArg a0);

/*********************************************************************
 * FUNCTIONS - Network Search LED
 */
extern void zclSampleLight_startNetworkSearchLedBlink(void);
extern void zclSampleLight_stopNetworkSearchLedBlink(void);
extern void zclSampleLight_processNwkSearchLedCallback(UArg a0);

#ifdef __cplusplus
}
#endif

#endif /* ZCL_APP_NETWORK_H */
