![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_001_figure_000.png)

AN5500 Application note

# ZSDK API implementation for Zigbee$^{c}$ on STM32WB Series

## Introduction

This application note describes the implementation of the ZSDK (Zigbee® software design kit) API (application programming interface) for Zigbee® on the STM32WB Series.

It describes all APIs exposed on Cortex® M4 side used to control the stack. In particular, it covers APIs used to access to the following layers: BDB (base device behavior), APS (applications services), NWK (network layer services) and ZDO (Zigbee® device object).

This document also includes the ZCL (ZigbeeR cluster library) generic functions used to control the clusters.

Parts of this document are under Copyright © 2019-2020 Exegin Technologies Limited. Reproduced with permission.

AN5500 - Rev 1 - July 2020

For further information contact your local STMicroelectronics sales office.

www.sl.com

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_002_figure_000.png)

AN5500 General information

## 1 General information

This document applies to STM32WB Series Arm$^{\circledR}$-based devices.

arm

Note: Arm is a registered trademark of Arm Limited (or its subsidiaries) in the US and/or elsewhere. The following table defines the acronyms needed for a better understanding of this document.

Table 1. List of acronyms

<table><tr><td>Acronym</td><td></td><td>Description</td></tr><tr><td>API</td><td>Application programming interface</td><td></td></tr><tr><td>APS</td><td>Applications services</td><td></td></tr><tr><td>BDB</td><td>Base device behavior</td><td></td></tr><tr><td>NWK</td><td>Network layer services</td><td></td></tr><tr><td>TC</td><td>Trust center</td><td></td></tr><tr><td>TCSO</td><td>Trust center swap out</td><td></td></tr><tr><td>ZCL</td><td>Zigbee cluster library</td><td></td></tr><tr><td>ZDO</td><td>Zigbee device object</td><td></td></tr><tr><td>ZSDK</td><td>Zigbee software design kit</td><td></td></tr></table>


AN5500·Rev1

page 2/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_003_figure_000.png)

AN5500 Reference documents

## 2 Reference documents

Table 2. Reference documents

<table><tr><td>Reference number</td><td>Document title</td><td>Document number</td></tr><tr><td>[R1]</td><td>Zigbee specification revision 22</td><td>5-3474-22</td></tr><tr><td>[R2]</td><td>Base device behavior specification version 1.0</td><td>13-0402-13</td></tr><tr><td>[R3]</td><td>Zigbee cluster library specification revision 6</td><td>07-5123-06</td></tr></table>


AN5500·Rev1

page 3/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_004_figure_000.png)

AN5500

Preliminaries

## 3 Preliminaries

### 3.1 Zigbee stack handle

The stack is initialized by calling the function ZbInit(), which returns a stack instance handle of type ZigBeeT *. This is an anonymous pointer meaning to the application that its contents are private to the stack. There is nothing that the application can or must do to this pointer, other than provides it back to the stack when calling virtually all the stack API functions. For this reason, the stack API functions look like:

```bash
#include "http://www.tandfonline.com/action/journalInformation?journalCode=120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120120121201201201201212012012012120120121201201212012012120121201212012120121212012121210121212121210121212121212121212121212121212121212121212121212121212121212121212121212121212121212121212121212121212121212121212121212121
```

### 3.2 Conventions

The stack makes a frequent use of fixed minimum size datatypes such as uint8_t, uint64_t. These are defined in and the applications have to include the following header file:

```bash
#include <stdint.h>
```

The use of bool is less common for logical types. This is defined in:

```bash
#include <stdbool.h>
```

### 3.3 Status codes

Many functions in the Zigbee stack return a status code as an enumeration. Below are the enumerations for the standard Zigbee status codes along with the Exegin add-ons.

### 3.3.1 General status codes

Table 3. General status codes

<table><tr><td>Status value</td><td></td><td>Status code</td></tr><tr><td>0x00</td><td>ZB_STATUS_SUCCESS</td><td></td></tr><tr><td>0x70</td><td>ZB_STATUS_ALLOC_FAIL</td><td></td></tr><tr><td>0x71</td><td>ZB_STATUS_TIMEOUT</td><td></td></tr></table>


### 3.3.2 ZDP status codes

Table 4. ZDP status codes

<table><tr><td>Status value</td><td>Status code</td></tr><tr><td>0x00</td><td>ZB_ZDP_STATUS_SUCCESS</td></tr><tr><td>0x80</td><td>ZB_ZDP_STATUS_INV_REQTYPE</td></tr><tr><td>0x81</td><td>ZB_ZDP_STATUS_DEVNOTFOUND</td></tr><tr><td>0x82</td><td>ZB_ZDP_STATUS_INVALID_EP</td></tr><tr><td>0x83</td><td>ZB_ZDP_STATUS_NOT_ACTIVE</td></tr><tr><td>0x84</td><td>ZB_ZDP_STATUS_NOT_SUPPORTED</td></tr><tr><td>0x85</td><td>ZB_ZDP_STATUS_TIMEOUT</td></tr><tr><td>0x86</td><td>ZB_ZDP_STATUS_NO_MATCH</td></tr><tr><td>0x88</td><td>ZB_ZDP_STATUS_NO_ENTRY</td></tr><tr><td>0x89</td><td>ZB_ZDP_STATUS_NO_DESCRIPTOR</td></tr></table>


AN5500·Rev1

page 4/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_005_figure_000.png)

AN5500

Status codes

<table><tr><td>Status value</td><td>Status code</td></tr><tr><td>0x8a</td><td>ZB_ZDP_STATUS_INSUFFICIENT_SPACE</td></tr><tr><td>0x8</td><td>ZB_ZDP_STATUS_NOT_PERMITTED</td></tr><tr><td>0x8c</td><td>ZB_ZDP_STATUS_TABLE_FULL</td></tr><tr><td>0x8d</td><td>ZB_ZDP_STATUS_NOT_AUTHORIZED</td></tr><tr><td>0x8e</td><td>ZB_ZDP_STATUS_DEVICE_BINDING_TABLE_FULL</td></tr><tr><td>0x8f</td><td>ZB_ZDP_STATUS_INVALID_INDEX</td></tr></table>


### 3.3.3 APS status codes

Table 5. APS status codes

<table><tr><td>Status value</td><td>Status code</td></tr><tr><td>0x00</td><td>ZB_APS_STATUS_SUCCESS</td></tr><tr><td>0xa0</td><td>ZB_APS_STATUS_ASDU_TOO_LONG</td></tr><tr><td>0xa1</td><td>ZB_APS_STATUS_DEFRAG_DEFERRED</td></tr><tr><td>0xa2</td><td>ZB_APS_STATUS_DEFRAG_UNSUPPORTED</td></tr><tr><td>0xa3</td><td>ZB_APS_STATUS_ILLEGAL_REQUEST</td></tr><tr><td>0xa4</td><td>ZB_APS_STATUS_INVALID_BINDING</td></tr><tr><td>0xa5</td><td>ZB_APS_STATUS_INVALID_GROUP</td></tr><tr><td>0xa6</td><td>ZB_APS_STATUS_INVALID_PARAMETER</td></tr><tr><td>0xa7</td><td>ZB_APS_STATUS_NO_ACK</td></tr><tr><td>0xa8</td><td>ZB_APS_STATUS_NO_BOUND_DEVICE</td></tr><tr><td>0xa9</td><td>ZB_APS_STATUS_NO_SHORT_ADDRESS</td></tr><tr><td>0xaa</td><td>ZB_APS_STATUS_NOT_SUPPORTED</td></tr><tr><td>0xa</td><td>ZB_APS_STATUS_SECURED_LINK_KEY</td></tr><tr><td>0xac</td><td>ZB_APS_STATUS_SECURED_NWK_KEY</td></tr><tr><td>0xad</td><td>ZB_APS_STATUS_SECURITY_FAIL</td></tr><tr><td>0xae</td><td>ZB_APS_STATUS_TABLE_FULL</td></tr><tr><td>0xaf</td><td>ZB_APS_STATUS_UNSECURED</td></tr><tr><td>0xb0</td><td>ZB_APS_STATUS_UNSUPPORTED_ATTRIBUTE</td></tr><tr><td>0xbd</td><td>ZB_APS_STATUS_INVALID_INDEX</td></tr></table>


### 3.3.4 NWK status codes

Table 6. NWK status codes

<table><tr><td>Status value</td><td>Status code</td></tr><tr><td>0x00</td><td>ZB_NWK_STATUS_SUCCESS</td></tr><tr><td>0xc1</td><td>ZB_NWK_STATUS_INVALID_PARAMETER</td></tr><tr><td>0xc2</td><td>ZB_NWK_STATUS_INVALID_REQUEST</td></tr><tr><td>0xc3</td><td>ZB_NWK_STATUS_NOT_PERMITTED</td></tr><tr><td>0xc4</td><td>ZB_NWK_STATUS_STARTUP_FAILURE</td></tr><tr><td>0xc5</td><td>ZB_NWK_STATUS_ALREADY_PRESENT</td></tr></table>


AN5500·Rev1

page 5/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_006_figure_000.png)

AN5500

Status codes

<table><tr><td>Status value</td><td>Status code</td></tr><tr><td>0xc6</td><td>ZB_NWK_STATUS_SYNC_FAILURE</td></tr><tr><td>0xc7</td><td>ZB_NWK_STATUS_TABLE_FULL</td></tr><tr><td>0xc8</td><td>ZB_NWK_STATUS_UNKNOWN_DEVICE</td></tr><tr><td>0xc9</td><td>ZB_NWK_STATUS_UNSUPPORTED_ATTRIBUTE</td></tr><tr><td>0xca</td><td>ZB_NWK_STATUS_NO_NETWORKS</td></tr><tr><td>0xc</td><td>ZB_NWK_STATUS_LEAVE_UNCONFIRMED</td></tr><tr><td>0xcc</td><td>ZB_NWK_STATUS_MAX_FRM_CNTR</td></tr><tr><td>0xcd</td><td>ZB_NWK_STATUS_NO_KEY</td></tr><tr><td>0xce</td><td>ZB_NWK_STATUS_BAD_CCM_OUTPUT</td></tr><tr><td>0xcf</td><td>ZB_NWK_STATUS_NO_ROUTING_CAPACITY</td></tr><tr><td>0xd0</td><td>ZB_NWK_STATUS_ROUTE_DISCOVERY_FAILED</td></tr><tr><td>0xd1</td><td>ZB_NWK_STATUS_ROUTE_ERROR</td></tr><tr><td>0xd2</td><td>ZB_NWK_STATUS_BT_TABLE_FULL</td></tr><tr><td>0xd3</td><td>ZB_NWK_STATUS_FRAME_NOT_BUFFERED</td></tr><tr><td>0xd4</td><td>ZB_NWK_STATUS_INVALID_INDEX</td></tr><tr><td>0xd5</td><td>ZB_NWK_STATUS_INTERNAL_ERR</td></tr></table>


### 3.3.5 WPAN status codes

Table 7. WPAN status codes

<table><tr><td>Status value</td><td>Status code</td></tr><tr><td>0x00</td><td>ZB_WPAN_STATUS_SUCCESS</td></tr><tr><td>0xdb</td><td>ZB_WPAN_STATUS_COUNTER_ERROR</td></tr><tr><td>0xdc</td><td>ZB_WPAN_STATUS_IMPROPER_KEY_TYPE</td></tr><tr><td>0xdd</td><td>ZB_WPAN_STATUS_IMPROPER_SECURITY_LEVEL</td></tr><tr><td>0xde</td><td>ZB_WPAN_STATUS_UNSUPPORTED_LEGACY</td></tr><tr><td>0xdf</td><td>ZB_WPAN_STATUS_UNSUPPORTED_SECURITY</td></tr><tr><td>0xe0</td><td>ZB_WPAN_STATUS_BEACON_LOSS</td></tr><tr><td>0xe1</td><td>ZB_WPAN_STATUS_CHANNEL_ACCESS_FAILURE</td></tr><tr><td>0xe2</td><td>ZB_WPAN_STATUS_DENIED</td></tr><tr><td>0xe3</td><td>ZB_WPAN_STATUS_DISABLE_TRX_FAILURE</td></tr><tr><td>0xe4</td><td>ZB_WPAN_STATUS_SECURITY_ERROR</td></tr><tr><td>0xe5</td><td>ZB_WPAN_STATUS_FRAME_TOO_LONG</td></tr><tr><td>0xe6</td><td>ZB_WPAN_STATUS_INVALID_GTS</td></tr><tr><td>0xe7</td><td>ZB_WPAN_STATUS_INVALID_HANDLE</td></tr><tr><td>0xe8</td><td>ZB_WPAN_STATUS_INVALID_PARAMETER</td></tr><tr><td>0xe9</td><td>ZB_WPAN_STATUS_NO_ACK</td></tr><tr><td>0xea</td><td>ZB_WPAN_STATUS_NO_BEACON</td></tr><tr><td>0xe</td><td>ZB_WPAN_STATUS_NO_DATA</td></tr><tr><td>0xec</td><td>ZB_WPAN_STATUS_NO_SHORT_ADDRESS</td></tr><tr><td>0xed</td><td>ZB_WPAN_STATUS_OUT_OF_CAP</td></tr></table>


AN5500·Rev1

page 6/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_007_figure_000.png)

AN5500

Status codes

<table><tr><td>Status value</td><td>Status code</td></tr><tr><td>0xee</td><td>ZB_WPAN_STATUS_PAN_ID_CONFLICT</td></tr><tr><td>0xef</td><td>ZB_WPAN_STATUS_REALIGNMENT</td></tr><tr><td>0xf0</td><td>ZB_WPAN_STATUS_TRANSACTION_EXPIRED</td></tr><tr><td>0xf1</td><td>ZB_WPAN_STATUS_TRANSACTION_OVERFLOW</td></tr><tr><td>0xf2</td><td>ZB_WPAN_STATUS_TX_ACTIVE</td></tr><tr><td>0xf3</td><td>ZB_WPAN_STATUS_UNAVAILABLE_KEY</td></tr><tr><td>0xf4</td><td>ZB_WPAN_STATUS_UNSUPPORTED_ATTRIBUTE</td></tr><tr><td>0xf5</td><td>ZB_WPAN_STATUS_INVALID_ADDRESS</td></tr><tr><td>0xf6</td><td>ZB_WPAN_STATUS_ON_TIME_TOO_LONG</td></tr><tr><td>0xf7</td><td>ZB_WPAN_STATUS_PAST_TIME</td></tr><tr><td>0xf8</td><td>ZB_WPAN_STATUS_TRACKING_OFF</td></tr><tr><td>0xf9</td><td>ZB_WPAN_STATUS_INVALID_INDEX</td></tr><tr><td>0xfa</td><td>ZB_WPAN_STATUS_LIMIT_REACHED</td></tr><tr><td>0xfb</td><td>ZB_WPAN_STATUS_READ_ONLY</td></tr><tr><td>0xfc</td><td>ZB_WPAN_STATUS_SCAN_IN_PROGRESS</td></tr><tr><td>0xfd</td><td>ZB_WPAN_STATUS_SUPERFRAME_OVERLAP</td></tr><tr><td>0xfe</td><td>ZB_WPAN_STATUS_DRIVER_ERROR</td></tr><tr><td>0xff</td><td>ZB_WPAN_STATUS_DEVICE_ERROR</td></tr></table>


### 3.3.6 ZCL status codes

Table 8. ZCL status codes

<table><tr><td>Status value</td><td>Status code</td></tr><tr><td>0z00</td><td>ZCL_STATUS_SUCCESS</td></tr><tr><td>0x01</td><td>ZCL_STATUS_FAILURE</td></tr><tr><td>0x70</td><td>ZCL_STATUS_ALLOC_FAIL</td></tr><tr><td>0x7e</td><td>ZCL_STATUS_NOT_AUTHORIZED</td></tr><tr><td>0x80</td><td>ZCL_STATUS_MALFORMED_COMMAND</td></tr><tr><td>0x81</td><td>ZCL_STATUS_UNSUPP_CLUSTER_COMMAND</td></tr><tr><td>0x82</td><td>ZCL_STATUS_UNSUPP_GENERAL_COMMAND</td></tr><tr><td>0x83</td><td>ZCL_STATUS_UNSUPP_MFR_CLUSTER_COMMAND</td></tr><tr><td>0x84</td><td>ZCL_STATUS_UNSUPP_MFR_GENERAL_COMMAND</td></tr><tr><td>0x85</td><td>ZCL_STATUS_INVALID_FIELD</td></tr><tr><td>0x86</td><td>ZCL_STATUS_UNSUPP_ATTRIBUTE</td></tr><tr><td>0x87</td><td>ZCL_STATUS_INVALID_VALUE</td></tr><tr><td>0x88</td><td>ZCL_STATUS_READ_ONLY</td></tr><tr><td>0x89</td><td>ZCL_STATUS_INSUFFICIENT_SPACE</td></tr><tr><td>0x8a</td><td>ZCL_STATUS_DUPLICATE_EXISTS</td></tr><tr><td>0x8b</td><td>ZCL_STATUS_NOT_FOUND</td></tr><tr><td>0x8c</td><td>ZCL_STATUS_UNREPORTABLE_ATTRIBUTE</td></tr><tr><td>0x8d</td><td>ZCL_STATUS_INVALID_DATA_TYPE</td></tr></table>


AN5500·Rev1

page 7/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_008_figure_000.png)

AN5500

Status codes

<table><tr><td>Status value</td><td>Status code</td></tr><tr><td>0x8e</td><td>ZCL_STATUS_INVALID_SELECTOR</td></tr><tr><td>0x8f</td><td>ZCL_STATUS_WRITE_ONLY</td></tr><tr><td>0x90</td><td>ZCL_STATUS_INCONSISTENT_STARTUP_STATE</td></tr><tr><td>0x91</td><td>ZCL_STATUS_DEFINED_OUT_OF_BAND</td></tr><tr><td>0x92</td><td>ZCL_STATUS_INCONSISTENT</td></tr><tr><td>0x93</td><td>ZCL_STATUS_ACTION_DENIED</td></tr><tr><td>0x94</td><td>ZCL_STATUS_TIMEOUT</td></tr><tr><td>0x95</td><td>ZCL_STATUS_ABORT</td></tr><tr><td>0x96</td><td>ZCL_STATUS_INVALID_IMAGE</td></tr><tr><td>0x97</td><td>ZCL_STATUS_WAIT_FOR_DATA</td></tr><tr><td>0x98</td><td>ZCL_STATUS_NO_IMAGE_AVAILABLE</td></tr><tr><td>0x99</td><td>ZCL_STATUS_REQUIRE_MORE_IMAGE</td></tr><tr><td>0x9A</td><td>ZCL_STATUS_NOTIFICATION_PENDING</td></tr><tr><td>0xc0</td><td>ZCL_STATUS_HARDWARE_FAILURE</td></tr><tr><td>0xc1</td><td>ZCL_STATUS_SOFTWARE_FAILURE</td></tr><tr><td>0xc2</td><td>ZCL_STATUS_CALIBRATION_ERROR</td></tr><tr><td>0xc3</td><td>ZCL_STATUS_UNSUPP_CLUSTER</td></tr><tr><td>0xc4</td><td>ZCL_STATUS_LIMIT_REACHED</td></tr></table>


### 3.3.7 Trust center swap out status codes

Table 9. Trust center swap out status codes

<table><tr><td>Status value</td><td>Status code</td></tr><tr><td>0x00</td><td>ZB_TCSO_STATUS_SUCCESS</td></tr><tr><td>0x01</td><td>ZB_TCSO_STATUS_DISCOVERY_UNDERWAY</td></tr><tr><td>0x02</td><td>ZB_TCSO_STATUS_REJOIN_PREV</td></tr><tr><td>0x03</td><td>ZB_TCSO_STATUS_NOT_FOUND</td></tr><tr><td>0x04</td><td>ZB_TCSO_STATUS_FATAL</td></tr></table>


### 3.3.8 Key establishment status codes

Table 10. Key establishment status codes

<table><tr><td>Status value</td><td>Status code</td></tr><tr><td>0x00</td><td>ZCL_KEY_STATUS_SUCCESS</td></tr><tr><td>0x01</td><td>ZCL_KEY_STATUS_UNKNOWN_ISSUER</td></tr><tr><td>0x02</td><td>ZCL_KEY_STATUS_BAD_KEY_CONFIRM</td></tr><tr><td>0x03</td><td>ZCL_KEY_STATUS_BAD_MESSAGE</td></tr><tr><td>0x04</td><td>ZCL_KEY_STATUS_NO_RESOURCES</td></tr><tr><td>0x05</td><td>ZCL_KEY_STATUS_UNSUPPORTED_SUITE</td></tr><tr><td>0x06</td><td>ZCL_KEY_STATUS_INVALID_CERTIFICATE</td></tr><tr><td>0x07</td><td>ZCL_KEY_STATUS_TIMEOUT</td></tr></table>


AN5500·Rev1

page 8/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_009_figure_000.png)

AN5500 Application callbacks

<table><tr><td>Status value</td><td>Status code</td></tr><tr><td>0x08</td><td>ZCL_KEY_STATUS_MATCH_DESC_FAILED</td></tr></table>


### 3.4 Application callbacks

Invoking the stack API functions often results in immediate effects, and sometimes produces results the application wants to know about in the future. In these cases, the stack API allows the application to provide a callback function. Some time after the API function has returned, when the requested action is completed (or in some cases a need to notify the application), the application's callback function is invoked.

When your application callback function is invoked, the callback function often requires contextual information known only to the application and not the stack. So that the application callback has the context information needed, the stack API functions take both a callback function and anonymous arg pointer parameter (known to the application, anonymous to the stack). When the stack invokes the callback function it provides the callback with that arg parameter. For example:

```bash
struct app_data app;
ZbFunc(zb, app_callback, &app);
```

Where app_callback is the application providing callback, which must match the function prototype defined by the stack. The application can provide any pointer as the argument (even NULL, if the callback accepts NULL), in this case it provides a pointer to struct of type app_data, of which the stack has no knowledge.

The application defined callback then looks something like static void.

The function prototype defined by the stack for most callback functions begins with the stack pointer.

Note that the arg parameter is type void *(anonymous) and the application must cast it back to its known type.

It is critical that the application carefully manages the type of the callback arg. The type provided to the stack function must be of the same type used by the callback function. C does not provide the type checking for these anonymous pointers, it is the responsibility of the application to ensure that they are the same type. Using different types result in an unexpected behavior, including the application crashing in the callback.

### 3.5 Application data structure paradigm

Most applications use some variant of the following technique. The stack does not mandate the following approach, the user is free to use another approach in his application, it is only a one possible approach.

Because of the callback paradigm, with callbacks passed the anonymous void * arg parameter, it is convenient to define a common application data structure. The content of this, is entirely up to the application but the stack handle and IEEE address are used virtually in all applications using this technique:

```bash
struct app_data {
struct ZigBeeT *zb;
uint64_t ieee_addr;
...
};
```

This structure is then used throughout the application, in the main thread of execution and this is the structure used for all callback functions. Having the stack handle ZigBeeT* in this structure is convenient, allowing any callback to invoke a stack function. The ieee_addr is another common element that is convenient to have accessible.

The reminder of this structure depends on the application. It typically contains many of the main components of the application. Care should be taken to only include elements that need to be accessed from multiple places (in the main thread and callbacks) so that it does not become unnecessarily large and unwieldy. The content is a mix of application specific components and shared stack components such as the ZCL cluster handles.

It may be tempting to segment the application structure for different components of the application, however the experience has shown that it is preferable to base all shared application data of one instance, otherwise there is confusion over which information is available in which context.

The information in this section is only a guideline based on experience, any specific application is free to choose a different approach.

AN5500·Rev1

page 9/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_010_figure_000.png)

AN5500 Timers

### 3.6 Timers

### 3.6.1 ZbTimer

The timers are fundamental to the operation of the stack. The stack uses many different timers internally and the timer operation is evident by side effects such as timeouts. It may also be useful for the application to make use of a timer, so some of the APIs are exposed.

A timer is created by calling ZbTimerAlloc(), where a callback function is provided (app_timer_callback). This callback is invoked when the timer expires.

```bash
struct ZbTimerT *timer;
timer = ZbTimerAlloc(zb, app_timer_callback, NULL);
```

However, the timer is not active until it is reseted. The following example resets and starts the timer with a delay of 1000 ms or 1 sec.

```bash
ZbTimerReset(timer, 1000);_____________________________________________________________
```

The application callback function:

```bash
static void
app_timer callback(struct ZigBeeT *zb, void *arg)
 {
 ...
 }
```

To stop a timer before it expires:

```bash
ZbTimerStop(timer);
```

To get the time remaining in milliseconds before the timer expires:

```bash
ZbTimerRemaining(timer); /* Returns UINT_MAX if the timer is not running. */
```

To free a timer:

```bash
ZbTimerFree(timer);
```

### 3.6.2 ZbTimerChangeCallback

Changes the given timer's callback function, without having to free and allocate a new timer.

Prototype

```bash
void ZbTimerChangeCallback(struct ZbTimerT *timer, void (*callback)(struct ZigBeeT *zb, void
*cb_arg), void *arg);
```

Parameters

- • timer – Zigbee timer structure
• zb – Zigbee stack structure
• arg – callback argument
### 3.6.3 ZbTimerRunning

Returns true if the given timer is active.

Prototype

```bash
bool ZbTimerRunning(struct ZbTimerT *timer);                   //
```

Parameters

- • timer - Zigbee timer structure
AN5500·Rev1

page 10/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_011_figure_000.png)

AN5500

Uptime

Returns true on success, false otherwise.

### 3.7 Uptime

### 3.7.1 ZbUptime

Retrieves the current uptime in milliseconds. This is typically only used internally by the stack for the timers.


Prototype


1

```bash
#ZbUptimeT ZbUptime(void);
```

Returns the current uptime in milliseconds.

### 3.7.2 ZbTimeoutRemaining

Used in conjunction with 2bUptime. This function returns the time difference between expire_time and now, or 0 if the time has expired (now >= expire_time). This function handles the case where the time value has rolled over starting back from 0.

Prototype

```bash
unsigned int ZbTimeoutRemaining(ZbUptimeT now, ZbUptimeT expire_time);
```

Parameters

- • now – current time
• expire_time – time of timeout expiry
Returns 0 if now >= expire_time, the difference in milliseconds between now and timeout if now < expire_time.

### 3.8 Stack threads of execution

The stack is designed to be used without change, in a full pre-emptive OS such as Linux®, an RTOS such as FreeRTOSTM, or non-OS bare-metal (forever loop while(true)). This is achieved by turning control of the thread of execution over to the application. The stack requires the specific API functions to be invoked in a timely fashion. In a pre-emptive OS typically a stack thread, separate from the application thread, is used. In bare-metal applications the same API functions are used from the application main loop, sequentially before or after the application steps. Care should be taken in the main loop that the application does not take too long or block, so that the stack can meet the timing requirements mandated by [R1].

When the application invokes the stack API, the stack processes anything that can be handled immediately. In many cases, often when a specific timing is required, the stack must defer the processing for some later time. In order to process these deferred operations the application must call ZbTimerWork() on a regular basis. This function evaluates the internal queue of pending operations and executes all operations whose time has come. Because the stack and MAC operate independently, the MAC provides a similar API which must also be called on a regular basis: WpanMacWork().

### 3.8.1 Bare-metal

A bare-metal application main loop looks something like this:

```bash
while (true){
ZbTimerWork();
MpanMacWork();
application(&app_data);
}
```

### 3.8.2 OS threading

In an OS or RTOS, the application may run in a separate thread from the stack kicking thread. The stack thread looks similar to the bare-metal example; however, a tight spin-loop is not ideal in a multi-threaded environment. For this reason the stack and MAC provide ZbCheckTime() and WpanMacCheck(). These functions return the number of milliseconds until the next operation in the stack and MAC respectively. Instead of spinning, the stack thread can then sleep for the minimum value returned by these two APIs, allowing other threads (application) to run without wasting time of unnecessarily and repeatedly checkings for pending events.

AN5500·Rev1

page 11/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_012_figure_000.png)

AN5500 Packet and message filters

Sleepy applications, the ones where the MCU halts and goes into a low power state, can use this same technique to determine how long the MCU can be in the low power halted state before it needs to wake and allow the stack and MAC to run.

### 3.8.2.1 ZbWakeupCallbackConfig

While the stack thread is waiting, an event may occur – for example a received packet -- that requires the attention of the stack to process. This function configures a callback for the stack to wake up and run the stack thread. For example, the stack thread may be waiting on a semaphore with a timeout. The callback simply posts to the semaphore for the stack thread to run immediately.

Prototype

```bash
void ZbMakeupCallbackConfig(struct ZigBeeT *zb, void {*wakeup_cb)(void));}
```

Parameters

- • zb – Zigbee stack structure
• wakeup_cb – wakeup callback function
### 3.9 Packet and message filters

For the most part, the message filters are used within the stack and the typical applications do not need to make use of message filters. However, the message filters are so central to stack operation that they afford a mechanism for applications to extend the stack functionality.

As the messages traverse the stack, through the MAC, NWK, APS, ZDO or ZCL layers, filters are used to direct messages to the appropriate destination. A filter is defined with certain criteria. When a message is processed, the filters are checked and matching messages directed to the requesting filter.

The following example shows how the application can register to receive network update device indications.

```bash
/* callback intialization */
{
struct ZigBeeT *zb;
struct ZbMsgFilterT * filter;
filter = ZbMsgFilterRegister(zb,
ZB_MSG_FILTER_STATUS_IND | ZB_MSG_FILTER_UPDATE_DEVICE_IND,
ZB_MSG_DEFAULT_PRIO, app_msg_filter_callback, &app);
}
/* callback function */
static int
app_msg_filter_callback(struct ZigBeeT *zb, uint32_t id, void *msg, void *arg)
{
struct app_data *app = arg;
if (id == ZB_MSG_FILTER_STATUS_IND) {
ZbNlmeNetworkStatusIndT *ind = msg;
return ZB_MSG_CONTINUE;
}
}
```

The application defines a callback app_msg_filter_callback and registers it by calling

ZbMsgFilterRegister(). Once registered the callback is invoked for every message that matches the filter.

Note that the callback has a return value. In this case the callback is ZB_MSG_CONTINUE, which allows further filters to receive this message. If instead the callback returns ZB_MSG_CONTINUE then the stack discards the message.

Without very careful consideration of the ramifications, the application must never discard a message as it could alter stack behavior.

There are a lot of additional possible functionalities in message filters, however the above example demonstrates the functionality needed in those occasional cases where the application needs to use the filter functionality.

AN5500·Rev1

page 12/83

---

Σ

AN5500 ZbMsgFilterRemove

### 3.10 ZbMsgFilterRemove

Removes the given message filter from the stack.

```bash
void ZbMsgFilterRemove(struct ZigBeeT *zb, struct ZbMsgFilterT *filter)
}
```

Parameters

• zb - Zigbee stack structure

filter - pointer to filter struct returned by ZbMsgFilterRegister.

AN5500·Rev1

page 13/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_014_figure_000.png)

AN5500

Stack startup

## 4 Stack startup

### 4.1 Initialization

### 4.1.1 MAC initialization

The stack can operate on many different real and virtual MAC interfaces. Additionally, physical devices can be connected by SPI, UART, or USB interfaces. The MAC and stack can be co-resident or operate on a separate MCU. On a separate MCU, the MCP (MAC control protocol) or a proprietary protocol may be used. There are many variations between devices, their options, and how they are configured and the specifics of the API depend on the device. However, at the end a WpanPublicT *device is created and passed to the stack, which has no knowledge of the device used. The following examples give an outline of how are used very different interfaces (SPI, USB, Linux named-pipes) on very different platforms (from bare-metal to Linux).

### 4.1.1.1 Example: bare metal device initialization

In this example of a bare-metal implementation, the device accesses the radio through the use of memorymapped registers. On power-up the radio hardware must be initialized. In this case the PHY is local, so a hardware specific PHY device is created and a MAC instance created that uses this PHY interface. The main steps in this process are:

```bash
#include "phy.h"
#include "wpan mac_init.h"
WpanPublicT *device;
struct phyif phy;
uint64_t ext_addr;
/* initialize radio */
radio_init(6phy);
ext_addr = radio_get_ext_addr(); /* obtain from device */
/* optional callbacks not used for simplicity */
device = WpanMacInit(&phy, ext_addr, NULL, NULL);
```

### 4.1.2 Zblnit

Initializes the Zigbee Layers and returns the stack handle used on all subsequent stack calls.

Prototype

```bash
struct ZigBeeT * ZbInit(uint64_t extAddr, ZbInitTblSizesT *tblSizes,
    ZbInitSetLoggingT *setLogging)
```

Parameters

• extAddr - extended IEEE address (EUI64)

• tblSizes - table sizes (optional, may be NULL)

- –
nwkNeighborTbISz - NWK neighbor table size (default = 64)
–
nwkRouteTbISz - NWK routing table size (default = 32)
–
nwkAddrMapTbISz - NWK address map table (default = 32)
–
nwkBttSz - NWK broadcast transaction table (default = 32)
–
nwkRReqSz - NWK route request table (default = 16)
–
apsPeerLinkKeyTbISz - APS link key table (default = 32)
• setLogging - logging info struct pointer (optional, may be NULL). Refer to the ZbSetLogging section below for more detailed info.

### 4.1.3 ZbMemConfig

For platforms that do not support malloc, this function configures the memory to be used by the stack. This function is called before calling Zblnit.

Prototype

```bash
void ZbMemConfig(void *mallocPtr, unsigned int mallocSz, void *heapPtr, unsigned int
```

unsigned int heapSz);

AN5500·Rev1

page 14/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_015_figure_000.png)

AN5500 Network management

Parameters

- • mallocPtr – memory for initializing the stack instance. The size depends on the table sizes required for the
stack (Zblnit tblSizes) and the type of device. A typical Zigbee router requires approximately 30 Kbytes. If
not enough memory is provided, the call to Zblnit fails.
• mallocSz – size of memory pointed to by mallocPtr
• heapPtr – memory for the stack to use for temporary buffers (for exemple packets, timers)
• heapSz – size of memory pointed to by heapPtr
### 4.1.4 ZbSetLogging

Sets the logging to use by the Zigbee stack, and the function that implements logging.

It is not thread-safe to call this function while the stack is running.

Prototype

```bash
void ZbSetLogging(struct ZigBeeT *zb, uint32_t mask,
        void (*func)(struct ZigBeeT *zb, uint32_t mask, const char *hdr,
        const char *fmt, va_list argptr)};
```

Parameters

• zb - zigbee stack instance

• mask - log mask bits. There are some predefined masks:

- –
ZB_LOG_MASK_LEVEL_0 = fatal errors
–
ZB_LOG_MASK_LEVEL_1 = level_0 + run-time errors
–
ZB_LOG_MASK_LEVEL_2 = level_1 + run-time warnings
–
ZB_LOG_MASK_LEVEL_3 = level_2 + general info
–
ZB_LOG_MASK_LEVEL_4 = level_3 + ZCL cluster debug
–
ZB_LOG_MASK_LEVEL_5 = level_4 + general debug
–
ZB_LOG_MASK_LEVEL_6 = all
• func - function callback. Arguments:

- –
zb - stack pointer
–
mask - log mask that generated this message (e.g. ZB_LOG_MASK_INFO)
–
hdr - header string (typically function name that generated debug message)
–
fmt - format string
–
argptr - va_list arguments (stdarg.h)
### 4.2 Network management

### 4.2.1 ZbStartup

Executes the startup procedure as described in section 2.5.5.5.6.2 of [R1].

The startup code also handles callbacks from the stack to maintain the network and security processes. For example, these include the handling of APSME-UPDATE-DEVICE.indication messages when acting as a coordinator trust center, to handle the authentication procedure described in section 4.6.3.2 of [R1].

The message callback handlers can be overridden by the application by creating message filters using ZbMsgFilterRegister. This function and the entire startup code can be bypassed by the application, and the network layer APIs used directly, if so desired.

If security is enabled (nwkSecurityLevel != 0), then this function also overloads the APSME callback functions and performs the authentication procedure described in section 4.6.3.2 of [R1].

This is purely a helper function, and if finer-grained control of startup and authentication is necessary then the application can perform these tasks manually.

Prototype

```bash
enum ZbStatusCodeT ZbStartup(struct ZigBeeT *zb, struct ZbStartupT *configPtr, void
[*callback)(enum ZbStatusCodeT status, void *cb_arg), void *arg);
```

Parameters

AN5500·Rev1

page 15/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_016_figure_000.png)

AN5500 Network management

- • zb – Zigbee stack structure
• ConfigPtr – startup configuration
• callback – function to call after the startup is complete
• arg – callback argument
Returns Zigbee status code whether the startup procedure has been started. If ZB_STATUS_SUCCESS, then the callback is called with the final result.

### 4.2.1.1 Stack configuration

Most stack configuration parameters are controlled by the ZbStartupT structure passed to ZbStartup.

```bash
struct ZbStartupT config; // Copyright 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 2019 Cengage 201
```

There are many configuration settings. Most applications want to first initialize the configuration using one of the following:

```bash
2bStartupConfigGetProDefaults(&config);
```

or

```bash
2bStartupConfigGetPro5eDefaults(&config);
```

The first sets the configuration to the Defaults for Zigbee PRO, the second has additional settings for Zigbee Smart Energy applications (SE).

These functions do not set the channel list, which must be set manually by the application. The following example sets the available channels (channel mask) to 11 and 15 on channel page 0 (2.4 GHz):

```bash
config.channelList.list[0].page = 0;
config.channelList.list[0].channelMask = (uint32_t){{lul << 11} | (lul << 15));
config.channelList.count = 1;
```

Each page must have its own mask. The list can contain a total of MAX_CHANNEL_LIST_ENTRIES.

Another common configuration change is the Commissioning mode:

```bash
config.bdbCommissioningMode |= BDB_COMMISSION_MODE_FIND_BIND; ______________________________________________________________________________________
```

or instead for Touchlink:

```bash
config.bdbCommissioningMode |= BDB_COMMISSION_MODE_TOUCHLINK;
config.touchlink.flags = 0;config.touchlink.zb_info = ZCL_TL_ZBINFO_TYPE_ROUTER;
config.touchlink.zb_info |= ZCL_TL_ZBINFO_RX_ON_IDLE;
```

A detailed description of all the configuration settings is done in a separate application note.

### 4.2.2 ZbStartupRejoin

ZbStartupRejoin is a wrapper for ZbNlmeJoinReq(ZB_NWK_REJOIN_TYPE_NWKREJOIN). Use ZbStartupRejoin instead, because the internal startup handler restarts any timers needed to maintain our parent. It must already be connected to a network. If not connected on a network and the user wants to rejoin as a way to connect, use ZbStartup with ZbStartTypeRejoin.

Prototype

```bash
enum ZbStatusCodeT ZbStartupRejoin(struct ZigBeeT *zb, void (*callback)(ZbNlmeJoinConfT
*conf, void *arg), void *cbarg);
```

Parameters

- • zb – Zigbee stack structure
• callback – function to call on completion
• cbarg – callback argument
AN5500·Rev1

page 16/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_017_figure_000.png)

AN5500 Network management

### 4.2.3 ZbTrustCenterRejoin

In case of an unsecured rejoin after already joined to a network, call this if it is determined that a key update may have been missed. The parent issues an Update_Device to the TC (trust center), and the TC must send us the (updated) NWK key.

Prototype

```bash
enum ZbStatusCodeT ZbTrustCenterRejoin(struct ZigBeeT *zb, void (*callback)(enum
ZbStatusCodeT status, void *arg), void *cbargl;
```

Parameters

- • zb – Zigbee stack structure
• callback – function to call on completion
• cbarg – callback argument
### 4.2.4 ZbStartupTouchlinkTargetStop

If Touchlink Target is started with ZbStartup, this API can be used to stop it.

Prototype

```bash
enum ZbStatusCodeT ZbStartupTouchlinkTargetStop(struct ZigBeeT *zb);
```

Parameters

- • zb - Zigbee stack structure
Returns status.

### 4.2.5 ZbStartupFindBindStart

It manually starts the finding and binding. The finding and binding are also started automatically after joining the network. See 8.5 and 8.6 in [R3].

Prototype

```bash
enum ZbStatusCodeT ZbStartupFindBindStart(struct ZigBeeT *zb, void (*callback)(enum
ZbStatusCodeT status, void *arg), void *arg);
```

Parameters

- • zb - Zigbee stack structure
Returns status.

### 4.2.6 ZbStartupFindBindStartEndpoint

Same as ZbStartupFindBindStart, but only for a single endpoint. See 8.5 and 8.6 in [R3].

Prototype

```bash
enum ZbStatusCodeT ZbStartupFindBindStartEndpoint(struct ZigBeeT *zb, uint8_t endpoint, void
(*callback)(enum ZbStatusCodeT status, void *arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• endpoint - Endpoint to perform the finding and binding from
• arg - Application callback argument
Returns status.

### 4.2.7 ZbStartupConfigGetProDefaults

Gets the default configuration for a PRO network.

Prototype

```bash
void ZbStartupConfigGetProDefaults(struct ZbStartupT *configPtr);
```

Parameters

AN5500·Rev1

page 17/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_018_figure_000.png)

AN5500 Network management

- • configPtr - startup configuration
### 4.2.8 ZbStartupConfigGetProSeDefaults

Gets the default configuration for a Smart Energy (SE) network, and clears the preconfigured global link keys.


Prototype

```bash
void ZbStartupConfigGetProSeDefaults(struct ZbStartupT *configPtr);
```

Parameters

- • configPtr - startup configuration
### 4.2.9 ZbStartupTcsoStart

The applications can call ZbStartupTcsoStart if they have lost communication with the trust center. The trust center swap out process is then performed. The callback status is set to ZB_STATUS_SUCCESS if the stack is operational.

Prototype

```bash
bool ZbStartupTcsoStart(struct ZigBeeT *zb, void (*callback)(enum ZbTcsoStatusT status, void
*arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• arg - Application callback argument
True if TCSO is started and to wait for callback to indicate completion. False if TCSO is not started.

### 4.2.10 ZbStartupTcsoAbort

Aborts a TCSO, if it is running. This function should not be necessary, but an application may require it.

Prototype

```bash
bool ZbStartupTcsoAbort(struct ZigBeeT *zb);                                                        ______________________________
```

Parameters

- • zb - Zigbee stack structure
True if TCSO is aborted, false otherwise (it is not running).

### 4.2.11 ZbDestroy

Deallocates a Zigbee stack instance. This function is for diagnostics only. This function should not be called multiple times.

Prototype

```bash
void ZbDestroy(struct ZigBeeT *zb);
```

Parameters

- • zb - Zigbee stack structure
### 4.2.12 ZbSeedRand

Helps seed the stack's PRNG. If the data has real entropy, set the has_entropy flag to true.

Prototype

```bash
void ZbSeedRand(struct ZigBeeT *zb, uint8_t *randBuf, unsigned int len, bool has_entropy);
```

Parameters

- • zb – Zigbee stack structure
• randBuf – buffer of entropy data
• len – length of seed number
has_entropy - has entropy

AN5500·Rev1

page 18/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_019_figure_000.png)

AN5500 Network management

### 4.2.13 ZbChangeExtAddr

Configures the Zigbee stack and attached interfaces with the extended address provided.

Prototype

```bash
void ZbChangeExtAddr(struct ZigBeeT *zb, uint64_t extAddr);
```

Parameters

zb - Zigbee stack structure

extAddr - exit address

void Zb returns true on success, false otherwise.

### 4.2.14 Reset

A helper function to perform an APS and NWK reset.

1. Resets the APS layer

- a.
resets the APS IB (including binding table, groups table, key pairs, channel list)
b.
releases any outstanding APS frames
c.
sends internal stack messages to reset other components (e.g. ZCL) back to defaults:
ZB_MSG_FILTER_FACTORY_RESET and ZB_MSG_FILTER_RESET_REPORTS
2. Performs an NLME-RESET.request

Prototype

```bash
void ZbReset(struct ZigBeeT *zb);
```

Parameters

zb - Zigbee stack structure

### 4.2.15 ZbGetLogging

Retrieves the current logging configuration to the stack (mask and callback).

Prototype

```bash
oid ZbGetLogging(struct ZigBeeT *zb, uint32_t *mask,
void(**func)(struct ZigBeeT *zb, uint32_t mask, const char *hdr, const char *fmt, va_list
argptr));
```

Parameters

• zb - zigBee stack instance

• mask - log mask bits. There are some predefined masks:

- –
ZB_LOG_MASK_LEVEL_0 = fatal errors
–
ZB_LOG_MASK_LEVEL_1 = level_0 + run-time errors
–
ZB_LOG_MASK_LEVEL_2 = level_1 + run-time warnings
–
ZB_LOG_MASK_LEVEL_3 = level_2 + general info
–
ZB_LOG_MASK_LEVEL_4 = level_3 + ZCL cluster debug
–
ZB_LOG_MASK_LEVEL_5 = level_4 + general debug
–
ZB_LOG_MASK_LEVEL_6 = all
• func - function callback. Arguments:

- –
zb - stack pointer
–
mask - log mask that generated this message (for example ZB_LOG_MASK_INFO)
–
hdr - header string (typically function name that generated debug message)
–
fmt - format string
–
argptr - va_list arguments (stdarg.h)
AN5500·Rev1

page 19/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_020_figure_000.png)

AN5500 Persistence

### 4.3 Persistence

To maintain a device's network parameters through a time of shutdown, the data can be stored in a buffer and used when the device is started again.

### 4.3.1 ZbPersistNotifyRegister

Registers a callback that notifies the application every time persistence data should be saved by calling ZbPersistGet. The callback can be disabled by setting it to NULL.

Prototype

```bash
bool ZbPersistNotifyRegister(struct ZigBeeT *zb, void [*callback](struct ZigBeeT *zb, void
*cbarg), void *cbarg);
```

Parameters

- • zb – Zigbee stack structure
• callback – function to register as callback, or NULL to disable persistence
• cbarg – callback argument
Returns true on success, false otherwise.

### 4.3.2 ZbPersistGet

The function populates a buffer with network persistent data. This buffer should be stored in non-volatile memory for it to be available for when the device is restarted.

Prototype

```bash
unsigned int ZbPersistGet(struct ZigBeeT *zb, uint8_t *buf, unsigned int maxlen);
```

Parameters

- • zb – Zigbee stack structure
• buf – (OUT) buffer to store persistant data, set to NULL to get the current size of persistant data
• maxlen – maximum number of bytes that can be written to buf. If buf is NULL, may be 0 (infinite) or set to the
maximum size available for persistent data storage
Returns length of persistent data or 0 for no data or error.

### 4.3.3 ZbStartupPersist

When the device is to be restarted with the persistent data, the data is passed in as a buffer. The function parses the buffer for network parameters and rejoins the network.

Prototype

```bash
enum ZbStatusCodeT ZbStartupPersist(struct ZigBeeT *zb, const void *pdata,
 unsigned int plen, struct ZbStartupCbkeT *cbke_config);
```

Parameters

- • zb – Zigbee stack structure
• pdata – persist data buffer
• plen – length of buffer
• cbke_config - Optional pointer to CBKE configuration data structure.
Returns status.

### 4.3.4 ZbLeaveReq

This is a wrapper function to external APIs to help with leaving a network and putting the stack into an initialized state.

If joined to a network, this first performs an NLME-LEAVE.request (ZbNlmeLeaveReq) to leave the network.

Once the leave is completed, or if not joined to a network, ZbReset is called to reset the network configuration back to an initialized state.

Prototype

AN5500·Rev1

page 20/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_021_figure_000.png)

AN5500

Enumerations

```bash
enum ZbStatusCodeT ZbLeaveReq(struct ZigBeeT *zb, void (*callback)(struct ZbNlmeLeaveConfT
*conf, void *arg), void *cbarg);
```

Parameters

- • zb - Zigbee stack structure
• callback – function to call on completion
• cbarg – callback argument
### 4.4 Enumerations

### 4.4.1 ZbStartType

The startup control-codes as listed in [R3], are commissioning the cluster's startup control attribute in the startup parameters attribute set.

<table><tr><td>ZbStartTypePreconfigured</td><td>(0x00)Preconfigured. No explicit form, join or rejoin to be performed.</td></tr><tr><td>ZbStartTypeForm</td><td>(0x01) form network</td></tr><tr><td>ZbStartTypeRejoin</td><td>(0x02) rejoin network</td></tr><tr><td>ZbStartTypeJoin</td><td>(0x03) join network</td></tr><tr><td>ZbStartTypeTouchlink</td><td>[Internal stack use only] touchlink</td></tr><tr><td>ZbStartTypeFindBind</td><td>[Internal stack use only] finding and binding</td></tr></table>


### 4.5 Stack startup structures

### 4.5.1 ZbStartupCbkeT

CBKE configuration parameters for ZbStartup. This configuration is only applicable if the 'suite_mask' is non-zero.

Parameters

- •
uint8_t endpoint: endpoint to assign ZCL Key Exchange cluster. Default is
ZB_ENDPOINT_CBKE_DEFAULT (240)

•
uint16_t deviceId: device Id to assign to the endpoint created for the ZCL Key Exchange cluster. Default is
ZCL_DEVICE_METER

•
uint16_t suite_mask: the key exchange suite bitmask. E.g. ZCL_KEY_SUITE_CBKE2_ECMQV for CBKE
version 2 (cbke_v2).

•
struct ZbZclCbkeInfoT cbke_v1: CBKE version 1 certificate and security keys configuration. Only applicable
if ZCL_KEY_SUITE_CBKE_ECMQV is set in suite_mask.

•
struct ZbZclCbke2InfoT cbke_v2: CBKE version 2 certificate and security keys configuration. Only applicable
if ZCL_KEY_SUITE_CBKE2_ECMQV is set in suite_mask.

•
bool tc_keepalive_server_enableIf: CBKE is enabled (suite_mask != 0), this flag determines whether to
allocate the Trust Center Keep Alive Server (true) or Client (false).

•
uint8_t tc_keepalive_base: trust center keep alive server 'Base' attribute value in minutes. If zero, let the
stack choose a default value.

•
uint16_t tc_keepalive_jitter: trust center keep alive server 'Jitter' attribute value in seconds. If zero, let the
stack choose a default value.

•
tcso_callback (callback) void (*tcso_callback)(enum ZbTcsoStatusT status, void *arg): application callback
that is called for any trust center swap out (TCSO) process initiated by the keep alive client cluster. This
includes when a TCSO has been started and the final outcome of a TCSO process.

•
void *tcso_arg
### 4.5.2 ZbStartupT

The set of configuration parameters used to form or join a network using ZbStartup. Must be first initialized using ZbStartupConfigGetProDefaults or ZbStartupConfigGetProSeDefaults.

Parameters

AN5500·Rev1

page 21/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_022_figure_000.png)

AN5500

Stack startup structures

• uint16_t shortAddress: network short address. Only applicable if startupControl is ZbStartTypePreconfigured or ZbStartTypeRejoin

• uint16_t panId: network PAN Id. Only applicable if startupControl is ZbStartTypePreconfigured or ZbStartTypeRejoin

• uint16_t networkManagerAddress: network manager address. Only applicable if startupControl is ZbStartTypePreconfigured or ZbStartTypeRejoin

• uint64_t extendedPanId: extended PAN Id.

- –
If startupControl is ZbStartTypeForm and extendedPanId is zero, then the device's extended address
(EUI) is used.
–
If startupControl is ZbStartTypeRejoin a non-zero extendedPanId must be provided.
–
If startupControl is ZbStartTypeJoin, the device only attempts to join a network matching the
extendedPanId.
–
If extendedPanId is zero, then the device attempts to join any available network, sorted by LQI.
–
If startupControl is ZbStartTypePreconfigured a non-zero extendedPanId must be provided.
• struct ZbChannelListT channelList: specify the channel mask(s) to use.

- -
If no channel masks are specified, ZB_BDB_PrimaryChannelSet and ZB_BDB_SecondaryChannelSet
are used instead.
• uint8_t stackProfile: network stack profile.

- – If not ZB_NWK_STACK_PROFILE_PRO, the application must configure the following NIB parameters
before calling ZbStartup: nwkMaxDepth, nwkMaxChildren, nwkReportConstantCost,
nwkLinkStatusPeriod, nwkTransactionPersistenceTime, nwkPassiveAckTimeout,
nwkMaxBroadcastRetries, nwkSecureAllFrames, nwkSecurityLevel
• uint8_t bdbCommissioningModeBDB Commissioning Mode mask. Set to 0 by default. If BDB_COMMISSION_MODE_TOUCHLINK is set, then Touchlink is used. If BDB_COMMISSION_MODE_FIND_BIND is set, then finding and binding are used after joining.

• enum ZbStartType startupControlStartup Type. Not applicable if BDB_COMMISSION_MODE_TOUCHLINK commissioning mode is set. If startup type is ZbStartTypeJoin, the ZB_APS_IB_ID_SCAN_COUNT attribute is used to control the number of scans to perform while searching for a network to join. Similarly, the ZB_BDB_ScanDuration attribute is used to configure the MAC scan duration to use for scans during network joining and forming.

• uint8_t levelSecurity Level. Default is 0x05.

·bool useInsecureRejoin: configures ZB_APS_IB_ID_USE_INSECURE_JOIN.

• uint64_t trustCenterAddress: configures ZB_APS_IB_ID_TRUST_CENTER_ADDRESS. If forming the network and assuming the role of Trust Center, the device's extended address is used instead, unless this parameter has been explicitly set to ZB_DISTRIBUTED_TC_ADDR.

• uint8_t preconfiguredLinkKey: preconfigured Link Key

· uint8_t distributedGlobalKey: preconfigured Distributed Global Link Key

• uint8_t networkKey: configures the Network Key with key type set to ZB_SEC_KEYTYPE_STANDARD_NWK. Only applicable if startupControl is ZbStartTypePreconfigured.

• uint8_t networkKeySeqNum: configures the Network Key Sequence Number for the Network Key. Also sets ZB_NWK_NIB_ID_ActiveKeySeqNumber to this value. Only applicable if startupControl is ZbStartTypePreconfigured.

• enum ZbSecKeyTypeT networkKeyType: deprecated and not used.

• struct ZbStartupCbkeT cbke: CBKE certificate configuration

• uint16_t timeBetweenScans: deprecated and not used.

• uint16_t rejoinInterval: deprecated and not used.

• uint16_t maxRejoinInterval: deprecated and not used.

• uint8_t capability: device capability mask. Default value includes: MCP_ASSOC_CAP_PWR_SRC (mains power), MCP_ASSOC_CAP_RXONIDLE (radio receiver is on, not sleepy), MCP_ASSOC_CAP_ALLOC_ADDR (parent allocates network address), MCP_ASSOC_CAP_DEV_TYPE (full function device)

AN5500·Rev1

page 22/83

---

Σ

AN5500

Stack startup structures

- •
uint8_t endDeviceTimeout: end-device timeout is only used by end-devices. It configures the time used to
periodically update the Parent device so this device is not removed from the Parent's NWK neighbor table.
Configures ZB_NWK_NIB_ID_EndDeviceTimeoutDefault. Timeout = (60 * 2^n) seconds for n > 0. If n = 0,
timeout = 10 seconds. Setting to ZB_NWK_CONST_ENDDEV_TIMEOUT_DISABLED (0xff) disables end-
device timeout.

•
uint16_t fastPolIPeriod: configures ZB_NWK_NIB_ID_FastPolIPeriod.

•
uint8_t tl_endpoint: endpoint for the Touchlink Cluster (e.g. )

•
uint8_t bind_endpoint: endpoint to use when binding clusters from Initiator to Target.

•
uint16_t deviceld: such as ZCL_DEVICE_ONOFF_SWITCH

•
uint8_t zb_info: such as ZCL_TL_ZBINFO_TYPE_ROUTER

•
uint8_t flags: such as ZCL_TL_FLAGS_IS_TARGET

•
const void *persist_buf: pointer to persistence data. Only applicable if ZCL_TL_ZBINFO_USE_PERSIST flag
is set in zb_info.

•
unsigned int persist_len: length of persistence data.
AN5500·Rev1

page 23/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_024_figure_000.png)

AN5500 Information bases

## 5 Information bases

### 5.1 BDB functions

Functions: ZbBdbGet / ZbBdbSet


Attribute IDs are found in zigbee.nwk.h in "enum ZbBdbAttrIdT".


1

Table 11. BDB functions

<table><tr><td>Attribute</td><td>Description</td></tr><tr><td>ZB_BDB_CommissioningMode</td><td></td></tr><tr><td>ZB_BDB_JoiningNodeEui64</td><td></td></tr><tr><td>ZB_BDB_JoiningNodeNewTCLinkKey</td><td></td></tr><tr><td>ZB_BDB_JoinUsesInstallCodeKey</td><td></td></tr><tr><td>ZB_BDB_NodeCommissioningCapability</td><td></td></tr><tr><td>ZB_BDB_NodesOnANetwork</td><td></td></tr><tr><td>ZB_BDB_NodeJoinLinkKeyType</td><td></td></tr><tr><td>ZB_BDB_PrimaryChannelSet</td><td></td></tr><tr><td>ZB_BDB_ScanDuration</td><td></td></tr><tr><td>ZB_BDB_SecondaryChannelSet</td><td></td></tr><tr><td>ZB_BDB_TCLK_ExchangeAttempts</td><td></td></tr><tr><td>ZB_BDB_TCLK_ExchangeAttemptsMax</td><td></td></tr><tr><td>ZB_BDB_TCLinkKeyExchangeMethod</td><td></td></tr><tr><td>ZB_BDB_TrustCenterNodeJoinTimeout</td><td></td></tr><tr><td>ZB_BDB_TrustCenterRequiresKeyExchange</td><td></td></tr><tr><td>ZB_BDB_AcceptNewUnsolicitedTCLinkKey</td><td></td></tr><tr><td>ZB_BDB_AcceptNewUnsolicitedApplicationLinkKey</td><td></td></tr><tr><td>ZB_BDB_JoiningNodeParent</td><td></td></tr><tr><td>ZB_BDB_vDoPrimaryScan</td><td></td></tr><tr><td>ZB_BDB_FreeNetAddBegin</td><td></td></tr><tr><td>ZB_BDB_FreeNetAddCurrent</td><td></td></tr><tr><td>ZB_BDB_FreeNetAddrEnd</td><td></td></tr><tr><td>ZB_BDB_FreeGroupIDBegin</td><td></td></tr><tr><td>ZB_BDB_FreeGroupIDEnd</td><td></td></tr><tr><td>ZB_BDB_TLRsslMin</td><td></td></tr><tr><td>ZB_BDB_TLTestFlags</td><td></td></tr><tr><td>ZB_BDB_UpdateDeviceKeyId</td><td></td></tr><tr><td>ZB_BDB_JoinScanType</td><td></td></tr><tr><td>ZB_BDB_JoinIgnoreLq</td><td></td></tr><tr><td>ZB_BDB_NlmeSyncFailNumBeforeError</td><td></td></tr><tr><td>ZB_BDB_ZdoTimeout</td><td></td></tr><tr><td>ZZB_BDB_TLStealFlags</td><td></td></tr><tr><td>ZB_BDB_JoinTclkNodeDescReqDelay</td><td></td></tr></table>


AN5500·Rev1

page 24/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_025_figure_000.png)

AN5500 APS functions

<table><tr><td>Attribute</td><td>Description</td></tr><tr><td>ZB_BDB_JoinTclkRequestKeyDelay</td><td></td></tr><tr><td>ZB_BDB_TLDenyFactoryNew</td><td></td></tr><tr><td>ZB_BDB_TLKey</td><td></td></tr><tr><td>ZB_BDB_TLKeyIndex</td><td></td></tr><tr><td>ZB_BDB_ZdoPermitJoinAfterJoin</td><td></td></tr><tr><td>ZB_BDB_ZdoZigbeeProtocolRevision</td><td></td></tr><tr><td>ZB_BDB_NwkAllowRouterLeaveRejoin</td><td></td></tr><tr><td>ZB_BDB_PersistTimeoutMs</td><td></td></tr><tr><td>ZB_BDBC_MaxSameNetworkRetryAttempts</td><td></td></tr><tr><td>ZB_BDBC_MinCommissioningTime</td><td></td></tr><tr><td>ZB_BDBC_RecSameNetworkRetryAttempts</td><td></td></tr><tr><td>ZB_BDBC_TCLinkKeyExchangeTimeout</td><td></td></tr><tr><td>ZB_BDBC_TLInterPANTransIdLifetime</td><td></td></tr><tr><td>ZB_BDBC_TLMinStartupDelayTime</td><td></td></tr><tr><td>ZB_BDBC_TLRxWindowDuration</td><td></td></tr><tr><td>ZB_BDBC_TLScanTimeBaseDuration</td><td></td></tr></table>


### 5.2 APS functions

Functions: ZbApsGet / ZbApsSet

Attribute IDs are found in zigbee.aps.h in "enum ZbApsmelbAttrIdT".

Table 12. APS funtions

<table><tr><td>Attribute</td><td>Description</td></tr><tr><td>ZB_APS_IB_ID_ADDRESS_MAP</td><td></td></tr><tr><td>ZB_APS_IB_ID_BINDING_TABLE</td><td></td></tr><tr><td>ZB_APS_IB_ID_DESIGNATED_COORD</td><td></td></tr><tr><td>ZB_APS_IB_ID_CHANNEL_MASK</td><td></td></tr><tr><td>ZB_APS_IB_ID_USE_EPID</td><td></td></tr><tr><td>ZB_APS_IB_ID_GROUP_TABLE</td><td></td></tr><tr><td>ZB_APS_IB_ID_NONMEMBER_RADIUS</td><td></td></tr><tr><td>ZB_APS_IB_ID_USE_INSECURE_JOIN</td><td></td></tr><tr><td>ZB_APS_IB_ID_INTERFRAME_DELAY</td><td></td></tr><tr><td>ZB_APS_IB_ID_LAST_CHANNEL_ENERGY</td><td></td></tr><tr><td>ZB_APS_IB_ID_LAST_CHANNEL_FAILRATE</td><td></td></tr><tr><td>ZB_APS_IB_ID_CHANNEL_TIMER</td><td></td></tr><tr><td>ZB_APS_IB_ID_MAX_WINDOW_SIZE</td><td></td></tr><tr><td>ZB_APS_IB_ID_DEVICE_KEY_PAIR_SET</td><td></td></tr><tr><td>ZB_APS_IB_ID_TRUST_CENTER_ADDRESS</td><td></td></tr><tr><td>ZB_APS_IB_ID_SECURITY_TIMEOUT_PERIOD</td><td></td></tr><tr><td>ZB_APS_IB_ID_TRUST_CENTER_POLICY</td><td></td></tr></table>


AN5500·Rev1

page 25/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_026_figure_000.png)

AN5500 NWK functions

<table><tr><td>Attribute</td><td>Description</td></tr><tr><td>ZB_APS_IB_ID_FRAGMENTATION_THRESH</td><td></td></tr><tr><td>ZB_APS_IB_ID_SCAN_COUNT</td><td></td></tr><tr><td>ZB_APS_IB_ID_LEAVE_REMOVE_CHILDREN</td><td></td></tr><tr><td>ZB_APS_IB_ID_PRECONFIGURED_LINK_KEY</td><td></td></tr><tr><td>ZB_APS_IB_ID_DISTRIBUTED_GLOBAL_KEY</td><td></td></tr><tr><td>ZB_APS_IB_ID_KEY_UPDATE_PERIOD</td><td></td></tr><tr><td>ZB_APS_IB_ID_MANUFACTURER_ID</td><td></td></tr></table>


### 5.3 NWK functions

Functions: ZbNwkGet / ZbNwkSet

Attribute IDs are found in zigbee.nwk.h in "enum ZbNwkNibAttrIdT"

Table 13. NWK functions

<table><tr><td>Attribute</td><td>Description</td></tr><tr><td>ZB_NWK_NIB_ID_PanId</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_SequenceNumber</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_PassiveAckTimeout</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_MaxBroadcastRetries</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_MaxChildren</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_MaxDepth</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_MaxRouters</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_NeighborTable</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_NetworkBroadcastDeliveryTime</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_ReportConstantCost</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_RouteDiscoveryRetriesPermitted</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_RouteTable</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_TimeStamp</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_TxTotal</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_SymLink</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_CapabilityInformation</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_AddrAlloc</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_UseTreeRouting</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_ManagerAddr</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_MaxSourceRoute</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_Updated</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_TransactionPersistenceTime</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_NetworkAddress</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_StackProfile</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_BroadcastTransactionTable</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_GroupIdTable</td><td></td></tr></table>


AN5500·Rev1

page 26/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_027_figure_000.png)

AN5500 NWK functions

<table><tr><td>Attribute</td><td>Description</td></tr><tr><td>ZB_NWK_NIB_ID_ExtendedPani</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_UseMulticast</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_RouteRecordTable</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_IsConcentrator</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_ConcentratorRadius</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_ConcentratorDiscoveryTime</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_SecurityLevel</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_SecurityMaterialSet</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_ActiveKeySeqNumber</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_AllFresh</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_SecureAllFrames</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_LinkStatusPeriod</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_RouterAgeLimit</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_UniqueAddr</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_AddressMap</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_Depth</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_FrameCounterSet</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_RouteDiscoverySendDelay</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_FastPolPeriod</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_SlowPolPeriod</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_FrameCounterCooldown</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_OutgoingCounter</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_PersistCounter</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_LeaveRequestAllowed</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_ParentInformation</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_EndDeviceTimeoutDefault</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_LeaveRequestWithoutRejoinAllowed</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_TxPowerMgmtSupported</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_LinkPowerDeltaPeriod</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_JoiningListUpdated</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_JoiningPolicy</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_JoiningListTotal</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_JoiningListExpiryInterval</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_ActiveChannelList</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_PermitJoinCounter</td><td></td></tr><tr><td>ZB_NWK_NIB_ID_DiscoveryTable</td><td></td></tr></table>


AN5500·Rev1

page 27/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_028_figure_000.png)

AN5500 BDB - base device behavior

## 6 BDB - base device behavior

### 6.1 ZbBdbCommissionModeBitSupported

Returns whether or not the specified BDB commission mode bit is supported.


Prototype


1

```bash
bool ZbBdbCommissionModeBitSupported(struct ZigBeeT *zb, uint8_t new_mode_bit);
```

Parameters

- • zb – Zigbee stack structure
• new_mode_bit – mode bit
Returns true on success, false otherwise.

For more information, refer to the table 4 in [R2].

### 6.2 ZbBdbCommissionModeBitSet

Sets the BDB commission mode.

Prototype

```bash
enum ZbStatusCodeT ZbBdbCommissionModeBitSet(struct ZigBeeT *zb,
 uint8_t new_mode_bit);
```

Parameters

- • zb – Zigbee stack structure
• new_mode_bit – mode bit
Returns status.

For more information, refer to the table 4 in [R2].

### 6.3 ZbBdbCommissionModeBitClear

Clears the BDB commissioning mode.

Prototype

```bash
enum ZbStatusCodeT ZbBdbCommissionModeBitClear(struct ZigBeeT *zb,
uint8_t new_mode_bit);
```

Parameters

- • zb – Zigbee stack structure
• new_mode_bit – mode bit
Returns status.

For more information, refer to the table 4 in [R2].

### 6.4 ZbBdbGetEndpointStatus

Gets the BDB endpoint status usually resulting from find and bind.

Prototype

```bash
int ZbBdbGetEndpointStatus(struct ZigBeeT *zb, uint8_t endpoint);
```

Parameters

- • zb – Zigbee stack structure
• endpoint – endpoint
Returns BDB Status code or -1 if the endpoint is not found.

AN5500·Rev1

page 28/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_029_figure_000.png)

AN5500 ZbBdbSetEndpointStatus

For more information, refer to section 5.3.3 of [R2].

### 6.5 ZbBdbSetEndpointStatus

Sets the endpoint status.

Prototype

```bash
void ZbBdbSetEndpointStatus(struct ZigBeeT *zb,
        enum ZbBdbCommissioningStatusT status, uint8_t endpoint);
```

Parameters

- • zb – Zigbee stack structure
• status – BDB status
• endpoint – endpoint
For more information, refer to section 5.3.3 of [R2].

### 6.6 ZbBdbGetIndex

Used to read BDB IB attributes.

Prototype

```bash
enum ZbStatusCodeT ZbBdbGetIndex(struct ZigBeeT *zb, enum ZbBdbAttrIdT attrId, void
*attrPtr, unsigned int attrSz, unsigned int attrIndex);
```

Parameters

- • zb – Zigbee stack structure
• attrId – attribute ID
• attrPtr – pointer to the attribute
• attrSz – size of the attribute
Returns the status code.

### 6.7 ZbBdbSetIndex

Used to write BDB IB attributes.

Prototype

```bash
enum ZbStatusCodeT ZbBdbSetIndex(struct ZigBeeT *zb, enum ZbBdbAttrIdT attrId, const void
*attrPtr, unsigned int attrSz, unsigned int attrIndex);
```

Parameters

- • zb – Zigbee stack structure
• attrId – attribute ID
• attrPtr – pointer to the attribute
• attrSz – size of the attribute
Returns the status code.

AN5500·Rev1

page 29/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_030_figure_000.png)

AN5500 APS - Application services

## 7 APS - Application services

### 7.1 APSME

### 7.1.1 ZbApsGet

Gets an APS information base attribute.

Prototype

```bash
enum ZbStatusCodeT ZbApsGet(struct ZigBeeT *zb, enum ZbApsmeIbAttrIdT attrId,
        void *attrPtr, unsigned int attrSz);
```

Parameters

- • zb – Zigbee stack structure
• attrId – attribute identifier to get
• attrPtr – (OUT) buffer to write the attribute into
• attrSz – size of the attribute
Returns the status.

### 7.1.2 ZbApsSet

Sets an APS information base attribute.

Prototype

```bash
enum ZbStatusCodeT ZbApsSet(struct ZigBeeT *zb, enum ZbApsmeIbAttrIdT attrId,
        const void *attrPtr, unsigned int attrSz);
```

Parameters

- • zb – Zigbee stack structure
• attrId – attribute identifier to set
• attrPtr – value to write into the AIB
• attrSz – size of the attribute
Returns the status.

### 7.1.3 ZbApsmeGetReq

Performs the APSME-GET.request. The confirm message is returned via the getConfPtr parameter.

Prototype

```bash
void ZbApsmeGetReq(struct ZigBeeT *zb, ZbApsmeGetReqT *get,
    ZbApsmeGetConfT *getConfPtr);
```

Parameters

- •
zb - Zigbee stack structure
•
getReqPtr – APSME-GET.request
•
getConfPtr – APSME-GET.confirm
For more information, refer to section 2.2.4.4.1 of [R1].

### 7.1.4 ZbApsmeSetReq

Performs the APSME-SET.request. The confirm message is returned via the setConfPtr parameter.

Prototype

```bash
void ZbApsmeSetReq(struct ZigBeeT *zb, ZbApsmeSetReqT *setReqPtr,
    ZbApsmeSetConfT *setConfPtr);
```

Parameters

AN5500·Rev1

page 30/83

---

Σ

AN5500 APSME

- • zb – Zigbee stack structure
• setReqPtr – APSME-SET.request
• setConfPtr – APSME-SET.confirm
For more information, refer to section 2.2.4.4.3 of [R1].

### 7.1.5 ZbApsmeBindReq

Adds an entry to the stack's binding table. The size of the binding table is determined in the tableSizes parameter to Zblnit(). The binding table is maintained by the stack.

Prototype

```bash
void ZbApsmeBindReq(struct ZigBeeT *zb, ZbApsmeBindReqT *bindReqPtr,
    ZbApsmeBindConfT *bindConfPtr);
```

Parameters

- • zb – Zigbee stack structure
• bindReqPtr – APSME-BIND.request
• bindConfPtr – APSME-BIND.confirm
For more information, refer to section 2.2.4.3.1 of [R1].

### 7.1.6 ZbApsmeUnbindReq

Removes an entry from the stack's binding table. The size of the binding table is determined in the tableSizes parameter to Zblnit(). The binding table is maintained by the stack.

Prototype

```bash
void ZbApsmeUnbindReq(struct ZigBeeT *zb, ZbApsmeUnbindReqT *unbindReqPtr,
    ZbApsmeUnbindConfT *unbindConfPtr);
```

Parameters

- • zb – Zigbee stack structure
• unbindReqPtr – APSME-UNBIND.request
• unbindConfPtr – APSME-UNBIND.confirm
For more information, refer to section 2.2.4.3.3 of [R1].

### 7.1.7 ZbApsUnbindAllReq

Removes all entries from the binding table.

Prototype

```bash
void ZbApaUnbindAllReq(struct ZigBeeT *zb);
```

Parameters

- • zb - Zigbee stack structure
### 7.1.8 ZbApsmeAddGroupReq

Adds an entry to group table.

Prototype

```bash
void (struct ZigBeeT *zb, ZbApsmeAddGroupReq7 *r, ZbApsmeAddGroupConfT *c);
```

Parameters

- • zb – Zigbee stack structure
• r – APSME-ADD-GROUP.request
• c – APSME-ADD-GROUP.confirm
For more information, refer to section 2.2.4.5.1 of [R1].

AN5500·Rev1

page 31/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_032_figure_000.png)

AN5500 APSME

### 7.1.9 ZbApsmeRemoveGroupReq

Removes an entry from the group table.

Prototype

```bash
void ZbApsameRemoveGroupReq(struct ZigBeeT *zb, ZbApsameRemoveGroupReqT *r,
    ZbApsameRemoveGroupConfT *c);
```

Parameters

- • zb – Zigbee stack structure
• r – APSME-REMOVE-GROUP.request
• c – APSME-REMOVE-GROUP.confirm
For more information, refer to section 2.2.4.5.3 of [R1].

### 7.1.10 ZbApsmeRemoveAllGroupsReq

Removes all entries from the group table.

Prototype

```bash
void ZbApsmeRemoveAllGroupsReq(struct ZigBeeT *zb, ZbApsmeRemoveAllGroupsReqT *r,
    ZbApsmeRemoveAllGroupsConfT *c);
```

Parameters

- • zb – Zigbee stack structure
• r – APSME-REMOVE-ALL-GROUPS.request
• c – APSME-REMOVE-ALL-GROUPS.confirm
For more information, refer to section 2.2.4.5.5 of [R1].

### 7.1.11 ZbApsmeAddEndpoint

Registers an endpoint with the Zigbee stack. This is typically called during initialization. This should be safe to call from an init function.

Prototype

```bash
void ZbApsmeAddEndpoint(struct ZigBeeT *zb, ZbApsmeAddEndpointReqT *addReqPtr,
    ZbApsmeAddEndpointConfT *addConfPtr);
```

Parameters

- • zb – Zigbee stack structure
• addReqPtr – APSME-ADD-ENDPOINT.request
• addConfPtr – APSME-ADD-ENDPOINT.confirm
### 7.1.12 ZbApsmeRemoveEndpoint

Unregisters and cleans up an endpoint from the APS endpoint table. Typically this is called when terminating an app.

Prototype

```bash
void ZbApsmeRemoveEndpoint(struct ZigBeeT *zb, ZbApsmeRemoveEndpointReqT *r,
    ZbApsmeRemoveEndpointConfT *c);
```

Parameters

- • zb – Zigbee stack structure
• r – APSME-REMOVE-ENDPOINT.request
• c – APSME-REMOVE-ENDPOINT.confirm
### 7.1.13 ZbApsmeEndpointClusterListAppend

Adds a cluster to an endpoint's cluster list.

Prototype

AN5500·Rev1

page 32/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_033_figure_000.png)

AN5500 APSME

```bash
bool ZbApsameEndpointClusterListAppend(struct ZigBeeT *zb, uint8_t endpoint,
        uint16_t cluster_id, bool is_input);
```

Parameters

• zb - Zigbee stack structure

· endpoint - endpoint

• cluster_id - ID of cluster to be added

- -
is_input - true if input cluster, false if output cluster
Returns true on success, false otherwise.

### 7.1.14 ZbApsmeEndpointClusterListRemove

Removes a cluster from an endpoint's cluster list.

Prototype

```bash
bool ZbApsameEndpointClusterListRemove(struct ZigBeeT *zb, uint8_t endpoint,
        uint16_t cluster_id, bool is_input);
```

Parameters

• zb - Zigbee stack structure

· endpoint - endpoint

- -
cluster_id - ID of cluster to be removed
-
is_input - true if input cluster, false if output cluster
Returns true on success, false otherwise.

### 7.1.15 ZbApsmeEndpointClusterPresent

Determines if a cluster is present on the specified endpoint.

Prototype

```bash
bool ZbApsameEndpointClusterPresent(struct ZigBeeT *zb, uint8_t endpoint,
        uint16_t cluster_id, bool is_input);
```

Parameters

• zb - Zigbee stack structure

· endpoint - endpoint

cluster_id - ID of cluster to be checked

is_input - true if input cluster, false if output cluster

Returns true on success, false otherwise.

### 7.1.16 ZbApsmeAddKeyReq

Implements APSME-ADD-KEY.request.

Prototype

```bash
void ZbApsameAddKeyReq(struct ZigBeeT *zb, ZbApsameAddKeyReqT *req,
    ZbApsameAddKeyConfT *conf);
```

Parameters

• zb - Zigbee stack structure

• req - APSME-ADD-KEY.request

• conf - APSME-ADD-KEY.confirm

### 7.1.17 ZbApsmeGetKeyReq

Implements APSME-GET-KEY.request.

Prototype

AN5500·Rev1

page 33/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_034_figure_000.png)

AN5500 APSME

```bash
void ZbApsmeGetKeyReq(struct ZigBeeT *zb, ZbApsmeGetKeyReqT *req,
    ZbApsmeGetKeyConfT *conf);
```

Parameters

- • zb – Zigbee stack structure
• req – APSME-GET-KEY.request
• conf – APSME-GET-KEY.confirm
### 7.1.18 ZbApsmeRemoveKeyReq

Implements APSME-REMOVE-KEY.request.

Prototype

```bash
void ZbApsmeRemoveKeyReq(struct ZigBeeT *zb, ZbApsmeRemoveKeyReqT *req,
    ZbApsmeRemoveKeyConfT *conf);
```

Parameters

- • zb – Zigbee stack structure
• req – APSME-REMOVE-KEY.request
### 7.1.19 ZbApsmeConfirmKeyReq

Implements APSME-CONFIRM-KEY.request.

Prototype

```bash
void ZbApsmeConfirmKeyReq(struct ZigBeeT *zb, ZbApsmeConfirmKeyReqT *req);
```

Parameters

- • zb – Zigbee stack structure
• req – APSME-CONFIRM-KEY.request
For more information, refer to section 4.4.9.1 of [R1]].

### 7.1.20 ZbApsmeRemoveDeviceReq

Implements the APSME-REMOVE-DEVICE.request.

Prototype

```bash
void ZbApsmeRemoveDeviceReq(struct ZigBeeT *zb, ZbApsmeRemoveDeviceReqT *req);
```

Parameters

- • zb – Zigbee stack structure
• req – APSME-REMOVE-DEVICE.request
For more information, refer to section 4.4.4.1 of [R1].

### 7.1.21 ZbApsmeRequestKeyReq

Implements APSME-REQUEST-KEY.request.

Prototype

```bash
enum ZbStatusCodeT ZbApsmeRequestKeyReq(struct ZigBeeT *zb, ZbApsmeRequestKeyReqT *req);
```

Parameters

- • zb – Zigbee stack structure
• req – APSME-REQUEST-KEY.request
Returns status.

For more information, refer to section 4.4.5.1 of [R1]].

### 7.1.22 ZbApsmeSwitchKeyReq

Implements APSME-SWITCH-KEY.request.

AN5500·Rev1

page 34/83

---

Σ

AN5500 APSDE

Prototype

```bash
void ZbApsmeSwitchKeyReq(struct ZigBeeT *zb, ZbApsmeSwitchKeyReqT *req);
```

Parameters

- • zb – Zigbee stack structure
• req – APSME-SWITCH-KEY.request
### 7.1.23 ZbApsmeTransportKeyReq

Implements APSME-TRANSPORT-KEY.request.

Prototype

```bash
void ZbApsmeTransportKeyReq(struct ZigBeeT *zb, ZbApsmeTransportKeyReqT *req);
```

Parameters

- • zb – Zigbee stack structure
• req – APSME-TRANSPORT-KEY.request
For more information, refer to section 4.4.2.1 of [R1].

### 7.1.24 ZbApsmeUpdateDeviceReq

Implements APSME-UPDATE-DEVICE.request.

Prototype

```bash
enum ZbSecHdrKeyIdT
    ZbApsmeUpdateDeviceReq(struct ZigBeeT *zb, ZbApsmeUpdateDeviceReqT *req);
```

Parameters

- • zb – Zigbee stack structure
• req – APSME-UPDATE-DEVICE.request
Returns the security used to send update device.
For more information, refer to section 4.4.3.1 of [R1].
### 7.1.25 ZbApsmeVerifyKeyReq

Implements the APSME-VERIFY-KEY.request.

Prototype

```bash
void ZbApsmeVerifyKeyReq(struct ZigBeeT *zb, ZbApsmeVerifyKeyReqT *req);
```

Parameters

- • zb – Zigbee stack structure
• req – APSME-VERIFY-KEY.request
For more information, refer to section 4.4.7.1 of [R1].

### 7.2 APSDE

### 7.2.1 ZbApsdeDataReqCallback

Sends an APSDE-DATA.request If the packet is queued, ZB_STATUS_SUCCESS is returned. Otherwise, an error status is returned.

Prototype

```bash
enum ZbStatusCodeT ZbApsdeDataReqCallback(struct ZigBeeT *zb, struct ZbApsdeDataReqT *req,
void (*callback)(struct ZbApsdeDataConfT *conf, void *arg), void *arg);
```

Parameters

- • zb-Zigbee instance
AN5500·Rev1

page 35/83

---

Σ

AN5500 Utility

• Req - APSDE-DATA.request data structure

- -
callback – Application callback function to call for APSDE-DATA.confirm. May be set to NULL.
-
arg – Application callback argument, which is passed to callback()
Returns the Zigbee status code

### 7.3 Utility

### 7.3.1 ZbApsAddrIsBcast

Checks if the address is set to broadcast.

Prototype

```bash
bool ZbApsAddrIsBcast(struct ZbApsAddrT *addr); ________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________
```

Parameters

- • addr - address
Returns true if address is set to broadcast, false otherwise.

### 7.3.2 ZbApsAddrIsLocal

Checks if the given address is that of the provided Zigbee stack structure.

Prototype

```bash
bool ZbApsAddrIsLocal(struct ZigBeeT *zb, struct ZbApsAddrT *addr);
```

Parameters

- • zb – Zigbee stack structure
• addr – address to check
Returns true if address is local, false otherwise.

### 7.3.3 ZbApsCommandSecurityCheck

Checks if an incoming command has the appropriate security level.

Prototype

```bash
bool ZbApsCommandSecurityCheck(struct ZigBeeT *zb, enum ZbApsCmdIdT cmdId,
        uint64_t srcExtAddr, enum ZbSecEncryptT encryptKeyType);
```

Parameters

- • zb – Zigbee stack structure
• cmdld – command ID
• srcExtAddr – source extended address
• encryptKeyType – key type
Returns true if the command is allowed, false otherwise.

For more information, refer to table 4-6 in [R1].

### 7.3.4 ZbApsBindTblNumEntries

Retrieves the number of entries in the binding table.

Prototype

```bash
uint8_t ZbApsBindTblNumEntries(struct ZigBeeT *zb); ______________________________________________________________________________________________
```

Parameters

- • zb - Zigbee stack structure
Returns number of entries.

AN5500·Rev1

page 36/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_037_figure_000.png)

AN5500 Utility

### 7.3.5 ZbApsEndpointExists

Determines if the provided endpoint exists in the stack. The endpoint was previously created by the application.


Prototype


1

```bash
bool ZbApsEndpointExists(struct ZigBeeT *zb, uint8_t endpoint);________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________
```

Parameters

- • zb – Zigbee stack structure
• endpoint – endpoint
Returns true if endpoint is found, false otherwise.

### 7.3.6 ZbApsEndpointProfile

Retrieves the profile ID of an endpoint.

Prototype

```bash
uint16_t ZbApsEndpointProfile(struct ZigBeeT *zb, uint8_t endpoint);
```

Parameters

- • zb – Zigbee stack structure
• endpoint – endpoint
Returns profile ID, or ZCL_PROFILE_WILDCARD (0xffff) on error.

For more information, refer to section 2.6.1.1 of [R3].

### 7.3.7 ZbApsFilterEndpointAdd

Creates an APS indication filter for a specific endpoint, with no specific cluster being filtered.

Prototype

```bash
struct ZbApsFilterT * ZbApsFilterEndpointAdd(struct ZigBeeT *zb, uint8_t endpoint, uint16_t
profileId, int (*callback)(struct ZbApsdeDataIndT *dataInd, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee instance
• endpoint – Endpoint Id to match with incoming packets
• profileId – Profile Id to match with incoming packets
• callback – APSDE-DATA.indication callback if the filter matches the incoming packet
• arg – Application callback argument, which is passed to callback()
### 7.3.8 ZbApsFilterClusterAdd

Creates an APSDE-DATA.indication filter for a specific endpoint, with no specific cluster being filtered. For any incoming APS data packets that match this filter, the provided 'callback' function is called.

Prototype

```bash
struct ZbApsFilterT * ZbApsFilterClusterAdd(struct ZigBeeT *zb, uint8_t endpoint, uint16_t
clusterId, uint16_t profileId, void (*callback)(ZbApsdeDataIndT *dataInd, void *cb_arg),
void *argl;
```

Parameters

- •
Zb - Zigbee instance
•
endpoint - Endpoint Id to match with incoming packets.
•
profileId - Profile Id to match with incoming packets.
•
Callback - APSDE-DATA.indication callback if the filter matches the incoming packet.
•
Arg - Application callback argument, which is passed to callback().
### 7.3.9 ZbApsFilterEndpointFree

Removes a filter created by ZbApsFilterEndpointAdd or ZbApsFilterClusterAdd.

AN5500·Rev1

page 37/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_038_figure_000.png)

AN5500 Utility

Prototype

```bash
void ZbApsFilterEndpointRemove(struct ZigBeeT *zb, struct ZbApsFilterT *filter);
```

Parameters

- • zb – Zigbee instance
• filter – Filter to remove
### 7.3.10 ZbApsGroupsGetCapacity

Retrieves the number of free entries in the group table.

Prototype

```bash
uint8_t ZbApsGroupsGetCapacity(struct ZigBeeT *zb);
```

Parameters

- • zb - Zigbee stack structure
Returns the number of free entries in the group table.

For more information, refer to section 2.2.8.3.1 of [R1].

### 7.3.11 ZbApsGroupsGetMembership

Returns all group addresses on this endpoint.

Prototype

```bash
uint8_t ZbApsGroupsGetMembership(struct ZigBeeT *zb, uint8_t endpoint,
     uint16_t *group_list, uint8_t max_len);
```

Parameters

- • zb – Zigbee stack structure
• endpoint – endpoint
• group_list – (OUT) list of groups on this endpoint
• max_len – maximum number of groups to be returned
Returns number of group addresses.

For more information, refer to section 2.2.8.3.1 of [R1].

### 7.3.12 ZbApsGroupIsMember

Checks if the local device is a member of a specified group.

Prototype

```bash
bool ZbApsGroupIsMember(struct ZigBeeT *zb, uint16_t groupAddr, uint8_t endpoint);
```

Parameters

- •
zb – Zigbee stack structure
•
groupAddr – group address
•
endpoint – may be ZB_ENDPOINT_BCAST if the user does not care about the endpoint
Returns true if device is a member, false otherwise.

### 7.3.13 ZbApsLinkKeyExists

Checks if a link key exists in the AIB.

Prototype

```bash
bool ZbApsLinkKeyExists(struct ZigBeeT *zb, uint64_t partner);______________________________________________________________________________
```

Parameters

- • zb – Zigbee stack structure
• partner – partner address
AN5500·Rev1

page 38/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_039_figure_000.png)

AN5500

Enumerations

Returns true if key exists, false otherwise.

For more information, refer to section 4.4.11 in [R1].

### 7.3.14 ZbApsLookupKey

Looks up an APS key pair descriptor from apsDeviceKeyPairSet AIB attribute.


Prototype

```bash
ZbApsmeKeyPairT * ZbApsLookupKey(struct ZigBeeT *zb, ZbApsmeKeyPairT *key,
    uint64_t addr, unsigned int *idx);
```

Parameters

- •
zb – Zigbee stack structure
•
key – (OUT) key pair descriptor
•
addr – partner addresses
•
idx – (OUT) index value into device key pair set table for the APS key returned, if successful
Returns key pair on success, or NULL if no such entry is found.

For more information, refer to section 4.4.11 in [R1].

### 7.4 Enumerations

The following table lists the APSDE and interpnan addressing modes

Table 14. APSDE and interpan addressing modes

<table><tr><td>Code</td><td>Mode</td></tr><tr><td>ZB_APSDE_ADDRMODE_NOTPRESENT</td><td>Binding table addressing</td></tr><tr><td>ZB_APSDE_ADDRMODE_GROUP</td><td>Group addressing</td></tr><tr><td>ZB_APSDE_ADDRMODE_SHORT</td><td>Short addressing</td></tr><tr><td>ZB_APSDE_ADDRMODE_EXT</td><td>Extended addressing</td></tr><tr><td>ZB_APSDE_ADDRMODE_IPGROUP</td><td>InterPAN</td></tr></table>


### 7.5 APS structures

### 7.5.1 ZbApsAddrT

APS address information data structure.

Parameters

- •
enum ZbApsAddrModeT mode - Address mode (e.g. short, group, extended)

•
uint16_t endpoint - Destination endpoint.

•
If set to ZB_ENDPOINT_INTERPAN, then packet is sent as an InterPAN packet.

•
uint16_t panId - Destination PAN Id.

•
This is for InterPAN packets, when the endpoint == ZB_ENDPOINT_INTERPAN.

•
uint16_t nwkAddr - Destination network address when mode == ZB_APSDE_ADDRMODE_SHORT,
ZB_APSDE_ADDRMODE_GROUP or ZB_APSDE_ADDRMODE_IPGROUP.

•
uint64_t extAddr - Destination extended address when mode == ZB_APSDE_ADDRMODE_EXT.
### 7.5.2 ZbApsBufT

Buffer descriptor for vectored/scatter-gather API. Used when ZB_APSDE_DATAREQ_TXOPTIONS_VECTOR TX Options bit is set.

Parameters

- • const uint8_t *data
• unsigned int len
AN5500·Rev1

page 39/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_040_figure_000.png)

AN5500 APS structures

### 7.5.3 ZbApsdeDataConfT

APSDE-DATA.confirm data structure.

Parameters

- •
struct ZbApsAddrT dst - Destination address information of the APSDE-DATA.request

•
uint8_t srcEndpt - Source endpoint of the APSDE-DATA.request

•
uint32_t asduHandle - The optional handle Id from the APSDE-DATA.request

•
enum ZbStatusCodeT status - Zigbee Status Code
### 7.5.4 ZbApsdeDataIndT

- • APSDE-DATA.indication data structure. These messages are received from the stack after setting up the
proper message filter using ZbApsFilterEndpointAdd or ZbApsFilterClusterAdd.

• struct ZbApsAddrT dst - Destination address information of the incoming APS message.

• struct ZbApsAddrT src - Source address information of the incoming APS message.

• uint16_t profileId - The profile for which this frame is intended.

• uint16_t clusterId - The object for which this frame is intended.

• uint8_t *asdu - The set of octets comprising the ASDU that is received.

• uint16_t asduLength - The number of octets comprising the ASDU.

• enum ZbStatusCodeT securityStatus - The security level used to encrypt the incoming frame. One of:
ZB_APS_STATUS_UNSECURED (no decryption necessary) ZB_APS_STATUS_SECURED_NWK_KEY
(decrypted with the Network Key) ZB_APS_STATUS_SECURED_LINK_KEY (decrypted with a Link Key)

• uint8_t linkQuality - The incoming Link Quality value, or set to 0 if not supported by lower layers.

• int8_t rssi - The incoming RSSI value, or set to PHY_RSSI_INVALID (-128) if not supported by lower layer

• uint16_t linkAddr - Exegin Addon for Inter-PAN portability.
### 7.5.5 ZbApsdeDataReqT

APSDE-DATA.request data structure

Parameters

- •
struct ZbApsAddrT dst - Destination address information, including address mode, address and endpoint.
•
uint16_t profileId - The profile for which this frame is intended.
•
uint16_t clusterId - The object for which this frame is intended.
•
uint16_t srcEndpt - The source endpoint.
•
const void *asdu - The set of octets comprising the ASDU to be transfered.
•
uint16_t asduLength - The number of octets comprising the ASDU.
•
uint32_t asduHandle - An optional handle Id to use in order to match up with the APSDE- DATA.confirm.
•
uint16_t txOptions - Transmit options bitmask (e.g. ZB_APSDE_DATAREQ_TXOPTIONS_SECURITY)
•
bool discoverRoute - If the user performs route discovery separately using ZbNlmeRouteDiscReq(), then he
can set discoverRoute to zero, decreasing the length of time an APS data request may take if there is a
problem sending the packet to the target.
•
uint8_t radius - Network radius. If 0, default value is used.
•
uint16_t aliasAddr - Requires ZB_APSDE_DATAREQ_TXOPTIONS_ALIAS to be enabled.
•
uint8_t aliasSeqnum - Requires ZB_APSDE_DATAREQ_TXOPTIONS_ALIAS to be enabled.
### 7.5.6 ZbApsmeAddKeyConfT

APSME-ADD-KEY.confirm - Exegin custom

Parameters

- • enum ZbStatusCodeT status
AN5500·Rev1

page 40/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_041_figure_000.png)

AN5500


NWK – Network layer services

8

## NWK - Network layer services

8.1

NLME

8.1.1

ZbNwkGet

Gets a NWK information base attribute.

Prototype

```bash
enum ZbStatusCodeT ZbNwkGet(struct ZigBeeT *zb, enum ZbNwkNibAttrIdT attrId,
        void *attrPtr, unsigned int attrSz);
```

Parameters

- • zb – Zigbee stack structure
• attrId – attribute ID to get
• attrPtr – (OUT) buffer to store the attribute
• attrSz – size of the attribute
8.1.2 ZbNwkSet

Sets a NWK information base attribute.

Prototype

```bash
enum ZbStatusCodeT ZbNwkSet(struct ZigBeeT *zb, enum ZbNwkNibAttrIdT attrId,
        void *attrPtr, unsigned int attrSz);
```

Parameters

- • zb – Zigbee stack structure
• attrId – attribute ID to set
• attrPtr – pointer to the attribute
• attrSz – size of the attribute
Returns the status.

8.1.3 ZbNlmePermitJoinReq

Implements NLME-PERMIT-JOIN.request.

Prototype

```bash
void ZbNlmePermitJoinReq(struct ZigBeeT *zb, ZbNlmePermitJoinReqT *permitReq,
    ZbNlmePermitJoinConfT *permitConf);
```

Parameters

- • zb – Zigbee stack structure
• permitReq – NLME-PERMIT-JOIN.request
• permitConf – NLME-PERMIT-JOIN.confirm
For more information, refer to section 3.2.2.7 of [R1].

8.1.4

ZbNlmeJoiningPolicyGet

Gets a network's joining policy.

Prototype

```bash
enum MpanJoinPolicyT ZbNlmeJoiningPolicyGet(struct ZigBeeT *zb); //
```

Parameters

- • zb - Zigbee stack structure
Returns the join policy as an enumeration.

AN5500·Rev1

page 41/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_042_figure_000.png)

AN5500 NLME

For more information, refer to Table 2-143 in [R1].

### 8.1.5 ZbNlmeJoiningPolicyConfigure

Configures the joining policy and IEEE joining list. Must only be called by the coordinator application. The router and end devices applications must not call this, but rather obtain these parameters from the coordinator through ZDP commands.

Prototype

```bash
bool ZbNlmeJoiningPolicyConfigure(struct ZigBeeT *zb, enum WpanJoinPolicyT policy,
        uint64_t *extAddrList, unsigned int numExtAddr, uint8_t *updateIdOverride);
```

Parameters

- • zb – Zigbee stack structure
• policy – joining policy to set
• extAddrList – IEEE List to append (duplicates are ignored)
• numExtAddr – number of IEEE List entries to append
• updateIdOverride – update Id to use rather than incrementing it on policy or IEEE List change. The user may
not want to increment the updatedd if he is appending IEEE List entries from multiple ZDP responses.
Returns true on success, failure otherwise.

For more information, refer to section 2.4.4.4.11 of [R1].

### 8.1.6 ZbNlmeleeeJoiningListClear

Clears the IEEE Joining List.

Prototype

```bash
void ZbNlmeIeeeJoiningListClear(struct ZigBeeT *zb);=============================================================================
```

Parameters

- • zb - Zigbee stack structure
### 8.1.7 ZbNlmeleeeJoiningListRemove

Removes an extended address from the IEEE Joining List.

Prototype

```bash
bool ZbNlmeIeeeJoiningListRemove(struct ZigBeeT *zb, uint64_t extAddr);
```

Parameters

- • zb – Zigbee stack structure
• extAddr – extended address to remove
Returns true on success, false otherwise.

### 8.1.8 ZbNlmeLeaveReq

Implements NLME-LEAVE.request.

Prototype

```bash
enum ZbStatusCodeT ZbNlmeLeaveReq(struct ZigBeeT *zb, ZbNlmeLeaveReqT *leaveReqPtr,
    void (*callback){ZbNlmeLeaveConfT *leaveConfPtr, void *arg}, void *cbarg};
```

Parameters

- • zb – Zigbee stack structure
• leaveReqPtr – NLME-LEAVE.request
• leaveConfPtr – NLME-LEAVE.confirm
Returns the status.

For more information, refer to section 3.2.2.18 of [R1].

AN5500·Rev1

page 42/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_043_figure_000.png)

AN5500 NLME

### 8.1.9 ZbNlmeRouteDiscReq

Implements NLME-ROUTE-DISCOVERY.request.

Prototype

```bash
enum ZbStatusCodeT ZbNlmeRouteDiscReq(struct ZigBeeT *zb, ZbNlmeRouteDiscReqT
*routeDiscReqPtr,
        void (*callback){ZbNlmeRouteDiscConfT *discConf, void *cbarg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• routeDiscReqPtr – NLME-ROUTE-DISCOVERY.request
• routeDiscConfPtr – NLME-ROUTE-DISCOVERY.confirm
Returns the status.

For more information, refer to section 3.2.2.33 of [R1].

### 8.1.10 ZbNlmeSetInterface

Implements NLME-SET-INTERFACE.request.

Prototype

```bash
void ZbNlmeSetInterface(struct ZigBeeT *zb, ZbNlmeSetInterfaceReqT *req,
    ZbNlmeSetInterfaceConfT *conf);
```

Parameters

- • zb – Zigbee stack structure
• req – NLME-SET-INTERFACE.request
• conf – NLME-SET-INTERFACE.confirm
For more information, refer to section 3.2.2.35 of [R1].

### 8.1.11 ZbNlmeGetInterface

Implements NLME-SET-INTERFACE.request.

Prototype

```bash
void ZbNlmeGetInterface(struct ZigBeeT *zb, ZbNlmeGetInterfaceReqT *req,
    ZbNlmeGetInterfaceConfT *conf);
```

Parameters

- • zb – Zigbee stack structure
• req – NLME-GET-INTERFACE.request
• conf – NLME-GET-INTERFACE.confirm
For more information, refer to section 3.2.2.37 of [R1].

### 8.1.12 ZbNlmeGetReq

Performs NLME-GET request to read NWK IB attributes.

Prototype

```bash
void ZbNlmeGetReq(struct ZigBeeT *zb, ZbNlmeGetReqT *getReqPtr, ZbNlmeGetConfT *getConfPtr);
```

Parameters

- • zb – Zigbee stack structure
• getReqPtr – NLME-GET.request
• getConfPtr – NLME-GET.confirm
### 8.1.13 ZbNlmeSetReq

Performs NLME-SET request to write NWK IB attributes.

Prototype

AN5500·Rev1

page 43/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_044_figure_000.png)

AN5500 NLME

```bash
void ZbNlmeSetReq(struct ZigBeeT *zb, ZbNlmeSetReqT *setReqPtr, ZbNlmeSetConfT *setConfPtr);
```

Parameters

- • zb – Zigbee stack structure
• setReqPtr – NLME-SET.request
• setConfPtr – NLME-SET.confirm
### 8.1.14 ZbNlmeResetReq

Performs an NLME-RESET.request/confirm to reset the NWK attributes to defaults.

Prototype

```bash
void ZbNlmeResetReq(struct ZigBeeT *zb, ZbNlmeResetReqT *resetReqPtr, ZbNlmeResetConfT
 *resetConfPtr);
```

Parameters

- • zb – Zigbee stack structure
• resetReqPtr – NLME-RESET.request struct
• resetConfPtr – NLME-RESET.confirm struct
### 8.1.15 ZbNlmeSyncReq

Performs an NLME-SYNC.request to poll the device's parent for data. The NLME-SYNC.confirm is received via the callback provided. Used by a sleepy device.

Prototype

```bash
enum ZbStatusCodeT ZbNlmeSyncReq(struct ZigBeeT *zb, ZbNlmeSyncReqT *syncReqPtr,
        void {*callback}(ZbNlmeSyncConfT *syncConfPtr, void *arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• syncReqPtr – NLME-SYNC.request
Returns the status code.

### 8.1.16 ZbNlmeNetDiscReq

NLME-NETWORK-DISCOVERY.request to perform a scan of the device's personal operating space to discover networks.

Prototype

```bash
enum ZbStatusCodeT ZbNlmeNetDiscReq(struct ZigBeeT *zb, ZbNlmeNetDiscReqT *req,
        void (*callback)(ZbNlmeNetDiscConfT *conf, void *cbargl, void *cbarg);
```

Parameters

- • zb – Zigbee stack structure
• req – NLME-NETWORK-DISCOVERY.request struct
• callback – this callback is called to deliver the NLME-NETWORK-DISCOVERY.confirm
Returns the status code.

### 8.1.17 ZbNlmeNetFormReq

NLME-NETWORK-FORMATION.request for the device starts a new Zigbee network with itself as the coordinator and subsequently makes changes to its superframe configuration.

Prototype

```bash
enum ZbStatusCodeT ZbNlmeNetFormReq(struct ZigBeeT *zb, ZbNlmeNetFormReqT *req,
    void (*callback){ZbNlmeNetFormConfT *formConf, void *arg}, void *cbarg);
```

Parameters

- • zb - Zigbee stack structure
AN5500·Rev1

page 44/83

---

Σ

AN5500 NLME

- • req - NLME-NETWORK-FORMATION.request struct
Returns the status code.

### 8.1.18 ZbNlmeJoinReq

NLME-JOIN.request to join or rejoin a network, or to change the operating channel for the device while within an operating network.

Prototype

```bash
enum ZbStatusCodeT ZbNlmeJoinReq(struct ZigBeeT *zb, ZbNlmeJoinReqT *joinReqPtr,
        void {*callback}(ZbNlmeJoinConfT *joinConf, void *arg), void *cbarg);
```

Parameters

- • zb - Zigbee stack structure
Returns status code.

### 8.1.19 ZbNlmeDirectJoinReq

NLME-DIRECT-JOIN.request to directly join another device to its network.

Prototype

```bash
void ZbNlmeDirectJoinReq(struct ZigBeeT *zb, ZbNlmeDirectJoinReqT *directJoinReqPtr,
ZbNlmeDirectJoinConfT
         *directJoinConfPtr);
```

Parameters

- • zb – Zigbee stack structure
• directJoinReqPtr – NLME-DIRECT-JOIN.request
• directJoinConfPtr – NLME-DIRECT-JOIN.confirm
### 8.1.20 ZbNlmeStartRouterReq

NLME-START-ROUTER.request initiates the activities expected of a Zigbee router, including the routing of data frames, route discovery, and the accepting of requests to join the network from other devices.

Prototype

```bash
void ZbNlmeStartRouterReq(struct ZigBeeT *zb, ZbNlmeStartRouterReqT *req,
ZbNlmeStartRouterConfT *conf);
```

Parameters

- • zb – Zigbee stack structure
• req – NLME-START-ROUTER.request
• conf – NLME-START-ROUTER.confirm
### 8.1.21 ZbNlmeEdScanReq

NLME-ED-SCAN.request initiates an energy scan to evaluate channels in the local area.

Prototype

```bash
enum ZbStatusCodeT ZbNlmeEdScanReq(struct ZigBeeT *zb, ZbNlmeEdScanReqT *req,
        void (*callback)(ZbNlmeEdScanConfT *scanConf, void *arg), void *cbarg);
```

Parameters

- • zb – Zigbee stack structure
• req – NLME-ED-SCAN.request
Returns the status code.

AN5500·Rev1

page 45/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_046_figure_000.png)

AN5500 NLDE

### 8.2 NLDE

### 8.2.1 ZbNldeDataReqCallback

Performs the NLDE-DATA.request. The NLDE-DATA.confirm is returned asynchronously through the callback function provided.

Prototype

```bash
enum ZbStatusCodeT ZbNldeDataReqCallback(struct ZigBeeT *zb, ZbNldeDataReqT *req,
    void (*callback){ZbNldeDataConfT *dataConf, void *cb_arg}, void *arg};
```

Parameters

- • zb – Zigbee stack structure
• req – NLDE-DATA.request
• callback – function to call on completion
• arg – callback argument
Returns the status.

For more information, refer to section 3.2.1.1 of [R1].

### 8.3 Utility

### 8.3.1 ZbNwkSendEdkaReq

Starts the Zigbee end-device timeout keepalive.

Prototype

```bash
bool ZbNwkSendEdkaReq(struct ZigBeeT *zb);                                                        ______________________________
```

Parameters

- • zb – Zigbee stack structure

Returns true on success, false otherwise.

For more information, refer to section 3.6.10.3 of [R1].
### 8.3.2 ZbNwkFastPollRequest

Requests the fast polling at the network layer.

Prototype

```bash
bool ZbNwkFastPollRequest(struct ZigBeeT *zb);
```

Parameters

- • zb - Zigbee stack structure
Returns true on success, false otherwise.

### 8.3.3 ZbNwkFastPollRelease

Releases the fast polling from the network layer.

Prototype

```bash
void ZbNwkFastPollRelease{struct ZigBeeT *zb};
```

Parameters

- • zb - Zigbee stack structure
### 8.3.4 ZbNwkFastPollResourceCount

Retrieves the fast poll resource count.

Prototype

AN5500·Rev1

page 46/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_047_figure_000.png)

AN5500 Utility

```bash
unsigned int ZbNNkFastPollResourceCount(struct ZigBeeT *zb);
```

Parameters

- • zb - Zigbee stack structure
Returns the fast poll resource count.

### 8.3.5 ZbNwkGetParentExtAddr

Gets the parent's extended address.

Prototype

```bash
uint64_t ZbNwkGetParentExtAddr(struct ZigBeeT *zb);
```

Parameters

- • zb - Zigbee stack structure
Returns the parent's extended address, or 0 if not found.

### 8.3.6 ZbNwkGetParentShortAddr

Gets the parent's short address.

Prototype

```bash
uint16_t ZbNwkGetParentShortAddr(struct ZigBeeT *zb);
```

Parameters

- • zb - Zigbee stack structure
Returns the parent's short address, or ZB_NWK_ADDR_UNDEFINED if not found.

### 8.3.7 ZbNwkIeeeJoiningListEnabled

Checks if the IEEE joining list is enabled.

Prototype

```bash
bool ZbNwkIeeoJoiningListEnabled(struct ZigBeeT *zb);                                                     //
```

Parameters

- • zb - Zigbee stack structure
Returns true if IEEE joining list is enabled, false otherwise.

### 8.3.8 ZbNwkIfGetTxPower

Gets the TX power on an interface.

Prototype

```bash
bool ZbNwkIfGetTxPower(struct ZigBeeT *zb, const char *name, int8_t *tx_power)
```

Parameters

- • zb – Zigbee stack structure
• name – interface name
• tx_power – (OUT) TX power
Returns true on success, false otherwise.

### 8.3.9 ZbNwkIfSetTxPower

Sets the TX power on an interface.

Prototype

```bash
bool ZbNwkIfSetTxPower(struct ZigBeeT *zb, const char *name, int8_t tx_power);
```

Parameters

AN5500·Rev1

page 47/83

---

Σ

AN5500 Utility

- • zb – Zigbee stack structure
• name – interface name
• tx_power – TX power
Returns true on success, false otherwise.

### 8.3.10 ZbNwkIfToggleByName

Toggles an interface on and off.

Prototype

```bash
bool ZbNwkIfToggleByName(struct ZigBeeT *zb, const char *name, bool enable);
```

Parameters

- • zb – Zigbee stack structure
• name – interface name
• enable – true to enable, false to disable
Returns true on success, false otherwise.

### 8.3.11 ZbNwkGetSecMaterial

Gets a network security material set for a given sequence number.

Prototype

```bash
bool ZbNwkGetSecMaterial(struct ZigBeeT *zb, uint8_t keySeqno, ZbNwkSecMaterialT *material);
```

Parameters

- • zb – Zigbee stack structure
• keySeqno – network key sequence number
• material – security material
Returns true on success, false otherwise.

For more information, refer to section 4.2.1 of [R1].

### 8.3.12 ZbNwkSetFrameCounter

Inserts or updates a frame counter in a given material set. If srcAddr is 0, or our local extended address then this call updates the outgoing frame counter. Otherwise this call updates (or creates) an incoming frame counter.

This function compares the new frame counter against the existing one (if found). If the new value of the frame counter is stale then the update is rejected and this function returns false. Otherwise, the update always succeeds (with a possible LRU eviction if the table is full).

However, due to some known buggy devices, frame counter resets have been observed out in the wild.

Therefore, stale frame counters are accepted into the table subject to rate limiting and cooldown policies (controlled by the nwkFrameCounterCooldown NIB attribute).

Prototype

```bash
bool ZbNwkSetFrameCounter(struct ZigBeeT *zb, uint8_t keySeqno, uint64_t srcAddr,
        uint32_t newFrameCount);
```

Parameters

- • zb – Zigbee stack structure
• keySeqno – network key sequence number
• srcAddr – source extended address
• newFrameCount – new frame counter value
Returns true on success, false otherwise.

### 8.3.13 ZbNwkAddrStoreMap

The attempts to store an address pair in the neighbor table or address map. The address map is stored in only one of the tables, with priority given to the neighbor table.

AN5500·Rev1

page 48/83

---

Σ

AN5500 Utility

This function also checks the address pair for conflicts. If an address conflict is found, this function returns false. In all other cases, true is returned.

Prototype

```bash
bool ZbNwkAddrStoreMap(struct ZigBeeT *zb, uint16_t nwkAddr, uint64_t extAddr,
    bool resolve_conflict);
```

Parameters

- •
zb – Zigbee stack structure
•
nwkAddr – network address
•
extAddr – extended address
•
resolve_conflict – true if a potential address conflict must be resolved, false otherwise
Returns true on success, false otherwise.

For more information, refer to table 3-60 [R1].

### 8.3.14 ZbNwkAddrLookupNwk

Retrieves the network address that corresponds to the extended address.

Prototype

```bash
uint16_t ZbNwkAddrLookupNwk(struct ZigBeeT *zb, uint64_t extAddr);
```

Parameters

- • zb – Zigbee stack structure
• extAddr – extended address
Returns the network address that corresponds to the extended address if known, otherwise returns ZB_NWK_ADDR_UNDEFINED.

### 8.3.15 ZbNwkAddrLookupExt

Retrieves the extended address that corresponds to the network address if known.

```bash
uint64_t ZbNwkAddrLookupExt(struct ZigBeeT *zb, uint16_t nwkAddr);
```

Parameters

- • zb – Zigbee stack structure
• nwkAddr – network address
Returns the extended address that corresponds to the network address if known, otherwise returns 0.

### 8.3.16 ZbNwkToggleDutyCycle

Toggles duty cycle on and off.

Prototype

```bash
// bool ZbNwkToggleDutyCycle(struct ZigBeeT *zb, bool enable);
```

Parameters

- • zb – Zigbee stack structure
• enable – true to enable, false to disable
Returns true on success, false otherwise.

### 8.3.17 ZbNwkNeighborClearAll

Clears all entries of neighbor table, expect and/or children if specified.

Prototype

```bash
void ZbNwkNeighborClearAll(struct ZigBeeT *zb, bool keep_parent, bool keep_children);
```

AN5500·Rev1

page 49/83

---

Σ

AN5500 Utility

Parameters

- • zb – Zigbee stack structure
• keep_parent – true to keep parent and only reset its age, false otherwise
• keep_children – true to keep children, false otherwise
For more information, refer to section 3.6.1.5 in [R1].

### 8.3.18 ZbNwkCommissioningConfig

Configures the MAC interface to be able to send and receive commissioning InterPAN packets. This function must be called before the stack has been started (that is Zbstartup).

```bash
bool ZbNwkCommissioningConfig(struct ZigBeeT *zb, struct ZbNwkCommissioningInfo
 *commission_info);
```

Parameters

- • zb – Zigbee stack structure
• commission_info – Pointer to commissioning data structure
Returns true if configuration is successfully applied, false otherwise.

### 8.3.19 ZbExtendedAddress

Retrieves the extended address the zigbee stack is using.

Prototype

```bash
uint64_t ZbExtendedAddress(struct ZigBeeT *zb); ______________________________________________________________________________________
```

Parameters

- • zb – Zigbee stack structure
Returns extended address.
### 8.3.20 ZbShortAddress

Retrieves the network short address the Zigbee stack is using.

Prototype

```bash
uint16_t ZbShortAddress(struct ZigBeeT *zb); ______________________________________________________________________________________________
```

Parameters

- • zb - Zigbee stack structure
Returns network short address.

AN5500·Rev1

page 50/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_051_figure_000.png)

AN5500


ZDO - Zigbee device object

## 9 ZDO - Zigbee device object

### 9.1 Device discovery

### 9.1.1 ZbZdoNwkAddrReq

Gets a device's 16-bit short address if given an extended address. Note that this causes a broadcast message.

Prototype

```bash
enum ZbStatusCodeT ZbZdoNwkAddrReq(struct ZigBeeT *zb, ZbZdoNwkAddrReqT *req, void
[*callback)(ZbZdoNwkAddrRspT *rsp, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – NWK_Addr_req
• callback – function to call on completion
• arg – callback argument
Returns the status.

For more information, refer to table 3-60 in [R1].

### 9.1.2 ZbZdoleeeAddrReq

Gets a device's 64-bit extended address if given a short network address.

Prototype

```bash
enum ZbStatusCodeT ZbZdoIeeeAddrReq(struct ZigBeeT *zb, ZbZdoIeeeAddrReqT *req, void
[*callback)(ZbZdoIeeeAddrRspT *rsp, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – IEEE_Addr_req
• callback – function to call on completion
• arg – callback argument
For more information, refer to table 3-60 in [R1].

### 9.1.3 ZbZdoNodeDescReq

Retrieves a device's node descriptor.

Prototype

```bash
enum ZbStatusCodeT ZbZdoNodeDescReq(struct ZigBeeT *zb, ZbZdoNodeDescReqT *req, void
[*callback)(ZbZdoNodeDescRspT *rsp, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – Node_desc_req
• callback – function to call on completion
• arg – callback argument
Returns the status.

For more information, refer to section 2.4.3.1.3 of [R1].

### 9.1.4 ZbZdoPowerDescReq

Retrieves a device's power descriptor.

Prototype

AN5500·Rev1

page 51/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_052_figure_000.png)

AN5500 Device discovery

```bash
enum ZbStatusCodeT ZbZdoPowerDescReq(struct ZigBeeT *zb, ZbZdoPowerDescReqT *req, void
[*callback)(ZbZdoPowerDescRspT *rsp, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – Power_desc_req
• callback – function to call on completion
• arg – callback argument
Returns the status.

For more information, refer to section 2.4.3.1.4 of [R1].

### 9.1.5 ZbZdoSimpleDescReq

Retrieves a device's simple descriptor.

Prototype

```bash
enum ZbStatusCodeT ZbZdoSimpleDescReq(struct ZigBeeT *zb, ZbZdoSimpleDescReqT *req, void
[*callback)(ZbZdoSimpleDescRspT *rsp, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – Simple_desc_req
• callback – function to call on completion
• arg – callback argument
Returns the status.

For more information, refer to section 2.4.3.1.5 of [R1].

### 9.1.6 ZbZdoSetComplexDesc

Configures the local complex descriptor. The information from the structPtr parameter is copied to the stack instance.

Prototype

```bash
enum ZbStatusCodeT ZB_WARN_UNUSED ZbZdoSetComplexDesc(struct ZigBeeT *zb, ZbZdoComplexDescT
*structPtr);
```

Parameters

- • zb – Zigbee stack structure
• structPtr – Pointer to complex descriptor structure to copy
### 9.1.7 ZbZdoActiveEpReq

Retrieves a device's active endpoint list.

Prototype

```bash
enum ZbStatusCodeT ZbZdoActiveEpReq(struct ZigBeeT *zb, ZbZdoActiveEpReqT *req, void
[*callback)(ZbZdoActiveEpRspT *rsp, void *cb_arg),
```

Parameters

- • zb – Zigbee stack structure
• req – Active_ep_req
• callback – function to call on completion
• arg – callback argument
For more information, refer to section 2.4.3.1.6 of [R1].

AN5500·Rev1

page 52/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_053_figure_000.png)

AN5500 Device discovery

### 9.1.8 ZbZdoMatchDescReq

Retrieves a device's match descriptor.

Prototype

```bash
enum ZbStatusCodeT ZbZdoMatchDescReq(struct ZigBeeT *zb, ZbZdoMatchDescReqT *req, void
[*callback)(ZbZdoMatchDescRspT *rsp, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – Match_desc_req
• callback – function to call on completion
• arg – callback argument
Returns the status.

For more information, refer to section 2.4.3.1.7 of [R1].

### 9.1.9 ZbZdoMatchDescMulti

Sends a ZDO Match-Desc request and receive multiple responses. The responses, if any, are received by the callback. Each callback contains the result of a callback from a single device.

The callback is called each time a response is received. After a timeout period, the callback is called with a status of ZB_ZDP_STATUS_TIMEOUT to indicate the internal response filter is removed and any additional responses for this request are not processed.

Prototype

```bash
enum ZbStatusCodeT ZbZdoMatchDescMulti(struct ZigBeeT *zb, ZbZdoMatchDescReqT *req, void
[*callback)(ZbZdoMatchDescRspT *rsp, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – Match_desc_req
• callback – function to call on completion
• arg – callback argument
Returns the status.

### 9.1.10 ZbZdoDeviceAnnce

Sends a Device_annce message to the network.

Prototype

```bash
void ZbZdoDeviceAnnce(struct ZigBeeT *zb, ZbZdoDeviceAnnceT *deviceAnncePtr);
```

Parameters

- • zb – Zigbee stack structure
• deviceAnncePtr – pointer to Device_annce structure
For more information, refer to section 2.4.3.1.11 of [R1].

### 9.1.11 ZbZdoDeviceAnnceAlias

Sends a Device_annce message to the network using aliasing.

Used primarily for Green Power.

Prototype

```bash
void ZbZdoDeviceAnnceAlias(struct ZigBeeT *zb, ZbZdoDeviceAnnceT *deviceAnncePtr);
```

Parameters

- • zb – Zigbee stack structure
• deviceAnncePtr – pointer to Device_annce structure
AN5500·Rev1

page 53/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_054_figure_000.png)

AN5500 Binding

For more information on Device_annce, refer to section 2.4.3.1.11 of [R1].

### 9.1.12 ZbZdoDeviceAnnceFilterRegister

Registers a filter in the ZDO for the application to receive Device_Annce messages.


Prototype


1

```bash
struct ZbZdoDeviceAnnceFilterT * ZbZdoDeviceAnnceFilterRegister(struct ZigBeeT *zb,
        void (*callback)(struct ZigBeeT *zb, ZbZdoDeviceAnnceT *annce, uint8_t seqno});
```

Parameters

- • zb – Zigbee stack structure
• callback - callback function to call with Device_Annce messages
Returns pointer to filter structure.

### 9.1.13 ZbZdoDeviceAnnceFilterRemove

Removes a Device_annce filter description.

Prototype

```bash
void ZbZdoDeviceAnnceFilterRemove(struct ZigBeeT *zb,
        struct ZbZdoDeviceAnnceFilterT *handler);
```

Parameters

- • zb Zigbee stack structure
• handler Device_annce filter handler
For more information on Device_annce, refer to section 2.4.3.1.11 of [R1].

### 9.1.14 ZbZdoExtSimpleDescReq

Retrieves a device's extended simple descriptor.

Prototype

```bash
void ZbZdoExtSimpleDescReq(struct ZigBeeT *zb, ZbZdoExtSimpleDescReqT *req,
        void (*callback){ZbZdoExtSimpleDescRspT *rsp, void *cb_arg}, void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – Ext_simple_desc_req
• callback – function to call on completion
• arg – callback argument
For more information, refer to section 2.4.3.1.22 of [R1].

### 9.1.15 ZbZdoGetNextSeqNum

Returns and increments the next ZDO sequence number

Prototype

```bash
uint8_t ZbZdoGetNextSeqNum(struct ZigBeeT *zb);
```

Parameters

- • zb - Zigbee stack structure
Returns the ZDO sequence number.

### 9.2 Binding

### 9.2.1 ZbZdoBindReq

Performs a ZDO bind operation.

AN5500·Rev1

page 54/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_055_figure_000.png)

AN5500 Network management

Prototype

```bash
enum ZbStatusCodeT ZbZdoBindReq(struct ZigBeeT *zb, ZbZdoBindReqT *req, void (*callback)
(ZbZdoBindRspT *rsp, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – Bind_req
• callback – function to call on completion
• arg – callback argument
Returns the status.

For more information, refer to section 2.4.3.2.2 of [R1].

### 9.2.2 ZbZdoUnbindReq

Performs a ZDP unbind bind operation.

Prototype

```bash
enum ZbStatusCodeT ZbZdoUnbindReq(struct ZigBeeT *zb, ZbZdoBindReqT *reg, void (*callback)
(ZbZdoBindRspT *rsp, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – Unbind_req
• callback – function to call on completion
• arg – callback argument
Returns the status.

For more information, refer to section 2.4.3.2.3 of [R1].

### 9.3 Network management

### 9.3.1 ZbZdoLqiReq

Performs a Mgmt_Lqi_req command.

Prototype

```bash
enum ZbStatusCodeT ZbZdoLqiReq(struct ZigBeeT *zb, ZbZdoLqiReqT *req, void (*callback)
(ZbZdoLqiRspT *rsp, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – Mgmt_Lqi_req
• callback – function to call on completion
• arg – callback argument
Returns the status.

For more information, refer to section 2.4.3.3.2 of [R1].

### 9.3.2 ZbZdoRtgReq

Performs a Mgmt_Rtg_req command.

Prototype

```bash
enum ZbStatusCodeT ZbZdoRtgReq(struct ZigBeeT *zb, ZbZdoRtgReqT *req, void (*callback)
(ZbZdoRtgRspT *rsp, void *cb_arg), void *arg);
```

Parameters

- • zb - Zigbee stack structure
AN5500·Rev1

page 55/83

---

Σ

AN5500 Network management

- • req – Mgmt_Rtg_req
• callback – function to call on completion
• arg – callback argument
Returns the status.

For more information, refer to section 2.4.3.3.3 of [R1].

### 9.3.3 ZbZdoMgmtBindReq

Performs a Mgmt_Bind_req command.

Prototype

```bash
enum ZbStatusCodeT ZbZdoMgmtBindReq(struct ZigBeeT *zb, ZbZdoMgmtBindReqT *req, void (*callback)
(ZbZdoMgmtBindRspT *rsp, void *cb_argl, void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – Mgmt_bind_req
• callback – function to call on completion
• arg – callback argument
Returns the status.

For more information, refer to section 2.4.3.3.4 of [R1].

### 9.3.4 ZbZdoPermitJoinReq

Performs a Mgmt_permit_joining_req command.

Prototype

```bash
enum ZbStatusCodeT ZbZdoPermitJoinReq(struct ZigBeeT *zb, ZbZdoPermitJoinReqT *req,
    void (*callback)(ZbZdoPermitJoinRspT *rsp, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – Mgmt_permit_joining_req
• callback – function to call on completion
• arg – callback argument
Returns the status.

For more information, refer to section 2.4.3.3.7 of [R1].

### 9.3.5 ZbZdoNwkUpdateReq

Performs a Mgmt_Nwk_update_req command.

Prototype

```bash
enum ZbStatusCodeT ZbZdoNwkUpdateReq(struct ZigBeeT *zb, ZbZdoNwkUpdateReqT *req,
    void (*callback){ZbZdoNwkUpdateNotifyT *reqPtr, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – Mgmt_Nwk_update_req
• callback – function to call on completion
• arg – callback argument
For more information, refer to section 2.4.3.3.9 of [R1].

### 9.3.6 ZbZdoNwkEnhUpdateReq

Performs a Mgmt_Nwk_Enhanced_Update_req command.

Prototype

AN5500·Rev1

page 56/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_057_figure_000.png)

AN5500 Network management

```bash
enum ZbStatusCodeT ZbZdoNwkEnhUpdateReq(struct ZigBeeT *zb, struct ZbZdoNwkEnhUpdateReqT
*req,
        void (*callback)(ZbZdoNwkUpdateNotifyT *reqPtr, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – Mgmt_Nwk_Enhanced_Update_req
• callback – function to call on completion
• arg – callback argument
Returns the status.

For more information, refer to section 2.4.3.3.10 of [R1].

### 9.3.7 ZbZdoNwkUpdateNotify

Sends an unsolicited Mgmt_Nwk_Update_notify command to the network manager. Does not wait for any response.

Prototype

```bash
enum ZbStatusCodeT ZbZdoNwkUpdateNotify(struct ZigBeeT *zb, ZbZdoNwkUpdateNotifyT *reqPtr);
```

Parameters

- • zb – Zigbee stack structure
• reqPtr – Mgmt_Nwk_Update_notify
Returns the status.

For more information, refer to section 2.4.4.4.12 of [R1].

### 9.3.8 ZbZdoLeaveReq

Performs a Mgmt_leave_req command.

Prototype

```bash
enum ZbStatusCodeT ZbZdoLeaveReq(struct ZigBeeT *zb, ZbZdoLeaveReqT *req,
        void (*callback)(ZbZdoLeaveRspT *rsp, void *cb_arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – Mgmt_Leave_req
• callback – function to call on completion
• arg – callback argument
Returns the status.

For more information, refer to section 2.4.3.3.5 of [R1].

### 9.3.9 ZbZdoNwkleeeJoinListRsp

Sends an IEEE-Joining-List.response.

Prototype

```bash
enum ZbStatusCodeT ZbZdoNwkIeeeJoinListReq(struct ZigBeeT *zb, struct
ZbZdoNwkIeeeJoinListReqT *req,
        void (*callback)(struct ZbZdoNwkIeeeJoinListRspT *rsp, void *cb_arg), void *arg);
        unsigned int ZbZdoNwkIeeeJoinListRsp(struct ZigBeeT *zb, uint16_t dstNwkAddr,
        uint8_t startIndex, uint8_t seqnum, bool fromRequest);
```

Parameters

- • zb – Zigbee stack structure
• dstNwkAddr – destination network address
Returns the number of entries sent in response.

AN5500·Rev1

page 57/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_058_figure_000.png)

AN5500 Network management

### 9.3.10 ZbZdoNwkleeeJoinListBcastAll

Sends an IEEE-Joining-List.response broadcast message for all entries in the IEEE join list.


Prototype


1

```bash
unsigned int ZbZdoNwkIeeeJoinListBcastAll(struct ZigBeeT *zb);
```

Parameters

- • zb – Zigbee stack structure

Returns the number of entries sent.

For more information, refer to section 2.4.4.4.11 of [R1].
AN5500·Rev1

page 58/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_059_figure_000.png)

AN5500 ZCL-Zigbee cluster library

## 10 ZCL-Zigbee cluster library

### 10.1 Endpoint Initialization

### 10.1.1 ZbZclAddEndpoint

Adds an endpoint with a basic server cluster allocated on it. Normally this is invoked at startup, however with ZSDK it is possible to add an endpoint at any time.

Prototype

```bash
void ZbZclAddEndpoint(struct ZigBeeT *zb, ZbApsameAddEndpointReqT *addReqPtr,
    ZbApsameAddEndpointConfT *addConfPtr);
```

Parameters

• zb - Zigbee stack structure

- - addReqPtr - addEndpoint request
- addConfPtr - addEndpoint confirm
### 10.1.2 ZbZclAddEndpointNoBasic

Adds an endpoint without a basic server cluster allocated on it. Normally this is invoked at startup, however with ZSDK it is possible to add an endpoint at any time.

Prototype

```bash
void ZbZclAddEndpointNoBasic(struct ZigBeeT *zb, ZbApsmeAddEndpointReqT *addReqPtr,
    ZbApsmeAddEndpointConfT *addConfPtr);
```

Parameters

- • zb – Zigbee stack structure
• addReqPtr – addEndpoint request
• addConfPtr – addEndpoint confirm
### 10.1.3 ZbZclRemoveEndpoint

Unregisters and cleans up an endpoint from the APS endpoint table. Typically, this is called when terminating an app. Also frees the basic cluster running on this endpoint.

The application is responsible for removing (and freeing) other clusters allocated for this endpoint.

Prototype

```bash
void ZbZclRemoveEndpoint(struct ZigBeeT *zb, ZbApsmeRemoveEndpointReqT *req,
    ZbApsmeRemoveEndpointConfT *conf);
```

Parameters

- • zb – Zigbee stack structure
• addReqPtr – removeEndpoint request
• addConfPtr – removeEndpoint confirm
### 10.2 Cluster initialization

### 10.2.1 ZbZclClusterAlloc

Allocates and initializes the cluster prior to use with the settings required for Zigbee 3. If different settings are needed (for example a different Profile ID) these can be reset later using convenience functions.

Prototype

```bash
struct ZbZclClusterT * ZbZclClusterAlloc(struct ZigBeeT *zb, unsigned int alloc_sz, enum
ZbZclClusterIdT cluster_id, uint8_t endpoint, enum ZbZclDirectionT direction};
```

Parameters

AN5500·Rev1

page 59/83

---

Σ

AN5500 Cluster initialization

- • zb – Zigbee stack structure
• alloc_sz – size of memory allocated. Must be at least size of (struct ZbZclClusterT). Can be larger to include
any cluster specific data.
### 10.2.2 ZbZclClusterInitCommandReq

Initializes a ZbZclCommandReqT command request struct with parameters from the cluster (for example: profile ID, cluster ID, source endpoint).

Prototype

```bash
void ZbZclClusterInitCommandReq(struct ZbZclClusterT *clusterPtr, ZbZclCommandReqT *cmdReq);
```

Parameters

- • clusterPtr – ZCL cluster structure
• cmdReq – command request
### 10.2.3 ZbZclClusterInitApsdeReq

Initializes a ZbApsdeDataReqT APS data request struct with parameters from the cluster (for example: profile ID, cluster ID, source endpoint).

Prototype

```bash
void ZbZclClusterInitApsdeReq(struct ZbZclClusterT *clusterPtr, ZbApsdeDataReqT *apsReq,
ZbApsdeDataIndT *dataIndPtr);
```

Parameters

- • clusterPtr – ZCL cluster structure
• dataIndPtr – source of originating command.
### 10.2.4 ZbZclClusterFree

Cleanup function to free an allocated cluster descriptor.

Prototype

```bash
void ZbZclClusterFree(struct ZbZclClusterT *clusterPtr);
```

Parameters

- • clusterPtr - ZCL cluster structure
### 10.2.5 ZbZclClusterEndpointRegister

Adds a cluster to its endpoint's cluster list.

Prototype

```bash
bool ZbZclClusterEndpointRegister(struct ZbZclClusterT *clusterPtr);                           #
```

Parameters

- • clusterPtr - ZCL Cluster structure
Returns true on success, failure otherwise.

### 10.2.6 ZbZclClusterEndpointRemove

Removes a cluster from its endpoint's cluster list.

Prototype

```bash
bool ZbZclClusterEndpointRemove(struct ZbZclClusterT *clusterPtr);
```

Parameters

- • clusterPtr - ZCL Cluster structure
Returns true on success, failure otherwise.

AN5500·Rev1

page 60/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_061_figure_000.png)

AN5500 Cluster configuration

### 10.2.7 ZbZclClusterBind

Binds the cluster structure to a particular endpoint, optional remote address, and sets up a packet filter to handle command reception.

Prototype

```bash
enum ZclStatusCodeT ZbZclClusterBind(struct ZbZclClusterT *clusterPtr,
        uint8_t endpoint, uint16_t profileId, enum ZbZclDirectionT direction);
```

Parameters

- • clusterPtr – ZCL cluster structure
• profileId – profile ID of clusterId
• direction – direction of cluster
Returns the ZCL Status Code.

### 10.3 Cluster configuration

### 10.3.1 ZbZcIClusterSetCallbackArg

Configures the application argument passed through the various callbacks to the application (such as custom attribute read/write).

Prototype

```bash
void ZbZclClusterSetCallbackArg(struct ZbZclClusterT *clusterPtr, void *app_cb_arg1;
```

Parameters

- • clusterPtr – ZCL cluster structure
• app_cb_arg – application callback argument
### 10.3.2 ZbZclClusterSetMfrCode

Sets the cluster manufacturer code.

Prototype

```bash
void ZbZclClusterSetMfrCode(struct ZbZclClusterT *clusterPtr, uint16_t mfrCode);
```

Parameters

- • clusterPtr – ZCL cluster structure
• mfrCode – manufacturer code
For more information, refer to section 2.3.3 of [R3].

### 10.3.3 ZbZclClusterSetProfileId

Sets the cluster profile ID.

Prototype

```bash
void ZbZclClusterSetProfileId(struct ZbZclClusterT *clusterPtr, uint16_t profileId);
```

Parameters

- • clusterPtr – ZCL cluster structure
• profileId – profile ID
For more information, refer to section 2.6.1.1 of [R3].

### 10.3.4 ZbZclClusterSetMinSecurity

Sets the cluster minimum security.

Prototype

AN5500·Rev1

page 61/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_062_figure_000.png)

AN5500 Cluster configuration

```bash
bool ZbZclClusterSetMinSecurity(struct ZbZclClusterT *clusterPtr,
        enum ZbStatusCodeT minSecurity);
```

Parameters

- •
clusterPtr – ZCL cluster structure

•
minSecurity – minimum security

–
ZB_APS_STATUS_UNSECURED – unsecured allowed (lowest level)
–
ZB_APS_STATUS_SECURED_NWK_KEY – must be at least NWK secured
–
ZB_APS_STATUS_SECURED_LINK_KEY – must be APS secured (highest level)
Returns true on success, false otherwise.

### 10.3.5 ZbZclClusterSetTxOptions

Sets the cluster TxOptions setting.

Prototype

```bash
void ZbZclClusterSetTxOptions(struct ZbZclClusterT *clusterPtr, uint16_t txOptions);
```

Parameters

- • clusterPtr – ZCL cluster structure
• txOptions – TxOptions setting
### 10.3.6 ZbZclClusterSetDiscoverRoute

Sets the cluster route discovery setting.

Prototype

```bash
void ZbZclClusterSetDiscoverRoute(struct ZbZclClusterT *clusterPtr,
    bool discoverRoute);
```

Parameters

- • clusterPtr – ZCL cluster structure
• discoverRoute – route discovery setting
### 10.3.7 ZbZclClusterSetRadius

Sets the cluster radius.

Note:

the default value of 0 means use the stack default which is correct for most applications.

Prototype

```bash
void ZbZclClusterSetRadius(struct ZbZclClusterT *clusterPtr, uint8_t radius);
```

Parameters

- • clusterPtr – ZCL cluster structure
• radius – radius
### 10.3.8 ZbZclClusterSetMaxAsduLength

Sets the cluster max ASDU length.

Warning: be careful changing this parameter, the default is correct for most applications.

Prototype

```bash
bool ZbZclClusterSetMaxAsduLength(struct ZbZclClusterT *clusterPtr,
        uint16_t maxAsduLength);
```

Parameters

- • clusterPtr – ZCL cluster structure
• maxAsduLength – max ASDU length
Returns true on success, false otherwise.

AN5500·Rev1

page 62/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_063_figure_000.png)

AN5500 Cluster configuration

### 10.3.9 ZbZcIClusterGetEndpoint

Gets the cluster's endpoint.

Prototype

```bash
uint8_t ZbZclClusterGetEndpoint(struct ZbZclClusterT *clusterPtr);
```

Parameters

- • clusterPtr - ZCL cluster structure
Returns the endpoint.

### 10.3.10 ZbZcIClusterGetClusterId

Gets the cluster's cluster ID.

Prototype

```bash
enum ZbZclClusterIdT ZbZclClusterGetClusterId(struct ZbZclClusterT *clusterPtr);
```

Parameters

- • clusterPtr - ZCL cluster structure
Returns the cluster ID.

### 10.3.11 ZbZclClusterGetProfileId

Gets the cluster's profile ID.

Prototype

```bash
uint16_t ZbZclClusterGetProfileId(struct ZbZclClusterT *clusterPtr); ______________________________________________________________________________________
```

Parameters

- • clusterPtr - ZCL cluster structure
Returns the profile ID.

### 10.3.12 ZbZclClusterGetTxOptions

Gets the cluster's TxOptions.

Prototype

```bash
uint16_t ZbZclClusterGetTxOptions(struct ZbZclClusterT *clusterPtr); ________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________
```

Parameters

- • clusterPtr - ZCL cluster structure
Returns the TxOptions.

### 10.3.13 ZbZcIClusterGetDirection

Gets the cluster's direction.

Prototype

```bash
enum ZbZclDirectionT ZbZclClusterGetDirection(struct ZbZclClusterT *clusterPtr);
```

Parameters

- • clusterPtr - ZCL cluster structure
Returns the direction.

### 10.3.14 ZbZcIClusterGetDirectionStr

Gets the cluster's direction as a string.

Prototype

AN5500·Rev1

page 63/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_064_figure_000.png)

AN5500 Cluster attributes

```bash
const char * ZbZclClusterGetDirectionStr(struct ZbZclClusterT *clusterPtr);
```

Parameters

- • clusterPtr - ZCL cluster structure
Returns the direction as a string.

### 10.3.15 ZbZclClusterGetRadius

Gets the cluster's radius.

Prototype

```bash
uint8_t ZbZclClusterGetRadius(struct ZbZclClusterT *clusterPtr);
```

Parameters

- • clusterPtr - ZCL cluster structure
Returns the radius.

### 10.3.16 ZbZclClusterGetMaxAsduLength

Gets the cluster's max ASDU length.

Prototype

```bash
unsigned int ZbZclClusterGetMaxAsduLength(struct ZbZclClusterT *clusterPtr);
```

Parameters

- • clusterPtr - ZCL cluster structure
Returns the max ASDU length.

### 10.4 Cluster attributes

### 10.4.1 ZbZclAttrIntegerRead

Reads an attribute of integer type.

Prototype

```bash
long long ZbZclAttrIntegerRead(struct ZbZclClusterT *clusterPtr,
        uint16_t attributeId, enum ZclDataTypeT *typePtr,
        enum ZclStatusCodeT *statusPtr);
```

Parameters

- • clusterPtr – ZCL cluster structure
• attributeId – ZCL attribute Identifier
• typePtr – (OUT) attribute data type
• statusPtr – (OUT) ZCL Status Code
Returns the attribute value.

For more information, refer to section 2.3.5 of [R3].

### 10.4.2 ZbZclAttrIntegerWrite

Writes an attribute of integer type.

Prototype

```bash
enum ZclStatusCodeT ZbZclAttrIntegerWrite(struct ZbZclClusterT *clusterPtr,
        uint16_t attributeId, long long value);
```

Parameters

- • clusterPtr – ZCL cluster structure
• attributeId – ZCL Attribute Identifier
AN5500·Rev1

page 64/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_065_figure_000.png)

AN5500 Cluster attributes

- • value - integer value (as unsigned 64-bit)
Returns the ZCL status code.

For more information, refer to section 2.3.5 of [R3].

### 10.4.3 ZbZclAttrIntegerIncrement

Increments an attribute of integer type by given value.

Prototype

```bash
enum ZclStatusCodeT ZbZclAttrIntegerIncrement(struct ZbZclClusterT *clusterPtr,
        uint16_t attributeId, long long value);
```

Parameters

- • clusterPtr – ZCL cluster structure
• attributeId – ZCL Attribute Identifier
• value – integer value (as signed 64-bit)
Returns the ZCL status code.

### 10.4.4 ZbZclAttrEuiRead

Reads an attribute of EUI type.

Prototype

```bash
uint64_t ZbZclAttrEuiRead(struct ZbZclClusterT *clusterPtr, uint16_t attributeId,
     enum ZclStatusCodeT *statusPtr};
```

Parameters

- • clusterPtr – ZCL cluster structure
• attributeId – ZCL Attribute Identifier
• statusPtr – (OUT) ZCL Status Code
Returns the attribute value.

For more information, refer to section 2.3.5 of [R3].

### 10.4.5 ZbZclAttrEuiWrite

Writes an attribute of EUI type.

Prototype

```bash
enum ZclStatusCodeT ZbZclAttrEuiWrite(struct ZbZclClusterT *clusterPtr,
        uint16_t attributeId, uint64_t eui);
```

Parameters

- • clusterPtr – ZCL cluster structure
• attributeId – ZCL Attribute Identifier
• eui – EUI value (as unsigned 64-bit)
Returns the ZCL status code.

For more information, refer to section 2.3.5 of [R3].

### 10.4.6 ZbZclAttrStringWrite

Writes an attribute of string type.

Prototype

```bash
enum ZclStatusCodeT ZbZclAttrStringWrite(struct ZbZclClusterT *clusterPtr,
        uint16_t attributeId, const char *strPtr);
```

Parameters

- • clusterPtr - ZCL cluster structure
AN5500·Rev1

page 65/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_066_figure_000.png)

AN5500 Cluster commands

- • attributed – ZCL attribute Identifier
• strPtr – string pointer (NULL terminated ASCII/UTF-8)
Returns the ZCL status code.

For more information, refer to section 2.3.5 of [R3].

### 10.4.7 ZbZclReadReq

Performs a ZCL read for an attribute over the network and returns the response via a callback.

Prototype

```bash
void ZbZclReadReq(struct ZbZclClusterT *clusterPtr, ZbZclReadReqT *req, void (*callback)
(const ZbZclReadRspT *readRsp, void *cb_arg), void *arg);
```

Parameters

clusterPtr - ZCL cluster structure

- • req – attribute read request
• callback – function to call on completion
• arg – callback argument
For more information, refer to section 2.5.1 of [R3].

### 10.4.8 ZbZclDiscoverAttrReq

Discovers an attribute over the network and returns the response via a callback.

Prototype

```bash
void ZbZclDiscoverAttrReq(struct ZbZclClusterT *clusterPtr,
    ZbZclDiscoverAttrReqT *req,
        void (*callback)(const ZbZclDiscoverAttrRspT *rsp, void *cb_arg), void *arg);
```

Parameters

- • clusterPtr – ZCL cluster structure
• req – discover attribute request
• callback – function to call on completion
• arg – callback argument
For more information, refer to section 2.5.13 of [R3].

### 10.5 Cluster commands

### 10.5.1 ZbZclCommandReq

Issues a ZCL command, with the response returned via a callback function.

Prototype

```bash
void ZbZclCommandReq(struct ZigBeeT *zb, ZbZclCommandReqT *zclReq,
        void (*callback)(struct ZbZclCommandRspT *rsp, void *arg), void *arg);
```

Parameters

- • zb – Zigbee stack structure
• req – ZCL Command Request
• callback – function to call on completion
• arg – callback argument
For more information, refer to section 2.4 of [R3].

### 10.5.2 ZbZclClusterCommandReq

Issues a client command, with a callback on completion.

Prototype

AN5500·Rev1

page 66/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_067_figure_000.png)

AN5500

Built-in clusters

```bash
void ZbZclClusterCommandReq(struct ZbZclClusterT *clusterPtr,
        struct ZbZclClusterCommandReqT *req,
        void (*callback)(struct ZbZclCommandRspT *zcl_rsp, void *arg), void *arg);
```

Parameters

- • clusterPtr – ZCL cluster structure
• req – ZCL cluster command Request
• callback – function to call on completion
• arg – callback argument
### 10.5.3 ZbZclSendDefaultResponse

Sends a default response command.

Prototype

```bash
void ZbZclSendDefaultResponse(struct ZbZclClusterT *clusterPtr,
        ZbApsideDataIndT *dataIndPtr, struct ZbZclHeaderT *zclHdrPtr,
        enum ZclStatusCodeT status);
```

Parameters

- • clusterPtr – ZCL cluster structure
• dataIndPtr – source of originating command.
• zclHdrPtr – ZCL hHeader structure of the originating command
• status – ZCL status code to use in the Default Response
For more information, refer to section 2.5.12 of [R3].

### 10.6 Built-in clusters

### 10.6.1 ZCL device log (smart energy)

### 10.6.1.1 ZbZclDeviceLogEnable

Enables a ZCL device log.

Prototype

```bash
enum ZclStatusCodeT ZbZclClusterRegisterAlarmResetHandler(
        struct ZbZclClusterT *clusterPtr, ZbZclAlarmResetFuncT callback);
```

Parameters

- • clusterPtr – ZCL cluster structure
• callback – function to call on completion
### 10.6.1.2 ZbZclDeviceLogAdd

Adds a ZCL device log for a device.

Prototype

```bash
bool ZbZclDeviceLogAdd(struct ZigBeeT *zb, uint64_t ext_addr);                     //
```

Parameters

- • zb – Zigbee stack structure
• ext_addr – extebded address of device
Returns true on success, false otherwise.

### 10.6.1.3 ZbZclDeviceLogRemove

Removes a device's ZCL device log.

Prototype

AN5500·Rev1

page 67/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_068_figure_000.png)

AN5500 Utility

```bash
bool ZbZclDeviceLogRemove(struct ZigBeeT *zb, uint64_t ext_addr);
```

Parameters

- • zb – Zigbee stack structure
• ext_addr – extended address of device
Returns true on success, false otherwise.

### 10.6.1.4 ZbZclDeviceLogClear

Prototype

```bash
bool ZbZclDeviceLogClear{struct ZigBeeT *zb};
```

Parameters

- • zb - Zigbee stack structure
Returns true on success, false otherwise.

### 10.7 Utility

### 10.7.1 ZbZclParseHeader

Parses a ZCL header from a received frame.

Prototype

```bash
int ZbZclParseHeader(struct ZbZclHeaderT *zclHdrPtr, const uint8_t *buf,
        unsigned int len);
```

Parameters

- • zclHdrPtr – ZCL header structure
• buf – Packet buffer
• len – Packet length
Returns the length of the ZCL header, or <0 on error.

### 10.7.2 ZbZclPrependHeader

Builds and appends a ZCL header to the end of a buffer.

Prototype

```bash
int ZbZclPrependHeader(struct ZbZclHeaderT *zclHdrPtr, uint8_t *data,
    unsigned int len);
```

Parameters

- • zclHdrPtr – ZCL header structure
• data – (OUT) buffer
• len – Size of the buffer
Returns the length of data written, or <0 on error.

### 10.7.3 ZbZclAppendHeader

Builds and appends a ZCL header to the start of a buffer.

Prototype

```bash
int ZbZclAppendHeader(struct ZbZclHeaderT *zclHdrPtr, uint8_t *data,
    unsigned int max_len};
```

Parameters

- • zclHdrPtr – ZCL header structure
• data – (OUT) buffer
AN5500·Rev1

page 68/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_069_figure_000.png)

AN5500 Utility

- • len - Size of the buffer
Returns the length of data written, or <0 on error.

### 10.7.4 ZbZcIAppendReportConfig

Appends a reporting configuration record to the end of the provided buffer.


Prototype


1

```bash
int ZbZclAppendReportConfig(struct ZbZclReportConfigT *configPtr,
        uint8_t *payload, unsigned int max_len);
```

Parameters

- • configPtr – reporting configuration structure
• payload – (OUT) buffer
• max_len – size of the buffer
Returns the length of data written, or <0 on error.

### 10.7.5 ZbZclClusterInitApsdeReq

A helper function that initializes the APS data request with appropriate defaults using the provided cluster instance. The resulting APS data request must be used with that cluster.

Prototype

```bash
void ZbZclClusterInitApsdeReq(struct ZbZclClusterT *clusterPtr, ZbApsdeDataReqT *apsReq,
ZbApsdeDataIndT *dataIndPtr);
```

Parameters

- •
clusterPtr – ZCL cluster structure
•
apsReq – APS request to be initialized
•
dataIndPtr – APS data indication used to populate the APS data request
### 10.7.6 ZbZclClusterInitCommandReq

A helper function that initializes the cluster command request with appropriate defaults using the provided cluster instance. The resulting command request must be used with that cluster.

Prototype

```bash
void ZbZclClusterInitCommandReq(struct ZbZclClusterT *clusterPtr,
    ZbZclCommandReqT *cmdReq);
```

Parameters

- • clusterPtr – ZCL cluster structure
• cmdReq – command request
### 10.7.7 ZbZclClusterRegisterAlarmResetHandler

Registers a callback function which is invoked on receipt of a reset alarm command in order to reset the alarms on this specific cluster.

Prototype

```bash
enum ZclStatusCodeT ZbZclClusterRegisterAlarmResetHandler(
        struct ZbZclClusterT *clusterPtr, ZbZclAlarmResetFuncT callback);
```

Parameters

- • clusterPtr – ZCL cluster structure
• callback – function to call on completion
Returns the ZCL status code.

AN5500·Rev1

page 69/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_070_figure_000.png)

AN5500 Basic cluster

### 10.7.8 ZbZclClusterSendAlarm

Generates a ZCL alarm message using the cluster in which it is detected, making appear that it originates from the alarms cluster (on the same endpoint).

Prototype

```bash
void ZbZclClusterSendAlarm(struct ZbZclClusterT *clusterPtr,
    uint8_t src_endpoint, uint8_t alarm_code);
```

Parameters

- • clusterPtr – cluster where the condition is detected (not Alarms cluster)
• src_endpoint – source endpoint
• alarm_code – cluster specific alarm code
### 10.7.9 ZbZclGetNextSeqnum

Gets the next outgoing sequence number.

Prototype

```bash
uint8_t ZbZclGetNextSeqnum(void);
```

Returns the next sequence number.

### 10.8 Basic cluster

### 10.8.1 ZbZclBasicServerResetCmdConfig

Controls whether the basic server is allowed to process the ZCL_BASIC_RESET_FACTORY command

Prototype

```bash
void ZbZclBasicServerResetCmdConfig(struct ZigBeeT *zb, bool allow_reset);
```

Parameters

- • zb - Zigbee stack instance
• allow_reset – see description
### 10.8.2 ZbZclBasicWriteDirect

Writes to the basic server's local attributes (for example: ZCL_BASIC_ATTR_MFR_NAME)

Prototype

```bash
enum ZclStatusCodeT ZbZclBasicWriteDirect(struct ZigBeeT *zb, uint8_t endpoint, uint16_t
attributeId, const void *ptr, unsigned int len);
```

Parameters

- • zb – Zigbee stack structure
• endpoint – endpoint
• attributed – attribute ID
• ptr – pointer
• len – length
Returns the status.

### 10.8.3 ZbZclBasicPostAlarm

Posts an alarm code to the basic server cluster.

Prototype

```bash
bool ZbZclBasicPostAlarm(struct ZigBeeT *zb, uint8_t endpoint, uint8_t alarm_code); //
```

Parameters

AN5500·Rev1

page 70/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_071_figure_000.png)

AN5500 Basic cluster

- • zb – Zigbee stack structure
• endpoint – endpoint
• alarm_code – alarm code
Returns true on success, false otherwise.

### 10.8.4 ZbZclBasicServerDefaults

Configures the default ZCL basic server attribute values. The basic server is integral to the stack in order for the attribute values to be made "global" and shared between all basic server instances on all endpoints.

```bash
void ZbZclBasicServerDefaults (struct ZigBeeT *zb, const struct ZbZclBasicServerDefaults
*defaults)
```

Parameters

- • zb – Zigbee stack structure
• defaults – Pointer to the default configuration data structure
AN5500·Rev1

page 71/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_072_figure_000.png)

AN5500

## Revision history

Table 15. Document revision history

<table><tr><td>Date</td><td>Version</td><td></td><td>Changes</td></tr><tr><td>24-Jul-2020</td><td>1</td><td>Initial release.</td><td></td></tr></table>


AN5500·Rev1

page 72/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_073_figure_000.png)

AN5500 Contents

## Contents

1 General information......2 2 Reference documents......3 3 Preliminaries......4 3.1 Zigbee stack handle......4 3.2 Conventions........................................................4 3.3 Status codes......4 3.3.1 General status codes......4 3.3.2 ZDP status codes......4 3.3.3 APS status codes......5 3.3.4 NWK status codes......5 3.3.5 WPAN status codes......6 3.3.6 ZCL status codes......7 3.3.7 Trust center swap out status codes.......8 3.3.8 Key establishment status codes......8 3.4 Application callbacks ........................................................9 3.5 Application data structure paradigm......9 3.6 Timers.......10 3.6.1 ZbTimer......10 3.6.2 ZbTimerChangeCallback.......10 3.6.3 ZbTimerRunning......10 3.7 Uptime......11 3.7.1 ZbUptime......11 3.7.2 ZbTimeoutRemaining......11 3.8 Stack threads of execution.......11 3.8.1 Bare-metal......11 3.8.2 OS threading.......11 3.9 Packet and message filters......12 3.10 ZbMsgFilterRemove......13 4 Stack startup......14 4.1 Initialization......14

AN5500·Rev1

page 73/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_074_figure_000.png)

AN5500 Contents

4.1.1 MAC initialization......14 4.1.2 Zblnit........3 4.1.3 ZbMemConfig......14 4.1.4 ZbSetLogging......15 4.2.1 Network management.......15 4.2.1 ZbStartup......15 4.2.2 ZbStartupRejoin......16 4.2.3 ZbTrustCenterRejoin......17 4.2.4 ZbStartupTouchlinkTargetStop......17 4.2.5 ZbStartupFindBindStart.......17 4.2.6 ZbStartupFindBindStartEndpoint.......17 4.2.7 ZbStartupConfigGetProDefaults......17 4.2.8 ZbStartupConfigGetProSeDefaults......18 4.2.9 ZbStartupTosoStart......18 4.2.10 ZbStartupTosoAbort......18 4.2.11 ZbDestroy......18 4.2.12 ZbSeedRand........................................18 4.2.13 ZbChangeExtAddr......19 4.2.14 Reset......19 4.2.15 ZbGetLogging......19 4.3.1 Persistence......20 4.3.1 ZbPersistNotifyRegister......20 4.3.2 ZbPersistGet.......20 4.3.3 ZbStartupPersist......20 4.3.4 ZbLeaveReq......20 4.4.1 Enumerations......21 4.4.1 ZbStartType......21 4.5 Stack startup structures......21 4.5.1 ZbStartupCbkeT......21 4.5.2 ZbStartupT......21 4.5.2 ZbStartupT......21 5 1 Information bases......24 5.1 BDB functions......24

AN5500·Rev1

page 74/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_075_figure_000.png)

AN5500 Contents

5.2 APS functions......25 5.3 NWK functions......26 6 BDB – base device behavior......28 6.1 ZbBdbCommissionModeBitSupported......28 6.2 ZbBdbCommissionModeBitSet......28 6.3 ZbBdbCommissionModeBitClear......28 6.4 ZbBdbGetEndpointStatus......28 6.5 ZbBdbSetEndpointStatus......29 6.6 ZbBdbGetIndex......29 6.7 ZbBdbSetIndex......29 7 APS – Application services......30 7.1 APSME......30 7.1.1 ZbApsGet......30 7.1.2 ZbApsSet......30 7.1.3 ZbApsmeGetReq......30 7.1.4 ZbApsmeBitReq......30 7.1.5 ZbApsmeUnbindReq......31 7.1.7 ZbApsmeAddGroupReq......31 7.1.9 ZbApsmeRemoveGroupReq......32 7.1.10 ZbApsmeRemoveAllGroupsReq......32 7.1.11 ZbApsmeAddEndpoint......32 7.1.12 ZbApsmeEndpoint......32 7.1.13 ZbApsmeEndpointClusterListAppend......32 7.1.14 ZbApsmeEndpointClusterListRemove......33 7.1.15 ZbApsmeEndpointClusterPresent......33 7.1.16 ZbApsmeAddKeyReq......33 7.1.17 ZbApsmeGetKeyReq......33 7.1.18 ZbApsmeRemoveKeyReq......34 7.1.19 ZbApsmeConfirmKeyReq......34

AN5500·Rev1

page 75/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_076_figure_000.png)

AN5500 Contents

8 NWK – Network layer services......41

AN5500·Rev1

page 76/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_077_figure_000.png)

AN5500 Contents

8.1 NLME......41 8.1.1 ZbNwkGet........34 8.1.2 ZbNwkSet......................................................41 8.1.3 ZbNlmePermitJoinReq......41 8.1.4 ZbNlmeJoiningPolicyGet......................................................41 8.1.5 ZbNlmeJoiningPolicyConfigure......42 8.1.6 ZbNlmeleeoJoiningListClear......42 8.1.7 ZbNlmeleeoJoiningListRemove......42 8.1.8 ZbNlmeLeaveReq......................................42 8.1.9 ZbNlmeRouteDiscReq......43 8.1.10 ZbNlmeSetInterface......43 8.1.11 ZbNlmeGetInterface......43 8.1.12 ZbNlmeGetReq......43 8.1.13 ZbNlmeSetReq......43 8.1.14 ZbNlmeResetReq......44 8.1.15 ZbNlmeSyncReq.......44 8.1.16 ZbNlmeNetDiscReq......44 8.1.17 ZbNlmeNetFormReq......44 8.1.17 ZbNlmeJoinReq......45 8.1.18 ZbNlmeJoinReq......45 8.1.19 ZbNlmeDirectJoinReq......45 8.1.20 ZbNlmeStartRouterReq......45 8.1.21 ZbNlmeEdScanReq......45 8.2 NlDE......46 8.2.1 ZbNldeDataReqCallback......46 8.3 Utility.......46 8.3.1 ZbNwkSendEdkaReq......46 8.3.2 ZbNwkFastPollRequest.......46 8.3.3 ZbNwkFastPollRelease......46 8.3.4 ZbNwkFastPollResourceCount......46 8.3.4 ZbNwkGetParentExtAddr......47 8.3.6 ZbNwkGetParentShortAddr......47 8.3.7 ZbNwkIeeoJoiningListEnabled......47

AN5500·Rev1

page 77/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_078_figure_000.png)

AN5500 Contents

8.3.8 ZbNwkIfGetTxPower......47 8.3.9 ZbNwkIfSetTxPower......47 8.3.1 ZbNwkIfToggleByName.......48 8.3.11 ZbNwkGetSecMaterial......48 8.3.12 ZbNwkSetFrameCounter......48 8.3.13 ZbNwkAddrStoreMap......48 8.3.14 ZbNwkAddrLookupNwk.......49 8.3.15 ZbNwkAddrLookupExt......49 8.3.16 ZbNwkToggleDutyCycle......49 8.3.17 ZbNwkNeighborClearAll......49 8.3.18 ZbNwkCommissioningConfig......50 8.3.19 ZbExtendedAddress......50 8.3.20 ZbShortAddress......50 90 ZDObjectObject......51 9.1 ODevice discovery......51 9.1.1 ZbZdoNwkAddrReq.......51 9.1.2 ZbZdoIeeeAddrReq.......51 9.1.3 ZbZdoNodeDescReq......51 9.1.4 ZbZdoPowerDescReq.......51 9.1.5 ZbZdoSimpleDescReq......52 9.1.6 ZbZdoSetComplexDesc......52 9.1.7 ZbZdoActiveEpReq.......52 9.1.8 ZbZdoMatchDescReq.......53 9.1.9 ZbZdoMatchDescMulti......53 9.1.10 ZbZdoDeviceAnnce.......53 9.1.11 ZbZdoDeviceAnnceAlias.......53 9.1.12 ZbZdoDeviceAnnceFilterRegister......54 9.1.13 ZbZdoDeviceAnnceFilterRemove......54 9.1.14 ZbZdoExtSimpleDescReq.......54 9.1.15 ZbZdoGetNextSeqNum.......54 9.1.15 ZbZdoGetNextSeqNum.......54 9.2.1 Binding......54 9.2.1 ZbZdoBindReq......54

AN5500·Rev1

page 78/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_079_figure_000.png)

AN5500 Contents

9.2.2 ZbZdoUnbindReq......55 3.3 Network management.......55 9.3.1 ZbZdoLqiReq......55 9.3.2 ZbZdoRtgReq......55 9.3.3 ZbZdoMgmtBindReq.......56 9.3.4 ZbZdoPermitJoinReq.......56 9.3.5 ZbZdoNwkUpdateReq.......56 9.3.6 ZbZdoNwkEnhUpdateReq......56 9.3.7 ZbZdoNwkUpdateNotify......57 9.3.8 ZbZdoLeaveReq.......57 9.3.9 ZbZdoNwkIeeoJoinListRsp.......57 9.3.10 ZbZdoNwkIeeoJoinListBcastAll.......58

10 ZCL – Zigbee cluster library.......59

10.1 Endpoint Initialization.......59

10.1.1 ZbZcIAddEndpointNoBasic.......59

10.1.3 ZbZcIRemoveEndpoint ........................................59

10.2 Cluster initialization.......59

10.2.1 ZbZcIClusterAlloc......59

10.2.2 ZbZcIClusterInitCommandReq......60

10.2.3 ZbZcIClusterInitApsdeReq......60

10.2.4 ZbZcIClusterFree ........................................60

10.2.5 ZbZcIClusterEndpointRegister ........................................60

10.2.6 ZbZcIClusterEndpointRemove ........................................60

10.2.7 ZbZcIClusterBind ........................................61

10.3.4 Cluster configuration.......61

10.3.1 ZbZcIClusterSetCallbackArg.......61

10.3.2 ZbZcIClusterSetMfrCode.......61

10.3.3 ZbZcIClusterSetProfileId.......61

10.3.4 ZbZcIClusterSetMinSecurity.......61

10.3.5 ZbZcIClusterSetTxOptions ........................................62

10.3.6 ZbZcIClusterSetDiscoverRoute ........................................62

AN5500·Rev1

page 79/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_080_figure_000.png)

AN5500 Contents

10.3.7 ZbZcClusterSetRadius......62 10.3.8 ZbZcClusterSetMaxAsduLength.......62 10.3.9 ZbZcClusterGetEndpoint......63 10.3.10 ZbZcClusterGetClusterId......63 10.3.11 ZbZcClusterGetProfileId.......63 10.3.12 ZbZcClusterGetTxOptions......63 10.3.13 ZbZcClusterGetDirection......63 10.3.14 ZbZcClusterGetDirectionStr......63 10.3.15 ZbZcClusterGetRadius.......64 10.3.16 ZbZcClusterGetMaxAsduLength......64 10.4 Cluster attributes......64 10.4.1 ZbZcIAttrIntegerRead......64 10.4.2 ZbZcIAttrIntegerWrite......64 10.4.3 ZbZcIAttrIntegerIncrement.......65 10.4.4 ZbZcIAttrEuiRead......65 10.4.5 ZbZcIAttrEuiWrite......65 10.4.6 ZbZcIAttrStringWrite......65 10.4.7 ZbZcIReadReq......66 10.4.8 ZbZcIDiscoverAttrReq......66 10.5 Cluster commands......66 10.5.1 ZbZcICommandReq......66 10.5.2 ZbZcIClusterCommandReq......66 10.5.3 ZbZcISendDefaultResponse......67 10.6 Built-in clusters......67 10.6.1 ZCL device log (smart energy)......67 10.7 Utility.......68 10.7.1 ZbZcIParseHeader......68 10.7.2 ZbZcIPrependHeader......68 10.7.3 ZbZcIAppendHeader......68 10.7.4 ZbZcIAppendReportConfig......69 10.7.5 ZbZcIClusterInitApsdeReq......69 10.7.6 ZbZcIClusterInitCommandReq......69

AN5500·Rev1

page 80/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_081_figure_000.png)

AN5500 Contents

10.7.7 ZbZclClusterRegisterAlarmResetHandler ......................................69 10.7.8 ZbZclClusterSendAlarm ......................................................70 10.7.9 ZbZclGetNextSeqnum......................................................70 10.8 Basic cluster ......................................................................70 10.8.1 ZbZclBasicServerResetCmdConfig ......................................................70 10.8.2 ZbZclBasicWriteDirect ......................................................70 10.8.3 ZbZclBasicPostAlarm ......................................................70 10.8.4 ZbZclBasicServerDefaults ......................................................71 Revision history ......................................................................72 Contents ......................................................................73 List of tables ......................................................................82

AN5500·Rev1

page 81/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_082_figure_000.png)

AN5500 List of tables

## List of tables

Table 1. List of acronyms ................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................................

AN5500·Rev1

page 82/83

---

![Figure](figures/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics_page_083_figure_000.png)

AN5500

## IMPORTANT NOTICE - PLEASE READ CAREFULLY

STMicroelectronics NV and its subsidiaries ("ST") reserve the right to make changes, corrections, enhancements, modifications, and improvements to ST products and/or to this document at any time without notice. Purchasers should obtain the latest relevant information on ST products before placing orders. ST products are sold pursuant to ST's terms and conditions of sale in place at the time of order acknowledgement.

Purchasers are solely responsible for the choice, selection, and use of ST products and ST assumes no liability for application assistance or the design of Purchasers' products.

No license, express or implied, to any intellectual property right is granted by ST herein.

Resale of ST products with provisions different from the information set forth herein shall void any warranty granted by ST for such product.

ST and the ST logo are trademarks of ST. For additional information about ST trademarks, please refer to www.st.com/trademarks. All other product or service names are the property of their respective owners.

Information in this document supersedes and replaces information previously supplied in any prior versions of this document.

c 2020 STMicroelectronics - All rights reserved

AN5500·Rev1

page 83/83

