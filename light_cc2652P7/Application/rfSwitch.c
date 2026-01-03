
#include "ti_drivers_config.h"
#include <ti/devices/DeviceFamily.h>
#include <ti/drivers/rf/RF.h>
#include <ti/drivers/GPIO.h>
#include <ioc.h>

/*
 * rfSwitch.c
 *
 *  Created on: May 31, 2023
 *      Author: Paolo Achdjian
 *      Email:  pachdjian@gmail.com
 */


/*
 * ======== rfDriverCallbackAntennaSwitching ========
 * Sets up the antenna switch depending on the current PHY configuration.

 */
void rfDriverCallbackAntennaSwitching(RF_Handle client, RF_GlobalEvent events, void *arg) {
    if (events & RF_GlobalEventRadioSetup) {
       /* Switch off all pathSs. */
       GPIO_write(CONFIG_RF_24GHZ, 0);
       GPIO_write(CONFIG_RF_HIGH_PA, 0);

       /* Decode the current PA configuration. */
       RF_TxPowerTable_PAType paType = (RF_TxPowerTable_PAType)RF_getTxPower(client).paType;

       if (paType == RF_TxPowerTable_HighPA) {
           /*
           * Mux GPIOs to RF Core signals:
           * - High PA    --> HIGH_PA
           * - LNA enable --> STANDARD_PA
           */
           IOCPortConfigureSet(IOID_28, IOC_PORT_RFC_GPO0, IOC_IOMODE_NORMAL);
           IOCPortConfigureSet(IOID_29, IOC_PORT_RFC_GPO3, IOC_IOMODE_NORMAL);
           GPIO_write(CONFIG_RF_HIGH_PA, 1);
       } else {
           /* RF core active --> 2.4 GHz */
           IOCPortConfigureSet(IOID_28, IOC_PORT_GPIO, IOC_IOMODE_NORMAL);
           IOCPortConfigureSet(IOID_29, IOC_PORT_GPIO, IOC_IOMODE_NORMAL);
           /* RF Core active --> 5_DBM */
           GPIO_write(CONFIG_RF_24GHZ, 1);
       }
   } else if (events & RF_GlobalEventRadioPowerDown) {
       /* Switch off all paths. */
       GPIO_write(CONFIG_RF_24GHZ, 0);
       GPIO_write(CONFIG_RF_HIGH_PA, 0);

       /* Reset the IO multiplexer to GPIO functionality */
       IOCPortConfigureSet(IOID_28, IOC_PORT_GPIO, IOC_IOMODE_NORMAL);
       IOCPortConfigureSet(IOID_29, IOC_PORT_GPIO, IOC_IOMODE_NORMAL);
   }
}

