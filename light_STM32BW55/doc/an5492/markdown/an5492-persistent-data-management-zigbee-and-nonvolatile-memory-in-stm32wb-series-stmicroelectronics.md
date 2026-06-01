![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_001_figure_000.png)

AN5492

Application note

Persistent data management ZigBee R and non-volatile memory in STM32WB Series

## Introduction

This application note describes the implementation of the persistent data management ZigBee ® and the non-volatile memory in the STM32WB Series. The stack context data and the application data are stored in a non-volatile memory (NVM). For the STM32WB Series the NVM is the internal Flash memory.

The NVM presented in this document is an example. The EEPROM emulator (EE) and Flash driver are given as an example of implementation. The integration of a proprietary EE and Flash driver implementation can be easily inserted to the project.

May 2020

AN5492 Rev 1

1/52

www.sf.com

---

Contents

AN5492

## Contents

6 General information......6 2 Terms and abbreviations ........................6 3 Reference documents ....................................7 4 Overview ........................................7 5 Persistent data management ........................8 5.1 Introduction ....................................8 5.2 Register the stack notification ........................8 5.2.1 Enable the stack notification ........................8 5.2.2 Disable the stack notification ........................8 5.3 Memory mapping and data path ........................9 5.4 Cluster attributes configuration ........................10 6 NVM configuration and sizing ........................10 6.1 Introduction ....................................10 6.2 Flash memory size allocation (scatter file) ....................11 6.3 Files location ....................................11 6.4 Persistent data size configuration ....................12 6.4.1 EEPROM emulation Flash memory page headers ................12 6.4.2 EEPROM emulation Flash memory bank partitioning ................13 6.4.3 EEPROM emulation Flash memory bank swapping ................14 6.4.4 EEPROM emulation Flash memory final effective data size ........14 6.4.5 NVM configuration and sizing in the code ....................15 6.4.6 Flash driver implementation ....................16 7 NVM initialization ....................16 7.1 Introduction ....................................16 7.2 NVM usage initialization ....................16 7.3 EE initialization ....................................17 7.4 Algorithm diagram ....................18

2/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_002_figure_006.png)

---

AN5492

Contents

8 NVM data storage algorithm ......19 9 NVM data retrieval algorithm ......21 10 NVM clearing algorithm ......23 11 API description ......24 12 Message sequence charts ......25 13 Persistent data application example ......29 13.1 Example project presentation ......29 13.2 Setup ......29 13.3 Testing description ......30 14 Conclusion ......31 15 Annexes ......32 15.1 Impact ......32 15.1.1 Persisted items ......32 15.2 Footprint and frequency ......37 15.2.1 Network report format ......37 15.2.2 Network report ......39 Network configuration ZigBee router 50 nodes network ......39 Network configuration ZigBee router 400 nodes network ......41 Network configuration ZigBee coordinator 400 nodes network ......44 15.3 Comments ......50 16 Revision history ......51

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_003_figure_003.png)

AN5492 Rev 1

3/52

---

List of tables

AN5492

## List of tables

Table 1. Terms and abbreviations ............................................ 6 Table 2. Flash memory size versus persistent data maximum size (unit in Kbytes)................ 14 Table 3. Persistent data and NVM APIs description.................................... 24 Table 4. Entry description format .................................................... 32 Table 5. BDB items .................................................................... 32 Table 6. APS items .................................................................... 33 Table 7. NWK items .................................................................... 35 Table 8. Miscellaneous items .................................................... 37 Table 9. Memory use table format for ZigBee stack .................................... 38 Table 10. Memory use ZigBee central router for 50 nodes network ................................ 40 Table 11. Memory use ZigBee level two router for 50 nodes network ................................ 41 Table 12. Memory use ZigBee central router for 400 nodes network .................... 43 Table 13. Memory use ZigBee level two router for 400 nodes network .................... 44 Table 14. Memory use ZigBee coordinator for 50 nodes network .................... 46 Table 15. Memory use level two router ZigBee coordinator for 50 nodes network .................... 47 Table 16. Memory use ZigBee coordinator for 400 nodes network .................... 49 Table 17. Memory use level two router ZigBee coordinator for 400 nodes network .................... 50 Table 18. Document revision history .................................... 51

4/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_004_figure_006.png)

---

AN5492

List of figures

## List of figures

Figure 1. Data path and memory mapping ....................................................9 Figure 2. Persistent data buffer structure....................................................10 Figure 3. Scatter file example ....................................................................11 Figure 4. NVM file location....................................................................11 Figure 5. Reserved page headers 16-kbyte Flash memory example ....................................12 Figure 6. EE header plus data and swap partitioning 16-kbyte Flash memory example ..................13 Figure 7. Bank swapping 16-kbyte Flash memory example ....................................14 Figure 8. Application file location ....................................................17 Figure 9. NVM initialization algorithm phase ....................................18 Figure 10. NVM data storage algorithm diagram (phase 1)....................................19 Figure 11. NVM data storage algorithm diagram (phase 2)....................................20 Figure 12. NVM data retrieval algorithm diagram (phase 1) ....................................21 Figure 13. NVM data retrieval algorithm diagram (phase 2) ....................................22 Figure 14. NVM data clearing algorithm diagram phase ....................................23 Figure 15. NVM data retrieval procedure MSC ....................................25 Figure 16. NVM data storage procedure MSC ....................................26 Figure 17. NVM data clearing procedure MSC ....................................................26 Figure 18. NVM cold start MSC ....................................................27 Figure 19. NVM warm start success MSC ....................................................27 Figure 20. NVM warm start failure MSC ....................................................28 Figure 21. Persistent data application example setup ....................................29 Figure 22. ZigBee router with 50 nodes network topology ....................................39 Figure 23. ZigBee router with 400 nodes network topology ....................................42 Figure 24. ZigBee coordinator with 50 nodes network topology ....................................45 Figure 25. ZigBee coordinator with 400 nodes network topology ....................48

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_005_figure_004.png)

AN5492 Rev 1

5/52

---

General information

AN5492

## 1 General information

This document applies to the STM32WB Series Arm®(a) Cortex®-M4/M0 core-based microcontrollers.

arm

## 2 Terms and abbreviations

Table 1. Terms and abbreviations

<table><tr><td>Acronyms</td><td>Definitions</td></tr><tr><td>HAL</td><td>Hardware abstraction layer</td></tr><tr><td>RAM</td><td>Random-access memory</td></tr><tr><td>EEPROM</td><td>Electrically erasable programmable read only memory</td></tr><tr><td>NVM</td><td>Non-volatile memory</td></tr><tr><td>API</td><td>Application programming interface</td></tr><tr><td>EE</td><td>EEPROM emulator</td></tr><tr><td>Persistent data</td><td>Data to save in NVM</td></tr><tr><td>Flash</td><td>Cortex  $^{\circledR}$ - M4 Internal Flash</td></tr><tr><td>Cold start</td><td>Refers to a first time start or re-start without or invalid persistent data in memory held</td></tr><tr><td>Power cycle</td><td>Refers to cold start</td></tr><tr><td>Warm start</td><td>Refers to a re-start with valid persistent data in memory held.</td></tr><tr><td>Power off</td><td>Refers to power lost where RAM memory lost</td></tr><tr><td>MSC</td><td>Message sequence chart</td></tr><tr><td>Secured</td><td>Memory cannot be accessed from M4</td></tr><tr><td>Unsecured</td><td>Memory can be accessed from M4</td></tr><tr><td>ZC</td><td>ZigBee coordinator</td></tr><tr><td>ZR</td><td>ZigBee router</td></tr><tr><td>ZED</td><td>ZigBee end device</td></tr></table>


a. Arm is a registered trademark of Arm Limited (or its subsidiaries) in the US and/or elsewhere.

6/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_006_figure_011.png)

---

AN5492

Reference documents

## 3 Reference documents

- • AN5500: ZSDK API for ZigBee$^{c}$ on STM32WB Series, available on www.st.com.
## 4 Overview

When data needed by a network node are stored only in RAM, they are maintained only while the node is powered and is lost if an interruption occurred such as a power shortage or a battery replacement. These data might be stack context needed by the network and application data such as cluster attributes. Persistence data is dynamic information such as frame counters and dynamic keys and is independent of static configuration data such as the IEEE address.

In order for the node to recover from a power shutdown and to resume its role in the network, data must be stored in NVM. Restarting from persistence does not involve leaving and joining again or rejoin the network, that is the node has remained on the network.

The STM32WB storage in Flash memory is done by the mean of dedicated persistent data APIs describes in this document.

The NVM implementation is emulating an EEPROM operations to finally write/read or erase the Flash memory in order to save Flash memory lifetime and to offer the end-user the possibility to save data in a real EEPROM or a Flash. Data and implementation are in the M4 and unsecured.

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_007_figure_009.png)

AN5492 Rev 1

7/52

---

Persistent data management

AN5492

## 5 Persistent data management

### 5.1 Introduction

In order to perform a warm start any time after a power off, the needed data can be saved in NVM each time they change.

To achieve this in his application implementation the end-user can either:

- • Manages by himself the moment he calls the save data in NVM

• Relies on the stack notification.
### 5.2 Register the stack notification

### 5.2.1 Enable the stack notification

The STM32WB ZigBee stack notifies the application each time persistent data change. In order to perform this the application must enable notification and to implement the associated callback, the following API must be called.

```bash
/* Register Persistent data change notification */
ZbPersistNotifyRegister(zigbee_app_info.zb, APP_ZIGBEE_persist_notify_cb,
NULL);
```

And the associated callback:

```bash
/**
  * @brief notify to save persistent data callback
  * @param zb: zigbee context pointer, cbarg: callback arg pointer
  * @retval: None
  */
   static void APP_ZIGBEE_persist_notify_cb(struct ZigbeeT * zb, void
 *cbarg)
   {
APP_DBG("Notification to save persistent data requested from stack");
/* Save the persistent data */
    APP_ZIGBEE_persist_save();
  }
```

### 5.2.2 Disable the stack notification

In order to disable the notification, the application calls the stack API with NULL parameters:

```bash
/* Disable Notification */
ZbPersistNotifyRegister(zigbee_app_info.zb, NULL, NULL);
```

Refer to Section 3: Reference documents and read about ZbPersistNotifyRegister API.

8/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_008_figure_019.png)

---

AN5492

Persistent data management

### 5.3 Memory mapping and data path

The stack provides the ZbPersistGet API to retrieve data and its length from an internal stack buffer in RAM. Refer to Section 3: Reference documents to read about ZbPersistGet API.

The data and length are copied in a RAM cache and through the EEPROM emulator are written in Flash. The revert path is done to read back persistent data.

In the read case the cache feeds with Flash data read after warm start is given to the stack API ZbStartupPersist. Refer to Section 3: Reference documents to read about ZbStartupPersist API.

The following figure shows memory mapping and data path.

Figure 1. Data path and memory mapping

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_009_figure_008.png)

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_009_figure_009.png)

AN5492 Rev 1

9/52

---

NVM configuration and sizing

AN5492

The persistent data have the following buffer structure as shown in the figure below. The data persistent data format is stored as TLV structures (tag, length, value) stack and cluster attribute data are stored all together.

Figure 2. Persistent data buffer structure

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_010_figure_004.png)

### 5.4 Cluster attributes configuration

Whereas the network stack data are always persisted, the cluster attributes are to be told so.

To indicate the cluster attributes to be persisted, this must declared with the flag ZCL_ATTR_FLAG_PERSISTABLE.

Here is an example of on off cluster attribute declared to be in persistent data.

```bash
/* Attributes */
Static const struct ZbZclAttrT zcl_onoff_server_attr_list[] = {
{
ZCL_ONOFF_ATTR_ONOFF, ZCL_DATATYPE_BOOLEAN,
ZCL_ATTR_FLAG_REPORTABLE|ZCL_ATTR_FLAG_PERSISTABLE, 0,NULL, {0, 0}, {0, 0}
},
};
```

## 6 NVM configuration and sizing

### 6.1 Introduction

The first question for the end-user is the Flash memory amount needed to save the persistent data. From this number he deducts the maximum persistent data the application can save at once while keeping the NVM management functional.

The STM32WB internal Flash memory unit is the page, a page size is 4 Kbytes and its width is 64 bits.

10/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_010_figure_016.png)

---

AN5492

NVM configuration and sizing

### 6.2 Flash memory size allocation (scatter file)

- • The M4 code is flashed starting at 0x08000000.
• The Cortex®-M0 code is flashed starting at 0x08080000.
Note: M0 starting address is an example, the real address in a product depends on the M0 firmware size.

Therefore the developer must define in the scatter file the allocated Flash memory dedicated for NVM between this range and must be a multiple of 2 pages.

Below an example of scatter file for IAR that allocates 64 Kbytes of NVM in the M4 internal Flash memory.

Figure 3. Scatter file example

```bash
#define symbol __ICFEDIT_intvec_start__ = 0x0000000;
 /*-Memory Regions-*/
 /***** FLASH Part dedicated to M4 *****/
  define symbol __ICFEDIT_region_ROM_start__ = 0x00000000;
  define symbol __ICFEDIT_region_ROM_end__  = 0x0006FFFF; // end of allocated flash for M4 code, 0x00070000 start of the WVM
  define symbol __ICFEDIT_region_RAM_start__ = 0x20000004;
  define symbol __ICFEDIT_region_RAM_end__  = 0x2002F000;
```

The NVM starts at 0x08070000 to end at 0x08080000 (64 Kbytes,16 pages).

### 6.3 Files location

The EEPROM emulator (EE) and the Flash driver files are located in the middleware as shown in the below figure.

Figure 4. NVM file location

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_011_figure_013.png)

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_011_figure_014.png)

AN5492 Rev 1

11/52

---

NVM configuration and sizing

AN5492

### 6.4 Persistent data size configuration

### 6.4.1 EEPROM emulation Flash memory page headers

Basically, the NVM implementation emulate an EEPROM meaning that the total size of the Flash memory defined in the scatter file is not fully available to store persistent data.

First a header of 4 U64 words is taken for the page state handling as shown in the following figure.

Figure 5. Reserved page headers 16-kbyte Flash memory example

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_012_figure_007.png)

12/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_012_figure_010.png)

---

AN5492

NVM configuration and sizing

### 6.4.2 EEPROM emulation Flash memory bank partitioning

In addition, each record requests an EE header of the data (tag, CRC, EEPROM address) that takes a U32 words. The second part of the record is the data sized on a U32 words. As shown in the below figure, half of the page taken for EE headers. 2032 data bytes remains per page. Finally, the Flash memory is partitioned in half.

First half is used to store data while second half of the bank size is reserved to swap data when the limit of the storage is reached. The below figure shows the configuration.

Figure 6. EE header plus data and swap partitioning 16-kbyte Flash memory example

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_013_figure_006.png)

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_013_figure_007.png)

AN5492 Rev 1

13/52

---

NVM configuration and sizing

AN5492

### 6.4.3 EEPROM emulation Flash memory bank swapping

The swap requesting a minimum of 2 pages by half bank to work. Once the limit of the half bank is reached, current EEPROM data is saved on the beginning of the second half bank and continue to save the new data. The first half of the bank is then erased and ready for next swap turnover. Finally, the Flash memory is partitioned in half.

First half is used to store data while second half of the bank size is reserved to swap data when the limit of the storage is reached. The below figure shows the configuration.

Figure 7. Bank swapping 16-kbyte Flash memory example

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_014_figure_006.png)

### 6.4.4 EEPROM emulation Flash memory final effective data size

This leads to have the (total Flash memory size/8) * 2032 bytes as a maximum size for a persistent data record. The following table shows an example of maximum data size versus Flash memory size and life cycle.

Note: 2032 bytes is the maximum number of data byte per page.

Table 2. Flash memory size versus persistent data maximum size (unit in Kbytes)

<table><tr><td>Used Flash size</td><td>Emulated EEPROM 10000 cycles</td><td>Emulated EEPROM 10000 cycles</td></tr><tr><td>8</td><td>1.9</td><td>0.2</td></tr><tr><td>16</td><td>3.9</td><td>0.4</td></tr><tr><td>24</td><td>5.9</td><td>0.6</td></tr><tr><td>32</td><td>7.9</td><td>0.8</td></tr><tr><td>40</td><td>9.9</td><td>1.0</td></tr><tr><td>48</td><td>11.9</td><td>1.2</td></tr><tr><td>56</td><td>13.8</td><td>1.4</td></tr></table>


14/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_014_figure_014.png)

---

AN5492

NVM configuration and sizing

Table 2. Flash memory size versus persistent data maximum size (unit in Kbytes) (continued)

<table><tr><td>Used Flash size</td><td>Emulated EEPROM 10000 cycles</td><td>Emulated EEPROM 10000 cycles</td></tr><tr><td>64</td><td>15.8</td><td>1.6</td></tr><tr><td>72</td><td>17.8</td><td>1.8</td></tr><tr><td>80</td><td>19.8</td><td>2.0</td></tr><tr><td>88</td><td>21.8</td><td>2.2</td></tr><tr><td>96</td><td>23.8</td><td>2.4</td></tr><tr><td>104</td><td>25.7</td><td>2.6</td></tr><tr><td>112</td><td>27.7</td><td>2.8</td></tr><tr><td>120</td><td>29.7</td><td>3.3</td></tr></table>


### 6.4.5 NVM configuration and sizing in the code

The configuration of the NVM constants is declared in the app_conf.h header file.

This file is in ProjectName/Core/Inc

```bash
#define CFG_NB_OF_PAGE                   (16U)
#define CFG_EE_BANKO_SIZE                   (CFG_NB_OF_PAGE * HN_FLASH_PAGE_SIZE)
#define CFG_NVM_BASE_ADDRESS          (0x70000U)
#define CFG_EE_BANKO_MAX_NB                   (1000U)                   // in U32 words
#define ST_PERSIST_MAX_ALLOC_SZ          (4U*CFG_EE_BANKO_MAX_NB) //max data in
                                 bytes
#define ST_PERSIST_FLASH_DATA_OFFSET  (4U)
#define ZIGBER_DB_START_ADDR          (0U)
#define CFG_EE_AUTO_CLEAN              (1U)
```

CFG_NB_OF_PAGE is the number of pages of NVM (in accordance with scatter file).

CFG_EE_BANK0_SIZE is the total Flash size in bytes of the NVM.

CFG_NVM_BASE_ADDRESS is the base offset of the Flash (in accordance with scatter file) so the starting NVM address in Flash is 0x0870 0000.

ZIGBEE_DB_START_ADDR start of the data base in case more DB are using the NVM.

CFG_EE_AUTO_CLEAN is used for internal cleaning is the EE emulator.

ST_PERSIST_FLASH_DATA_OFFSET is the 4 bytes used by the data length storage.

CFG_EE_BANK0_MAX_NB is the maximum size of data in U32 refer to Table 2.

ST_PERSIST_MAX_ALLOC_SZ is the maximum size of data in bytes.

The highlighted value must be configured based on scatter file config and max possible data allowed by the bank size. The EE at compile time checks if those values are consistent at compile time.

The RAM cache memory allocation is declared statically in the app_zigbee.c and relies to the above define ST_PERSIST_MAX_ALLOC_SZ. IT can be access either in U8 or U32.

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_015_figure_018.png)

AN5492 Rev 1

15/52

---

NVM initialization

AN5492

```bash
/* NVM variables */
/* cache in uninit RAM to store/retrieve persistent data */
union cache
{
uint8_t U8_data[ST_PERSIST_MAX_ALLOC_SZ];     //in bytes
uint8_t U32_data[ST_PERSIST_MAX_ALLOC_SZ/4U]; // in U32 words
};
__no_init union cache cache_persistent_data;
```

### 6.4.6 Flash driver implementation

The EE at some point calls Flash memory procedure APIs. The HW_FLASH_Write and HW_FLASH_Erase wrapper APIs implementation are given as example. The developer can integrate and call its own Flash driver from the wrapper.

## 7 NVM initialization

### 7.1 Introduction

For his application the end-user can choose either the NVM (EE plus Flash memory) or stick with the RAM cache only.

Using only the cache leads to lose persistent data in case of power off. Doing a SW reset keeps the cache data since it is defined in the unit zone though.

Note: This capability to not use the Flash memory prevents the end-user from burning the life cycle of his Flash memory during test or debug phase.

### 7.2 NVM usage initialization

• To use the Flash declares the following define:

```bash
#define CFG_NVM (1U) /* Use NVM */
```

• To use the RAM cache only skip this code line.

Note: In both cases the cache is always used.

16/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_016_figure_017.png)

---

AN5492

NVM initialization

### 7.3 EE initialization

The whole NVM implementation is in the app_zigbee.c files located as shown in the below figure.

Figure 8. Application file location

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_017_figure_005.png)

The EE must be initialized at each cold or warm start.

The APP_ZIGBEE_NVM_Init API is therefore called in the APP_ZIGBEE_Init API.

```bash
void APP_ZIGBEE_Init(void)
 {
        SHCI_CmdStatus_t ZigbeeInitStatus;
        APP_DBG(*APP_ZIGBEE_Init*);
        /* Check the compatibility with the Coprocessor Wireless Firmware
 loaded */
        APP_ZIGBEE_CheckWirelessFirmwareInfo();
        /* Register cmdbuffer */
        APP_ZIGBEE_RegisterCmdBuffer(&ZigbeeOtCmdBuffer);
        /* Init config buffer and call TL_ZIGBEE_Init */
        APP_ZIGBEE_TL_INIT();
        /* NVM Init */
    #if CFG_NVM
        APP_ZIGBEE_NVM_Init();
    #endif
 }
```

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_017_figure_009.png)

AN5492 Rev 1

17/52

---

NVM initialization

AN5492

### 7.4 Algorithm diagram

The following figure shows the algorithm diagram of the (NVM) initialization phase.

Figure 9. NVM initialization algorithm phase

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_018_figure_005.png)

18/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_018_figure_008.png)

---

AN5492

NVM data storage algorithm

## 8 NVM data storage algorithm

The following figures show the algorithm of the NVM data storage phase.

Figure 10. NVM data storage algorithm diagram (phase 1)

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_019_figure_005.png)

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_019_figure_006.png)

AN5492 Rev 1

19/52

---

NVM data storage algorithm

AN5492

Figure 11. NVM data storage algorithm diagram (phase 2)

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_020_figure_003.png)

20/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_020_figure_006.png)

---

AN5492

NVM data retrieval algorithm

## 9 NVM data retrieval algorithm

The following figures show the algorithm of the NVM data retrieval phase.

Figure 12. NVM data retrieval algorithm diagram (phase 1)

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_021_figure_005.png)

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_021_figure_006.png)

AN5492 Rev 1

21/52

---

NVM data retrieval algorithm

AN5492

Figure 13. NVM data retrieval algorithm diagram (phase 2)

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_022_figure_003.png)

22/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_022_figure_006.png)

---

AN5492

NVM clearing algorithm

## 10 NVM clearing algorithm

The following figure shows the algorithm of the NVM data clearing phase.

Figure 14. NVM data clearing algorithm diagram phase

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_023_figure_005.png)

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_023_figure_006.png)

AN5492 Rev 1

23/52

---

API description

AN5492

## 11 API description

The below table describes the persistent data and NVM APIs.

Table 3. Persistent data and NVM APIs description

<table><tr><td>API</td><td>Description</td></tr><tr><td colspan="2">Persistent data application APIs</td></tr><tr><td>APP_ZIGBEE_peristent_save</td><td>Starts the persistent data saving procedure.</td></tr><tr><td>APP_ZIGBEE_peristent_load</td><td>Starts the persistent data loading procedure.</td></tr><tr><td>APP_ZIGBEE_peristent_delete</td><td>Starts the persistent data clearing procedure.</td></tr><tr><td colspan="2">NVM application APIs</td></tr><tr><td>APP_ZIGBEE_NVM_Init</td><td>Initializes the NVM.</td></tr><tr><td>APP_ZIGBEE_NVM_Write</td><td>Starts to write the persistent data to the NVM form cache.</td></tr><tr><td>APP_ZIGBEE_NVM_Read</td><td>Starts to read the persistent data from the NVM and load the cache.</td></tr><tr><td>APP_ZIGBEE_NVM_Erase</td><td>Starts to erase the NVM and clear the cache.</td></tr><tr><td colspan="2">EE APIs</td></tr><tr><td>EE_Init</td><td>Initializes the EE. If format variable is set the NVM Erase is triggered.</td></tr><tr><td>EE_WriteEl</td><td>Writes the persistent data to NVM adding EE header.</td></tr><tr><td>EE_ReadEl</td><td>Read the persistent data from NVM stripping EE header off.</td></tr><tr><td colspan="2">Flash driver wrapper APIs</td></tr><tr><td>HW_FLASH_Write</td><td>Calls the Flash driver write procedure.</td></tr><tr><td>HW_FLASH_Erase</td><td>Calls the Flash diver erase procedure.</td></tr></table>


24/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_024_figure_008.png)

---

AN5492

Message sequence charts

## 12 Message sequence charts

The message sequence charts (MSC) shown in the following figures in this section are to be considered with CFG_NVM defined.

Legend for all figures represents:

- • Pink: memory
• Light blue: modules
• Dark blue: API
Figure 15. NVM data retrieval procedure MSC

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_025_figure_007.png)

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_025_figure_008.png)

AN5492 Rev 1

25/52

---

Message sequence charts

AN5492

Figure 16. NVM data storage procedure MSC

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_026_figure_003.png)

Figure 17. NVM data clearing procedure MSC

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_026_figure_005.png)

26/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_026_figure_008.png)

---

AN5492

Message sequence charts

Figure 18. NVM cold start MSC

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_027_figure_003.png)

Figure 19. NVM warm start success MSC

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_027_figure_005.png)

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_027_figure_006.png)

AN5492 Rev 1

27/52

---

Message sequence charts

AN5492

Figure 20. NVM warm start failure MSC

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_028_figure_003.png)

Note: APP_ZIGBEE_Init must configure endpoint and cluster server before a startup from persist.

28/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_028_figure_007.png)

---

AN5492

Persistent data application example

## 13 Persistent data application example

### 13.1 Example project presentation

This example is based on the on off cluster. Both boards can toggle the red LED of the other thanks to on off cluster, the router when starting from persist restore the red LED latest state before the power off demonstrating the on off attribute is well saved and load in NVM.

There are two projects, one for a coordinator and one for the router:

• Coordinator project binaries

- -Located in firmware/project/zigbee//Zigbee_OnOff_Coord_NVM

-One STM32WB55xx board loaded with:
a) Wireless coprocessor:M0 stm32wb5x_Zigbee_FFD_fw.bin

b) Application M4: Zigbee_OnOff_Coord_NVM

• Router project binaries

- -Located in firmware/project/zigbee//Zigbee_ OnOff_Router_NVM
-One or more STM32WB55xx board loaded with:

a) Wireless coprocessor: stm32wb5x_Zigbee_FFD_fw.bin

b) Application: Zigbee_OnOff_Router_NVM

### 13.2 Setup

The below figure gives the example setup.

Figure 21. Persistent data application example setup

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_029_figure_018.png)

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_029_figure_019.png)

AN5492 Rev 1

29/52

---

Persistent data application example

AN5492

### 13.3 Testing description

Cold start:

- 1. Start the coordinator → blue LED must light on.
2. Start the router, no persistent data stored, so normal network form is performed → Blue
LED should light on. The network is up and ready.

3. Push the coordinator button1 → the red LED of the router should toggle. After few
seconds the stack should notify the router and persistent data must be saved in NVM.

4. Push the router button1 → the red LED of the coordinator should toggle.
Warm start:

- 1. Power off the router.
2. Power on the router → NVM load the persistent data and start from persist → green
LED should light on.

3. The router red LED must be restored to the state it has before the power off.
4. On off cluster should still work toggling both board red LED when pushing the button1.
Factory setting reinitialization:

- 1. Push the button2 of the router board to erase the Flash memory.

2. Cold start is performed the next time both boards are plugged on.
30/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_030_figure_011.png)

---

AN5492

Conclusion

## 14 Conclusion

The persistent data management ZigBee® and non-volatile memory in the STM32WB Series provide an implementation to save or load persistent data to/from a Flash memory NVM.

The emulation of an EEPROM is used to save the Flash memory life cycle and offers the opportunity to go with an external EEPROM only (small persistent data). The code provided in this application note is given as an example only as well as examples of application.

The persistent data size depends of the network size and number of clusters used. Refer to Section 15: Annexes.

The integrity of the NVM is not guaranteed if a power off is performed during a write to the Flash memory. To guarantee the data integrity an external hardware setup is needed.

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_031_figure_007.png)

AN5492 Rev 1

31/52

---

Annexes

AN5492

## 15 Annexes

This section covers three aspects of the ZigBee stack use of persistent memory:

- • Impact:
–What is the number and size of attributes that need to be persisted.
• Footprint:
–How much memory is required to store the persistent attributes on an active network.
• Frequency:
–How often is the state of these attributes to be saved to memory.
Information regarding these three areas is described in Section 15.1: Impact and Section 15.2: Footprint and frequency.

### 15.1 Impact

### 15.1.1 Persisted items

This section contains the details of each persisted item. The description for each entry is formatted as shown in Table 4.

Table 4. Entry description format

<table><tr><th>Name</th><th>ID </th><th>Format</th><th>Length</th></tr><tr><td>The designated name for each item</td><td>The identifier for each item</td><td>The format of the data stored in the item</td><td>The number of bytes needed to store the current state of the item</td></tr></table>


Table 5. BDB items

<table><tr><td>Name</td><td>ID</td><td>Format</td><td>Length</td></tr><tr><td>ZB_BDB_CommissioningMode</td><td>0x1001</td><td> $2 B_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_PrimaryChannelSet</td><td>0x1008</td><td> $2 B_{PERSIST_TYPE_UINT32 }$ </td><td>4</td></tr><tr><td>ZB_BDB_ScanDuration</td><td>0x1009</td><td> $2 B_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_SecondaryChannelSet</td><td>0x100a</td><td> $2 B_{PERSIST_TYPE_UINT32 }$ </td><td>4</td></tr><tr><td>ZB_BDB_TCLK_ExchangeAttemptsMax</td><td>0x100c</td><td> $2 B_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_TCLinkKeyExchangeMethod</td><td>0x100d</td><td> $2 B_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_TrustCenterNodeJoinTimeout</td><td>0x100e</td><td> $2 B_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_TrustCenterRequiresKeyExchange</td><td>0x100f</td><td> $2 B_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_AcceptNewUnsolicitedTCLinkKey</td><td>0x1010</td><td> $2 B_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_AcceptNewUnsolicitedApplicationLinkKey</td><td>0x1011</td><td> $2 B_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_TLRssiMin</td><td>0x1107</td><td> $2 B_{PERSIST_TYPE_INT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_UpdateDeviceKeyId</td><td>0x1109</td><td> $2 B_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr></table>


32/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_032_figure_015.png)

---

AN5492

Annexes

Table 5. BDB items (continued)

<table><tr><td>Name</td><td>ID</td><td>Format</td><td>Length</td></tr><tr><td>ZB_BDB_JoinScanType</td><td>0x110a</td><td> $2 E_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_JoinIgnoreLqi,</td><td>0x110</td><td> $2 E_{PERSIST_TYPE_BOOL }$ </td><td>1</td></tr><tr><td>ZB_BDB_NlmeSyncFailNumBeforeError</td><td>0x110c</td><td> $2 E_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_ZdoTimeout</td><td>0x110d</td><td> $2 E_{PERSIST_TYPE_UINT32 }$ </td><td>4</td></tr><tr><td>ZB_BDB_TLStealFlags</td><td>0x110e</td><td> $2 E_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_JoinTclkNodeDescReqDelay</td><td>0x110f</td><td> $2 E_{PERSIST_TYPE_UINT16 }$ </td><td>2</td></tr><tr><td>ZB_BDB_JoinTclkRequestKeyDelay</td><td>0x1110</td><td> $2 E_{PERSIST_TYPE_UINT16 }$ </td><td>2</td></tr><tr><td>ZB_BDB_TLDenyFactoryNew</td><td>0x1111</td><td> $2 E_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_TLKeyIndex</td><td>0x1113</td><td> $2 E_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_ZdoPermitJoinAfterJoin</td><td>0x1114</td><td> $2 E_{PERSIST_TYPE_BOOL }$ </td><td>1</td></tr><tr><td>ZB_BDB_ZdoZigbeeProtocolRevision</td><td>0x1115</td><td> $2 E_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_NwkAllowRouterLeaveRejoin</td><td>0x1116</td><td> $2 E_{PERSIST_TYPE_BOOL }$ </td><td>1</td></tr><tr><td>ZB_BDB_PersistTimeoutMs</td><td>0x1117</td><td> $2 E_{PERSIST_TYPE_UINT32 }$ </td><td>4</td></tr><tr><td>ZB_BDB_JoinAttemptsMax</td><td>0x1118</td><td> $2 E_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_MaxConcurrentJoiners</td><td>0x1119</td><td> $2 E_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_BDB_DisablePersistRejoin</td><td>0x111a</td><td> $2 E_{PERSIST_TYPE_BOOL }$ </td><td>1</td></tr><tr><td>ZB_BDB_TLKey</td><td>0x1112</td><td> $2 E_{SEC_KEYSIZE }$ </td><td>16</td></tr></table>


Table 6. APS items

<table><tr><td>Name</td><td>ID</td><td>Format</td><td>Length</td></tr><tr><td>ZB_APS_IB_ID_USE_INSECURE_JOIN</td><td>0x00c8</td><td> $Z B_{PERSIST_TYPE_UINT8}$ </td><td>1</td></tr><tr><td>ZB_APS_IB_ID_SCAN_COUNT</td><td>0x0500</td><td> $Z B_{PERSIST_TYPE_UINT8}$ </td><td>1</td></tr><tr><td>ZB_APS_IB_ID_LEAVE_REMOVE_CHILDREN</td><td>0x0501</td><td> $Z B_{PERSIST_TYPE_UINT8}$ </td><td>1</td></tr><tr><td>ZB_APS_IB_ID_TRUST_CENTER_ADDRESS</td><td>0x00a</td><td> $Z B_{PERSIST_TYPE_UINT64}$ </td><td>8</td></tr><tr><td>ZB_APS_IB_ID_CHANNEL_MASK</td><td>0x00c3</td><td>1 channel mask (9 bytes), of format:struct zbChannelListT ( /* Number of channel masks in list */ uint8_t count;struct { /* 802.15.4 Channel Page */ uint8_t page;uint32_t channelMask; } )list[MAX_CHANNEL_LIST_ENTRIES];};</td><td>9</td></tr><tr><td>ZB_APS_IB_ID_PRECONFIGURED_LINK_KEY</td><td>0x0502</td><td> $Z B_{SEC_KEYSIZE}$ </td><td>16</td></tr></table>


![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_033_figure_006.png)

AN5492 Rev 1

33/52

---

Annexes

AN5492

Table 6. APS items (continued)

<table><tr><td>Name</td><td>ID</td><td>Format</td><td>Length</td></tr><tr><td>ZB_APS_IB_ID_DISTRIBUTED_GLOBAL_KEY</td><td>0x0503</td><td>ZB_SEC_KEYSIZE</td><td>16</td></tr><tr><td>ZB_APS_IB_ID_BINDING_TABLE</td><td>0x00c1</td><td>Binding Table Value Format: uint8_t numEntries; { uint64_t arcAddr; uint8_t arcEndpt; uint16_t clusterId; uint8_t dstAddrMode; uint64_t dstExtAddr; uint16_t dstGroupAddr; uint8_t dstEndpt; } entry{numEntries};</td><td>23 bytes per entry</td></tr><tr><td>ZB_APS_IB_ID_GROUP_TABLE</td><td>0x00c5</td><td>Group Table Value Format: uint8_t numEntries; { uint16_t groupAddr; uint8_t endpoint; } entry{numEntries};</td><td>3 bytes per entry</td></tr><tr><td>ZB_APS_IB_ID_DEVICE_KEY_PAIR_SET</td><td>0x00aa</td><td>Link Keys Value Format: uint8_t numEntries; { uint64_t deviceAddress; uint8_t linkKey[16]; uint32_t outCounter; uint32_t incompatibleFrameCounter; } entry{numEntries};</td><td>33 bytes per entry</td></tr></table>


34/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_034_figure_006.png)

---

AN5492

Annexes

Table 7. NWK items

<table><tr><td>Name</td><td>ID</td><td>Format</td><td>Length</td></tr><tr><td>ZB_NWK_NIB_ID_IsConcentrator</td><td>0x009d</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_ConcentratorRadius</td><td>0x009e</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_ConcentratorDiscoveryTime</td><td>0x009f</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_LinkStatusPeriod</td><td>0x00a6</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_MaxChildren</td><td>0x0084</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_MaxSourceRoute</td><td>0x0093</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_ExtendedPanId</td><td>0x009a</td><td> $\underline{z B}_{PERSIST_TYPE_UINT64 }$ </td><td>8</td></tr><tr><td>ZB_NWK_NIB_ID_StackProfile</td><td>0x0097</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_PassiveAckTimeout</td><td>0x0082</td><td> $\underline{z B}_{PERSIST_TYPE_UINT16 }$ </td><td>2</td></tr><tr><td>ZB_NWK_NIB_ID_MaxBroadcastRetries</td><td>0x0083</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_MaxDepth</td><td>0x0085</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_TransactionPersistenceTime</td><td>0x0095</td><td> $\underline{z B}_{PERSIST_TYPE_UINT16 }$ </td><td>2</td></tr><tr><td>ZB_NWK_NIB_ID_RouterAgeLimit</td><td>0x00a7</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_SecurityLevel</td><td>0x00a0</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_NetworkAddress</td><td>0x0096</td><td> $\underline{z B}_{PERSIST_TYPE_UINT16 }$ </td><td>2</td></tr><tr><td>ZB_NWK_NIB_ID_PanId</td><td>0x0080</td><td> $\underline{z B}_{PERSIST_TYPE_UINT16 }$ </td><td>2</td></tr><tr><td>ZB_NWK_NIB_ID_Depth</td><td>0x0400</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_CapabilityInformation</td><td>0x008f</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_UpdatedId</td><td>0x0094</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_ParentInformation</td><td>0x0409</td><td> $\underline{z B}_{PERSIST_TYPE_UINT16 }$ </td><td>2</td></tr><tr><td>ZB_NWK_NIB_ID_EndDeviceTimeoutDefault</td><td>0x040a</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_TxPowerMgmtSupported</td><td>0x040e</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_LinkPowerDeltaPeriod</td><td>0x040f</td><td> $\underline{z B}_{PERSIST_TYPE_UINT16 }$ </td><td>2</td></tr><tr><td>ZB_NWK_NIB_ID_JoiningListUpdatedId</td><td>0x0410</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_JoiningPolicy</td><td>0x0411</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_JoiningListTotal</td><td>0x0412</td><td> $\underline{z B}_{PERSIST_TYPE_UINT8 }$ </td><td>1</td></tr><tr><td>ZB_NWK_NIB_ID_AddressMap</td><td></td><td>Address Map Table Value Format: uint16_t numEntries; { unit64_t extAddr; unit64_t nwkAddr; } entry{numEntries};</td><td>10 bytes per entry</td></tr></table>


![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_035_figure_004.png)

AN5492 Rev 1

35/52

---

Annexes

AN5492

Table 7. NWK items (continued)

<table><tr><td>Name</td><td>ID</td><td>Format</td><td>Length</td></tr><tr><td>ZB_NWK_NIB_ID_NeighborTable</td><td>0x0087</td><td>Neighbor Table Value Format: uint8_t numEntries; { uint8_t relationship; uint64_t extAddr; uint16_t nwkAddr; uint8_t capability; } entry[numEntries];</td><td>12 bytes per entry</td></tr><tr><td>ZB_NWK_NIB_ID_RouteTable</td><td>0x008</td><td>Routing Table Value Format: uint8_t numEntries; { uint8_t noCache; uint8_t isNaryToOne; uint8_t isNcast; uint16_t destAddr; uint16_t nextAddr; } entry[numEntries];</td><td>7 bytes per entry</td></tr><tr><td>ZB_NWK_NIB_ID_RouteRecordTable</td><td>0x009c</td><td>Routing Record Table Value Format: uint8_t numEntries; { uint6_t destAddr; uint16_t nextAddr; } entry[numEntries];</td><td>4 bytes per entry</td></tr><tr><td>ZB_NWK_NIB_ID_SecurityMaterialSet</td><td>0x00a1</td><td>Value Format: uint8_t keySeqNumber; uint32_t outFrameCounter; uint8_t key[16]; uint8_t keyType;</td><td>22 bytes per entry</td></tr><tr><td>ZB_NWK_NIB_ID_FrameCounterSet</td><td>0x0401</td><td>Incoming Network Frame Counters Value Format: uint8_t numEntries; { uint8_t keySeqNumber; uint64_t senderAddr; uint32_t counter; } entry[numEntries];</td><td>13 bytes per entry</td></tr><tr><td>ZB_NWK_NIB_ID_OutgoingCounter</td><td>0x0406</td><td>ZB_PERSIST_TYPE_UINT32</td><td>4 bytes per entry</td></tr></table>


36/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_036_figure_006.png)

---

AN5492

Annexes

Table 8. Miscellaneous items

<table><tr><td>Name</td><td>ID</td><td>Format</td><td>Length</td></tr><tr><td>MAC interface channel mask list</td><td>0x0001U</td><td>Up to eight entries of type: 2B_PERSIST_TYPE_UINT32</td><td>4 bytes per entry</td></tr><tr><td>Extended address</td><td>0x0002U</td><td>2B_PERSIST_TYPE_UINT64</td><td>8 bytes per entry</td></tr></table>


### 15.2 Footprint and frequency

The following section contains the results of simulations run on four networks, each configured with a different central node, number of routers, and number of end devices.

The purpose of the simulations was to gather information regarding the memory footprint of persisted items, and frequency with which the state of these items was saved.

The data gathered during the 24-hour runtime of each network is described in the format detailed in the following section.

### 15.2.1 Network report format

### Network configuration

The first section describes the configuration used when simulating a network, including:

- • The type of central node: a ZigBee coordinator, or a ZigBee router without trust center
capability

• The number of routers in the network

• The number of end devices in the network
### Network architecture

This section details how the nodes in the simulated networks are connected.

### Cluster configuration

This section describes the configuration of clusters being used with the devices on the simulated network, including:

- • The types of cluster used

• The simulated use of each cluster over a 24-hour period
Note: The information listed in the next three sections is provided for both the central node of the network, and level two routers.

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_037_figure_018.png)

AN5492 Rev 1

37/52

---

Annexes

AN5492

## Writes to persistent memory

This section lists:

- • The total number of writes to persistent memory over a 24-hour period
• The number of writes to persistent memory that occurred during the initialization of the
network
• The total number of writes that occurred while the network was running.
Some of this information is provided for both the central node of the network, and level two routers

## Persistent memory required

This section lists, in bytes, the total amount of persistent memory used by the configuration being tested.

## Memory use table

This section consists of a table listing the amount of memory used by ZigBee stack for reasons detailed in the following table.

Table 9. Memory use table format for ZigBee stack

<table><tr><td>Name</td><td>Definition</td><td>Name</td><td>Definition</td></tr><tr><td>Persistence table version</td><td>Persistence table version</td><td>APS channel mask</td><td>Application support sublayer channel mask</td></tr><tr><td>ddb_ib</td><td>Base device behaviour information base</td><td>APS pre-conf link key</td><td>Application support sublayer pre-confirmation link key</td></tr><tr><td>aps_ib</td><td>Application support Sublayer Information Base</td><td>APS binding table</td><td>Application support sublayer binding table</td></tr><tr><td>nwk_ib</td><td>Network information base</td><td>APS group table</td><td>Application support sublayer group table</td></tr><tr><td>ddb_tl_key</td><td>Touchlink key</td><td>APS link key table</td><td>Application support sublayer link key table</td></tr><tr><td>address_map</td><td>Address map</td><td>MAC channels</td><td>Media access control channels</td></tr><tr><td>NNT</td><td>Network neighbour table</td><td>MAC power Table</td><td>Media access control power table</td></tr><tr><td>NRT</td><td>Network routing table</td><td>EUI address</td><td>Extended unique identifier address</td></tr><tr><td>NWK RREC</td><td>Table of outstanding route requests</td><td>ZCL persist server</td><td>Zigbee cluster library persist server</td></tr><tr><td>NWK key table</td><td>Network key table</td><td></td><td></td></tr></table>


38/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_038_figure_014.png)

---

AN5492

Annexes

### 15.2.2 Network report

### Network configuration ZigBee router 50 nodes network

This network is configured to run with a total of 51 nodes: 31 ZigBee routers and 20 ZigBee end devices.

### Network architecture

- • 1 central router without trust center capability
• 10 end devices connected to the central router
• 30 level two routers
• 10 end devices connected to level two routers
### Network diagram

Figure 22. ZigBee router with 50 nodes network topology

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_039_figure_009.png)

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_039_figure_010.png)

AN5492 Rev 1

39/52

---

Annexes

AN5492

## Cluster configuration

On/Off cluster:

- • On/Off cluster clients are mapped to each end device connected to level two routers.
• On/Off servers are mapped to all level two routers.
• User presses On/Off button 20 times over 24 hours.
Temperature sensors:

- • Temperature servers are on each standard end device connected to the central router.
• Reports to the client on the central router every 10 minutes.
Data: central router

## Writes to persistent memory

- • Total writes after 24 hours of testing: 85
• Flash writes during network initialization: 41
• Network initialization time: approximately 0.5 hours
• Runtime writes: 44
## Persistent memory required

- • 2636 bytes
## Memory use table: central router

Table 10. Memory use ZigBee central router for 50 nodes network

<table><tr><td>Name</td><td>Bytes</td><td>Name</td><td>Bytes</td></tr><tr><td>Persistence Table Version</td><td>6</td><td>APS channel mask</td><td>9</td></tr><tr><td>cdb_i</td><td>182</td><td>APS pre-conf link key</td><td>42</td></tr><tr><td>aps_i</td><td>31.</td><td>APS binding table</td><td>0</td></tr><tr><td>nwk_i</td><td>169</td><td>APS group table</td><td>0</td></tr><tr><td>cdb_t1_key</td><td>21</td><td>APS link key table</td><td>1327</td></tr><tr><td>address_map</td><td>107</td><td>MAC channels</td><td>9</td></tr><tr><td>NNT</td><td>127</td><td>MAC power table</td><td>0</td></tr><tr><td>NRT</td><td>0</td><td>EUI address</td><td>13.</td></tr><tr><td>NWK RREC</td><td>0</td><td>ZCL persist server</td><td>30</td></tr><tr><td>NWK Key table</td><td>563</td><td></td><td></td></tr></table>


Note: The results listed above are for this specific network topology. Different network topologies yield different data. Even a small change to the network can result in a large change in the data gathered.

40/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_040_figure_018.png)

---

AN5492

Annexes

Data: level two routers

## Writes to persistent memory

- • Total writes after 24 hours of testing: 103
• Flash writes during network initialization: 4
• Network initialization time: approximately 3.5 hours
• Runtime writes: 99
## Persistent memory required

- • 979 bytes
## Memory use table: level two router

Table 11. Memory use ZigBee level two router for 50 nodes network

<table><tr><td>Name</td><td>Bytes</td><td>Name</td><td>Bytes</td></tr><tr><td>Persistence table version</td><td>6</td><td>APS channel mask</td><td>9</td></tr><tr><td>ddb_i</td><td>182</td><td>APS pre-conf link key</td><td>42</td></tr><tr><td>aps_i</td><td>31</td><td>APS binding table</td><td>0</td></tr><tr><td>nwk_i</td><td>169</td><td>APS group table</td><td>0</td></tr><tr><td>ddb_tl_key</td><td>21</td><td>APS link key table</td><td>1327</td></tr><tr><td>address_map</td><td>327</td><td>MAC channels</td><td>9</td></tr><tr><td>NNT</td><td>31</td><td>MAC power table</td><td>0</td></tr><tr><td>NRT</td><td>0</td><td>EUI address</td><td>13</td></tr><tr><td>NWK RREC</td><td>0</td><td>ZCL persist server</td><td>30</td></tr><tr><td>NWK key table</td><td>69</td><td colspan="2"></td></tr></table>


Note: The results listed above are for this specific network topology. Different network topologies yield different data. Even a small change to the network can result in a large change in the data gathered.

## Network configuration ZigBee router 400 nodes network

This network was configured to run with a total of 436 nodes: 36 ZigBee routers and 400 ZigBee end devices.

## Network Architecture

- • 1 central router without trust center capability
• 50 end devices connected to the central router
• 35 level two routers
• 350 end devices connected to level two routers
![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_041_figure_015.png)

AN5492 Rev 1

41/52

---

Annexes

AN5492

## Network diagram

Figure 23. ZigBee router with 400 nodes network topology

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_042_figure_004.png)

## Cluster configuration

On/Off cluster:

- • On/Off cluster clients are mapped to each end device connected to level two routers
• On/Off servers are mapped to all level two routers
• User presses On/Off button 20 times over 24 hours.
Temperature sensors

- • Temperature servers are on each standard end device connected to the central router
• Reports to the client on the central router every 10 minutes.
Data: central router

## Writes to persistent memory

- • Total writes after 24 hours of testing: 131
• Flash writes during network initialization: 86
• Network initialization time: approximately 3.5 hours
• Runtime writes: 45
42/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_042_figure_015.png)

---

AN5492

Annexes

## Persistent memory required

- • 8586 bytes
## Memory use table: central router

Table 12. Memory use ZigBee central router for 400 nodes network

<table><tr><td>Name</td><td>Bytes</td><td>Name</td><td>Bytes</td></tr><tr><td>Persistence table version</td><td>6</td><td>APS channel mask</td><td>9</td></tr><tr><td>tdb_i</td><td>182</td><td>APS pre-conf link key</td><td>42</td></tr><tr><td>aps_i</td><td>31</td><td>APS binding table</td><td>0</td></tr><tr><td>nwk_i</td><td>169</td><td>APS group table</td><td>0</td></tr><tr><td>tdb_tl_key</td><td>21</td><td>APS link key table</td><td>2812</td></tr><tr><td>address_map</td><td>3507</td><td>MAC channels</td><td>9</td></tr><tr><td>NNT</td><td>607</td><td>MAC power table</td><td>0</td></tr><tr><td>NRT</td><td>0</td><td>EUI address</td><td>13</td></tr><tr><td>NWK RREC</td><td>0</td><td>ZCL persist server</td><td>30</td></tr><tr><td>NWK Key Table</td><td>1148</td><td colspan="2"></td></tr></table>


Note: The results listed above are for this specific network topology. Different network topologies yield different data. Even a small change to the network can result in a large change in the data gathered.

Data: level two routers

## Writes to persistent memory

- • Total writes after 24 hours of testing: 204
• Flash writes during network initialization: 37
• Network initialization time: approximately 3.5 hours
• Runtime writes: 167
## Persistent memory required

- • 1501 bytes
![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_043_figure_013.png)

AN5492 Rev 1

43/52

---

Annexes

AN5492

Memory use table: level two router

Table 13. Memory use ZigBee level two router for 400 nodes network

<table><tr><td>Name</td><td>Bytes</td><td>Name</td><td>Bytes</td></tr><tr><td>Persistence table version</td><td>6</td><td>APS channel mask</td><td>9</td></tr><tr><td>ddb_i</td><td>182</td><td>APS pre-conf link key</td><td>42</td></tr><tr><td>aps_i</td><td>31.</td><td>APS binding table</td><td>0</td></tr><tr><td>nwk_i</td><td>169</td><td>APS group table</td><td>0</td></tr><tr><td>ddb_tl_key</td><td>21</td><td>APS link key table</td><td>337</td></tr><tr><td>address_map</td><td>327</td><td>MAC channels</td><td>9</td></tr><tr><td>NNT</td><td>139</td><td>MAC power table</td><td>0</td></tr><tr><td>NRT</td><td>0</td><td>EUI address</td><td>13.</td></tr><tr><td>NWK RREC</td><td>0</td><td>ZCL persist server</td><td>30</td></tr><tr><td>NWK key table</td><td>186</td><td colspan="2"></td></tr></table>


Note: The results listed above are for this specific network topology. Different network topologies yield different data. Even a small change to the network can result in a large change in the data gathered.

## Network configuration ZigBee coordinator 50 nodes network

This network was configured to run with a total of 51 nodes: 1 ZigBee coordinator, 30 ZigBee routers and 20 ZigBee end devices.

## Network architecture

- • 1 ZigBee coordinator
• 10 end devices connected to the coordinator
• 30 level two routers
• 10 end devices connected to level two routers
44/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_044_figure_012.png)

---

AN5492

Annexes

## Network diagram

Figure 24. ZigBee coordinator with 50 nodes network topology

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_045_figure_004.png)

## Cluster configuration

On/Off cluster:

- • On/Off cluster clients are mapped to each end device connected to level two routers
• On/Off Servers are mapped to routers all routers
• User presses On/Off button 20 times over 24 hours.
Temperature sensors:

- • Temperature servers are on each standard end device connected to the coordinator
• Reports to the client on the coordinator every 10 minutes.
Data: ZigBee coordinator

## Writes to persistent memory

- • Total writes after 24 hours of testing: 109
• Flash writes during network initialization: 51
• Network initialization time: approximately 0.5 hours
• Runtime writes: 58
## Persistent memory required

- • 3183 bytes
![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_045_figure_015.png)

AN5492 Rev 1

45/52

---

Annexes

AN5492

Memory use table: ZigBee coordinator

Table 14. Memory use ZigBee coordinator for 50 nodes network

<table><tr><td>Name</td><td>Bytes</td><td>Name</td><td>Bytes</td></tr><tr><td>Persistence table version</td><td>6</td><td>APS channel mask</td><td>9</td></tr><tr><td>tdb_i</td><td>182</td><td>APS pre-conf link key</td><td>42</td></tr><tr><td>aps_i</td><td>31</td><td>APS binding table</td><td>0</td></tr><tr><td>nwk_i</td><td>169</td><td>APS group table</td><td>0</td></tr><tr><td>tdb_tl_key</td><td>21</td><td>APS link key table</td><td>1657</td></tr><tr><td>address_map</td><td>117</td><td>MAC channels</td><td>9</td></tr><tr><td>NNT</td><td>127</td><td>MAC power table</td><td>0</td></tr><tr><td>NRT</td><td>0</td><td>EUI address</td><td>13</td></tr><tr><td>NWK RREC</td><td>207</td><td>ZCL persist server</td><td>30</td></tr><tr><td>NWK Key Table</td><td>563</td><td colspan="2"></td></tr></table>


Note: The results listed above are for this specific network topology. Different network topologies yield different data. Even a small change to the network can result in a large change in the data gathered.

Data level two routers

Writes to persistent memory

- • Total writes after 24 hours of testing: 110
• Flash writes during network initialization: 5
• Network initialization time: approximately 0.5 hours
• Runtime writes: 105
Persistent memory required

- • 979 bytes
46/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_046_figure_013.png)

---

AN5492

Annexes

Memory use table: level two router

Table 15. Memory use level two router ZigBee coordinator for 50 nodes network

<table><tr><td>Name</td><td>Bytes</td><td>Name</td><td>Bytes</td></tr><tr><td>Persistence table version</td><td>6</td><td>APS channel mask</td><td>9</td></tr><tr><td>tdb_i</td><td>182</td><td>APS pre-conf link key</td><td>42</td></tr><tr><td>aps_i</td><td>31</td><td>APS binding table</td><td>0</td></tr><tr><td>nwk_i</td><td>169</td><td>APS group table</td><td>0</td></tr><tr><td>tdb_tl_key</td><td>21</td><td>APS link key table</td><td>40</td></tr><tr><td>address_map</td><td>327</td><td>MAC channels</td><td>9</td></tr><tr><td>NNT</td><td>31</td><td>MAC power table</td><td>0</td></tr><tr><td>NRT</td><td>0</td><td>EUI address</td><td>13</td></tr><tr><td>NWK RREC</td><td>0</td><td>ZCL persist server</td><td>30</td></tr><tr><td>NWK Key Table</td><td>69</td><td colspan="2"></td></tr></table>


Note: The results listed above are for this specific network topology. Different network topologies yield different data. Even a small change to the network can result in a large change in the data gathered.

Network configuration ZigBee coordinator 400 nodes network

This network was configured to run with a total of 436 nodes: 1 ZigBee coordinator, 35 ZigBee routers and 400 ZigBee end devices.

Network architecture

- • 1 ZigBee coordinator
• 50 end devices connected to the coordinator
• 35 level two routers
• 350 end devices connected to level two routers
![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_047_figure_010.png)

AN5492 Rev 1

47/52

---

Annexes

AN5492

## Network Diagram

Figure 25. ZigBee coordinator with 400 nodes network topology

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_048_figure_004.png)

## Cluster configuration

On/Off Cluster:

- • On/Off cluster clients are mapped to each end device connected to level two routers
• On/Off servers are mapped to all routers
• User presses On/Off button 20 times over 24 hours.
Temperature sensors:

- • Temperature servers are on each standard end device connected to the coordinator
• Reports to the client on the coordinator every 10 minutes.
Data: ZigBee coordinator

## Writes to persistent memory

- • Total writes after 24 hours of testing: 496
• Flash writes during network initialization: 436
• Network initialization time: approximately 3.5 hours
• Runtime writes: 60
48/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_048_figure_015.png)

---

AN5492

Annexes

## Persistent memory required

- · 21903 bytes
## Memory use table: ZigBee coordinator

Table 16. Memory use ZigBee coordinator for 400 nodes network

<table><tr><td>Name</td><td>Bytes</td><td>Name</td><td>Bytes</td></tr><tr><td>Persistence table version</td><td>6</td><td>APS channel mask</td><td>9</td></tr><tr><td>cdb_i</td><td>182</td><td>APS pre-conf link Key</td><td>42</td></tr><tr><td>aps_i</td><td>31</td><td>APS binding table</td><td>0</td></tr><tr><td>nwk_i</td><td>169</td><td>APS group table</td><td>0</td></tr><tr><td>cdb_tl_key</td><td>21</td><td>APS link key table</td><td>14362</td></tr><tr><td>address_map</td><td>3517</td><td>MAC channels</td><td>9</td></tr><tr><td>NNT</td><td>607</td><td>MAC power table</td><td>0</td></tr><tr><td>NRT</td><td>14</td><td>EUI address</td><td>13</td></tr><tr><td>NWK RREC</td><td>1743</td><td>ZCL persist server</td><td>30</td></tr><tr><td>NWK key table</td><td>1148</td><td colspan="2"></td></tr></table>


Note: The results listed above are for this specific network topology. Different network topologies will yield different data. Even a small change to the network can result in a large change in the data gathered.

Data: level two routers

## Writes to persistent memory

- • Total writes after 24 hours of testing: 222
• Flash writes during network initialization: 51
• Network initialization time: approximately 3.5 hours
• Runtime writes:171
## Persistent memory required

- • 1204 bytes
![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_049_figure_013.png)

AN5492 Rev 1

49/52

---

Annexes

AN5492

Memory use table: level two router

Table 17. Memory use level two router ZigBee coordinator for 400 nodes network

<table><tr><td>Name</td><td>Bytes</td><td>Name</td><td>Bytes</td></tr><tr><td>Persistence table version</td><td>6</td><td>APS channel Mask</td><td>9</td></tr><tr><td>cdb_i</td><td>182</td><td>APS pre-conf link Key</td><td>42</td></tr><tr><td>aps_i</td><td>31.</td><td>APS binding table</td><td>0</td></tr><tr><td>nwk_i</td><td>169</td><td>APS group table</td><td>0</td></tr><tr><td>cdb_tl_key</td><td>21</td><td>APS link key table</td><td>40</td></tr><tr><td>address_map</td><td>327</td><td>MAC channels</td><td>9</td></tr><tr><td>NNT</td><td>139</td><td>MAC power table</td><td>0</td></tr><tr><td>NRT</td><td>0</td><td>EUI address</td><td>13.</td></tr><tr><td>NWK RREC</td><td>0</td><td>ZCL persist server</td><td>30</td></tr><tr><td>NWK key table</td><td>186</td><td></td><td></td></tr></table>


Note: The results listed above are for this specific network topology. Different network topologies will yield different data. Even a small change to the network can result in a large change in the data gathered.

### 15.3 Comments

Incoming frame counters are saved every 128th frame when originating from a unique sender. This is why updates occur on the Coordinator approximately every 20 minutes, as a result of link status and MTORR messages. The value 128 is used to limit the window for replay attack attempt

The outgoing frame counter window size is set to 2048, as it is not vulnerable to replay attacks. This means when a device resets, the outgoing frame counter jumps by 2048.

50/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_050_figure_011.png)

---

AN5492

Revision history

## 16 Revision history

Table 18. Document revision history

<table><tr><td>Date</td><td>Revision</td><td>Changes</td></tr><tr><td>18-May-2020</td><td>1</td><td>Initial release</td></tr></table>


![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_051_figure_005.png)

AN5492 Rev 1

51/52

---

AN5492

## IMPORTANT NOTICE - PLEASE READ CAREFULLY

STMicroelectronics NV and its subsidiaries ("ST") reserve the right to make changes, corrections, enhancements, modifications, and improvements to ST products and/or to this document at any time without notice. Purchasers should obtain the latest relevant information on ST products before placing orders. ST products are sold pursuant to ST's terms and conditions of sale in place at the time of order acknowledgment.

Purchasers are solely responsible for the choice, selection, and use of ST products and ST assumes no liability for application assistance or the design of Purchasers' products.

No license, express or implied, to any intellectual property right is granted by ST herein.

Resale of ST products with provisions different from the information set forth herein shall void any warranty granted by ST for such product.

ST and the ST logo are trademarks of ST. For additional information about ST trademarks, please refer to www.st.com/trademarks. All other product or service names are the property of their respective owners.

Information in this document supersedes and replaces information previously supplied in any prior versions of this document.

c 2020 STMicroelectronics - All rights reserved

52/52

AN5492 Rev 1

![Figure](figures/an5492-persistent-data-management-zigbee-and-nonvolatile-memory-in-stm32wb-series-stmicroelectronics_page_052_figure_011.png)

