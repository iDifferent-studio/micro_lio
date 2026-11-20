/**
  ******************************************************************************
  * @file    lsm6dsv16x_io.h
  * @brief   LSM6DSV16X IO header driver file for I3C.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef LSM6DSV16X_IO_H
#define LSM6DSV16X_IO_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "stm32_hal.h"

#if defined (USE_HAL_EXTI_REGISTER_CALLBACKS) && (USE_HAL_EXTI_REGISTER_CALLBACKS == 1)
#if defined (USE_HAL_EXTI_USER_DATA) && (USE_HAL_EXTI_USER_DATA == 1)
#define LSM6DSV16X_CALLBACKS 1
#endif /* USE_HAL_EXTI_USER_DATA */
#endif /* USE_HAL_EXTI_REGISTER_CALLBACKS */

#define LSM6DSV16X_USE_I3C_POLL                /*!< use I3C in polling mode */
#define LSM6DSV16X_I3C_POLL_TIMEOUT 0x1000     /*!< default I3C timeout in polling mode */
#define LSM6DSV16X_I3C_REG_BUF_SIZE 64U        /*!< max register + payload size for a single private write frame */


/**
  * @brief LSM6DSV16X IO interrupt pin.
  */
typedef enum
{
  LSM6DSV16X_IO_INT1_PIN,     /*!< IO int1 pin         */
  LSM6DSV16X_IO_INT2_PIN,     /*!< IO int2 pin         */
} lsm6dsv16x_io_sensorintpin_t;

typedef struct lsm6dsv16x_io_s lsm6dsv16x_io_t;

#if defined (LSM6DSV16X_CALLBACKS) && (LSM6DSV16X_CALLBACKS == 1)
typedef void (*lsm6dsv16x_io_callback_t)(lsm6dsv16x_io_t *pio, void *arg); /*!< IO callback function pointer definition */

/**
  * @brief  Defines the LSM6DSV16X IO context callback structure for I3C communication.
  */
typedef struct
{
  lsm6dsv16x_io_callback_t io_callback;
  void *arg;
} lsm6dsv16x_io_cb_ctx_t;

#endif /* LSM6DSV16X_CALLBACKS */
/**
  * @brief  Defines the LSM6DSV16X IO context structure for I3C communication.
  *
  */
struct lsm6dsv16x_io_s
{
  hal_i3c_handle_t *hi3c;          /*!< I3C handle                            */
  uint8_t addr;                    /*!< LSM6DSV16X I3C dynamic address (7-bit) used for transfers */
  uint8_t static_addr;             /*!< LSM6DSV16X I3C static address (8-bit) used as SETDASA target */
  uint32_t id;                     /*!< Device id                             */
  uint64_t dcr_bcr_pid;            /*!< DCR/BCR/PID used for IBI configuration */
  hal_exti_handle_t *hexti_int1;   /*!< EXTI handle INT1                      */
  hal_exti_handle_t *hexti_int2;   /*!< EXTI handle INT2                      */
#if defined (LSM6DSV16X_CALLBACKS) && (LSM6DSV16X_CALLBACKS == 1)
  lsm6dsv16x_io_cb_ctx_t exti_cb_ctx1;
  lsm6dsv16x_io_cb_ctx_t exti_cb_ctx2;
#endif /* LSM6DSV16X_CALLBACKS */
};


int32_t lsm6dsv16x_io_init(lsm6dsv16x_io_t *pio);
int32_t lsm6dsv16x_io_write_reg(lsm6dsv16x_io_t *pio, const uint8_t reg, const uint8_t *pdata, uint16_t len);
int32_t lsm6dsv16x_io_read_reg(lsm6dsv16x_io_t *pio, const uint8_t reg, uint8_t *pdata, uint16_t len);

int32_t lsm6dsv16x_io_enable_irq(lsm6dsv16x_io_t *pio, lsm6dsv16x_io_sensorintpin_t intpin);
int32_t lsm6dsv16x_io_disable_irq(lsm6dsv16x_io_t *pio, lsm6dsv16x_io_sensorintpin_t intpin);

#if defined (LSM6DSV16X_CALLBACKS) && (LSM6DSV16X_CALLBACKS == 1)
int32_t lsm6dsv16x_io_register_callback(lsm6dsv16x_io_t *pio, lsm6dsv16x_io_callback_t io_cb, void *arg,
                                        lsm6dsv16x_io_sensorintpin_t intpin);
#endif /* LSM6DSV16X_CALLBACKS */

#ifdef __cplusplus
}
#endif

#endif /* LSM6DSV16X_IO_H */
