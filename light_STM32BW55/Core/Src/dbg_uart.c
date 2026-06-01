#include "dbg_uart.h"
#include <stdarg.h>
#include <stdio.h>

void DBG_UART_Printf(const char *fmt, ...)
{
  char buf[160];
  va_list args;
  va_start(args, fmt);
  int n = vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);

  if (n <= 0) {
    return;
  }
  if ((size_t)n >= sizeof(buf)) {
    n = (int)sizeof(buf) - 1;
  }
  (void)HAL_UART_Transmit(&huart1, (const uint8_t *)buf, (uint16_t)n, HAL_MAX_DELAY);
}
