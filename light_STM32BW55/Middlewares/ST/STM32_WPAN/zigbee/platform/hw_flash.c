/*****************************************************************************
 * @file    hw_flash.c
 * @author  MCD Application Team
 * @brief   This file contains the Flash driver needed by EE module
 *****************************************************************************
 * @attention
 *
 * Copyright (c) 2018-2021 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 *****************************************************************************
 */

#include "hw_flash.h"
#include "stm32wbxx_hal.h"
/* HSEM base + LL_HSEM_* helpers + CFG_HW_*_SEMID (shared flash arbitration). */
#include "app_conf.h"

/*
 * STM32WB has a single flash macro shared between CPU1 (CM4, this code) and
 * CPU2 (CM0+, the radio). Two rules must be respected on every flash op, both
 * of which the previous "copy of the HAL internals" version violated:
 *
 *   1. Wait for the operation to actually complete (poll BSY / check error
 *      flags) before issuing the next op or re-locking. A page erase takes
 *      ~22 ms; firing the next CR write while BSY is still set silently drops
 *      the operation and corrupts the EE pages. The HAL public functions
 *      HAL_FLASH_Program() / HAL_FLASHEx_Erase() embed FLASH_WaitForLastOperation()
 *      and the error-flag checks, so we use them instead of hand-rolled writes.
 *
 *   2. Arbitrate against CPU2. We hold SEM6 (BLOCK_FLASH_REQ_BY_CPU1) so the
 *      radio will not start a flash op while we run, and we only proceed when
 *      SEM7 (BLOCK_FLASH_REQ_BY_CPU2) is free, i.e. the radio is not currently
 *      mid-flash. This is the ST dual-core flash protocol and is what prevents
 *      the post-join persist save from colliding with the radio committing its
 *      own NWK security material to flash.
 */

/*****************************************************************************/

int HW_FLASH_Write(uint32_t address, uint64_t data)
{
  HAL_StatusTypeDef hal = HAL_ERROR;
  uint8_t ran;

  HAL_FLASH_Unlock();
  do
  {
    ran = 0U;

    /* Block CPU2 from starting a flash op while we run. */
    while (LL_HSEM_1StepLock(HSEM, CFG_HW_BLOCK_FLASH_REQ_BY_CPU1_SEMID));

    /* Proceed only if CPU2 is not currently mid-flash (SEM7 free). */
    if (LL_HSEM_GetStatus(HSEM, CFG_HW_BLOCK_FLASH_REQ_BY_CPU2_SEMID) == 0U)
    {
      /* A double-word program is short (~tens of us); keep IRQs masked so the
         op is not interrupted by code that would also touch the flash. */
      __disable_irq();
      hal = HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, address, data);
      __enable_irq();
      ran = 1U;
    }

    LL_HSEM_ReleaseLock(HSEM, CFG_HW_BLOCK_FLASH_REQ_BY_CPU1_SEMID, 0);
  } while (ran == 0U);
  HAL_FLASH_Lock();

  return (hal == HAL_OK) ? HW_OK : HW_BUSY;
}

/*****************************************************************************/

int HW_FLASH_Erase(uint32_t page, uint16_t n, int interrupt)
{
  FLASH_EraseInitTypeDef erase;
  uint32_t page_error = 0U;
  HAL_StatusTypeDef hal = HAL_ERROR;
  uint16_t loop;

  UNUSED(interrupt);

  erase.TypeErase = FLASH_TYPEERASE_PAGES;
  erase.NbPages   = 1U;

  HAL_FLASH_Unlock();

  /* Erase one page per arbitration window so CPU2 is re-checked between the
     long (~22 ms) per-page erases. */
  for (loop = 0U; loop < n; loop++)
  {
    uint8_t ran;

    erase.Page = page + loop;
    do
    {
      ran = 0U;

      while (LL_HSEM_1StepLock(HSEM, CFG_HW_BLOCK_FLASH_REQ_BY_CPU1_SEMID));

      if (LL_HSEM_GetStatus(HSEM, CFG_HW_BLOCK_FLASH_REQ_BY_CPU2_SEMID) == 0U)
      {
        /* HAL_FLASHEx_Erase polls BSY and checks the error flags. */
        hal = HAL_FLASHEx_Erase(&erase, &page_error);
        ran = 1U;
      }

      LL_HSEM_ReleaseLock(HSEM, CFG_HW_BLOCK_FLASH_REQ_BY_CPU1_SEMID, 0);
    } while (ran == 0U);

    if (hal != HAL_OK)
    {
      HAL_FLASH_Lock();
      return HW_BUSY;
    }
  }

  HAL_FLASH_Lock();
  return HW_OK;
}

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE***/
