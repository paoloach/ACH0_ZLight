/**************************************************************************************************
  Filename:       zcl_app_uart.h
  Revised:        $Date: 2026-01-03 $
  Revision:       $Revision: 1.0 $

  Description:    UART debug utilities for Zigbee Light application.
                  Provides UART2 initialization and formatted output functions.

**************************************************************************************************/

#ifndef ZCL_APP_UART_H
#define ZCL_APP_UART_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************
 * INCLUDES
 */
#include <stdint.h>

/*********************************************************************
 * FUNCTIONS
 */

/**
 * @brief   Initialize UART2 for debug output
 *
 * @param   none
 * @return  none
 */
extern void uart2_init(void);

/**
 * @brief   Write a null-terminated string to UART2
 *
 * @param   str - pointer to null-terminated string
 * @return  none
 */
extern void uart2_write_string(const char *str);

/**
 * @brief   Printf-style function to send formatted data to UART2
 *
 * @param   format - printf-style format string
 * @param   ... - variable arguments
 * @return  none
 */
extern void uart2_printf(const char *format, ...);

#ifdef __cplusplus
}
#endif

#endif /* ZCL_APP_UART_H */
