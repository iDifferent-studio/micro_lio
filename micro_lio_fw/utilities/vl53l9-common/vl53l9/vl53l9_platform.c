/**
 ******************************************************************************
 * @file    vl53l9_platform.c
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
#include "vl53l9_platform.h"
#include "vl53l9_interface.h"
#include <string.h>

#define VL53L9_I3C_WRITE_CHUNK_SIZE (64U)
#define VL53L9_I3C_TRANSFER_TIMEOUT_MS (100U)
#define VL53L9_I3C_READ_TIMEOUT_MS (1000U)

typedef struct {
    hal_i3c_handle_t *volatile bus;
    hal_i3c_transfer_ctx_t context;
    hal_i3c_private_desc_t descriptors[2];
    uint32_t control_buffer[2];
    uint8_t address_buffer[2];
    volatile uint8_t transfer_complete;
    volatile uint8_t error;
} vl53l9_i3c_async_t;

static vl53l9_i3c_async_t async_transfer;

static int _i3c_transfer(vl53l9_device_t *p_device, uint16_t address,
                         const uint8_t *p_write_data, uint32_t write_size,
                         uint8_t *p_read_data, uint32_t read_size)
{
    hal_i3c_handle_t *p_i3c;
    hal_i3c_transfer_ctx_t context = { 0 };
    hal_i3c_private_desc_t descriptors[2];
    uint32_t control_buffer[2];
    uint8_t tx_buffer[VL53L9_I3C_WRITE_CHUNK_SIZE];
    uint32_t descriptor_count;
    uint32_t tx_size;
    hal_status_t status;

    if ((p_device == NULL) || (p_device->bus == NULL) || (p_device->address > 0x7FU) ||
        ((write_size != 0U) && (p_write_data == NULL)) ||
        ((read_size != 0U) && (p_read_data == NULL)) ||
        ((write_size == 0U) && (read_size == 0U)) ||
        (write_size + 2U > sizeof(tx_buffer)))
    {
        return VL53L9_ERROR_PLATFORM;
    }

    p_i3c = (hal_i3c_handle_t *)p_device->bus;
    if (async_transfer.bus == p_i3c)
    {
        return VL53L9_ERROR_PLATFORM;
    }
    tx_buffer[0] = (uint8_t)(address >> 8);
    tx_buffer[1] = (uint8_t)address;
    if (write_size != 0U)
    {
        (void)memcpy(&tx_buffer[2], p_write_data, write_size);
    }

    descriptors[0].tgt_addr = p_device->address;
    descriptors[0].data_size_byte = write_size + 2U;
    descriptors[0].direction = HAL_I3C_DIRECTION_WRITE;
    descriptor_count = 1U;
    tx_size = write_size + 2U;

    if (read_size != 0U)
    {
        descriptors[1].tgt_addr = p_device->address;
        descriptors[1].data_size_byte = read_size;
        descriptors[1].direction = HAL_I3C_DIRECTION_READ;
        descriptor_count = 2U;
    }

    status = HAL_I3C_CTRL_InitTransferCtxTc(&context, control_buffer, descriptor_count);
    if (status != HAL_OK)
    {
        return VL53L9_ERROR_PLATFORM;
    }

    status = HAL_I3C_CTRL_InitTransferCtxTx(&context, tx_buffer, tx_size);
    if (status != HAL_OK)
    {
        return VL53L9_ERROR_PLATFORM;
    }

    if (read_size != 0U)
    {
        status = HAL_I3C_CTRL_InitTransferCtxRx(&context, p_read_data, read_size);
        if (status != HAL_OK)
        {
            return VL53L9_ERROR_PLATFORM;
        }
    }

    status = HAL_I3C_CTRL_BuildTransferCtxPrivate(
        &context, descriptors, descriptor_count, HAL_I3C_PRIVATE_WITHOUT_ARB_RESTART);
    if (status != HAL_OK)
    {
        return VL53L9_ERROR_PLATFORM;
    }

    status = HAL_I3C_CTRL_Transfer(p_i3c, &context,
                                   (read_size != 0U) ? VL53L9_I3C_READ_TIMEOUT_MS :
                                                       VL53L9_I3C_TRANSFER_TIMEOUT_MS);
    return (status == HAL_OK) ? VL53L9_ERROR_NONE : VL53L9_ERROR_PLATFORM;
}

int vl53l9_read(void *const p_dev, uint16_t address, uint8_t *p_values, uint32_t size)
{
    if ((p_values == NULL) || (size == 0U))
    {
        return VL53L9_ERROR_PLATFORM;
    }

    return _i3c_transfer((vl53l9_device_t *)p_dev, address, NULL, 0U, p_values, size);
}

int vl53l9_read_async(void *const p_dev, uint16_t address, volatile uint8_t *p_values, uint32_t size)
{
    vl53l9_device_t *p_device = (vl53l9_device_t *)p_dev;
    hal_i3c_handle_t *p_i3c;
    hal_i3c_ctrl_fifo_config_t fifo_config;
    hal_status_t status;

    if ((p_device == NULL) || (p_device->bus == NULL) || (p_device->address > 0x7FU) ||
        (p_values == NULL) || (size == 0U) || (size > UINT16_MAX) ||
        (async_transfer.bus != NULL))
    {
        return VL53L9_ERROR_PLATFORM;
    }

    p_i3c = (hal_i3c_handle_t *)p_device->bus;
    if ((p_i3c->hdma_tc == NULL) || (p_i3c->hdma_tx == NULL) || (p_i3c->hdma_rx == NULL) ||
        (HAL_I3C_GetState(p_i3c) != HAL_I3C_STATE_IDLE) ||
        (HAL_DMA_GetState(p_i3c->hdma_tc) != HAL_DMA_STATE_IDLE) ||
        (HAL_DMA_GetState(p_i3c->hdma_tx) != HAL_DMA_STATE_IDLE) ||
        (HAL_DMA_GetState(p_i3c->hdma_rx) != HAL_DMA_STATE_IDLE))
    {
        return VL53L9_ERROR_PLATFORM;
    }
    HAL_I3C_CTRL_GetConfigFifo(p_i3c, &fifo_config);
    if ((fifo_config.ctrl_fifo != HAL_I3C_CTRL_FIFO_CONTROL_ONLY) ||
        (fifo_config.tx_fifo_threshold != HAL_I3C_TX_FIFO_THRESHOLD_1_8) ||
        (fifo_config.rx_fifo_threshold != HAL_I3C_RX_FIFO_THRESHOLD_1_8))
    {
        return VL53L9_ERROR_PLATFORM;
    }

    (void)memset(&async_transfer.context, 0, sizeof(async_transfer.context));
    async_transfer.address_buffer[0] = (uint8_t)(address >> 8);
    async_transfer.address_buffer[1] = (uint8_t)address;
    async_transfer.descriptors[0].tgt_addr = p_device->address;
    async_transfer.descriptors[0].data_size_byte = sizeof(async_transfer.address_buffer);
    async_transfer.descriptors[0].direction = HAL_I3C_DIRECTION_WRITE;
    async_transfer.descriptors[1].tgt_addr = p_device->address;
    async_transfer.descriptors[1].data_size_byte = size;
    async_transfer.descriptors[1].direction = HAL_I3C_DIRECTION_READ;

    status = HAL_I3C_CTRL_InitTransferCtxTc(&async_transfer.context, async_transfer.control_buffer, 2U);
    if (status == HAL_OK)
    {
        status = HAL_I3C_CTRL_InitTransferCtxTx(&async_transfer.context, async_transfer.address_buffer, 2U);
    }
    if (status == HAL_OK)
    {
        status = HAL_I3C_CTRL_InitTransferCtxRx(&async_transfer.context, (uint8_t *)p_values, size);
    }
    if (status == HAL_OK)
    {
        status = HAL_I3C_CTRL_BuildTransferCtxPrivate(&async_transfer.context, async_transfer.descriptors, 2U,
                                                      HAL_I3C_PRIVATE_WITHOUT_ARB_RESTART);
    }
    if (status != HAL_OK)
    {
        return VL53L9_ERROR_PLATFORM;
    }

    async_transfer.transfer_complete = 0U;
    async_transfer.error = 0U;
    async_transfer.bus = p_i3c;
    /* The HAL DMA error callback uses this field even when GET_LAST_ERRORS is disabled. */
    p_i3c->last_error_codes = HAL_I3C_ERROR_NONE;
    status = HAL_I3C_CTRL_Transfer_DMA(p_i3c, &async_transfer.context);
    if (status != HAL_OK)
    {
        async_transfer.error = 1U;
        return VL53L9_ERROR_PLATFORM;
    }
    return VL53L9_ERROR_NONE;
}

void HAL_I3C_CTRL_TransferCpltCallback(hal_i3c_handle_t *p_i3c)
{
    if (async_transfer.bus == p_i3c)
    {
        async_transfer.transfer_complete = 1U;
    }
}

void HAL_I3C_ErrorCallback(hal_i3c_handle_t *p_i3c)
{
    if (async_transfer.bus == p_i3c)
    {
        async_transfer.error = 1U;
    }
}

void HAL_I3C_AbortCpltCallback(hal_i3c_handle_t *p_i3c)
{
    if (async_transfer.bus == p_i3c)
    {
        async_transfer.error = 1U;
    }
}

static bool _i3c_dma_idle(const hal_i3c_handle_t *p_i3c)
{
    return (HAL_DMA_GetState(p_i3c->hdma_tc) == HAL_DMA_STATE_IDLE) &&
           (HAL_DMA_GetState(p_i3c->hdma_tx) == HAL_DMA_STATE_IDLE) &&
           (HAL_DMA_GetState(p_i3c->hdma_rx) == HAL_DMA_STATE_IDLE);
}

platform_i3c_async_status_t platform_i3c_async_poll(const vl53l9_device_t *p_device)
{
    platform_i3c_async_status_t result = PLATFORM_I3C_ASYNC_BUSY;
    uint32_t irq_state = __get_PRIMASK();
    __disable_irq();

    hal_i3c_handle_t *p_i3c = async_transfer.bus;
    if ((p_device == NULL) || (p_i3c == NULL) || (p_device->bus != p_i3c) ||
        (async_transfer.error != 0U) || (p_i3c->last_error_codes != HAL_I3C_ERROR_NONE))
    {
        result = PLATFORM_I3C_ASYNC_ERROR;
    }
    else if ((async_transfer.transfer_complete != 0U) &&
             (HAL_I3C_GetState(p_i3c) == HAL_I3C_STATE_IDLE) && _i3c_dma_idle(p_i3c) &&
             (HAL_DMA_GetDirectXferRemainingDataByte(p_i3c->hdma_tc) == 0U) &&
             (HAL_DMA_GetDirectXferRemainingDataByte(p_i3c->hdma_tx) == 0U) &&
             (HAL_DMA_GetDirectXferRemainingDataByte(p_i3c->hdma_rx) == 0U))
    {
        __DMB();
        async_transfer.bus = NULL;
        result = PLATFORM_I3C_ASYNC_COMPLETE;
    }
    __set_PRIMASK(irq_state);
    return result;
}

int platform_i3c_async_abort(const vl53l9_device_t *p_device)
{
    uint32_t irq_state = __get_PRIMASK();
    __disable_irq();
    hal_i3c_handle_t *p_i3c = async_transfer.bus;
    hal_status_t status = HAL_ERROR;

    if ((p_device != NULL) && (p_i3c != NULL) && (p_device->bus == p_i3c))
    {
        async_transfer.error = 1U;
        if ((HAL_I3C_GetState(p_i3c) == HAL_I3C_STATE_IDLE) && _i3c_dma_idle(p_i3c))
        {
            status = HAL_OK;
        }
        else
        {
            status = HAL_I3C_Abort_IT(p_i3c);
        }
    }
    __set_PRIMASK(irq_state);
    return (status == HAL_OK) ? VL53L9_ERROR_NONE : VL53L9_ERROR_PLATFORM;
}

bool platform_i3c_async_stopped(const vl53l9_device_t *p_device)
{
    uint32_t irq_state = __get_PRIMASK();
    __disable_irq();
    hal_i3c_handle_t *p_i3c = async_transfer.bus;
    bool stopped = (p_device != NULL) && (p_i3c != NULL) && (p_device->bus == p_i3c) &&
                   (HAL_I3C_GetState(p_i3c) == HAL_I3C_STATE_IDLE) && _i3c_dma_idle(p_i3c);
    __set_PRIMASK(irq_state);
    return stopped;
}

int vl53l9_read8(void *const p_dev, uint16_t address, uint8_t *p_value)
{
    return vl53l9_read(p_dev, address, p_value, sizeof(*p_value));
}

int vl53l9_read16(void *const p_dev, uint16_t address, uint16_t *p_value)
{
    uint8_t data[2];
    int status;

    if (p_value == NULL)
    {
        return VL53L9_ERROR_PLATFORM;
    }

    status = vl53l9_read(p_dev, address, data, sizeof(data));
    if (status == VL53L9_ERROR_NONE)
    {
        *p_value = (uint16_t)data[0] | ((uint16_t)data[1] << 8);
    }
    return status;
}

int vl53l9_read32(void *const p_dev, uint16_t address, uint32_t *p_value)
{
    uint8_t data[4];
    int status;

    if (p_value == NULL)
    {
        return VL53L9_ERROR_PLATFORM;
    }

    status = vl53l9_read(p_dev, address, data, sizeof(data));
    if (status == VL53L9_ERROR_NONE)
    {
        *p_value = (uint32_t)data[0] |
                   ((uint32_t)data[1] << 8) |
                   ((uint32_t)data[2] << 16) |
                   ((uint32_t)data[3] << 24);
    }
    return status;
}

int vl53l9_write(void *const p_dev, uint16_t address, uint8_t *p_values, uint32_t size)
{
    uint32_t offset = 0U;

    if ((p_dev == NULL) || (p_values == NULL) || (size == 0U))
    {
        return VL53L9_ERROR_PLATFORM;
    }

    while (offset < size)
    {
        uint32_t chunk_size = size - offset;
        if (chunk_size > VL53L9_I3C_WRITE_CHUNK_SIZE - 2U)
        {
            chunk_size = VL53L9_I3C_WRITE_CHUNK_SIZE - 2U;
        }
        if (((uint32_t)address + offset) > UINT16_MAX)
        {
            return VL53L9_ERROR_PLATFORM;
        }

        int status = _i3c_transfer((vl53l9_device_t *)p_dev,
                                   (uint16_t)((uint32_t)address + offset),
                                   &p_values[offset], chunk_size, NULL, 0U);
        if (status != VL53L9_ERROR_NONE)
        {
            return status;
        }
        offset += chunk_size;
    }

    return VL53L9_ERROR_NONE;
}

int vl53l9_write8(void *const p_dev, uint16_t address, uint8_t value)
{
    return vl53l9_write(p_dev, address, &value, sizeof(value));
}

int vl53l9_write16(void *const p_dev, uint16_t address, uint16_t value)
{
    uint8_t data[2] = { (uint8_t)value, (uint8_t)(value >> 8) };
    return vl53l9_write(p_dev, address, data, sizeof(data));
}

int vl53l9_write32(void *const p_dev, uint16_t address, uint32_t value)
{
    uint8_t data[4] = {
        (uint8_t)value,
        (uint8_t)(value >> 8),
        (uint8_t)(value >> 16),
        (uint8_t)(value >> 24)
    };
    return vl53l9_write(p_dev, address, data, sizeof(data));
}

int vl53l9_wait_ms(void *const p_dev, uint32_t delay_ms)
{
    (void)p_dev;
    HAL_Delay(delay_ms);
    return VL53L9_ERROR_NONE;
}

int vl53l9_get_config_vddio(void *const p_dev, vl53l9_vddio_t *voltage)
{
    if ((p_dev == NULL) || (voltage == NULL))
    {
        return VL53L9_ERROR_PLATFORM;
    }
    *voltage = ((vl53l9_device_t *)p_dev)->vddio;
    return VL53L9_ERROR_NONE;
}

int vl53l9_get_config_vdda(void *const p_dev, vl53l9_vdda_t *voltage)
{
    if ((p_dev == NULL) || (voltage == NULL))
    {
        return VL53L9_ERROR_PLATFORM;
    }
    *voltage = ((vl53l9_device_t *)p_dev)->vdda;
    return VL53L9_ERROR_NONE;
}

int vl53l9_get_config_ext_clock(void *const p_dev, uint32_t *ext_clock)
{
    if ((p_dev == NULL) || (ext_clock == NULL))
    {
        return VL53L9_ERROR_PLATFORM;
    }
    *ext_clock = ((vl53l9_device_t *)p_dev)->ext_clock;
    return VL53L9_ERROR_NONE;
}
