/**
  ******************************************************************************
  * file           : mx_lsm6dsv16x.c
  * brief          : Code generation for the LSM6DSV16X part driver.
  ******************************************************************************
  * attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the mx_lsm6dsv16x_license.md file
  * in the same directory as the generated code.
  * If no mx_lsm6dsv16x_license.md file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "mx_lsm6dsv16x.h"
static lsm6dsv16x_object_t lsm6dsv16x_0_obj;
int32_t lsm6dsv16x_io_init(lsm6dsv16x_io_t *pio)
{
  switch (pio->id)
  {

  case LSM6DSV16X_0:
    pio->hspi  = LSM6DSV16X_0_SPI_GETHANDLE();
    pio->cs_port = LSM6DSV16X_0_CS_PORT;
    pio->cs_pin = LSM6DSV16X_0_CS_PIN;
    pio->hexti_int1 = LSM6DSV16X_0_INT1_EXTI_GETHANDLE();
    pio->hexti_int2 = NULL;
    break;
  default:
    break;
  }
  return 0;
}

lsm6dsv16x_object_t *mx_lsm6dsv16x_0_getobject(void)
{
  return &lsm6dsv16x_0_obj;
}
