# Graph Report - doc  (2026-05-22)

## Corpus Check
- 6 files · ~49,291 words
- Verdict: corpus is large enough that graph structure adds value.

## Summary
- 117 nodes · 85 edges · 40 communities (11 shown, 29 thin omitted)
- Extraction: 75% EXTRACTED · 25% INFERRED · 0% AMBIGUOUS · INFERRED: 21 edges (avg confidence: 0.91)
- Token cost: 189,689 input · 8,000 output

## Community Hubs (Navigation)
- [[_COMMUNITY_NVM Write Path|NVM Write Path]]
- [[_COMMUNITY_Startup & Trust Center|Startup & Trust Center]]
- [[_COMMUNITY_Stack Init & Memory|Stack Init & Memory]]
- [[_COMMUNITY_ZCL Attribute Framework|ZCL Attribute Framework]]
- [[_COMMUNITY_Find-and-Bind Commissioning|Find-and-Bind Commissioning]]
- [[_COMMUNITY_Sleepy End Device|Sleepy End Device]]
- [[_COMMUNITY_Mfr-Specific Command Flow|Mfr-Specific Command Flow]]
- [[_COMMUNITY_Application Notes Index|Application Notes Index]]
- [[_COMMUNITY_Fast Poll & MAC Polling|Fast Poll & MAC Polling]]
- [[_COMMUNITY_Basic & Alarms Clusters|Basic & Alarms Clusters]]
- [[_COMMUNITY_ZDO Bind & Match|ZDO Bind & Match]]
- [[_COMMUNITY_ZCL Layer Architecture|ZCL Layer Architecture]]
- [[_COMMUNITY_NVM Read Path|NVM Read Path]]
- [[_COMMUNITY_EEPROM Emulation|EEPROM Emulation]]
- [[_COMMUNITY_Groups & Scenes|Groups & Scenes]]
- [[_COMMUNITY_Addressing & Write Helpers|Addressing & Write Helpers]]
- [[_COMMUNITY_APS Layer & Binding|APS Layer & Binding]]
- [[_COMMUNITY_BDB Layer Config|BDB Layer Config]]
- [[_COMMUNITY_NWK Layer|NWK Layer]]
- [[_COMMUNITY_Stack Timers|Stack Timers]]
- [[_COMMUNITY_Endpoint Registration|Endpoint Registration]]
- [[_COMMUNITY_OTA  FUOTA|OTA / FUOTA]]
- [[_COMMUNITY_Router & Distributed Net|Router & Distributed Net]]
- [[_COMMUNITY_Touchlink Commissioning|Touchlink Commissioning]]
- [[_COMMUNITY_End Device Keepalive|End Device Keepalive]]
- [[_COMMUNITY_NVM Erase|NVM Erase]]
- [[_COMMUNITY_NVM Config Macro|NVM Config Macro]]
- [[_COMMUNITY_NVM Base Address|NVM Base Address]]
- [[_COMMUNITY_Persist Max Alloc|Persist Max Alloc]]
- [[_COMMUNITY_Cold Start|Cold Start]]
- [[_COMMUNITY_ZCL ClientServer|ZCL Client/Server]]
- [[_COMMUNITY_Attr Integer Write|Attr Integer Write]]
- [[_COMMUNITY_CBKE Key Establishment|CBKE Key Establishment]]
- [[_COMMUNITY_Green Power Proxy|Green Power Proxy]]
- [[_COMMUNITY_PICS Conformance|PICS Conformance]]
- [[_COMMUNITY_Message Filter Registry|Message Filter Registry]]
- [[_COMMUNITY_APSME Endpoint Add|APSME Endpoint Add]]
- [[_COMMUNITY_Zigbee 802.15.4 Base|Zigbee 802.15.4 Base]]
- [[_COMMUNITY_FFD Firmware Binary|FFD Firmware Binary]]
- [[_COMMUNITY_BLEZigbee Concurrent|BLE/Zigbee Concurrent]]

## God Nodes (most connected - your core abstractions)
1. `struct ZbZclAttrT (attribute descriptor)` - 5 edges
2. `AN5500: ZSDK API implementation for Zigbee on STM32WB` - 5 edges
3. `Sleepy End Device (SED) Concept` - 5 edges
4. `ZbStartup` - 4 edges
5. `AN5506: Getting Started with Zigbee on STM32WB Series` - 4 edges
6. `Poll Control Cluster` - 4 edges
7. `AN5491: Creating manufacture specific clusters on STM32WB` - 3 edges
8. `Command End-to-End Walkthrough` - 3 edges
9. `Persistent Data Management` - 3 edges
10. `ZbPersistNotifyRegister` - 3 edges

## Surprising Connections (you probably didn't know these)
- `Zigbee End Device (ZED)` --semantically_similar_to--> `Sleepy End Device (SED) Concept`  [INFERRED] [semantically similar]
  doc/an5506/markdown/an5506-getting-started-with-zigbee-on-stm32wb-series-stmicroelectronics.md → doc/an5732/markdown/an5732-developing-zigbee-sleepy-end-devices-on-stm32wb-series-stmicroelectronics.md
- `struct ZbZclClusterT (generic cluster handle)` --shares_data_with--> `struct ZbZclAttrT (attribute descriptor)`  [INFERRED]
  doc/an5498/markdown/an5498-how-to-use-zigbee-clusters-templates-on-stm32wb-series-stmicroelectronics.md → doc/an5491/markdown/an5491-creating-manufacture-specific-clusters-on-stm32wb-series-stmicroelectronics.md
- `ZbWakeupCallbackConfig` --conceptually_related_to--> `Sleepy End Device (SED) Concept`  [INFERRED]
  doc/an5500/markdown/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics.md → doc/an5732/markdown/an5732-developing-zigbee-sleepy-end-devices-on-stm32wb-series-stmicroelectronics.md
- `Sleepy End Device (SED) Application` --conceptually_related_to--> `Sleepy End Device (SED) Concept`  [INFERRED]
  doc/an5506/markdown/an5506-getting-started-with-zigbee-on-stm32wb-series-stmicroelectronics.md → doc/an5732/markdown/an5732-developing-zigbee-sleepy-end-devices-on-stm32wb-series-stmicroelectronics.md
- `ZCL Cluster Architecture` --conceptually_related_to--> `ZCL Layer (Zigbee Cluster Library)`  [INFERRED]
  doc/an5491/markdown/an5491-creating-manufacture-specific-clusters-on-stm32wb-series-stmicroelectronics.md → doc/an5500/markdown/an5500-zsdk-api-implementation-for-zigbee-on-stm32wb-series-stmicroelectronics.md

## Hyperedges (group relationships)
- **NVM Persistence Save/Load Chain** — markdown_an5492_app_zigbee_persist_save, markdown_an5492_zbpersistget, markdown_an5492_app_zigbee_nvm_write, markdown_an5492_ee_writeel, markdown_an5492_hw_flash_write [INFERRED 0.85]
- **Zigbee Logical Device Roles** — markdown_an5506_coordinator, markdown_an5506_router, markdown_an5506_end_device, markdown_an5732_sleepy_end_device [EXTRACTED 1.00]
- **ZCL Cluster on Zigbee Stack Layers** — markdown_an5500_zcl_layer, markdown_an5500_aps_layer, markdown_an5500_nwk_layer, markdown_an5500_zdo_layer, markdown_an5500_bdb_layer [EXTRACTED 1.00]

## Communities (40 total, 29 thin omitted)

### Community 0 - "NVM Write Path"
Cohesion: 0.20
Nodes (11): APP_ZIGBEE_NVM_Write, APP_ZIGBEE_persist_save, EE_WriteEl, HW_FLASH_Write, Persistent Data Management, TLV Persistent Data Buffer Format, ZbPersistGet, ZbPersistNotifyRegister (+3 more)

### Community 1 - "Startup & Trust Center"
Cohesion: 0.20
Nodes (10): Warm Start (restored from NVM), ZbStartupPersist, Trust Center / TCSO, ZbStartType enum (Form/Join/Rejoin), ZbStartup, ZbStartupPersist (warm-start), Centralized Network, Zigbee Coordinator (ZC) (+2 more)

### Community 2 - "Stack Init & Memory"
Cohesion: 0.22
Nodes (9): APP_ZIGBEE_NVM_Init, EE_Init, HW_FLASH_Erase, ZbInit, ZbMemConfig, struct ZigBeeT (stack handle), app_zigbee.c (Application Module), M4/M0 Dual-Core Split (IPCC) (+1 more)

### Community 3 - "ZCL Attribute Framework"
Cohesion: 0.25
Nodes (8): Attribute Read/Write Callback Pattern, ZbZclAttrAppendList, struct ZbZclAttrT (attribute descriptor), ZbZclReadReq, ZCL_ATTR_FLAG_CB_READ / CB_WRITE, ZCL_ATTR_FLAG_PERSISTABLE, OnOff Cluster Template, struct ZbZclClusterT (generic cluster handle)

### Community 4 - "Find-and-Bind Commissioning"
Cohesion: 0.25
Nodes (8): Find and Bind (BDB), Identify Cluster, ZbStartupFindBindStart, BDB_COMMISSION_MODE_FIND_BIND, struct ZbStartupT, Poll Control Cluster, zcl_poll_server_alloc, zcl_poll_server_send_checkin

### Community 5 - "Sleepy End Device"
Cohesion: 0.29
Nodes (7): ZbWakeupCallbackConfig, Zigbee End Device (ZED), stm32wb5x_ZigBee_RFD_fw.bin (Reduced Function Device), Sleepy End Device (SED) Application, Parent Indirect Message Queue, RxOnWhenIdle (capability flag), Sleepy End Device (SED) Concept

### Community 6 - "Mfr-Specific Command Flow"
Cohesion: 0.33
Nodes (6): Command End-to-End Walkthrough, ZCL Default Response Mechanism, ZbZclCalClientCommandGetCalReq, ZbZclCalServerAlloc, ZCL_STATUS_UNSUPP_MFR_CLUSTER_COMMAND, ZCL_NO_DEFAULT_RESPONSE_FALSE flag

### Community 7 - "Application Notes Index"
Cohesion: 0.80
Nodes (5): AN5491: Creating manufacture specific clusters on STM32WB, AN5492: Persistent Data Management Zigbee and NVM in STM32WB, AN5498: How to use Zigbee clusters templates on STM32WB, AN5500: ZSDK API implementation for Zigbee on STM32WB, AN5506: Getting Started with Zigbee on STM32WB Series

### Community 8 - "Fast Poll & MAC Polling"
Cohesion: 0.50
Nodes (4): ZbNwkFastPollRelease, ZbNwkFastPollRequest, MAC Data Poll (slow/fast rates), nwkTransactionPersistenceTime (7.68s)

### Community 9 - "Basic & Alarms Clusters"
Cohesion: 0.67
Nodes (3): Alarms Cluster, Basic Cluster (singleton), ZbZclBasicWriteDirect

### Community 10 - "ZDO Bind & Match"
Cohesion: 0.67
Nodes (3): ZbZdoBindReq, ZbZdoMatchDescReq, ZDO Layer (Zigbee Device Object)

## Knowledge Gaps
- **74 isolated node(s):** `ZCL Cluster Architecture`, `ZbZclReadReq`, `ZbZclAttrAppendList`, `ZCL_ATTR_FLAG_CB_READ / CB_WRITE`, `ZbZclCalClientCommandGetCalReq` (+69 more)
  These have ≤1 connection - possible missing edges or undocumented components.
- **29 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `ZbStartup` connect `Startup & Trust Center` to `Find-and-Bind Commissioning`?**
  _High betweenness centrality (0.023) - this node is a cross-community bridge._
- **Why does `struct ZbStartupT` connect `Find-and-Bind Commissioning` to `Startup & Trust Center`?**
  _High betweenness centrality (0.016) - this node is a cross-community bridge._
- **Are the 2 inferred relationships involving `struct ZbZclAttrT (attribute descriptor)` (e.g. with `struct ZbZclClusterT (generic cluster handle)` and `ZCL_ATTR_FLAG_PERSISTABLE`) actually correct?**
  _`struct ZbZclAttrT (attribute descriptor)` has 2 INFERRED edges - model-reasoned connections that need verification._
- **Are the 3 inferred relationships involving `Sleepy End Device (SED) Concept` (e.g. with `Sleepy End Device (SED) Application` and `Zigbee End Device (ZED)`) actually correct?**
  _`Sleepy End Device (SED) Concept` has 3 INFERRED edges - model-reasoned connections that need verification._
- **What connects `ZCL Cluster Architecture`, `ZbZclReadReq`, `ZbZclAttrAppendList` to the rest of the system?**
  _79 weakly-connected nodes found - possible documentation gaps or missing edges._