/**
  ******************************************************************************
  * @file    lsm6dsv16x_io.c
  * @brief   LSM6DSV16X IO driver file for Custom IO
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
/* Includes ------------------------------------------------------------------*/
#include "lsm6dsv16x_io.h"
/**
  * @brief initializes the IO layer by assigning resources to the IO object.
  * @param  pio       : pointer to io interface object
  * @retval 0 in case of success, an error code otherwise
  */
int32_t lsm6dsv16x_io_init(lsm6dsv16x_io_t *pio)
{
  switch (pio->id)
  {
    /* assign resources to the pio according to its ID */
    /* case LSM6DSV16X_0: ... */
    default:
      return -1; /* unrecognized object: return an error */
  }
}
/**
  * @brief  the write register function for LSM6DSV16X IO Custom flavor.
  * @param  pio the IO instance object
  * @param  reg the device register to write
  * @param  pdata the write data
  * @param  len the length of the write buffer
  * @retval 0 in case of success, an error code otherwise
  */
int32_t lsm6dsv16x_io_write_reg(lsm6dsv16x_io_t *pio, const uint8_t reg, uint8_t *pdata, uint16_t len)
{
  return -1;
}
/**
  * @brief  the read register function for LSM6DSV16X IO Custom flavor.
  * @param  pio the IO instance object
  * @param  reg the device register to read
  * @param  pdata the pointer where the read data are written
  * @param  len the length of the read buffer
  * @retval 0 in case of success, an error code otherwise
  */
int32_t lsm6dsv16x_io_read_reg(lsm6dsv16x_io_t *pio, const uint8_t reg, uint8_t *pdata, uint16_t len)
{
  return -1;
}

/**
  * @brief  enable the IRQ line and start the EXTI.
  * @param  pio the IO instance object
  * @param  intpin the IO interrupt pin
  * @retval 0 in case of success, an error code otherwise
  */
int32_t lsm6dsv16x_io_enable_irq(lsm6dsv16x_io_t *pio, lsm6dsv16x_io_sensorintpin_t intpin)
{
  return -1;
}
/**
  * @brief  disable the IRQ line and clear the interrupt pending bit.
  * @param  pio the IO instance object
  * @param  intpin the IO interrupt pin
  * @retval 0 in case of success, an error code otherwise
  */
int32_t lsm6dsv16x_io_disable_irq(lsm6dsv16x_io_t *pio, lsm6dsv16x_io_sensorintpin_t intpin)
{
  return -1;
}
#if defined (LSM6DSV16X_CALLBACKS) && (LSM6DSV16X_CALLBACKS == 1)
/**
  * @brief  registers a callback on the IT pin of the LSM6DSV16X.
  * @param  pio the IO instance object
  * @param  io_cb the callback function to be registered
  * @param  arg the optional argument given to the callback
  * @param  intpin the IO interrupt pin
  * @retval 0 in case of success, an error code otherwise
  */
int32_t lsm6dsv16x_io_register_callback(lsm6dsv16x_io_t *pio, lsm6dsv16x_io_callback_t io_cb, void *arg,
                                        lsm6dsv16x_io_sensorintpin_t intpin)
{
  if (intpin == LSM6DSV16X_IO_INT1_PIN)
  {
    pio->exti_cb_ctx1.io_callback = io_cb;
    pio->exti_cb_ctx1.arg = arg;
  }
  if (intpin == LSM6DSV16X_IO_INT2_PIN)
  {
    pio->exti_cb_ctx2.io_callback = io_cb;
    pio->exti_cb_ctx2.arg = arg;
  }

  /* Implement your own callback mechanism here. */
  return -1;
}
#endif /* LSM6DSV16X_CALLBACKS */
