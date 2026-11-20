# origin-pack: generated_STMicroelectronics::lsm6dsv16x_part_drivers@0.5.0
# file-format: 1.0.0
project(generated_STMicroelectronics_lsm6dsv16x_part_drivers_0_5_0)
cmake_minimum_required(VERSION 3.30)
add_library(generated_STMicroelectronics_lsm6dsv16x_part_drivers_0_5_0 INTERFACE)

# List of all CMSIS properties that influence conditions for this package


# Device specific defined symbols








# Enable all components in this package
if(CMSIS_ENTIRE_generated_STMicroelectronics_lsm6dsv16x_part_drivers_0_5_0)
  list(APPEND CMSIS_COMPONENTS_LIST "Cvendor:STMicroelectronics#Cclass:Board Part#Cgroup:STM32CubeMX2 Config#Csub:LSM6DSV16X#Cversion:1.1.0#generated:true")
endif()

# All conditions used by this package

# condition: generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0:LSM6DSV16X CFG Condition
# description: STMicroelectronics configuration for LSM6DSV16X part driver
set(generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_CFG_Condition "$<AND:$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Board Part#.*Cgroup:Sensor#.*Csub:LSM6DSV16X Core(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Board Part#.*Cgroup:Sensor#.*Csub:LSM6DSV16X IO#.*Cvariant:SPI Polling(#.*|$)>,>>>")
message(DEBUG "CMSIS condition generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_CFG_Condition enabled")


# condition: generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0:LSM6DSV16X Core Condition
# description: STMicroelectronics LSM6DSV16X Core Driver
set(generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_Core_Condition "$<AND:$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Board Part#.*Cgroup:Sensor#.*Csub:LSM6DSV16X IO(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Board Part#.*Cgroup:Sensor#.*Csub:LSM6DSV16X Reg(#.*|$)>,>>>")
message(DEBUG "CMSIS condition generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_Core_Condition enabled")


# condition: generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0:LSM6DSV16X Custom IO Condition
# description: 
set(generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_Custom_IO_Condition "1")
message(DEBUG "CMSIS condition generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_Custom_IO_Condition enabled")


# condition: generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0:LSM6DSV16X IO I2C Polling Condition
# description: STMicroelectronics LSM6DSV16X IO I2C Polling Driver
set(generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_IO_I2C_Polling_Condition "$<AND:$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:I2C(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:GPIO(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:EXTI(#.*|$)>,>>>")
message(DEBUG "CMSIS condition generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_IO_I2C_Polling_Condition enabled")


# condition: generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0:LSM6DSV16X IO I3C Polling Condition
# description: STMicroelectronics LSM6DSV16X IO I3C Polling Driver
set(generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_IO_I3C_Polling_Condition "$<AND:$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:I3C(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:GPIO(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:EXTI(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL UTILS#.*Csub:I3C(#.*|$)>,>>>")
message(DEBUG "CMSIS condition generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_IO_I3C_Polling_Condition enabled")


# condition: generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0:LSM6DSV16X IO SPI Polling Condition
# description: STMicroelectronics LSM6DSV16X IO SPI Polling Driver
set(generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_IO_SPI_Polling_Condition "$<AND:$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:SPI(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:GPIO(#.*|$)>,>>,$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Device#.*Cgroup:STM32 HAL#.*Csub:EXTI(#.*|$)>,>>>")
message(DEBUG "CMSIS condition generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_IO_SPI_Polling_Condition enabled")

# Files and components in this package
if("Cvendor:STMicroelectronics#Cclass:Board Part#Cgroup:STM32CubeMX2 Config#Csub:LSM6DSV16X#Cversion:1.1.0#generated:true" IN_LIST CMSIS_COMPONENTS_LIST)  # TO BE DEFINED
  message(DEBUG "Using component generated_Board_Part_STM32CubeMX2_Config_LSM6DSV16X_1_1_0")
  target_compile_definitions(generated_STMicroelectronics_lsm6dsv16x_part_drivers_0_5_0 INTERFACE "$<${generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_CFG_Condition}:-DCMSIS_USE_generated_Board_Part_STM32CubeMX2_Config_LSM6DSV16X_1_1_0=1>")
  target_include_directories(generated_STMicroelectronics_lsm6dsv16x_part_drivers_0_5_0 INTERFACE "$<${generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_CFG_Condition}:${CMAKE_CURRENT_LIST_DIR}/.>")
  target_sources(generated_STMicroelectronics_lsm6dsv16x_part_drivers_0_5_0 INTERFACE "$<${generated_STMicroelectronics.lsm6dsv16x_part_drivers.0.5.0_LSM6DSV16X_CFG_Condition}:${CMAKE_CURRENT_LIST_DIR}/mx_lsm6dsv16x.c>")
endif()

