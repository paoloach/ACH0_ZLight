/**************************************************************************************************
  Filename:       zcl_app_ui.h
  Revised:        $Date: 2026-01-03 $
  Revision:       $Revision: 1.0 $

  Description:    User interface handling for Light application (Button, LED).

**************************************************************************************************/

#ifndef ZCL_APP_UI_H
#define ZCL_APP_UI_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************
 * INCLUDES
 */
#include <stdint.h>
#include <ti/sysbios/knl/Clock.h>
#include <ti/drivers/apps/Button.h>

/*********************************************************************
 * FUNCTIONS - Button Handling
 */
extern void zclSampleLight_buttonCallback(Button_Handle handle, Button_EventMask events);
extern void zclSampleLight_processKey(uint8_t key, Button_EventMask buttonEvents);
extern void zclSampleLight_processButtonHoldTimeoutCallback(UArg a0);
extern void zclSampleLight_processSystemResetTimeoutCallback(UArg a0);

/*********************************************************************
 * FUNCTIONS - LED Control
 */
extern void zclSampleLight_UpdateLedState(void);

/*********************************************************************
 * FUNCTIONS - UI Actions
 */
extern void zclSampleLight_UiActionToggleLight(const int32_t _itemEntry);
extern void zclSampleLight_UiActionSwitchDiscovery(const int32_t _itemEntry);

#ifdef __cplusplus
}
#endif

#endif /* ZCL_APP_UI_H */
