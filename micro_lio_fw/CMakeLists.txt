# file-format: 1.0.0
cmake_minimum_required(VERSION 3.30)

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)
set(CMAKE_C_COMPILER_FORCED TRUE)
set(CMAKE_CXX_COMPILER_FORCED TRUE)

include(cmake/target.cmake)
include(cmake/${TOOLCHAIN_FILE})

project(micro_lio)
add_executable(micro_lio)
enable_language(C CXX ASM)
include(cmake/files.cmake)
include(cmake/flags.cmake)
include(cmake/components.cmake)

if(NOT "Cvendor:STMicroelectronics#Cclass:Device#Cgroup:STM32 HAL UTILS#Csub:I3C#Cversion:2.0.0" IN_LIST CMSIS_COMPONENTS_LIST)
  target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    stm32c5xx_drivers/utils/i3c_timing/stm32_utils_i3c.c
  )
  target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    stm32c5xx_drivers/utils/i3c_timing
  )
endif()

if(NOT "Cvendor:STMicroelectronics#Cclass:USB#Cgroup:USBX Controllers Driver#Csub:Device#Cversion:6.5.1" IN_LIST CMSIS_COMPONENTS_LIST)
  set(USBX_DCD_DIR middleware/usbx/interfaces/usbx_stm32_device_controllers)
  target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${USBX_DCD_DIR})
  target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    ${USBX_DCD_DIR}/ux_dcd_stm32_callback.c
    ${USBX_DCD_DIR}/ux_dcd_stm32_endpoint_create.c
    ${USBX_DCD_DIR}/ux_dcd_stm32_endpoint_destroy.c
    ${USBX_DCD_DIR}/ux_dcd_stm32_endpoint_reset.c
    ${USBX_DCD_DIR}/ux_dcd_stm32_endpoint_stall.c
    ${USBX_DCD_DIR}/ux_dcd_stm32_endpoint_status.c
    ${USBX_DCD_DIR}/ux_dcd_stm32_frame_number_get.c
    ${USBX_DCD_DIR}/ux_dcd_stm32_function.c
    ${USBX_DCD_DIR}/ux_dcd_stm32_initialize.c
    ${USBX_DCD_DIR}/ux_dcd_stm32_initialize_complete.c
    ${USBX_DCD_DIR}/ux_dcd_stm32_register_callback.c
    ${USBX_DCD_DIR}/ux_dcd_stm32_transfer_abort.c
    ${USBX_DCD_DIR}/ux_dcd_stm32_transfer_run.c
    ${USBX_DCD_DIR}/ux_dcd_stm32_uninitialize.c
  )
endif()

# Stubs to be able to add compiler flag overrides, e.g. -Os
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
  misc.c
  usb_stream.c
  raw2pcd.c
  middleware/raw2pcd/vl53l9_calib_utils.c
  middleware/raw2pcd/algo/confidence.c
  middleware/raw2pcd/algo/distance_calibration.c
  middleware/raw2pcd/algo/radial_to_perp.c
)

target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC
  part_drivers/vl53l9
  utilities/vl53l9-common
  utilities/vl53l9-common/vl53l9
  utilities/vl53l9-common/platform
  middleware/raw2pcd
)

target_compile_definitions(${CMAKE_PROJECT_NAME} PUBLIC
  # CDC polling I/O uses the application buffers directly.
  UX_DEVICE_ENDPOINT_BUFFER_OWNER=1
  UX_DEVICE_CLASS_CDC_ACM_ZERO_COPY
)

target_compile_options(${CMAKE_PROJECT_NAME} PUBLIC
  # Add additional compiler flags here
)

if(CMAKE_BUILD_TYPE STREQUAL "debug_GCC_STM32C552KEU6")
  target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE -O2)
endif()

target_link_options(${CMAKE_PROJECT_NAME} PUBLIC
  # Add additional linker flags here
)

target_link_directories(${CMAKE_PROJECT_NAME} PUBLIC
  # Add additional linker search directories here
)

target_link_libraries(${CMAKE_PROJECT_NAME} PUBLIC
  # Add additional linker libraries here
)
