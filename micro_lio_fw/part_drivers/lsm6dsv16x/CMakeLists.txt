# origin-pack: STMicroelectronics::lsm6dsv16x_part_drivers@1.1.0
# file-format: 1.0.0
project(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0)
cmake_minimum_required(VERSION 3.30)
add_library(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE)

# List of all CMSIS properties that influence conditions for this package


# Device specific defined symbols








# Enable all components in this package
if(CMSIS_ENTIRE_STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0)
  list(APPEND CMSIS_COMPONENTS_LIST "Cvendor:STMicroelectronics#Cclass:Board Part#Cgroup:Sensor#Csub:LSM6DSV16X Reg#Cversion:6.1.1")
  list(APPEND CMSIS_COMPONENTS_LIST "Cvendor:STMicroelectronics#Cclass:Board Part#Cgroup:Sensor#Csub:LSM6DSV16X Core#Cversion:1.1.0")
  list(APPEND CMSIS_COMPONENTS_LIST "Cvendor:STMicroelectronics#Cclass:Board Part#Cgroup:Sensor#Csub:LSM6DSV16X IO#Cvariant:I2C Polling#Cversion:1.1.0")
  list(APPEND CMSIS_COMPONENTS_LIST "Cvendor:STMicroelectronics#Cclass:Board Part#Cgroup:Sensor#Csub:LSM6DSV16X IO#Cvariant:SPI Polling#Cversion:1.1.0")
  list(APPEND CMSIS_COMPONENTS_LIST "Cvendor:STMicroelectronics#Cclass:Board Part#Cgroup:Sensor#Csub:LSM6DSV16X IO#Cvariant:I3C Polling#Cversion:1.1.0")
  list(APPEND CMSIS_COMPONENTS_LIST "Cvendor:STMicroelectronics#Cclass:Board Part#Cgroup:Sensor#Csub:LSM6DSV16X IO#Cvariant:Custom#Cversion:1.1.0")
endif()

# All conditions used by this package

# condition: STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0:LSM6DSV16X CFG Condition
# description: STMicroelectronics configuration for LSM6DSV16X part driver
set(STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_CFG_Condition "1")
message(DEBUG "CMSIS condition STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_CFG_Condition enabled")


# condition: STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0:LSM6DSV16X Core Condition
# description: STMicroelectronics LSM6DSV16X Core Driver
set(STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_Core_Condition "$<AND:$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Board Part#.*Cgroup:Sensor#.*Csub:LSM6DSV16X IO(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Board Part#.*Cgroup:Sensor#.*Csub:LSM6DSV16X Reg(#.*|$)>,>>>")
message(DEBUG "CMSIS condition STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_Core_Condition enabled")


# condition: STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0:LSM6DSV16X Custom IO Condition
# description: 
set(STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_Custom_IO_Condition "1")
message(DEBUG "CMSIS condition STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_Custom_IO_Condition enabled")


# condition: STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0:LSM6DSV16X IO I2C Polling Condition
# description: STMicroelectronics LSM6DSV16X IO I2C Polling Driver
set(STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_I2C_Polling_Condition "$<AND:$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:I2C(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:GPIO(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:EXTI(#.*|$)>,>>>")
message(DEBUG "CMSIS condition STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_I2C_Polling_Condition enabled")


# condition: STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0:LSM6DSV16X IO I3C Polling Condition
# description: STMicroelectronics LSM6DSV16X IO I3C Polling Driver
set(STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_I3C_Polling_Condition "$<AND:$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:I3C(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:GPIO(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:EXTI(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL UTILS#.*Csub:I3C(#.*|$)>,>>>")
message(DEBUG "CMSIS condition STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_I3C_Polling_Condition enabled")


# condition: STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0:LSM6DSV16X IO SPI Polling Condition
# description: STMicroelectronics LSM6DSV16X IO SPI Polling Driver
set(STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_SPI_Polling_Condition "$<AND:$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:SPI(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:GPIO(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:EXTI(#.*|$)>,>>>")
message(DEBUG "CMSIS condition STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_SPI_Polling_Condition enabled")

# Files and components in this package
if("Cvendor:STMicroelectronics#Cclass:Board Part#Cgroup:Sensor#Csub:LSM6DSV16X Reg#Cversion:6.1.1" IN_LIST CMSIS_COMPONENTS_LIST)  # https://github.com/STMicroelectronics/lsm6dsv16x-pid/releases/tag/v6.1.1
  message(DEBUG "Using component Board_Part_Sensor_LSM6DSV16X_Reg_6_1_1")
  target_compile_definitions(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "-DCMSIS_USE_Board_Part_Sensor_LSM6DSV16X_Reg_6_1_1=1")
  target_include_directories(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "${CMAKE_CURRENT_LIST_DIR}/regs")
  target_sources(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "${CMAKE_CURRENT_LIST_DIR}/regs/lsm6dsv16x_reg.c")
endif()

if("Cvendor:STMicroelectronics#Cclass:Board Part#Cgroup:Sensor#Csub:LSM6DSV16X Core#Cversion:1.1.0" IN_LIST CMSIS_COMPONENTS_LIST)  # Driver for LSM6DSV16X MEMS sensor
  message(DEBUG "Using component Board_Part_Sensor_LSM6DSV16X_Core_1_1_0")
  target_compile_definitions(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_Core_Condition}:-DCMSIS_USE_Board_Part_Sensor_LSM6DSV16X_Core_1_1_0=1>")
  target_include_directories(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_Core_Condition}:${CMAKE_CURRENT_LIST_DIR}/.>")
  target_sources(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_Core_Condition}:${CMAKE_CURRENT_LIST_DIR}/lsm6dsv16x.c>")
endif()

if("Cvendor:STMicroelectronics#Cclass:Board Part#Cgroup:Sensor#Csub:LSM6DSV16X IO#Cvariant:I2C Polling#Cversion:1.1.0" IN_LIST CMSIS_COMPONENTS_LIST)  # I2C IO in polling mode for LSM6DSV16X MEMS sensor
  message(DEBUG "Using component Board_Part_Sensor_LSM6DSV16X_IO_I2C_Polling_1_1_0")
  target_compile_definitions(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_I2C_Polling_Condition}:-DCMSIS_USE_Board_Part_Sensor_LSM6DSV16X_IO_I2C_Polling_1_1_0=1>")
  target_include_directories(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_I2C_Polling_Condition}:${CMAKE_CURRENT_LIST_DIR}/interfaces/i2c>")
  target_sources(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_I2C_Polling_Condition}:${CMAKE_CURRENT_LIST_DIR}/interfaces/i2c/lsm6dsv16x_io.c>")
endif()

if("Cvendor:STMicroelectronics#Cclass:Board Part#Cgroup:Sensor#Csub:LSM6DSV16X IO#Cvariant:SPI Polling#Cversion:1.1.0" IN_LIST CMSIS_COMPONENTS_LIST)  # SPI IO in polling mode for LSM6DSV16X MEMS sensor
  message(DEBUG "Using component Board_Part_Sensor_LSM6DSV16X_IO_SPI_Polling_1_1_0")
  target_compile_definitions(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_SPI_Polling_Condition}:-DCMSIS_USE_Board_Part_Sensor_LSM6DSV16X_IO_SPI_Polling_1_1_0=1>")
  target_include_directories(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_SPI_Polling_Condition}:${CMAKE_CURRENT_LIST_DIR}/interfaces/spi>")
  target_sources(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_SPI_Polling_Condition}:${CMAKE_CURRENT_LIST_DIR}/interfaces/spi/lsm6dsv16x_io.c>")
endif()

if("Cvendor:STMicroelectronics#Cclass:Board Part#Cgroup:Sensor#Csub:LSM6DSV16X IO#Cvariant:I3C Polling#Cversion:1.1.0" IN_LIST CMSIS_COMPONENTS_LIST)  # I3C IO in polling mode for LSM6DSV16X MEMS sensor
  message(DEBUG "Using component Board_Part_Sensor_LSM6DSV16X_IO_I3C_Polling_1_1_0")
  target_compile_definitions(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_I3C_Polling_Condition}:-DCMSIS_USE_Board_Part_Sensor_LSM6DSV16X_IO_I3C_Polling_1_1_0=1>")
  target_include_directories(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_I3C_Polling_Condition}:${CMAKE_CURRENT_LIST_DIR}/interfaces/i3c>")
  target_sources(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_IO_I3C_Polling_Condition}:${CMAKE_CURRENT_LIST_DIR}/interfaces/i3c/lsm6dsv16x_io.c>")
endif()

if("Cvendor:STMicroelectronics#Cclass:Board Part#Cgroup:Sensor#Csub:LSM6DSV16X IO#Cvariant:Custom#Cversion:1.1.0" IN_LIST CMSIS_COMPONENTS_LIST)  # Custom I/O layer for LSM6DSV16X IO
  message(DEBUG "Using component Board_Part_Sensor_LSM6DSV16X_IO_Custom_1_1_0")
  target_compile_definitions(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_Custom_IO_Condition}:-DCMSIS_USE_Board_Part_Sensor_LSM6DSV16X_IO_Custom_1_1_0=1>")
  target_include_directories(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_Custom_IO_Condition}:${CMAKE_CURRENT_LIST_DIR}/interfaces/custom>")
  if(EXISTS ${CMSIS_RTE_FOLDER}/Board Part/lsm6dsv16x_io.c)
    target_sources(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_Custom_IO_Condition}:${CMSIS_RTE_FOLDER}/Board Part/lsm6dsv16x_io.c>")
  else()
    target_sources(STMicroelectronics_lsm6dsv16x_part_drivers_1_1_0 INTERFACE "$<${STMicroelectronics.lsm6dsv16x_part_drivers.1.1.0_LSM6DSV16X_Custom_IO_Condition}:${CMAKE_CURRENT_LIST_DIR}/interfaces/custom/lsm6dsv16x_io.c>")
  endif()
endif()

