/**************************************************************************************************
  Filename:       zcl_app_uart.c
  Revised:        $Date: 2026-01-03 $
  Revision:       $Revision: 1.0 $

  Description:    UART debug utilities for Zigbee Light application.
                  Provides UART2 initialization and formatted output functions.

**************************************************************************************************/

/*********************************************************************
 * INCLUDES
 */
#include "zcl_app_uart.h"
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include <ti/drivers/UART2.h>
#include "ti_drivers_config.h"

/*********************************************************************
 * LOCAL VARIABLES
 */
// UART2 handle for direct access
static UART2_Handle uart2Handle = NULL;

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

/**
 * @fn      uart2_init
 *
 * @brief   Initialize UART2 for debug output
 *
 * @param   none
 * @return  none
 */
void uart2_init(void) {
  UART2_Params uart2Params;

  // Initialize UART2 parameters with defaults
  UART2_Params_init(&uart2Params);
  uart2Params.baudRate = 115200;
  uart2Params.readMode = UART2_Mode_NONBLOCKING;
  uart2Params.writeMode = UART2_Mode_BLOCKING;

  // Open UART2 instance
  uart2Handle = UART2_open(CONFIG_UART2_LOG, &uart2Params);

  if (uart2Handle == NULL) {
    // Failed to open UART2 - halt on error
    while (1)
      ;
  }
}

/**
 * @fn      uart2_write_string
 *
 * @brief   Write a null-terminated string to UART2
 *
 * @param   str - pointer to null-terminated string
 * @return  none
 */
void uart2_write_string(const char *str) {
  if (uart2Handle == NULL || str == NULL) {
    return;
  }

  size_t len = strlen(str);
  size_t bytesWritten = 0;

  UART2_write(uart2Handle, str, len, &bytesWritten);
}

/**
 * @fn      uart2_printf
 *
 * @brief   Printf-style function to send formatted data to UART2
 *
 * @param   format - printf-style format string
 * @param   ... - variable arguments
 * @return  none
 */
void uart2_printf(const char *format, ...) {
  if (uart2Handle == NULL || format == NULL) {
    return;
  }

  char buffer[256];
  va_list args;

  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);

  uart2_write_string(buffer);
}
