/**
 ******************************************************************************
 * @file    vl53l9_device.c
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */

#include "mx_gpio_default.h"
#include "mx_i3c1.h"
#include "vl53l9_device.h"
#include <stdint.h>

vl53l9_device_t device[NB_DEVICES] = {
    {
        .bus = NULL,
        .bus_type = PLATFORM_BUS_I3C,
        .bus_property = PLATFORM_BUS_PROPERTY_NONE,
        .address = VL53L9_DEFAULT_ADDRESS,
        .vdda = VDDA_2V8,
        .vddio = VDDIO_1V8,
        .ext_clock = 16000000U,
        .instance_id = 0U,
        .intr = { .pin = TOF_INT_PIN, .port = (void *)(uintptr_t)TOF_INT_PORT },
        .xshut = { .pin = TOF_EN_PIN, .port = (void *)(uintptr_t)TOF_EN_PORT }
    }
};
