# file-format: 1.0.0
if(CMAKE_BUILD_TYPE STREQUAL "debug_GCC_STM32C552KEU6")
  target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    main.c
    main.h
    part_drivers/vl53l9/vl53l9.c
    utilities/vl53l9-common/vl53l9/vl53l9_device.c
    utilities/vl53l9-common/vl53l9/vl53l9_platform.c
    utilities/vl53l9-common/vl53l9/vl53l9_utils.c
    utilities/vl53l9-common/platform/platform_utils.c
  )
endif()
