/**
  ******************************************************************************
  * @file           : mx_gpio_default.c
  * @brief          : gpio_default Peripheral initialization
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

/* Includes ------------------------------------------------------------------*/
#include "mx_gpio_default.h"

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private functions ---------------------------------------------------------*/
/* Exported variables by reference -------------------------------------------*/
static hal_exti_handle_t hEXTI3;
static hal_exti_handle_t hEXTI4;

/******************************************************************************/
/* Exported functions for GPIO in HAL layer                                   */
/******************************************************************************/
system_status_t mx_gpio_default_init(void)
{
  hal_gpio_config_t  gpio_config;

  HAL_RCC_GPIOA_EnableClock();

  HAL_RCC_GPIOB_EnableClock();

  /*
    GPIO pin labels :
    PA3   ---------> IMU_INT1
    */
  /* Configure PA3 GPIO pin in input mode */
  gpio_config.mode            = HAL_GPIO_MODE_INPUT;
  gpio_config.pull            = HAL_GPIO_PULL_NO;
  if (HAL_GPIO_Init(IMU_INT1_PORT, IMU_INT1_PIN, &gpio_config) != HAL_OK)
  {
    return SYSTEM_PERIPHERAL_ERROR;
  }

  hal_exti_config_t exti_config;

  /* Initialize the EXTI for line 3 */
  HAL_EXTI_Init(&hEXTI3, HAL_EXTI_LINE_3);

  /* Set the trigger as RISING for the GPIOA */
  exti_config.trigger   = HAL_EXTI_TRIGGER_RISING;
  exti_config.gpio_port = HAL_EXTI_GPIOA;
  HAL_EXTI_SetConfig(&hEXTI3, &exti_config);

  /* Enable the INTERRUPT mode */
  HAL_EXTI_Enable(&hEXTI3, HAL_EXTI_MODE_INTERRUPT);

  /* Set line 3 Interrupt priority */
  HAL_CORTEX_NVIC_SetPriority(EXTI3_IRQn, HAL_CORTEX_NVIC_PREEMP_PRIORITY_1, HAL_CORTEX_NVIC_SUB_PRIORITY_0);
  HAL_CORTEX_NVIC_EnableIRQ(EXTI3_IRQn);

  /*
    GPIO pin labels :
    PA4   ---------> IMU_CS
    */
  /* Configure PA4 GPIO pin in output mode */
  gpio_config.mode            = HAL_GPIO_MODE_OUTPUT;
  gpio_config.speed           = HAL_GPIO_SPEED_FREQ_VERY_HIGH;
  gpio_config.pull            = HAL_GPIO_PULL_NO;
  gpio_config.output_type     = HAL_GPIO_OUTPUT_PUSHPULL;
  gpio_config.init_state      = IMU_CS_INIT_STATE;
  if (HAL_GPIO_Init(IMU_CS_PORT, IMU_CS_PIN, &gpio_config) != HAL_OK)
  {
    return SYSTEM_PERIPHERAL_ERROR;
  }

  /*
    GPIO pin labels :
    PA15  ---------> TOF_SYNC
    */
  /* Configure PA15 GPIO pin in output mode */
  gpio_config.mode            = HAL_GPIO_MODE_OUTPUT;
  gpio_config.speed           = HAL_GPIO_SPEED_FREQ_VERY_HIGH;
  gpio_config.pull            = HAL_GPIO_PULL_UP;
  gpio_config.output_type     = HAL_GPIO_OUTPUT_PUSHPULL;
  gpio_config.init_state      = TOF_SYNC_INIT_STATE;
  if (HAL_GPIO_Init(TOF_SYNC_PORT, TOF_SYNC_PIN, &gpio_config) != HAL_OK)
  {
    return SYSTEM_PERIPHERAL_ERROR;
  }

  /*
    GPIO pin labels :
    PB0   ---------> LED
    PB3   ---------> TOF_EN
    */
  /* Configure PB0, PB3 GPIO pins in output mode */
  gpio_config.mode            = HAL_GPIO_MODE_OUTPUT;
  gpio_config.speed           = HAL_GPIO_SPEED_FREQ_VERY_HIGH;
  gpio_config.pull            = HAL_GPIO_PULL_NO;
  gpio_config.output_type     = HAL_GPIO_OUTPUT_PUSHPULL;
  gpio_config.init_state      = HAL_GPIO_PIN_RESET;
  if (HAL_GPIO_Init(HAL_GPIOB, LED_PIN | TOF_EN_PIN, &gpio_config) != HAL_OK)
  {
    return SYSTEM_PERIPHERAL_ERROR;
  }

  /*
    GPIO pin labels :
    PB4   ---------> TOF_INT
    */
  /* Configure PB4 GPIO pin in input mode */
  gpio_config.mode            = HAL_GPIO_MODE_INPUT;
  gpio_config.pull            = HAL_GPIO_PULL_UP;
  if (HAL_GPIO_Init(TOF_INT_PORT, TOF_INT_PIN, &gpio_config) != HAL_OK)
  {
    return SYSTEM_PERIPHERAL_ERROR;
  }

  /* Initialize the EXTI for line 4 */
  HAL_EXTI_Init(&hEXTI4, HAL_EXTI_LINE_4);

  /* Set the trigger as FALLING for the GPIOB */
  exti_config.trigger   = HAL_EXTI_TRIGGER_FALLING;
  exti_config.gpio_port = HAL_EXTI_GPIOB;
  HAL_EXTI_SetConfig(&hEXTI4, &exti_config);

  /* Enable the INTERRUPT mode */
  HAL_EXTI_Enable(&hEXTI4, HAL_EXTI_MODE_INTERRUPT);

  /* Set line 4 Interrupt priority */
  HAL_CORTEX_NVIC_SetPriority(EXTI4_IRQn, HAL_CORTEX_NVIC_PREEMP_PRIORITY_2, HAL_CORTEX_NVIC_SUB_PRIORITY_0);
  HAL_CORTEX_NVIC_EnableIRQ(EXTI4_IRQn);

  return SYSTEM_OK;
}

system_status_t mx_gpio_default_deinit(void)
{
  /* De-initialize the EXTI for GPIOA line3 */
  HAL_EXTI_DeInit(&hEXTI3);

  /* set line 3 Interrupt priority */
  HAL_CORTEX_NVIC_DisableIRQ(EXTI3_IRQn);

  /* De-initialize the EXTI for GPIOB line4 */
  HAL_EXTI_DeInit(&hEXTI4);

  /* set line 4 Interrupt priority */
  HAL_CORTEX_NVIC_DisableIRQ(EXTI4_IRQn);

  /* De-initialize pins of GPIOA port */
  HAL_GPIO_DeInit(HAL_GPIOA, IMU_INT1_PIN | IMU_CS_PIN | TOF_SYNC_PIN);

  /* De-initialize pins of GPIOB port */
  HAL_GPIO_DeInit(HAL_GPIOB, LED_PIN | TOF_EN_PIN | TOF_INT_PIN);

  return SYSTEM_OK;
}

hal_exti_handle_t *mx_gpio_default_exti3_gethandle(void)
{
  return &hEXTI3;
}

hal_exti_handle_t *mx_gpio_default_exti4_gethandle(void)
{
  return &hEXTI4;
}

/******************************************************************************/
/*                            EXTI Line3 interrupt                            */
/******************************************************************************/
void EXTI3_IRQHandler(void)
{
  HAL_EXTI_IRQHandler(&hEXTI3);
}

/******************************************************************************/
/*                            EXTI Line4 interrupt                            */
/******************************************************************************/
void EXTI4_IRQHandler(void)
{
  HAL_EXTI_IRQHandler(&hEXTI4);
}
