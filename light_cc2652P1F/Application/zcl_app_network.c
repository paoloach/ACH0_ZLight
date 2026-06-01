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
 * @fn      processCommissioningStatus
 *
 * @brief   Callback in which the status of the commissioning process are
 * reported
 *
 * @param   bdbCommissioningModeMsg - Context message of the status of a
 * commissioning process
 *
 * @return  none
 */
void processCommissioningStatus(
    bdbCommissioningModeMsg_t *bdbCommissioningModeMsg) {
      uart2_write_string("processCommissioningStatus\r\n");
  switch (bdbCommissioningModeMsg->bdbCommissioningMode) {
  case BDB_COMMISSIONING_FORMATION:
    uart2_write_string("BDB_COMMISSIONING_FORMATION\r\n");
    if (bdbCommissioningModeMsg->bdbCommissioningStatus == BDB_COMMISSIONING_SUCCESS) {
      uart2_write_string("*** Network join SUCCESSFUL ***\r\n");
      // YOUR JOB:
    } else {
      // Want to try other channels?
      // try with bdb_setChannelAttribute
    }
    break;
  case BDB_COMMISSIONING_NWK_STEERING:
  uart2_write_string("BDB_COMMISSIONING_NWK_STEERING\r\n");
    if (bdbCommissioningModeMsg->bdbCommissioningStatus == BDB_COMMISSIONING_IN_PROGRESS) {
      // Scan started - this is the START notification, not a result.
      // Wait for the completion notification (SUCCESS or NO_NETWORK).
      uart2_write_string("NWK steering scan started...\r\n");
    } else if (bdbCommissioningModeMsg->bdbCommissioningStatus == BDB_COMMISSIONING_SUCCESS) {
      zclSampleLight_stopNetworkSearchLedBlink();
      uart2_write_string("*** Network join SUCCESSFUL ***\r\n");

      zstack_sysNwkInfoReadRsp_t nwkInfo;
      Zstackapi_sysNwkInfoReadReq(appServiceTaskId, &nwkInfo);
      uart2_printf("PAN ID: 0x%04X, Short Addr: 0x%04X\r\n", nwkInfo.panId,
                   nwkInfo.nwkAddr);

      uart2_write_string("Scheduling attribute reports (3s delay)...\r\n");
      UtilTimer_setTimeout(ReportDelayClkHandle, 3000);
      UtilTimer_start(&ReportDelayClkStruct);
    } else {
      uart2_printf("Network join FAILED, status: 0x%02X\r\n",
                   bdbCommissioningModeMsg->bdbCommissioningStatus);

      // After TCLK failure the BDB starts a 5s leave timer; wait longer so the
      // leave completes before we attempt another join (avoids a race condition
      // that stalls the NWK layer and starves the WDT task).
      uint32_t retryDelay = (bdbCommissioningModeMsg->bdbCommissioningStatus ==
                             BDB_COMMISSIONING_TCLK_EX_FAILURE)
                            ? 15000   // 15 s: let BDB leave sequence finish
                            : 5000;   // 5 s: BDB already reset state (NO_NETWORK path)

      UtilTimer_setTimeout(RetrySteeringClkHandle, retryDelay);
      UtilTimer_start(&RetrySteeringClkStruct);
    }
    break;
  case BDB_COMMISSIONING_FINDING_BINDING:
  uart2_write_string("BDB_COMMISSIONING_FINDING_BINDING\r\n");
    if (bdbCommissioningModeMsg->bdbCommissioningStatus ==
        BDB_COMMISSIONING_SUCCESS) {
      // YOUR JOB:
    } else {
      // YOUR JOB:
      // retry?, wait for user interaction?
    }
    break;
  case BDB_COMMISSIONING_INITIALIZATION:
  uart2_write_string("BDB_COMMISSIONING_INITIALIZATION\r\n");
    // Initialization notification can only be successful. Failure on
    // initialization only happens for ZED and is notified as
    // BDB_COMMISSIONING_PARENT_LOST notification

    uart2_printf("BDB Initialization complete, status=%d\r\n",
                 bdbCommissioningModeMsg->bdbCommissioningStatus);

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
            "Not on network - Scheduling network search via event\r\n");

        // Start LED blink to indicate searching for network
        zclSampleLight_startNetworkSearchLedBlink();

        // Post event so commissioning starts from the main loop (not from within callback)
        appServiceTaskEvents |= SAMPLEAPP_RETRY_STEERING_EVT;
        Semaphore_post(appSemHandle);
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

/*
 * ======== Antenna switching ========
 */
/*
 * ======== rfDriverCallbackAntennaSwitching ========
 * Sets up the antenna switch according to the TX power table PA type.
 *
 * Truth table:
 *
 * Path       DIO0  DIO3 
 * ========== ===== ===== 
 * Off        0     0
 * STANDARD PA 1     0
 * HIGH PA    0     1
 */
void rfDriverCallbackAntennaSwitching(RF_Handle client, RF_GlobalEvent events, void *arg)
{

    if (events & RF_GlobalEventRadioSetup) {

        /* Switch off all paths. */
        GPIO_write(CONFIG_RF_TX, 0);
        GPIO_write(CONFIG_RF_RX, 0);

        /* Decode the current PA configuration. */
        RF_TxPowerTable_PAType paType = (RF_TxPowerTable_PAType)RF_getTxPower(client).paType;

        if (paType == RF_TxPowerTable_HighPA) {
            /*
            * Mux GPIOs to RF Core signals:
            * - High PA    --> HIGH_PA
            * - LNA enable --> STANDARD_PA
            */
            GPIO_setConfigAndMux(CONFIG_RF_RX, GPIO_CFG_OUTPUT, IOC_PORT_RFC_GPO0);
            GPIO_setConfigAndMux(CONFIG_RF_TX, GPIO_CFG_OUTPUT, IOC_PORT_RFC_GPO3);
        } else {
            GPIO_setConfigAndMux(CONFIG_RF_TX, GPIO_CFG_OUTPUT, IOC_PORT_GPIO);
            GPIO_setConfigAndMux(CONFIG_RF_RX, GPIO_CFG_OUTPUT, IOC_PORT_GPIO);
            /* RF Core active --> 5_DBM */
            GPIO_write(CONFIG_RF_RX, 1);
        }
    }
    else if (events & RF_GlobalEventRadioPowerDown) {
        /* Switch off all paths. */
        GPIO_write(CONFIG_RF_TX, 0);
        GPIO_write(CONFIG_RF_RX, 0);

        /* Reset the IO multiplexer to GPIO functionality */
        GPIO_setConfigAndMux(CONFIG_RF_TX, GPIO_CFG_OUTPUT, IOC_PORT_GPIO);
        GPIO_setConfigAndMux(CONFIG_RF_RX, GPIO_CFG_OUTPUT, IOC_PORT_GPIO);
    }
}