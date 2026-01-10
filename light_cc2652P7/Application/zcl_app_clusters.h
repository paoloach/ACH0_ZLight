/**************************************************************************************************
  Filename:       zcl_app_clusters.h
  Revised:        $Date: 2026-01-03 $
  Revision:       $Revision: 1.0 $

  Description:    ZCL cluster handlers for Light application (OnOff, Level Control, Scenes).

**************************************************************************************************/

#ifndef ZCL_APP_CLUSTERS_H
#define ZCL_APP_CLUSTERS_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************
 * INCLUDES
 */
#include <stdint.h>
#include <ti/sysbios/knl/Clock.h>
#include "zcl_general.h"

/*********************************************************************
 * FUNCTIONS - On/Off Cluster
 */
extern void zclSampleLight_OnOffCB(uint8_t cmd);
extern void zclSampleLight_DefaultMove(uint8_t OnOff);

/*********************************************************************
 * FUNCTIONS - Level Control Cluster
 */
#ifdef ZCL_LEVEL_CTRL
extern void zclSampleLight_LevelControlMoveToLevelCB(zclLCMoveToLevel_t *pCmd);
extern void zclSampleLight_LevelControlMoveCB(zclLCMove_t *pCmd);
extern void zclSampleLight_LevelControlStepCB(zclLCStep_t *pCmd);
extern void zclSampleLight_LevelControlStopCB(zclLCStop_t *pCmd);
extern void zclSampleLight_MoveBasedOnRate(uint8_t newLevel, uint32_t rate);
extern void zclSampleLight_MoveBasedOnTime(uint8_t newLevel, uint16_t time);
extern void zclSampleLight_AdjustLightLevel(void);
extern void zclSampleLight_processLevelControlTimeoutCallback(UArg a0);
#endif

/*********************************************************************
 * FUNCTIONS - Scenes Cluster
 */
extern uint8_t zclSampleLight_SceneStoreCB(zclSceneReq_t *pReq);
extern void zclSampleLight_SceneRecallCB(zclSceneReq_t *pReq);

/*********************************************************************
 * FUNCTIONS - Basic/Identify Cluster
 */
extern void zclSampleLight_BasicResetCB(void);
extern void zclSampleLight_IdentifyQueryRspCB(zclIdentifyQueryRsp_t *pRsp);

/*********************************************************************
 * FUNCTIONS - Occupancy Sensing Cluster
 */
extern uint8_t zclSampleLight_OccupancyAttrWriteCB(uint16_t attrId,
                                                   uint8_t *pValue,
                                                   uint16_t len);

#ifdef __cplusplus
}
#endif

#endif /* ZCL_APP_CLUSTERS_H */
