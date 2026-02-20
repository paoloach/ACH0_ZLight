![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_001_figure_000.png)

Shenzhen Hi-Link Electronic Co.,Ltd

HLK-LD2410C

Human presence sensing module serial communication protocol

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_001_figure_004.png)

Version: V1.07 Modify date: 2024-8-5 Copyright @Shenzhen Hi-Link Electronic Co.,Ltd

第1页共17页

---

M-Link Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

## Contents

1 Communication interface introduction......5 1.1 Pin definition......5 1.2 Use and configuration......6 1.2.1 Typical application circuits......6 1.2.2 The role of configuration parameters......6 1.2.3 Visual configuration tool description......7 2 Communication protocols......8 2.1 Protocol format......8 2.1.1 Protocol data format......8 2.1.2 Command protocol frame format......8 2.2 Send command with ACK......9 2.2.1 Enabling configuration commands......9 2.2.2 End configuration command......9 2.2.3 Maximum distance gate and unoccupied duration parameters......9 configuration command......10 2.2.4 Read parameter command......11 2.2.5 Enabling engineering mode command......11 2.2.6 Close project mode command......12 2.2.7 Distance gate sensitivity configuration command......12 2.2.8 Read firmware version command......13 2.2.9 Set serial port baud rate......13 2.2.10 Restore factory settings......14 2.2.11 Restart module......15 2.2.12 Bluetooth settings......16 2.2.13 Get mac address......16 2.2.14 Obtaining bluetooth permissions......16 2.2.15 Setting Bluetooth password......17

Page 2 / 27

---

Hr-Link Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

2.2.16 Distance resolution setting......17 2.2.17 Query distance resolution setting......18 2.2.18 Auxiliary control function settings......17 2.2.19 Query auxiliary control function configuration......180 2.2.20 Start performing background noise detection and automatic sensitivity configuration......170 2.2.21 Query the execution status of bottom noise detection......218 2.3 Radar data output protocol......21 2.3.1 Reported data frame format......22 2.3.2 Target data composition......22 2.4 Radar command configuration method......24 2.4.1 Radar command configuration steps......24 3 Revision records......26 4 Technical support and contact information......27

Page 3 / 27

---

M-Link|Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

## Chart Index

Table 1 Pin definition table......5 Table 2 Send command protocol frame format......9 Table 3 Data format in the sending frame......9 Table 4 ACK command protocol frame format......9 Table 5 ACK intra-frame data format......9 Table 6 Serial port baud rate selection......14 Table 7 Factory default configuration values......15 Table 8 Distance resolution selection......18 Table 9 Command values for auxiliary control function settings......18 Table 10 Reported data frame format......22 Table 11 Intra-frame data frame format......22 Table 12 Data type description......22 Table 13 Target basic information data composition......22 Table 14 Target state value description......23 Table 15 Engineering model target data composition......23 Figure 1 Module pin definition diagram......5 Figure 2 Radar command configuration process......25

Page 4 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_005_figure_000.png)

LD2410C

## 1 Communication interface introduction

### 1.1 Pin definition

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_005_figure_005.png)

Figure 1 Module pin definition diagram

<table><tr><td>Pin</td><td>Symbol</td><td>Name</td><td>Function</td></tr><tr><td>1</td><td>UART_Tx</td><td>UART Tx</td><td>UART Tx pin</td></tr><tr><td>2</td><td>UART_Rx</td><td>UART Rx</td><td>UART Rx pin</td></tr><tr><td>3</td><td>OUT</td><td>Target state output</td><td>Human presence detected: output high level No human presence: output low level</td></tr><tr><td>4</td><td>GND</td><td>Power Ground</td><td>Power Ground</td></tr><tr><td>5</td><td>VCC</td><td>Power input</td><td>Power input 5V</td></tr></table>


Table 1 Pin definition table

Page 5 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_006_figure_000.png)

LD2410C

### 1.2 Use and configuration

### 1.2.1 Typical application circuits

LD2410C module directly through an IO pin output the detected target state (someone high, no one low), but also through the serial port in accordance with the prescribed protocol for the output of the detection results data, the serial output data contains the target state and distance auxiliary information, etc., the user can be used flexibly according to specific application scenarios.

The module power supply voltage is 5V and the power supply capacity of the input power supply is required to be greater than 200mA.

The module IO output level is 3.3 V. The default baud rate of the serial port is 256000, with 1 stop bit and no parity bit.

### 1.2.2 The role of configuration parameters

Users can modify the configuration parameters to the module through the serial port of LD2410C to adapt to different application requirements.

The configurable radar detection parameters include the following :

### ● The farthest detection distance

Set the farthest detectable distance, only human targets that appear within this farthest distance will be detected and output results.

Set in units of distance gates, with a maximum of 8 distance gates and configurable distance resolution (0.2m or 0.75m per distance gate).

Including the farthest distance door for motion detection and the farthest distance door for stationary detection, the range can be set from 1 to 8. For example, if the farthest distance door is set to 2 and the distance resolution is 0.75m, only the presence of a human body within 1.5m will be effectively detected and the result output.

### ● Sensitivity

The presence of a target is determined when the detected target energy value (range 0 to 100) is greater than the sensitivity value, otherwise it is ignored.

Sensitivity value can be set in the range of 0 to 100. Each distance gate can be set independently of the sensitivity, that is, the detection of different distances within the

Page 6/27

---

N-Link Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

range of precise adjustment, local precision detection or filtering of specific areas of interference sources.

In addition if the sensitivity of a distance gate is set to 100, the effect of not identifying the target under this distance gate can be achieved. For example, the sensitivity of distance gate 3 and distance gate 4 is set to 20, and the sensitivity of all other distance gates is set to 100, then only the human body within 2.25 to 3.75m of the distance module can be achieved to detect.

### · no­one duration

Radar in the output from occupied to unoccupied results, will continue to report a period of time on the occupied, if the radar test range in this time period continued unoccupied, the radar reported unoccupied; if the radar detects someone in this time period, then refreshed this time, unit seconds. Equivalent to no one delay time, after the person left, keep no one more than this duration before the output status for no one.

### 1.2.3 Visual configuration tool description

In order to facilitate users to quickly and efficiently test and configure the module, the PC terminal configuration tool is provided. Users can use this tool software to connect to the serial port of the module, read and configure the parameters of the module, and also receive the detection result data reported by the module, and make real-time visualization display, which is greatly convenient for users.

### Usage of the Uplink tool:

- 1. properly connect the module serial port with the USB to serial port tool.
2. select the corresponding serial port number in the upper computer tool, set the ba
d rate 256000, select the engineering mode and click connect the devic
.3. after successful connection, click the start button, the right graphical interface wil
l display the detection results and dat
.4. after connection, when the start button is not clicked, or click stop after starting, t
e mode parameter information can be read or se
.Note: Parameters cannot be read and configured after clicking Start, and can only 
e configured after stopping.
The interface and common functions of the OP tool are shown below :

Page 7 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_008_figure_000.png)

Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_008_figure_003.png)

The ball is the target status output indication: red means there is a moving target; purple means there is a stationary target; green means no one.

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_008_figure_005.png)

Green line: the set sensitivity Blue line: moving target energy value on each distance gate Red line: static target energy value on each range gate

## 2 Communication protocols

The LD2410C communicates with the outside world through a serial port (TTL level). Data output and parameter configuration commands of the radar are carried out under this protocol. The default baud rate of the radar serial port is 256000, 1 stop bit, no parity bit.

### 2.1 Protocol format

### 2.1.1 Protocol data format

The LD2410C uses small-end format for serial data communication, and all data in the following tables are in hexadecimal.

### 2.1.2 Command protocol frame format

Page 8 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_009_figure_000.png)

Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

The format of the protocol-defined radar configuration commands and ACK commands are shown in Table 1 to Table 4.

Table 2 Send command protocol frame format

<table><tr><td>Frame header</td><td>Intra-frame data length</td><td>Intra-frame data</td><td>End of frame</td></tr><tr><td>FD FC FB FA</td><td>2 bytes</td><td>See Table 3</td><td>04 03 02 01</td></tr></table>


Table 3 Data format in the sending frame

<table><tr><td>Command word (2 bytes)</td><td>Command value (N bytes)</td></tr></table>


Table 4 ACK command protocol frame format

<table><tr><td>Frame header</td><td>Intra-frame data length</td><td>Intra-frame data</td><td>End of frame</td></tr><tr><td>FD FC FB FA</td><td>2 bytes</td><td>See Table 5</td><td>04 03 02 01</td></tr></table>


Table 5 ACK intra-frame data format

<table><tr><td>Send command word | 0x0100 (2 bytes)</td><td>Return value (N bytes)</td></tr></table>


### 2.2 Send command with ACK

### 2.2.1 Enabling configuration commands

Any other commands issued to the radar must be executed after this command is issued, otherwise they are invalid.

Command word: 0x00FF

Command value: 0x0001

Return value: 2 bytes ACK status (0 success, 1 failure) + 2 bytes protocol version (0x0001) + 2 bytes buffer size (0x0040)

Send data:

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{04 00}</td><td>\textbf{FF 00}</td><td>\textbf{01 00}</td><td>\textbf{04 03 02 01}</td></tr></table>


Radar ACK (success):

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{08 00}</td><td>\textbf{FF 01}</td><td>\textbf{00 00}</td><td>\textbf{01 00}</td><td>\textbf{40 00}</td><td>\textbf{04 03 02 01}</td></tr></table>


### 2.2.2 End configuration command

Page 9 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_010_figure_000.png)

Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

End the configuration command and the radar resumes working mode after execution. If you need to issue other commands again, you need to send the enable configuration command first.

Command word: 0x00FE Command value: None Return value: 2-byte ACK status (0 success, 1 failure)

Send data:

<table><tr><td>FD FC FB FA</td><td>0200</td><td>FE 00</td><td>04030201</td></tr></table>


Radar ACK (success):

<table><tr><td>FD FC FB FA</td><td>0400</td><td>FE 01</td><td>0000</td><td>04030201</td></tr></table>


### 2.2.3 Maximum distance gate and unoccupied duration parameters configuration command

This command sets the radar maximum detection distance gate (motion & stationary) (configuration range 2~8), and the unmanned duration parameter (configuration range 0~65535 seconds). Please refer to the specific parameter word Table 5- 5. This configuration value is not lost when power is dropped.

Command word: 0x0060

Command value: 2-byte maximum motion distance gate word + 4-byte maximum motion distance gate parameter + 2-byte maximum standstill distance gate word + 4byte maximum standstill distance gate parameter + 2-byte unoccupied duration word + 4-byte unoccupied duration parameter

Return value: 2-byte ACK status (0 success, 1 failure)

0x0060 protocol parameter word

<table><tr><td>Parameter name</td><td>Parameter word</td></tr><tr><td>Maximum movement distance door</td><td>0x0000</td></tr><tr><td>Maximum resting distance door</td><td>0x0001</td></tr><tr><td>No one duration</td><td>0x0002</td></tr></table>


Send data: maximum distance door 8 (motion & stationary), no one duration 5 seconds

<table><tr><td>FD FC FB FA</td><td>14 00</td><td>60 00</td><td>00 00</td><td>08 00 00 00</td><td>01 00</td><td>08 00 00 00</td><td>02 00</td><td>05 00 00 00</td><td>04 03 02 01</td></tr></table>


Page 10 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_011_figure_000.png)

Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

Radar ACK (success):

<table><tr><td>FD FC FB FA</td><td>0400</td><td>6001</td><td>0000</td><td>04030201</td></tr></table>


### 2.2.4 Read parameter command

This command allows you to read the current configuration parameters of the radar. Command word: 0x0061

Command value: None

Return value: 2 bytes ACK status (0 success, 1 failure) + header (0xAA) + max distance gate N (0x08) + configure max motion distance gate + configure max rest distance gate + distance gate 0 motion sensitivity (1 byte) + ... + distance gate N motion sensitivity (1 byte) + distance gate 0 rest sensitivity 1 byte) + ... + distance gate N stationary sensitivity (1 byte) + unoccupied duration (2 bytes)

Send data:

<table><tr><td>FD FC FB FA</td><td>02 00</td><td>61 00</td><td>04 03 02 01</td></tr></table>


Radar ACK: (success, maximum distance gate 8, configured motion distance gate 8, stationary distance gate 8, 0~8 motion sensitivity 20, 0~8 stationary sensitivity 25, unoccupied duration 5 seconds)

<table><tr><td colspan="2">Byte 1~4</td><td>Byte 5, 6</td><td>Byte 7, 8</td><td>Byte 9, 10</td><td>Byte 11</td><td>Byte 12</td><td>Byte 13</td><td>Byte 14</td><td>Byte 15</td><td>Byte 16</td><td>Byte 17</td><td>Byte 18</td></tr><tr><td colspan="2">FD FC FB FA</td><td>1C 00</td><td>61 01</td><td>00 00</td><td>AA</td><td>08</td><td>08</td><td>08</td><td>14</td><td>14</td><td>14</td><td>14</td></tr><tr><td>Byte 19</td><td>Byte 20</td><td>Byte 21</td><td>Byte 22</td><td>Byte 23</td><td>Byte 24</td><td>Byte 25</td><td>Byte 26</td><td>Byte 27</td><td>Byte 28</td><td>Byte 29</td><td colspan="2">Byte 30</td></tr><tr><td>14</td><td>14</td><td>14</td><td>14</td><td>14</td><td>19</td><td>19</td><td>19</td><td>19</td><td>19</td><td>19</td><td colspan="2">19</td></tr><tr><td>Byte 31</td><td>Byte 32</td><td>Byte 33, 34</td><td>Byte 35~38</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>19</td><td>19</td><td>05 00</td><td>04 03 02 01</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr></table>


### 2.2.5 Enabling engineering mode command

This command opens the radar engineering mode. When the engineering mode is turned on, each distance gate energy value will be added to the radar report data, please refer to 2.3.2 Target Data Composition for detailed format. Engineering mode is off by default after the module is powered on, this configuration value is lost when power is lost.

Command word: 0x0062

Page 11 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_012_figure_000.png)

Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

Command value: None Return value: 2-byte ACK status (0 success, 1 failure)

Send data:

<table><tr><td>FD FC FB FA</td><td>02 00</td><td>62 00</td><td>04 03 02 01</td></tr></table>


Radar ACK (success):

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{04 00}</td><td>\textbf{62 01}</td><td>\textbf{00 00}</td><td>\textbf{04 03 02 01}</td></tr></table>


### 2.2.6 Close project mode command

This command turns off the radar engineering mode. After it is turned off, please refer to 2.3.2 Target Data Composition for the format of radar report data.

Command word: 0x0063

Command value: None

Return value: 2-byte ACK status (0 success, 1 failure)

Send data:

<table><tr><td>FD FC FB FA</td><td>02 00</td><td>63 00</td><td>04 03 02 01</td></tr></table>


Radar ACK (success):

<table><tr><td>FD FC FB FA</td><td>0400</td><td>6301</td><td>0000</td><td>04030201</td></tr></table>


### 2.2.7 Distance gate sensitivity configuration command

This command configures the sensitivity of the distance gate, and the configured value is not lost when power is dropped. It supports both configuring each distance gate individually and configuring all distance gates to a uniform value at the same time. If setting all distance gates sensitivity to the same value at the same time, the distance gate value needs to be set to 0xFFFF.

Command word: 0x0064

Command value: 2-byte distance gate word + 4-byte distance gate value + 2-byte motion sensitivity word + 4-byte motion sensitivity value + 2-byte standstill sensitivity word + 4-byte standstill sensitivity value

Return value: 2-byte ACK status (0 success, 1 failure)

0x0064 protocol parameter word

<table><tr><td>Parameter name</td><td>Parameter word</td></tr><tr><td>Distance door</td><td>0x0000</td></tr></table>


Page 12 / 27

---

--Link|Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

<table><tr><td>Movement sensitivity word</td><td>0x0001</td></tr><tr><td>Static Sensitivity Word</td><td>0x0002</td></tr></table>


Send data: configured distance from the door 3 motion sensitivity 40, stationary sensitivity 40

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{14 00}</td><td>\textbf{64 00}</td><td>\textbf{00 00}</td><td>\textbf{03 00 00 00}</td><td>\textbf{01 00}</td><td>\textbf{28 00 00 00}</td><td>\textbf{02 00}</td><td>\textbf{28 00 00 00}</td><td>\textbf{04 03 02 01}</td></tr></table>


Radar ACK (success):

<table><tr><td>FD FC FB FA</td><td>0400</td><td>6401</td><td>0000</td><td>04030201</td></tr></table>


Send data: Configure motion sensitivity 40 for all distance doors, rest sensitivity 40

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{14 00}</td><td>\textbf{64 00}</td><td>\textbf{00 00}</td><td>\textbf{FF FF 00 00}</td><td>\textbf{01 00}</td><td>\textbf{28 00 00 00}</td><td>\textbf{02 00}</td><td>\textbf{28 00 00 00}</td><td>\textbf{04 03 02 01}</td></tr></table>


Radar ACK (success):

<table><tr><td>FD FC FB FA</td><td>0400</td><td>6401</td><td>0000</td><td>04030201</td></tr></table>


### 2.2.8 Read firmware version command

This command reads the radar firmware version information.

Command word: 0x00A0

Command value: None

Return value: 2 bytes ACK status (0 success, 1 failure) + 2 bytes firmware type (0x0001) + 2 bytes major version number + 4 bytes minor version number

Send data:

<table><tr><td>FD FC FB FA</td><td>02 00</td><td>A0 00</td><td>04 03 02 01</td></tr></table>


Radar ACK (success):

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{0C 00}</td><td>\textbf{00 00}</td><td>\textbf{00 01}</td><td>\textbf{07 01}</td><td>\textbf{16 15 09 22}</td><td>\textbf{04 03 02 01}</td></tr></table>


The corresponding version number is V1.02.22062416

### 2.2.9 Set serial port baud rate

This command is used to set the baud rate of the serial port of the module. The configured value is not lost when power is lost, and the configured value takes effect after restarting the module.

Page 13 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_014_figure_000.png)

Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

Command word: 0x00A Command value: 2-byte baud rate selection index Return value: 2-byte ACK status (0 success, 1 failure)

Table 6 Serial port baud rate selection

<table><tr><td>Baud rate selection index value</td><td>Baud rate</td></tr><tr><td>0x0001</td><td>9600</td></tr><tr><td>0x0002</td><td>19200</td></tr><tr><td>0x0003</td><td>38400</td></tr><tr><td>0x0004</td><td>57600</td></tr><tr><td>0x0005</td><td>115200</td></tr><tr><td>0x0006</td><td>230400</td></tr><tr><td>0x0007</td><td>256000</td></tr><tr><td>0x0008</td><td>460800</td></tr></table>


The factory default value is 0x0007, which is 256000

Send data:

<table><tr><td>FD FC FB FA</td><td>0400</td><td>A100</td><td>0700</td><td>04030201</td></tr></table>


Radar ACK (success):

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{04 00}</td><td>\textbf{A1 01}</td><td>\textbf{00 00}</td><td>\textbf{04 03 02 01}</td></tr></table>


### 2.2.10 Restore factory settings

This command is used to restore all the configuration values to their non-factory values, which take effect after rebooting the module.

Command word: 0x00A Command value: None Return value: 2-byte ACK status (0 success, 1 failure)

Send data:

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{02 00}</td><td>\textbf{A2 00}</td><td>\textbf{04 03 02 01}</td></tr></table>


Radar ACK (success):

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{04 00}</td><td>\textbf{A2 01}</td><td>\textbf{00 00}</td><td>\textbf{04 03 02 01}</td></tr></table>


Page 14 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_015_figure_000.png)

Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

The factory default configuration values are as follows:

Table 7 Factory default configuration values

<table><tr><td>Configuration items</td><td>Default value</td></tr><tr><td>Maximum movement distance door</td><td>8</td></tr><tr><td>Maximum resting distance door</td><td>8</td></tr><tr><td>No one duration</td><td>5</td></tr><tr><td>Serial port baud rate</td><td>256000</td></tr><tr><td>Distance resolution</td><td>0.75m</td></tr></table>


<table><tr><td>Configuration items</td><td>Default value</td><td>Configuration items</td><td>Default value</td></tr><tr><td>Motion sensitivity of distance gate 0</td><td>50</td><td>Static sensitivity of distance gate 0</td><td>-(not settable)</td></tr><tr><td>Motion sensitivity of distance gate 1</td><td>50</td><td>Static sensitivity of distance gate 1</td><td>-(not settable)</td></tr><tr><td>Motion sensitivity of distance gate 2</td><td>40</td><td>Static sensitivity of distance gate 2</td><td>40</td></tr><tr><td>Motion sensitivity of distance gate 3</td><td>30</td><td>Static sensitivity of distance gate 3</td><td>40</td></tr><tr><td>Motion sensitivity of distance gate 4</td><td>20</td><td>Static sensitivity of distance gate 4</td><td>30</td></tr><tr><td>Motion sensitivity of distance gate 5</td><td>15</td><td>Static sensitivity of distance gate 5</td><td>30</td></tr><tr><td>Motion sensitivity of distance gate 6</td><td>15</td><td>Static sensitivity of distance gate 6</td><td>20</td></tr><tr><td>Motion sensitivity of distance gate 7</td><td>15</td><td>Static sensitivity of distance gate 7</td><td>20</td></tr><tr><td>Motion sensitivity of distance gate 8</td><td>15</td><td>Static sensitivity of distance gate 8</td><td>20</td></tr></table>


### 2.2.11 Restart module

The module receives this command and will automatically restart after the answer is sent.

Command word: 0x00A Command value: None Return value: 2-byte ACK status (0 success, 1 failure)

Send data:

<table><tr><td>FD FC FB FA</td><td>0200</td><td>A300</td><td>04030201</td></tr></table>


Radar ACK (success):

<table><tr><td>FD FC FB FA</td><td>0400</td><td>A301</td><td>0000</td><td>04030201</td></tr></table>


Page 15 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_016_figure_000.png)

LD2410C

### 2.2.12 Bluetooth settings

This command is used to control the Bluetooth on or off, the Bluetooth function of the module is on by default.

After receiving this command, a reboot is required for the function to take effect.

Command word: 0x00A4

Command value: 0x0100 Turn on bluetooth 0x0000 Turn off bluetooth

Return value: 2-byte ACK status (0 success, 1 failure)

Send data: (Turn on bluetooth)

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{04 00}</td><td>\textbf{A4 00}</td><td>\textbf{01 00}</td><td>\textbf{04 03 02 01}</td></tr></table>


Radar ACK (success):

<table><tr><td>FD FC FB FA</td><td>0400</td><td>A401</td><td>0000</td><td>04030201</td></tr></table>


### 2.2.13 Get mac address

This command is used to query the MAC address.

Command word: 0x00A5

Command value: 0x0001

Return value: 2-byte ACK status (0 success, 1 failure) + 1 byte fixed type (0x00) + 3 bytes MAC address (address is in big terminal order)

Send data:

<table><tr><td>FD FC FB FA</td><td>0400</td><td>A500</td><td>0100</td><td>04030201</td></tr></table>


Radar ACK (success):

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{0A 00}</td><td>\textbf{A5 01}</td><td>\textbf{00 00}</td><td>\textbf{8F 27}</td><td>\textbf{2E B8}</td><td>\textbf{0F 65}</td><td>\textbf{04 03 02 01}</td></tr></table>


The mac address queried is: 8F 27 2E B8 0F 65

### 2.2.14 Obtaining bluetooth permissions

This command is used to get the Bluetooth permission, and you can use the APP to get the device information and debugging parameters through Bluetooth after successful acquisition.

Command word: 0x00A8

Page 16 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_017_figure_000.png)

LD2410C

Command value: 6 bytes of password value (every 2 bytes in small end order)

Return value: 2-byte ACK status (0 success, 1 failure)

The default password is "HiLink", then the corresponding value is 0x4869 (Hi) 0x4c69 (Li) 0x6e6b (nk).

Send data:

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{08 00}</td><td>\textbf{A8 00}</td><td>\textbf{48 69}</td><td>\textbf{4c 69}</td><td>\textbf{6e 6b}</td><td>\textbf{48 69}</td><td>\textbf{04 03 02 01}</td></tr></table>


Radar ACK (success):

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{04 00}</td><td>\textbf{A8 01}</td><td>\textbf{00 00}</td><td>\textbf{04 03 02 01}</td></tr></table>


Note: This response only answers to Bluetooth, not to the serial port.

### 2.2.15 Setting Bluetooth password

This command is used to set the password for Bluetooth control.

Command word: 0x00A9

Command value: 6 bytes of password value (each byte is in small end order)

Return value: 2-byte ACK status (0 success, 1 failure)

Send data:

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{08 00}</td><td>\textbf{A9 00}</td><td>\textbf{48 69}</td><td>\textbf{4c 69}</td><td>\textbf{6e 6b}</td><td>\textbf{48 69}</td><td>\textbf{04 03 02 01}</td></tr></table>


Radar ACK (success):

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{04 00}</td><td>\textbf{A9 01}</td><td>\textbf{00 00}</td><td>\textbf{04 03 02 01}</td></tr></table>


### 2.2.16 Distance resolution setting

Set the distance resolution of the module, that is how far away each distance gate represents, the configuration value is not lost when power is lost, and the configuration value takes effect after restarting the module.

Can be configured to 0.75m or 0.2m per distance gate, the maximum number of distance gates supported are 8.

Command word: 0x00AA

Command value: 2-byte distance resolution selection index

Page 17 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_018_figure_000.png)

Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

Return value: 2-byte ACK status (0 success, 1 failure)

Table 8 Distance resolution selection

<table><tr><td>Distance resolution selection index value</td><td>Distance resolution (distance represented by each distance gate)</td></tr><tr><td>0x0000</td><td>0.75m</td></tr><tr><td>0x0001</td><td>0.2m</td></tr></table>


Factory default value is 0x0001, which is 0.75m.

Send data:

<table><tr><td>FD FC FB FA</td><td>0400</td><td>AA 00</td><td>0100</td><td>04030201</td></tr></table>


Radar ACK (success):

<table><tr><td>FD FC FB FA</td><td>0400</td><td>A101</td><td>0000</td><td>04030201</td></tr></table>


### 2.2.17 Query distance resolution setting

Query the module's current distance resolution setting, i.e. how far away each distance gate represents.

Command word: 0x00AB

Command value: None

Return value: 2-byte ACK status (0 success, 1 failure) + 2-byte distance resolution selection index

Return value definition is the same as Table 8 Distance resolution selection

Send data:

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{02 00}</td><td>\textbf{AB 00}</td><td>\textbf{04 03 02 01}</td></tr></table>


Radar ACK (success):

<table><tr><td>\textbf{FD FC FB FA}</td><td>\textbf{06 00}</td><td>\textbf{AB 01}</td><td>\textbf{00 00}</td><td>\textbf{01 00}</td><td>\textbf{04 03 02 01}</td></tr></table>


Represents the currently set distance resolution of 0.2m.

### 2.2.18 Query distance resolution setting

This module comes with a photo diode that can be used to detect the output light sensing value (please refer to Table 15 for the composition of engineering mode target data). Users can also configure the light sensing auxiliary control function to be turned on;

Activate the light sensing auxiliary control function, and the output of the OUT pin

Page 18 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_019_figure_000.png)

Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

is simultaneously affected by the radar detection results and the light sensing control logic:

The OUT pin output changes from unmanned to manned, and it needs to meet the following conditions: the radar detects the presence of a person and the light sensing auxiliary control logic condition is met;

The OUT pin output changes from manned to unmanned, and it needs to meet the following requirements: radar detects unmanned;

The light sensing control logic can choose to detect that the light sensing value is less than the set light sensing threshold, or detect that the light sensing value is greater than the set light sensing threshold;

The default output level of OUT pin can also be configured;

Command word: 0x00AD

Command value: 4-byte configuration value

Return value: 2-byte ACK status (0 successful, 1 failed)

Table 9 Command values for auxiliary control function settings

<table><tr><td>The first byte</td><td>Illustration</td></tr><tr><td>0x00</td><td>Turn off the light sensing auxiliary control function, and the OUT pin output is not affected by light sensing</td></tr><tr><td>0x01</td><td>Enable the light sensing auxiliary control function, and when the detected light sensing value is less than the set threshold, the auxiliary control conditions are metThe second byte is the light sensing threshold to be set (range 0x00~0xFF)</td></tr><tr><td>0x02</td><td>Enable the light sensing auxiliary control function, and when the light sensing detection value is greater than the set threshold, the auxiliary control conditions are met;The second byte is the light sensing threshold to be set (range 0x00~0xFF)</td></tr></table>


The factory default value is 0x00, which means the light sensing auxiliary control function is turned off

<table><tr><td>The second byte</td><td>Illustration</td></tr><tr><td>0x00 ~ 0xFF</td><td>The light sensitivity threshold to be set (range 0-255) defaults to 0x80</td></tr></table>


OUT pin default level configuration

<table><tr><td>The third byte configuration value</td><td>Illustration</td></tr><tr><td>0x00</td><td>OUT pin defaults to low level, outputs low level when no target is triggered, and outputs high level when there is a target trigger</td></tr><tr><td>0x01</td><td>OUT pin defaults to high level, outputs high level when there is no target trigger, and outputs low level when there is a target trigger</td></tr></table>


Page 19 / 27

---

N-Link Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

The default value is 0x00, which means the OUT pin defaults to a low level

Sending data:

<table><tr><td>FD FC FB FA</td><td>06 00</td><td>AD 00</td><td>01 60 00 00</td><td>04 03 02 01</td></tr></table>


When the detected light sensitivity value is less than the set threshold, the auxiliary control condition is satisfied; The light sensing threshold is set to 0x060; OUT default level is low level

Radar ACK (success):

<table><tr><td>FD FC FB FA</td><td>0400</td><td>AD 01</td><td>0000</td><td>04030201</td></tr></table>


### 2.2.19 Query auxiliary control function configuration

Query the current auxiliary control configuration value of the module

Command word: 0x00AE

Command value: None

Return value: 2-byte ACK status (0 successful, 1 failed)+4-byte configuration value

The definition of configuration values is the same as the command values for auxiliary control function settings in Table 9

Sending data:

<table><tr><td>FD FC FB FA</td><td>02 00</td><td>AE 00</td><td>04 03 02 01</td></tr></table>


Radar ACK (success):

<table><tr><td>FD FC FB FA</td><td>08 00</td><td>AE 01</td><td>00 00</td><td>01 60 01 00</td><td>04 03 02 01</td></tr></table>


Indicates that the auxiliary control condition is met when the detected light sensitivity value is less than the set threshold; The light sensing threshold is set to 0x060; OUT default level is high level

### 2.2.20 Start performing background noise detection and automatic sensitivity configuration

After receiving this command, the module will enter the bottom noise detection mode and start detection after 10 seconds. It is required that everyone leave the detection range of the module within 10 seconds and ensure that there is no one within the detection range of the module during the detection process. The module will

Page 20 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_021_figure_000.png)

Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

automatically calculate and record the energy value on each distance door under unmanned conditions, which is the background noise value. After the detection is completed, the sensitivity value of each distance door will be automatically configured based on the detected background noise value.

During the process of performing bottom noise detection, there will be corresponding outputs for the target state values in the reported data frames to indicate the current state. Please refer to Table 14 for details on target state values.

Command word: 0x000B Command value: Two byte detection duration value, in seconds Return value: 2-byte ACK status (0 successful, 1 failed)

Sending data:

<table><tr><td>FD FC FB FA</td><td>04 00</td><td>0B 00</td><td>0A 00</td><td>04 03 02 01</td></tr></table>


Radar ACK (success):

<table><tr><td>FD FC FB FA</td><td>04 00</td><td>0B 01</td><td>00 00</td><td>04 03 02 01</td></tr></table>


### 2.2.21 Querying the Execution Status of Bottom Noise Detection

This command is used to query the status value of background noise detection

Command word: 0x001B Command value: None Return value: 2-byte ACK status (0 successful, 1 failed)+2-byte status value Status value: 0x0000 not in progress, 0x0001 in progress, 0x0002 detection completed

Sending data:

<table><tr><td>FD FC FB FA</td><td>02 00</td><td>1B 00</td><td>04 03 02 01</td></tr></table>


Radar ACK (success):

<table><tr><td>FD FC FB FA</td><td>06 00</td><td>1B 01</td><td>00 00</td><td>01 00</td><td>04 03 02 01</td></tr></table>


### 2.3 Radar data output protocol

LD2410C outputs the radar detection result through serial port, the default output is basic target information, including target status, motion energy value, stationary energy value, motion distance, stationary distance and other information. If the radar is

Page 21 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_022_figure_000.png)

LD2410C

configured as engineering mode, the radar will additionally output each distance gate energy value (motion & stationary). Radar data is output in the prescribed frame format.

### 2.3.1 Reported data frame format

The format of the radar uplink message frames defined by the protocol is shown in 10 and 11. The definition of the report data type values in normal operation mode and engineering mode are shown in Table 12.

Table 9 Reported data frame format

<table><tr><td>Frame header</td><td>Length of data in the frame</td><td>Intra-frame data</td><td>End of frame</td></tr><tr><td>F4 F3 F2 F1</td><td>2 bytes</td><td>See Table 11</td><td>F8 F7 F6 F5</td></tr></table>


Table 10 Intra-frame data frame format

<table><tr><td>Data type</td><td>Head</td><td>Target data</td><td>Tail</td><td>Calibration</td></tr><tr><td>1 byte (See Table 12)</td><td>0xAA</td><td>See Table 13, Table 15</td><td>0x55</td><td>0x00</td></tr></table>


Table 11 Data type description

<table><tr><td>Data type value</td><td>Description</td></tr><tr><td>0x01</td><td>Engineering mode data</td></tr><tr><td>0x02</td><td>Target basic information data</td></tr></table>


### 2.3.2 Target data composition

The content of the target data reported by the radar will change depending on the operating mode of the radar. In normal operation mode, the radar outputs the basic information data of the target by default; when configured to engineering mode, the radar adds each distance gate energy value information after the basic information data of the target. Therefore, the basic information of the target will always be output in the radar report data, while the distance gate energy value information needs to be enabled by command to be output.

The composition of the target data reported by the radar in normal operation mode is shown in Table 11 , and the definition of the target state values is shown in Table 12 . The composition of the target data frame in engineering mode is shown in Table 13 , with additional data added to the data reported in normal operation mode.

Table 12 Target basic information data composition

Page 22 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_023_figure_000.png)

Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

<table><tr><td>Target Status</td><td>Movement target distance (cm)</td><td>Exercise target energy value</td><td>Distance to stationary target (cm)</td><td>Stationary target energy value</td><td>Detection distance (cm)</td></tr><tr><td>1 byte (See Table 12)</td><td>2 bytes</td><td>1 byte</td><td>2 bytes</td><td>1 byte</td><td>2 bytes</td></tr></table>


Table 13 Target state value description

<table><tr><td>Target state value</td><td>Description</td></tr><tr><td>0x00</td><td>No target</td></tr><tr><td>0x01</td><td>Campaign target</td></tr><tr><td>0x02</td><td>Stationary target</td></tr><tr><td>0x03</td><td>Campaign \&amp; Stationary target</td></tr><tr><td>0x04</td><td>Under background noise detection, only valid when performing background noise detection function</td></tr><tr><td>0x05</td><td>Bottom noise detection successful, only valid when performing the bottom noise detection function</td></tr><tr><td>0x06</td><td>Bottom noise detection failed, only valid when performing the bottom noise detection function</td></tr></table>


Table 14 Engineering model target data composition

Add the following data after the target basic information data in Table 11

<table><tr><td>...</td><td>Maximum movement distance door N</td><td>Maximum resting distance door N</td><td>Movement distance gate 0 energy value</td><td>...</td><td>Movement distance gate N energy value</td><td>Stationary distance gate 0 energy value</td><td>...</td><td>Stationary distance gate N energy value</td><td>Retain data, store additional information</td></tr><tr><td>...</td><td>1 byte</td><td>1 byte</td><td>1 byte</td><td>...</td><td>1 byte</td><td>1 byte</td><td>...</td><td>1 byte</td><td>M byte</td></tr></table>


Example of reported data:

Data reported in normal operating mode:

<table><tr><td>Frame header</td><td>Length of data in frame</td><td>Intra-frame data</td><td>End of frame</td></tr><tr><td>F4 F3 F2 F1</td><td>0D 00</td><td>02 AA 02 51 00 00 00 00 3B 00 00 55 00</td><td>F8 F7 F6 F5</td></tr></table>


Data reported in engineering mode:

<table><tr><td>Frame header</td><td>Length of data in frame</td><td>Intra-frame data</td><td>End of frame</td></tr><tr><td>F4 F3 F2 F1</td><td>2300</td><td>01 AA 03 1E 00 3C 00 00 39 00 00 08 08 3C 22 05 03 03 04 03 06 05 00 00 39 10 13 06 06 08 04 03 05 55 00</td><td>F8 F7 F6 F5</td></tr></table>


Page 23 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_024_figure_000.png)

LD2410C

Example analysis:

F4 F3 F2 F1 Frame Head 23 00 Frame Data Length 01 Engineering Mode AA frame data header 03 target state value 1E 00 moving target distance 3C moving target energy value 00 00 Static target distance 39 Static target energy value 00 00 Detection distance 08 08 Maximum Motion Distance Door Maximum Static Distance Door 3C 22 05 03 04 06 05 Motion distance door energy value (9) 00 00 39 10 13 06 08 04 Static distance door energy values (9) 60 photosensitive 01 out status 55 00 tail verification F8 F7 F6 F5 End of frame

### 2.4 Radar command configuration method

### 2.4.1 Radar command configuration steps

The process of executing a configuration command by LD2410C radar consists of two parts: the upper computer "sends the command" and the radar "replies to the command ACK". If the radar does not reply with ACK or fails to reply with ACK, it means the radar fails to execute the configuration command.

As mentioned earlier, before sending any other commands to the radar, the developer needs to send the "enable configuration" command and then send the configuration command within the specified time. After the commands are configured, the "end configuration" command is sent to inform the radar that the configuration is finished.

For example, if you want to read the radar configuration parameters, first the host computer sends the "enable configuration" command; after receiving a successful radar ACK, then sends the "read parameters" command; after receiving a successful radar ACK, finally sends the After receiving successful radar ACK, then send "end configuration" command; after receiving successful radar ACK, it indicates that the complete action of reading parameters is finished.

The radar command configuration flow is shown in the following figure.

Page 24 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_025_figure_000.png)

Shenzhen Hi-Link Electronic Co.,Ltd

LD2410C

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_025_figure_003.png)

Figure 2 Radar command configuration process

Page 25 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_026_figure_000.png)

LD2410C

## 3 Revision records

<table><tr><td>Data</td><td>version</td><td>Modify the content</td></tr><tr><td>2022-6-24</td><td>1.01</td><td>Initial version</td></tr><tr><td>2022-07-01</td><td>1.02</td><td>Fix some incorrect descriptions, add restart and factory reset commands</td></tr><tr><td>2022-07-19</td><td>1.03</td><td>Correct the length values of some command instances</td></tr><tr><td>2022-08-26</td><td>1.04</td><td>Instructions for configuring commands to increase distance resolution</td></tr><tr><td>2022-09-20</td><td>1.05</td><td>Add protocols for Bluetooth</td></tr><tr><td>2023-02-21</td><td>1.06</td><td>Add instructions for outputting light sensitivity values and commands for setting auxiliary control functions</td></tr><tr><td>2024-08-05</td><td>1.07</td><td>Command instructions for adding background noise detection and sensitivity automatic configuration related functions</td></tr><tr><td>2024-11-22</td><td>1.08</td><td>Modify some instruction reply errors and add engineering mode data parsing</td></tr></table>


Page 26 / 27

---

![Figure](figures/HLK-LD2410C Serial communication protocol V1.07_page_027_figure_000.png)

LD2410C

4 Technical support and contact information

hī-Līnk

Shenzhen Hi-Link Electronic Co.,Ltd

Email: sales@hlktech.com

Website: www.hlktech.net

Page 27 / 27

