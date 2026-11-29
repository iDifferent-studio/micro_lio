/**
 ******************************************************************************
 * @file    platform_utils.c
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

#include "main.h"
#include "mx_gpio_default.h"
#include "mx_i3c1.h"
#include "stm32_utils_i3c.h"
#include "vl53l9_device.h"
#include "vl53l9_interface.h"
#include <stdbool.h>
#include <stdint.h>

#define FW_MAJOR (1U)
#define FW_MINOR (0U)
#define FW_PATCH (0U)
#define VL53L9_DAA_TIMEOUT_MS (5000U)

platform_gpio_t g_debug_gpio_1 = { LED_PIN, (void *)(uintptr_t)LED_PORT };
platform_gpio_t g_debug_gpio_2 = { TOF_SYNC_PIN, (void *)(uintptr_t)TOF_SYNC_PORT };

static volatile uint32_t g_platform_evt;

static int _valid_device(uint8_t id)
{
    return (id < NB_DEVICES);
}

platform_i3c_speed_status_t platform_i3c_set_speed(platform_i3c_speed_t speed)
{
    hal_i3c_handle_t *p_i3c = mx_i3c1_gethandle();
    hal_i3c_ctrl_config_t config;
    stm32_utils_i3c_ctrl_timing_config_t timing = {
        .clock_src_freq_hz = HAL_RCC_I3C1_GetKernelClkFreq(),
        .i3c_pp_freq_hz = (uint32_t)speed,
        .i2c_od_freq_hz = 1000000U, /* The timing utility divides by this even for a pure I3C bus. */
        .duty_cycle_purcent = 50U,
        .wait_time = STM32_UTILS_I3C_ACTIVITY_STATE_0,
        .bus_type = STM32_UTILS_I3C_PURE_I3C_BUS
    };

    if ((speed != PLATFORM_I3C_1_MHZ) && (speed != PLATFORM_I3C_6_MHZ) &&
        (speed != PLATFORM_I3C_12_MHZ))
    {
        return PLATFORM_I3C_SPEED_INVALID;
    }

    if ((p_i3c == NULL) || (HAL_I3C_GetState(p_i3c) != HAL_I3C_STATE_IDLE))
    {
        return PLATFORM_I3C_SPEED_NOT_IDLE;
    }

    if (STM32_UTILS_I3C_CTRL_ComputeTiming(&timing, &config.timing_reg0,
                                            &config.timing_reg1) != STM32_UTILS_I3C_OK)
    {
        return PLATFORM_I3C_SPEED_TIMING_ERROR;
    }

    if (HAL_I3C_CTRL_SetConfig(p_i3c, &config) != HAL_OK)
    {
        return PLATFORM_I3C_SPEED_CONFIG_ERROR;
    }

    return PLATFORM_I3C_SPEED_OK;
}

int platform_get_version(platform_version_t *version)
{
    if (version == NULL)
    {
        return -1;
    }

    version->interface = (_version_t){ .major = INTERFACE_MAJOR, .minor = INTERFACE_MINOR, .patch = INTERFACE_PATCH };
    version->firmware = (_version_t){ .major = FW_MAJOR, .minor = FW_MINOR, .patch = FW_PATCH };
    version->driver = (_version_t){ .major = VL53L9_CORE_MAJOR, .minor = VL53L9_CORE_MINOR, .patch = VL53L9_CORE_PATCH };
    version->board_name[0] = '\0';
    return 0;
}

int platform_power_reset(uint8_t id)
{
    if (!_valid_device(id))
    {
        return -1;
    }

    (void)platform_ctrl_gpio(device[id].xshut, PLATFORM_GPIO_STATE_RESET);
    HAL_Delay(50U);
    (void)platform_ctrl_gpio(device[id].xshut, PLATFORM_GPIO_STATE_SET);
    HAL_Delay(50U);
    return 0;
}

int platform_power_enable(uint8_t id)
{
    if (!_valid_device(id))
    {
        return -1;
    }
    (void)platform_ctrl_gpio(device[id].xshut, PLATFORM_GPIO_STATE_SET);
    HAL_Delay(50U);
    return 0;
}

int platform_power_disable(uint8_t id)
{
    if (!_valid_device(id))
    {
        return -1;
    }
    (void)platform_ctrl_gpio(device[id].xshut, PLATFORM_GPIO_STATE_RESET);
    HAL_Delay(50U);
    return 0;
}

int platform_set_device_address(uint8_t id, uint8_t address)
{
    if (!_valid_device(id) || (address > 0x7FU) || (device[id].bus_type != PLATFORM_BUS_I2C))
    {
        return -1;
    }
    device[id].address = address;
    return 0;
}

int platform_assign_dynamic_address(void)
{
    return platform_assign_dynamic_address_multisensor();
}

int platform_assign_dynamic_address_multisensor(void)
{
    hal_i3c_handle_t *p_i3c = mx_i3c1_gethandle();
    hal_i3c_ctrl_device_config_t bus_devices[NB_DEVICES];
    uint8_t assigned[NB_DEVICES] = { 0U };
    hal_i3c_dyn_addr_opt_t option = HAL_I3C_DYN_ADDR_RSTDAA_THEN_ENTDAA;
    uint32_t assigned_count = 0U;
    hal_status_t status;
    hal_i3c_target_detection_status_t detection;

    if (p_i3c == NULL)
    {
        return -1;
    }

    for (uint32_t index = 0U; index < NB_DEVICES; index++)
    {
        if (device[index].bus_type != PLATFORM_BUS_I3C)
        {
            return -1;
        }
        device[index].bus = p_i3c;
    }

    do
    {
        uint64_t payload = 0U;
        status = HAL_I3C_CTRL_DynAddrAssign(p_i3c, &payload, option, &detection, VL53L9_DAA_TIMEOUT_MS);
        if (status != HAL_OK)
        {
            return -1;
        }
        option = HAL_I3C_DYN_ADDR_ONLY_ENTDAA;

        if (detection == HAL_I3C_TGT_DETECTED)
        {
            uint8_t instance_id = HAL_I3C_GET_MIPIID(payload);
            uint32_t index;
            for (index = 0U; index < NB_DEVICES; index++)
            {
                if ((device[index].instance_id == instance_id) && (assigned[index] == 0U))
                {
                    break;
                }
            }
            if ((index == NB_DEVICES) || (assigned_count >= NB_DEVICES))
            {
                return -1;
            }

            status = HAL_I3C_CTRL_SetDynAddr(p_i3c, device[index].address);
            if (status != HAL_OK)
            {
                return -1;
            }

            bus_devices[assigned_count].device_index = (uint8_t)assigned_count;
            bus_devices[assigned_count].tgt_dynamic_addr = device[index].address;
            bus_devices[assigned_count].ibi_ack = HAL_I3C_CTRL_IBI_ACK_DISABLED;
            bus_devices[assigned_count].ibi_payload = HAL_I3C_CTRL_IBI_PAYLOAD_DISABLED;
            bus_devices[assigned_count].ctrl_role_req_ack = HAL_I3C_CTRL_ROLE_ACK_DISABLED;
            bus_devices[assigned_count].ctrl_stop_transfer = HAL_I3C_CTRL_STOP_TRANSFER_DISABLED;
            assigned[index] = 1U;
            assigned_count++;
        }
    } while (detection == HAL_I3C_TGT_DETECTED);

    if ((assigned_count != NB_DEVICES) ||
        (HAL_I3C_CTRL_SetConfigBusDevices(p_i3c, bus_devices, assigned_count) != HAL_OK))
    {
        return -1;
    }
    return 0;
}

int platform_ctrl_gpio(platform_gpio_t gpio, platform_gpio_state_t state)
{
    hal_gpio_t port = (hal_gpio_t)(uintptr_t)gpio.port;
    switch (state)
    {
        case PLATFORM_GPIO_STATE_RESET:
            HAL_GPIO_WritePin(port, gpio.pin, HAL_GPIO_PIN_RESET);
            break;
        case PLATFORM_GPIO_STATE_SET:
            HAL_GPIO_WritePin(port, gpio.pin, HAL_GPIO_PIN_SET);
            break;
        case PLATFORM_GPIO_STATE_TOGGLE:
            HAL_GPIO_TogglePin(port, gpio.pin);
            break;
        default:
            return -1;
    }
    return 0;
}

int platform_profiler_enable(void)
{
    return 0;
}

int platform_profiler_disable(void)
{
    return 0;
}

uint32_t platform_profiler_get_timestamp(void)
{
    return HAL_GetTick();
}

uint32_t platform_profiler_convert_to_us(uint32_t timestamp)
{
    return timestamp * 1000U;
}

int platform_enable_event(platform_event_t event)
{
    if (event != PLATFORM_GPIO_IT_EVT)
    {
        return -1;
    }
    g_platform_evt &= ~(uint32_t)PLATFORM_GPIO_IT_EVT;
    return 0;
}

int platform_disable_event(platform_event_t event)
{
    if (event != PLATFORM_GPIO_IT_EVT)
    {
        return -1;
    }
    g_platform_evt &= ~(uint32_t)PLATFORM_GPIO_IT_EVT;
    return 0;
}

int platform_wait_for_event(platform_event_t event, uint32_t timeout_ms)
{
    uint32_t start = HAL_GetTick();

    if (event != PLATFORM_GPIO_IT_EVT)
    {
        return -1;
    }
    while ((uint32_t)(HAL_GetTick() - start) < timeout_ms)
    {
        if (HAL_GPIO_ReadPin((hal_gpio_t)(uintptr_t)device[0].intr.port, device[0].intr.pin) == HAL_GPIO_PIN_RESET)
        {
            g_platform_evt |= (uint32_t)PLATFORM_GPIO_IT_EVT;
            return 0;
        }
    }
    return -1;
}

int platform_acknowledge_event(platform_event_t event)
{
    if (event != PLATFORM_GPIO_IT_EVT)
    {
        return -1;
    }
    g_platform_evt &= ~(uint32_t)PLATFORM_GPIO_IT_EVT;
    return 0;
}

int platform_get_event_status(platform_event_t event, bool *active)
{
    if ((event != PLATFORM_GPIO_IT_EVT) || (active == NULL))
    {
        return -1;
    }

    *active = (HAL_GPIO_ReadPin((hal_gpio_t)(uintptr_t)device[0].intr.port, device[0].intr.pin) ==
               HAL_GPIO_PIN_RESET);
    if (*active)
    {
        g_platform_evt |= (uint32_t)PLATFORM_GPIO_IT_EVT;
    }
    return 0;
}

int platform_start_csi_pipe(uint8_t *buff_csi)
{
    (void)buff_csi;
    return -1;
}

int platform_stop_csi_pipe(void)
{
    return -1;
}
