/**************************************************************************************************
  Filename:       zcl_app_ui.c
  Revised:        $Date: 2026-01-03 $
  Revision:       $Revision: 1.0 $

  Description:    User interface handling for Light application (Button, LED).

**************************************************************************************************/

/*********************************************************************
 * INCLUDES
 */
#include "zcl_app_ui.h"
#include "zcl_app_internal.h"
#include "zcl_app.h"
#include "zcl_app_network.h"

#include <ti/drivers/apps/LED.h>
#include <ti/drivers/apps/Button.h>
#include <ti/sysbios/knl/Semaphore.h>
#include "bdb_interface.h"
#include "zstackapi.h"
#include "sys_ctrl.h"
#include "util_timer.h"
#include "ti_drivers_config.h"


/*********************************************************************
 * EXTERNAL VARIABLES
 */
extern uint32_t appServiceTaskEvents;
extern Semaphore_Handle appSemHandle;
extern uint8_t appServiceTaskId;
extern Button_Handle gLeftButtonHandle;
extern LED_Handle gLightLedHandle;

extern ClockP_Handle ButtonHoldClkHandle;
extern ClockP_Struct ButtonHoldClkStruct;
extern ClockP_Handle SystemResetClkHandle;
extern ClockP_Struct SystemResetClkStruct;

extern uint8_t discoveryInprogress;

/*********************************************************************
 * EXTERNAL FUNCTIONS
 */
extern uint8_t zclSampleLight_getOnOffAttribute(void);
extern uint8_t zclSampleLight_getCurrentLevelAttribute(void);
extern void zclSampleLight_updateOnOffAttribute(uint8_t OnOff);

/*********************************************************************
 * LOCAL FUNCTIONS
 */

 
void zclSampleLight_buttonCallback(Button_Handle handle, Button_EventMask events) {
  uint8_t key = 0xFF;
  if (handle == gLeftButtonHandle) {
    key = CONFIG_BTN_LEFT;
  }

  if (key != 0xFF) {
   
    zclSampleLight_processKey(key, events);
  }
}

 
void zclSampleLight_processButtonHoldTimeoutCallback(UArg a0) {
  (void)a0; // Parameter is not used

  appServiceTaskEvents |= SAMPLEAPP_BUTTON_HOLD_EVT;

  // Wake up the application thread
  Semaphore_post(appSemHandle);
}

 
void zclSampleLight_processSystemResetTimeoutCallback(UArg a0) {
  (void)a0; // Parameter is not used

  // Perform system reset
  SysCtrlSystemReset();
}


void zclSampleLight_UpdateLedState(void) {
  // Get current ON/OFF state
  uint8_t onOff = zclSampleLight_getOnOffAttribute();

  if (gLightLedHandle == NULL) {
    return; // LED not initialized
  }

  if (onOff == LIGHT_OFF) {
    // Turn off the light LED
    LED_setOn(gLightLedHandle, 100);
    // Turn off the red indicator LED when light is OFF
    if (gRedLedHandle_NwkSearch != NULL) {
      LED_setOff(gRedLedHandle_NwkSearch);
    }
  } else {
    // Light is ON - set brightness based on level control
#ifdef ZCL_LEVEL_CTRL
    // Get current level (0-254)
    uint8_t currentLevel = zclSampleLight_getCurrentLevelAttribute();

    // Convert ZCL level (0-254) to LED brightness percentage (0-100)
    // ZCL: 0=minimum, 254=maximum
    // LED_BRIGHTNESS_MAX is 100 in TI LED driver
    volatile uint8_t brightness = (currentLevel * LED_BRIGHTNESS_MAX) / 254;

    // Ensure minimum brightness when ON (avoid completely off)
    if (brightness == 0 && currentLevel > 0) {
      brightness = 1;
    }

    // Set LED on with brightness level
    // Invert the value because 100 means OFF e 0 means ON
    LED_setOn(gLightLedHandle, 100-brightness);
#else
    // No level control - just turn LED fully on
    LED_setOn(gLightLedHandle, LED_BRIGHTNESS_MAX);
#endif

    // Turn on the red indicator LED when light is ON (any brightness)
    if (gRedLedHandle_NwkSearch != NULL) {
      LED_setOn(gRedLedHandle_NwkSearch, LED_BRIGHTNESS_MAX);
    }
  }
}


void zclSampleLight_UiActionToggleLight(const int32_t _itemEntry) {
  zclSampleLight_OnOffCB(COMMAND_ON_OFF_TOGGLE);
}


void zclSampleLight_UiActionSwitchDiscovery(const int32_t _itemEntry) {

  afAddrType_t destAddr;
  zstack_getZCLFrameCounterRsp_t Rsp;
  discoveryInprogress = TRUE;

  UtilTimer_setTimeout(DiscoveryClkHandle, DISCOVERY_IN_PROGRESS_TIMEOUT);
  UtilTimer_start(&DiscoveryClkStruct);

  destAddr.endPoint = 0xFF;
  destAddr.addrMode = afAddr16Bit;
  destAddr.addr.shortAddr = 0xFFFF;

  Zstackapi_getZCLFrameCounterReq(appServiceTaskId, &Rsp);

  zclGeneral_SendIdentifyQuery(SAMPLELIGHT_ENDPOINT, &destAddr, FALSE,
                               Rsp.zclFrameCounter);
}

