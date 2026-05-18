# Equilibrio PDB Controller

Firmware project for the **Equilibrio PDB Controller**, based on the **STM32L432KC**.

This repository contains the embedded project configuration, peripheral setup, and sensor interface libraries used for the PDB controller board.

## Getting Started

Clone the repository:

```bash 
git clone https://github.com/KRGRS/Equilibrio_PDB_Controller.git
``` 

Open the project with the STM32Cube Extension in VSCode. (Alternatively MXCube should also work). 

## Current Peripheral Configuration

The project is currently set up for the following peripherals on the STM32F446RET6:
- System clock configuration -> SysTick with TIM6
- I2C1 & I2C2 (I2C1 = LED_I2C1; I2C2 = Sensors)
- SPI (LoRa)
- Serial Wire debug
- GPIOs
- UART1 (over CP2102N -> USB)

## Included Sensor / Module Libraries

The repository currently includes drivers or integration code for:
- INA745BIRELR — Texas Instruments power monitor
- TMP116NAIDRV — Texas Instruments temperature sensor
- SX126x LoRa module

## Intellisense resp. includes 

Once you create a new file inside the folder open the CMakeLists.txt in the project root and do CTRL+S. CMake should automatically see the new files and generate the build files for them. After this the intellisense for the new files should work automatically. 

PROBABLY DOES NOT WORK ANYMORE!!
## Build from console: 
For setting the right preset we can do: 
```bash 
cmake --preset Debug
```

For building the project from console (if the vscode extension does not show a build option): 

```bash
cmake --build --preset Debug
```

# CMSIS FreeRTOS 

Seems like the STM32 expects us to use the CMSIS API for the FreeRTOS stuff, to see the functions and arguments have a look at [CMSIS-RTOS2](https://arm-software.github.io/CMSIS_5/RTOS2/html/index.html) 

# TODOs

Overall in the project are now TODOs where I see some potential to adjust fix some things. To see them cleanly in a tree view install: https://marketplace.visualstudio.com/items?itemName=Gruntfuggly.todo-tree. Then you can select it in the bar on the left hand side and see all todos. 

# How to flash the file to the STM32 with cli 

`STM32_Programmer_CLI -c port=SWD -w ./build/Debug/Equilibrio_PDB_ControllerV2.elf -v -rst`

# EquiTrace Debug Protocol

## Frame Format 

[0] 0xA5 Magic Byte 1
[1] 0xA5 Magic Byte 2
[2] version e.g. 0x01
[3] type => follows after
[4] sensor ID / Task ID / MCU ID  
[5] seq => counter 0-255
[6] len => Payload length in bytes
[7..] payload 
[last - 2] crc_low 
[last - 1] crc_high

### Types 

0x01
-	RESERVED
0x09
0x0A = INA_MEAS
0x0B = TEMP_MEAS
0x0C = tbd

0xEF = Human Readable message; 

