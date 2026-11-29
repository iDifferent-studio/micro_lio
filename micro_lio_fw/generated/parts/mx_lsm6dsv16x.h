/**
  ******************************************************************************
  * file           : mx_lsm6dsv16x.h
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef MX_LSM6DSV16X_H
#define MX_LSM6DSV16X_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/* Includes ------------------------------------------------------------------*/
#include "lsm6dsv16x.h"
#include "mx_hal_def.h"

/* Exported macros --------------------------------------------------------- */


/* Part Config ID */
#define LSM6DSV16X_0                              0 /* Main label */
#define MX_LSM6DSV16X                                  0 /* Extra label */

/* alias for the getter function based on the extra label */
#define MX_LSM6DSV16X_getobject() mx_lsm6dsv16x_0_getobject()


#define LSM6DSV16X_0_SPI_GETHANDLE    mx_spi1_gethandle
#define LSM6DSV16X_0_CS_PIN HAL_GPIO_PIN_4
#define LSM6DSV16X_0_CS_PORT HAL_GPIOA
/* LSM6DSV16X INT1 pin mapping */
#define LSM6DSV16X_0_INT1_EXTI_GETHANDLE     mx_gpio_default_exti3_gethandle
lsm6dsv16x_object_t *mx_lsm6dsv16x_0_getobject(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MX_LSM6DSV16X_H */
