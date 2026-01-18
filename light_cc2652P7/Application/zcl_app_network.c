/**************************************************************************************************
  Filename:       zcl_app_network.c
  Revised:        $Date: 2026-01-03 $
  Revision:       $Revision: 1.0 $

  Description:    Network management and commissioning for Light application.

**************************************************************************************************/

/*********************************************************************
 * INCLUDES
 */
#include "zcl_app_network.h"
#include "zcl_app_internal.h"
#include "zcl_app.h"
#include "zcl_app_uart.h"
#include "zcl_app_reporting.h"

#include <ti/drivers/apps/LED.h>
#include <ti/sysbios/knl/Semaphore.h>
#include "bdb_interface.h"
#include "zstackapi.h"
#include "util_timer.h"
#include "ti_drivers_config.h"

/*********************************************************************
 * EXTERNAL VARIABLES
 */
extern uint32_t appServiceTaskEvents;
extern Semaphore_Handle appSemHandle;
extern uint8_t appServiceTaskId;

extern LED_Handle gRedLedHandle_NwkSearch;
extern LED_Handle gGreenLedHandle_NwkSearch;
extern ClockP_Handle DiscoveryClkHandle;
extern ClockP_Struct DiscoveryClkStruct;
extern ClockP_Handle NwkSearchLedClkHandle;
extern ClockP_Struct NwkSearchLedClkStruct;
extern ClockP_Handle RetrySteeringClkHandle;
extern ClockP_Struct RetrySteeringClkStruct;
extern ClockP_Handle ReportDelayClkHandle;
extern ClockP_Struct ReportDelayClkStruct;
extern ClockP_Handle LD2410ReadParamsClkHandle;
extern ClockP_Struct LD2410ReadParamsClkStruct;

#if ZG_BUILD_ENDDEVICE_TYPE
extern ClockP_Handle EndDeviceRejoinClkHandle;
extern ClockP_Struct EndDeviceRejoinClkStruct;
#endif

extern bool isSearchingForNetwork;
extern bool ledBlinkState;
extern uint8_t discoveryInprogress;

/*********************************************************************
 * LOCAL FUNCTIONS
 */

 
static void zclSampleLight_processEndDeviceRejoinTimeoutCallback(UArg a0) {
  (void)a0; // Parameter is not used

  appServiceTaskEvents |= SAMPLEAPP_END_DEVICE_REJOIN_EVT;

  // Wake up the application thread when it waits for clock event
  Semaphore_post(appSemHandle);
}

 
void zclSampleLight_processDiscoveryTimeoutCallback(UArg a0) {
  (void)a0; // Parameter is not used

  appServiceTaskEvents |= SAMPLEAPP_DISCOVERY_TIMEOUT_EVT;

  // Wake up the application thread when it waits for clock event
  Semaphore_post(appSemHandle);
}

 
void zclSampleLight_processRetrySteeringTimeoutCallback(UArg a0) {
  (void)a0; // Parameter is not used

  appServiceTaskEvents |= SAMPLEAPP_RETRY_STEERING_EVT;

  // Wake up the application thread when it waits for clock event
  Semaphore_post(appSemHandle);
}

 
void zclSampleLight_startNetworkSearchLedBlink(void) {
  isSearchingForNetwork = true;
  ledBlinkState = false;

  // Turn on red LED initially
  LED_setOn(gRedLedHandle_NwkSearch, LED_BRIGHTNESS_MAX);
  LED_setOff(gGreenLedHandle_NwkSearch);

  // Start the periodic timer
  UtilTimer_start(&NwkSearchLedClkStruct);
}

 
void zclSampleLight_stopNetworkSearchLedBlink(void) {
  isSearchingForNetwork = false;

  // Stop the timer
  UtilTimer_stop(&NwkSearchLedClkStruct);

  // Turn off both LEDs
  LED_setOff(gRedLedHandle_NwkSearch);
  LED_setOff(gGreenLedHandle_NwkSearch);
}

 
void zclSampleLight_processNwkSearchLedCallback(UArg a0) {
  (void)a0; // Parameter is not used

  if (!isSearchingForNetwork) {
    return;
  }

  // Toggle LED state
  if (ledBlinkState) {
    // Turn red on, green off
    LED_setOff(gGreenLedHandle_NwkSearch);
    LED_setOn(gRedLedHandle_NwkSearch, LED_BRIGHTNESS_MAX);
    ledBlinkState = false;
  } else {
    // Turn green on, red off
    LED_setOff(gRedLedHandle_NwkSearch);
    LED_setOn(gGreenLedHandle_NwkSearch, LED_BRIGHTNESS_MAX);
    ledBlinkState = true;
  }
}

/*********************************************************************
 * @fn      zclSampleLight_ProcessCommissioningStatus
 *
 * @brief   Callback in which the status of the commissioning process are
 * reported
 *
 * @param   bdbCommissioningModeMsg - Context message of the status of a
 * commissioning process
 *
 * @return  none
 */
void zclSampleLight_ProcessCommissioningStatus(
    bdbCommissioningModeMsg_t *bdbCommissioningModeMsg) {
  switch (bdbCommissioningModeMsg->bdbCommissioningMode) {
  case BDB_COMMISSIONING_FORMATION:
    if (bdbCommissioningModeMsg->bdbCommissioningStatus ==
        BDB_COMMISSIONING_SUCCESS) {
      // YOUR JOB:
    } else {
      // Want to try other channels?
      // try with bdb_setChannelAttribute
    }
    break;
  case BDB_COMMISSIONING_NWK_STEERING:
    if (bdbCommissioningModeMsg->bdbCommissioningStatus ==
        BDB_COMMISSIONING_SUCCESS) {
      // Stop LED blink only on success
      zclSampleLight_stopNetworkSearchLedBlink();

      // We are on the nwk, what now?
      //  Network joined successfully
      uart2_write_string("*** Network join SUCCESSFUL ***\r\n");

      // Leggi le informazioni della rete
      zstack_sysNwkInfoReadRsp_t nwkInfo;
      Zstackapi_sysNwkInfoReadReq(appServiceTaskId, &nwkInfo);
      uart2_printf("PAN ID: 0x%04X, Short Addr: 0x%04X\r\n", nwkInfo.panId,
                   nwkInfo.nwkAddr);

      // Schedule attribute report sending after a delay to ensure system is stable
      uart2_write_string("Scheduling attribute reports (3s delay)...\r\n");
      UtilTimer_setTimeout(ReportDelayClkHandle, 3000);
      UtilTimer_start(&ReportDelayClkStruct);

      // Schedule LD2410 read params after 1 second
      uart2_write_string("Scheduling LD2410 read params (1s delay)...\r\n");
      UtilTimer_setTimeout(LD2410ReadParamsClkHandle, 1000);
      UtilTimer_start(&LD2410ReadParamsClkStruct);
    } else {
      // See the possible errors for nwk steering procedure
      // No suitable networks found
      // Want to try other channels?
      // try with bdb_setChannelAttribute
      uart2_printf("Network join FAILED, status: 0x%02X\r\n",
                   bdbCommissioningModeMsg->bdbCommissioningStatus);

      // Retry in 5 seconds
      UtilTimer_setTimeout(RetrySteeringClkHandle, 5000);
      UtilTimer_start(&RetrySteeringClkStruct);
    }
    break;
  case BDB_COMMISSIONING_FINDING_BINDING:
    if (bdbCommissioningModeMsg->bdbCommissioningStatus ==
        BDB_COMMISSIONING_SUCCESS) {
      // YOUR JOB:
    } else {
      // YOUR JOB:
      // retry?, wait for user interaction?
    }
    break;
  case BDB_COMMISSIONING_INITIALIZATION:
    // Initialization notification can only be successful. Failure on
    // initialization only happens for ZED and is notified as
    // BDB_COMMISSIONING_PARENT_LOST notification

    uart2_write_string("BDB Initialization complete\r\n");

    // Check if we are on a network
    {
      zstack_sysNwkInfoReadRsp_t nwkInfoRsp;

      Zstackapi_sysNwkInfoReadReq(appServiceTaskId, &nwkInfoRsp);

      uart2_printf("Device state: %d\r\n", nwkInfoRsp.devState);

      // If not on a network (devState is not DEV_ROUTER, DEV_END_DEVICE, or
      // DEV_ZB_COORD)
      if (nwkInfoRsp.devState != zstack_DevState_DEV_ROUTER &&
          nwkInfoRsp.devState != zstack_DevState_DEV_END_DEVICE &&
          nwkInfoRsp.devState != zstack_DevState_DEV_ZB_COORD) {
        uart2_write_string(
            "Not on network - Starting automatic network search\r\n");

        // Not on a network, start automatic network steering
        zstack_bdbStartCommissioningReq_t commissioningReq;
        commissioningReq.commissioning_mode =
            BDB_COMMISSIONING_MODE_NWK_STEERING;

        // Start LED blink to indicate searching for network
        zclSampleLight_startNetworkSearchLedBlink();

        // Start network steering
        Zstackapi_bdbStartCommissioningReq(appServiceTaskId, &commissioningReq);
      } else {
        uart2_printf("Already on network, PAN ID: 0x%04X\r\n",
                     nwkInfoRsp.panId);

        // Schedule attribute report sending after a delay to ensure system is stable
        uart2_write_string("Scheduling attribute reports (3s delay)...\r\n");
        UtilTimer_setTimeout(ReportDelayClkHandle, 3000);
        UtilTimer_start(&ReportDelayClkStruct);
      }
    }

    break;
#if ZG_BUILD_ENDDEVICE_TYPE
  case BDB_COMMISSIONING_PARENT_LOST:
    if (bdbCommissioningModeMsg->bdbCommissioningStatus ==
        BDB_COMMISSIONING_NETWORK_RESTORED) {
      // We did recover from losing parent
    } else {
      // Parent not found, attempt to rejoin again after a fixed delay
      UtilTimer_setTimeout(EndDeviceRejoinClkHandle,
                           SAMPLEAPP_END_DEVICE_REJOIN_DELAY);
      UtilTimer_start(&EndDeviceRejoinClkStruct);
    }
    break;
#endif
  }

}

/*********************************************************************
 * @fn      zclSampleLight_processKey
 *
 * @brief   Key event handler function
 *
 * @param   key - key to handle action for
 *          buttonEvents - event to handle action for
 *
 * @return  none
 */
void zclSampleLight_processKey(uint8_t key,
                                      Button_EventMask buttonEvents) {
  if (key == CONFIG_BTN_LEFT) {
    // Handle short press (join network) - post event to main loop
    if (buttonEvents & Button_EV_CLICKED) {
      appServiceTaskEvents |= SAMPLEAPP_BUTTON_CLICK_EVT;
      Semaphore_post(appSemHandle);
    }

    // Handle long press (leave network and reset) - post event to main loop
    if (buttonEvents & Button_EV_LONGCLICKED) {
      appServiceTaskEvents |= SAMPLEAPP_BUTTON_HOLD_EVT;
      Semaphore_post(appSemHandle);
    }
  }
}