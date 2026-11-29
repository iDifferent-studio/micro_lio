/**
  ******************************************************************************
  * @file    lsm6dsv16x_io.c
  * @brief   LSM6DSV16X IO driver file for I3C.
  ******************************************************************************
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

#include "lsm6dsv16x_io.h"
#include <string.h>


/**
  * @brief  initialize the LSM6DSV16X IO I3C flavor.
  * @param  pio the IO instance object
  * @retval 0 in case of success, an error code otherwise
  */
int32_t __weak lsm6dsv16x_io_init(lsm6dsv16x_io_t *pio)
{
  (void) pio;
  return 0;
}

/**
  * @brief  the write register function for LSM6DSV16X IO I3C flavor.
  * @param  pio the IO instance object
  * @param  reg the device register to write
  * @param  pdata the data to write
  * @param  len the length of the write buffer
  * @retval 0 in case of success, an error code otherwise
  *
  * @note   A single private write frame is issued. The register address is
  *         concatenated with the payload in one contiguous transmit buffer.
  */
int32_t lsm6dsv16x_io_write_reg(lsm6dsv16x_io_t *pio, const uint8_t reg, const uint8_t *pdata, uint16_t len)
{
  int32_t ret = 0;
  /* Transfer context aggregating control/Tx buffers for the private write frame */
  hal_i3c_transfer_ctx_t ctx;
  /* Control buffer (one word per private descriptor) computed by the HAL */
  uint32_t control_buffer[1];
  hal_i3c_private_desc_t desc;
  /* Contiguous Tx buffer: register address followed by the payload */
  uint8_t data[LSM6DSV16X_I3C_REG_BUF_SIZE];
  uint32_t tx_size = (uint32_t)len + 1U;

  if ((uint32_t)len > (LSM6DSV16X_I3C_REG_BUF_SIZE - 1U))
  {
    return -1;
  }

  data[0] = reg;
  if (len != 0U)
  {
    (void)memcpy(&data[1], pdata, len);
  }

  desc.tgt_addr = pio->addr;
  desc.data_size_byte = tx_size;
  desc.direction = HAL_I3C_DIRECTION_WRITE;

  if (HAL_I3C_CTRL_ResetTransferCtx(&ctx) != HAL_OK)
  {
    ret = -1;
  }
  else if (HAL_I3C_CTRL_InitTransferCtxTc(&ctx, control_buffer,
                                          1U)
           != HAL_OK)
  {
    ret = -1;
  }
  else if (HAL_I3C_CTRL_InitTransferCtxTx(&ctx, data, tx_size) != HAL_OK)
  {
    ret = -1;
  }
  else if (HAL_I3C_CTRL_BuildTransferCtxPrivate(&ctx, &desc, 1U, HAL_I3C_PRIVATE_WITH_ARB_STOP) != HAL_OK)
  {
    ret = -1;
  }
  else if (HAL_I3C_CTRL_Transfer(pio->hi3c, &ctx, LSM6DSV16X_I3C_POLL_TIMEOUT) != HAL_OK)
  {
    ret = -1;
  }

  return ret;
}

/**
  * @brief  the read register function for LSM6DSV16X IO I3C flavor.
  * @param  pio the IO instance object
  * @param  reg the device register to read
  * @param  pdata the pointer where the read data is written
  * @param  len the length of the read buffer
  * @retval 0 in case of success, an error code otherwise
  *
  * @note   The read is split in two private frames: a private write sending the
  *         register address, followed by a private read fetching the payload.
  */
int32_t lsm6dsv16x_io_read_reg(lsm6dsv16x_io_t *pio, const uint8_t reg, uint8_t *pdata, uint16_t len)
{
  int32_t ret = 0;
  /* Transfer context aggregating control/Tx/Rx buffers for the private frames */
  hal_i3c_transfer_ctx_t ctx = {0};
  /* Control buffer (one word per private descriptor) computed by the HAL */
  uint32_t control_buffer[0xF] = {0};
  hal_i3c_private_desc_t desc[2] = {0};
  uint8_t reg_in[1] = {reg};

  /* Step 1: private write of the register address to read from */
  desc[0].tgt_addr = pio->addr;
  desc[0].data_size_byte = 1U;
  desc[0].direction = HAL_I3C_DIRECTION_WRITE;
  desc[1].tgt_addr = pio->addr;
  desc[1].data_size_byte = len;
  desc[1].direction = HAL_I3C_DIRECTION_READ;

  if (HAL_I3C_CTRL_ResetTransferCtx(&ctx) != HAL_OK)
  {
    ret = -1;
  }
  else if (HAL_I3C_CTRL_InitTransferCtxTc(&ctx, control_buffer,
                                          2U)
           != HAL_OK)
  {
    ret = -1;
  }
  else if (HAL_I3C_CTRL_InitTransferCtxTx(&ctx, reg_in, 1U) != HAL_OK)
  {
    ret = -1;
  }
  else if (HAL_I3C_CTRL_InitTransferCtxRx(&ctx, pdata, (uint32_t)len) != HAL_OK)
  {
    ret = -1;
  }
  else if (HAL_I3C_CTRL_BuildTransferCtxPrivate(&ctx, desc, 2U, HAL_I3C_PRIVATE_WITHOUT_ARB_RESTART) != HAL_OK)
  {
    ret = -1;
  }
  else if (HAL_I3C_CTRL_Transfer(pio->hi3c, &ctx, LSM6DSV16X_I3C_POLL_TIMEOUT) != HAL_OK)
  {
    ret = -1;
  }

  return ret;
}

/**
  * @brief  enable the IRQ line and start the EXTI.
  * @param  pio the IO instance object
  * @param  intpin the IO interrupt pin
  * @retval 0 in case of success, an error code otherwise
  */
int32_t lsm6dsv16x_io_enable_irq(lsm6dsv16x_io_t *pio, lsm6dsv16x_io_sensorintpin_t intpin)
{
  int32_t ret_val = -1;

  if (intpin == LSM6DSV16X_IO_INT1_PIN)
  {
    hal_exti_handle_t *p_exti = pio->hexti_int1;
    if (p_exti != NULL)
    {
      ret_val = 0;
      /* Clear interrupt pending bit */
      HAL_EXTI_ClearPending(p_exti, HAL_EXTI_TRIGGER_RISING);

      /* Start the selected EXTI line on Interrupt Mode. */
      if (HAL_EXTI_Enable(p_exti, HAL_EXTI_MODE_INTERRUPT) != HAL_OK)
      {
        ret_val = -1;
      }
    }
  }

  if (intpin == LSM6DSV16X_IO_INT2_PIN)
  {
    hal_exti_handle_t *p_exti = pio->hexti_int2;
    if (p_exti != NULL)
    {
      ret_val = 0;
      /* Clear interrupt pending bit */
      HAL_EXTI_ClearPending(p_exti, HAL_EXTI_TRIGGER_RISING);

      /* Start the selected EXTI line on Interrupt Mode. */
      if (HAL_EXTI_Enable(p_exti, HAL_EXTI_MODE_INTERRUPT) != HAL_OK)
      {
        ret_val = -1;
      }
    }
  }
  return ret_val;
}

/**
  * @brief  disable the IRQ line and clear the interrupt pending bit.
  * @param  pio the IO instance object
  * @param  intpin the IO interrupt pin
  * @retval 0 in case of success, an error code otherwise
  */
int32_t lsm6dsv16x_io_disable_irq(lsm6dsv16x_io_t *pio, lsm6dsv16x_io_sensorintpin_t intpin)
{
  int32_t ret_val = -1;
  if (intpin == LSM6DSV16X_IO_INT1_PIN)
  {
    hal_exti_handle_t *p_exti = pio->hexti_int1;

    if (p_exti != NULL)
    {
      ret_val = 0;
      if (HAL_EXTI_Disable(p_exti) != HAL_OK)
      {
        ret_val = -1;
      }
      /* Clear interrupt pending bit */
      HAL_EXTI_ClearPending(p_exti, HAL_EXTI_TRIGGER_RISING);

    }
  }

  if (intpin == LSM6DSV16X_IO_INT2_PIN)
  {
    hal_exti_handle_t *p_exti = pio->hexti_int2;

    if (p_exti != NULL)
    {
      ret_val = 0;
      if (HAL_EXTI_Disable(p_exti) != HAL_OK)
      {
        ret_val = -1;
      }
      /* Clear interrupt pending bit */
      HAL_EXTI_ClearPending(p_exti, HAL_EXTI_TRIGGER_RISING);

    }
  }
  return ret_val;
}

#if defined (LSM6DSV16X_CALLBACKS) && (LSM6DSV16X_CALLBACKS == 1)

static void lsm6dsv16x_exti_rising_callback1(hal_exti_handle_t *p_exti, hal_exti_trigger_t trigger)
{
  lsm6dsv16x_io_t *pio = (lsm6dsv16x_io_t *)HAL_EXTI_GetUserData(p_exti);
  switch (trigger)
  {
    case HAL_EXTI_TRIGGER_RISING:
      pio->exti_cb_ctx1.io_callback(pio, pio->exti_cb_ctx1.arg);
      break;
    default:
      break;
  }
}

static void lsm6dsv16x_exti_rising_callback2(hal_exti_handle_t *p_exti, hal_exti_trigger_t trigger)
{
  lsm6dsv16x_io_t *pio = (lsm6dsv16x_io_t *)HAL_EXTI_GetUserData(p_exti);
  switch (trigger)
  {
    case HAL_EXTI_TRIGGER_RISING:
      pio->exti_cb_ctx2.io_callback(pio, pio->exti_cb_ctx2.arg);
      break;
    default:
      break;
  }
}

/**
  * @brief  Registers a callback on the IT pin of the LSM6DSV16X.
  * @param  pio the IO instance object
  * @param  io_cb the callback function to be registered
  * @param  arg the optional argument given to the callback
  * @param  intpin the IO interrupt pin
  */
int32_t lsm6dsv16x_io_register_callback(lsm6dsv16x_io_t *pio, lsm6dsv16x_io_callback_t io_cb, void *arg,
                                        lsm6dsv16x_io_sensorintpin_t intpin)
{
  int32_t ret_val = -1;
  if (intpin == LSM6DSV16X_IO_INT1_PIN)
  {
    hal_exti_handle_t *p_exti = pio->hexti_int1;

    if (p_exti != NULL)
    {
      ret_val = 0;
      pio->exti_cb_ctx1.io_callback = io_cb;
      pio->exti_cb_ctx1.arg = arg;
      HAL_EXTI_SetUserData(p_exti, pio);

      if (HAL_EXTI_RegisterTriggerCallback(p_exti, lsm6dsv16x_exti_rising_callback1) != HAL_OK)
      {
        ret_val = -1;
      }
    }
  }

  if (intpin == LSM6DSV16X_IO_INT2_PIN)
  {
    hal_exti_handle_t *p_exti = pio->hexti_int2;

    if (p_exti != NULL)
    {
      ret_val = 0;
      pio->exti_cb_ctx2.io_callback = io_cb;
      pio->exti_cb_ctx2.arg = arg;
      HAL_EXTI_SetUserData(p_exti, pio);

      if (HAL_EXTI_RegisterTriggerCallback(p_exti, lsm6dsv16x_exti_rising_callback2) != HAL_OK)
      {
        ret_val = -1;
      }
    }
  }

  return ret_val;
}

#endif /* LSM6DSV16X_CALLBACKS */
