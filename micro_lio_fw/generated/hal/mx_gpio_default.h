/**
  ******************************************************************************
  * @file           : mx_gpio_default.h
  * @brief          : Header for mx_gpio_default.c file.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the mx_stm32c5xx_hal_drivers_license.md file
  * in the same directory as the generated code.
  * If no mx_stm32c5xx_hal_drivers_license.md file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef MX_GPIO_DEFAULT_H
#define MX_GPIO_DEFAULT_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/* Includes ------------------------------------------------------------------*/
#include "stm32_hal.h"
#include "mx_def.h"

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
/******************************************************************************/
/* Exported defines for gpio_default in HAL layer                             */
/******************************************************************************/

/* Primary aliases for GPIO PA3 pin */
#define IMU_INT1_PORT                                   HAL_GPIOA
#define IMU_INT1_PIN                                    HAL_GPIO_PIN_3

/* EXTI aliases */
#define IMU_INT_EXTI_LINE                               HAL_EXTI_LINE_3
#define IMU_INT_EXTI_TRIGGER                            HAL_EXTI_TRIGGER_RISING

/* Primary aliases for GPIO PA4 pin */
#define IMU_CS_PORT                                     HAL_GPIOA
#define IMU_CS_PIN                                      HAL_GPIO_PIN_4
#define IMU_CS_INIT_STATE                               HAL_GPIO_PIN_SET
#define IMU_CS_ACTIVE_STATE                             HAL_GPIO_PIN_SET
#define IMU_CS_INACTIVE_STATE                           HAL_GPIO_PIN_RESET

/* Primary aliases for GPIO PA15(JTDI) pin */
#define TOF_SYNC_PORT                                   HAL_GPIOA
#define TOF_SYNC_PIN                                    HAL_GPIO_PIN_15
#define TOF_SYNC_INIT_STATE                             HAL_GPIO_PIN_SET
#define TOF_SYNC_ACTIVE_STATE                           HAL_GPIO_PIN_RESET
#define TOF_SYNC_INACTIVE_STATE                         HAL_GPIO_PIN_SET

/* Primary aliases for GPIO PB0 pin */
#define LED_PORT                                        HAL_GPIOB
#define LED_PIN                                         HAL_GPIO_PIN_0
#define LED_INIT_STATE                                  HAL_GPIO_PIN_RESET
#define LED_ACTIVE_STATE                                HAL_GPIO_PIN_RESET
#define LED_INACTIVE_STATE                              HAL_GPIO_PIN_SET

/* Primary aliases for GPIO PB3(JTDO/TRACESWO) pin */
#define TOF_EN_PORT                                     HAL_GPIOB
#define TOF_EN_PIN                                      HAL_GPIO_PIN_3
#define TOF_EN_INIT_STATE                               HAL_GPIO_PIN_RESET
#define TOF_EN_ACTIVE_STATE                             HAL_GPIO_PIN_RESET
#define TOF_EN_INACTIVE_STATE                           HAL_GPIO_PIN_SET

/* Primary aliases for GPIO PB4(NJTRST) pin */
#define TOF_INT_PORT                                    HAL_GPIOB
#define TOF_INT_PIN                                     HAL_GPIO_PIN_4

/* EXTI aliases */
#define TOF_INT_EXTI_LINE                               HAL_EXTI_LINE_4
#define TOF_INT_EXTI_TRIGGER                            HAL_EXTI_TRIGGER_FALLING

/* Exported macros -----------------------------------------------------------*/
/* Exported variables --------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */
/******************************************************************************/
/* Exported functions for gpio_default in HAL layer                           */
/******************************************************************************/
/**
  * @brief mx_gpio_default init function
  * This function configures the hardware resources used in this example
  * @retval 0  GPIO group correctly initialized
  * @retval -1 Issue detected during GPIO group initialization
  */
system_status_t mx_gpio_default_init(void);

/**
  * @brief  De-initialize gpio_default instance.
  */
system_status_t mx_gpio_default_deinit(void);

/**
  * @brief  Get the EXTI3 object.
  * @retval Pointer on the EXTI3 Handle
  */
hal_exti_handle_t *mx_gpio_default_exti3_gethandle(void);

/**
  * @brief  Get the EXTI4 object.
  * @retval Pointer on the EXTI4 Handle
  */
hal_exti_handle_t *mx_gpio_default_exti4_gethandle(void);

/******************************************************************************/
/*                            EXTI Line3 interrupt                            */
/******************************************************************************/
void EXTI3_IRQHandler(void);

/******************************************************************************/
/*                            EXTI Line4 interrupt                            */
/******************************************************************************/
void EXTI4_IRQHandler(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MX_GPIO_DEFAULT_H */
