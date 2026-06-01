#ifndef DBG_UART_H
#define DBG_UART_H

#include "stm32wbxx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

extern UART_HandleTypeDef huart1;

static inline void DBG_UART_Print(const char *msg, uint16_t len)
{
  (void)HAL_UART_Transmit(&huart1, (const uint8_t *)msg, len, HAL_MAX_DELAY);
}

#define DBG_UART(s) DBG_UART_Print((s), (uint16_t)(sizeof(s) - 1U))

void DBG_UART_Printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

#ifdef __cplusplus
}
#endif

#endif /* DBG_UART_H */
