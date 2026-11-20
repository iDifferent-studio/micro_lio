/**
  ******************************************************************************
  * @file    lsm6dsv16x.h
  * @brief   LSM6DSV16X header driver file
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
#ifndef LSM6DSV16X_H
#define LSM6DSV16X_H

#include <math.h>
#ifdef __cplusplus
extern "C"
{
#endif

/* Includes ------------------------------------------------------------------*/
#include "lsm6dsv16x_reg.h"
#include "lsm6dsv16x_io.h"
#include <string.h>

typedef struct lsm6dsv16x_object_s lsm6dsv16x_object_t; /*!< LSM6DSV16X object structure type */
#if defined (LSM6DSV16X_CALLBACKS) && (LSM6DSV16X_CALLBACKS == 1)
/*!< callback function pointer definition */
typedef void (*lsm6dsv16x_callback_t)(lsm6dsv16x_object_t *pobj, void *arg);

/**
  * @brief Callback context structure
  */
typedef struct
{
  lsm6dsv16x_callback_t callback; /*!< Callback function pointer */
  void *arg;                      /*!< Callback user argument */
} lsm6dsv16x_cb_ctx_t;

#endif /* LSM6DSV16X_CALLBACKS */
/**
  * @brief  sensor interrupt pin selection.
  */
typedef enum
{
  LSM6DSV16X_INT1_PIN, /*!< INT1 pin selection */
  LSM6DSV16X_INT2_PIN, /*!< INT2 pin selection */
} lsm6dsv16x_sensorintpin_t;

/**
  * @brief  accelerometer operating mode selection.
  */
typedef enum
{
  LSM6DSV16X_ACC_HIGH_PERFORMANCE_MODE, /*!< Accelerometer high performance mode */
  LSM6DSV16X_ACC_HIGH_ACCURACY_MODE,    /*!< Accelerometer high accuracy mode */
  LSM6DSV16X_ACC_NORMAL_MODE,           /*!< Accelerometer normal mode */
  LSM6DSV16X_ACC_LOW_POWER_MODE1,       /*!< Accelerometer low power mode 1 */
  LSM6DSV16X_ACC_LOW_POWER_MODE2,       /*!< Accelerometer low power mode 2 */
  LSM6DSV16X_ACC_LOW_POWER_MODE3        /*!< Accelerometer low power mode 3 */
} lsm6dsv16x_acc_operating_mode_t;

/**
  * @brief  gyroscope operating mode selection.
  */
typedef enum
{
  LSM6DSV16X_GYRO_HIGH_PERFORMANCE_MODE, /*!< Gyroscope high performance mode */
  LSM6DSV16X_GYRO_HIGH_ACCURACY_MODE,    /*!< Gyroscope high accuracy mode */
  LSM6DSV16X_GYRO_SLEEP_MODE,            /*!< Gyroscope sleep mode */
  LSM6DSV16X_GYRO_LOW_POWER_MODE         /*!< Gyroscope low power mode */
} lsm6dsv16x_gyro_operating_mode_t;

/**
  * @brief  free-fall threshold level.
  */
typedef enum
{
  LSM6DSV16X_ULTRA_LIGHT  = 0, /*!< Ultra light threshold */
  LSM6DSV16X_VERY_LIGHT   = 1, /*!< Very light threshold */
  LSM6DSV16X_LIGHT        = 2, /*!< Light threshold */
  LSM6DSV16X_MEDIUM       = 3, /*!< Medium threshold */
  LSM6DSV16X_STRONG       = 4, /*!< Strong threshold */
  LSM6DSV16X_VERY_STRONG  = 5, /*!< Very strong threshold */
  LSM6DSV16X_AGGRESSIVE   = 6, /*!< Aggressive threshold */
  LSM6DSV16X_XTREME       = 7, /*!< Extreme threshold */
} lsm6dsv16x_ftype_t;

/**
  * @brief  gyroscope high-pass filter mode.
  */
typedef enum
{
  LSM6DSV16X_HP_FILTER_NONE     = 0x00, /*!< Gyroscope filter disabled */
  LSM6DSV16X_HP_FILTER_16mHz    = 0x80, /*!< Gyroscope 16 mHz high-pass filter */
  LSM6DSV16X_HP_FILTER_65mHz    = 0x81, /*!< Gyroscope 65 mHz high-pass filter */
  LSM6DSV16X_HP_FILTER_260mHz   = 0x82, /*!< Gyroscope 260 mHz high-pass filter */
  LSM6DSV16X_HP_FILTER_1Hz04    = 0x83, /*!< Gyroscope 1.04 Hz high-pass filter */
} lsm6dsv16x_hpm_g_t;

/**
  * @brief  accelerometer high-pass and slope filter mode.
  */
typedef enum
{
  LSM6DSV16X_HP_PATH_DISABLE_ON_OUT    = 0x00, /*!< Filter path disabled on output */
  LSM6DSV16X_SLOPE_ODR_DIV_4           = LSM6DSV16X_ULTRA_LIGHT, /*!< Slope filter at ODR/4 */
  LSM6DSV16X_HP_ODR_DIV_10             = LSM6DSV16X_VERY_LIGHT, /*!< High-pass filter at ODR/10 */
  LSM6DSV16X_HP_ODR_DIV_20             = LSM6DSV16X_LIGHT,      /*!< High-pass filter at ODR/20 */
  LSM6DSV16X_HP_ODR_DIV_45             = LSM6DSV16X_MEDIUM,     /*!< High-pass filter at ODR/45 */
  LSM6DSV16X_HP_ODR_DIV_100            = LSM6DSV16X_STRONG,     /*!< High-pass filter at ODR/100 */
  LSM6DSV16X_HP_ODR_DIV_200            = LSM6DSV16X_VERY_STRONG, /*!< High-pass filter at ODR/200 */
  LSM6DSV16X_HP_ODR_DIV_400            = LSM6DSV16X_AGGRESSIVE, /*!< High-pass filter at ODR/400 */
  LSM6DSV16X_HP_ODR_DIV_800            = LSM6DSV16X_XTREME,     /*!< High-pass filter at ODR/800 */

  LSM6DSV16X_HP_REF_MD_ODR_DIV_10      = 0x31, /*!< Reference mode high-pass at ODR/10 */
  LSM6DSV16X_HP_REF_MD_ODR_DIV_20      = 0x32, /*!< Reference mode high-pass at ODR/20 */
  LSM6DSV16X_HP_REF_MD_ODR_DIV_45      = 0x33, /*!< Reference mode high-pass at ODR/45 */
  LSM6DSV16X_HP_REF_MD_ODR_DIV_100     = 0x34, /*!< Reference mode high-pass at ODR/100 */
  LSM6DSV16X_HP_REF_MD_ODR_DIV_200     = 0x35, /*!< Reference mode high-pass at ODR/200 */
  LSM6DSV16X_HP_REF_MD_ODR_DIV_400     = 0x36, /*!< Reference mode high-pass at ODR/400 */
  LSM6DSV16X_HP_REF_MD_ODR_DIV_800     = 0x37, /*!< Reference mode high-pass at ODR/800 */
  LSM6DSV16X_LP_ODR_DIV_10             = 0x01, /*!< Low-pass filter at ODR/10 */
  LSM6DSV16X_LP_ODR_DIV_20             = 0x02, /*!< Low-pass filter at ODR/20 */
  LSM6DSV16X_LP_ODR_DIV_45             = 0x03, /*!< Low-pass filter at ODR/45 */
  LSM6DSV16X_LP_ODR_DIV_100            = 0x04, /*!< Low-pass filter at ODR/100 */
  LSM6DSV16X_LP_ODR_DIV_200            = 0x05, /*!< Low-pass filter at ODR/200 */
  LSM6DSV16X_LP_ODR_DIV_400            = 0x06, /*!< Low-pass filter at ODR/400 */
  LSM6DSV16X_LP_ODR_DIV_800            = 0x07, /*!< Low-pass filter at ODR/800 */
} lsm6dsv16x_hp_slope_xl_en_t;

/**
  * @brief  raw axes data structure.
  */
typedef struct
{
  int16_t x_axis; /*!< Raw X-axis data */
  int16_t y_axis; /*!< Raw Y-axis data */
  int16_t z_axis; /*!< Raw Z-axis data */
} lsm6dsv16x_axesraw_t;

/**
  * @brief  converted axes data structure.
  */
typedef struct
{
  int32_t x_axis; /*!< Converted X-axis data */
  int32_t y_axis; /*!< Converted Y-axis data */
  int32_t z_axis; /*!< Converted Z-axis data */
} lsm6dsv16x_axes_t;

/**
  * @brief  event status flags.
  */
typedef struct
{
  uint32_t freefallstatus        : 1; /*!< Free-fall event status */
  uint32_t tapstatus             : 1; /*!< Tap event status */
  uint32_t doubletapstatus       : 1; /*!< Double tap event status */
  uint32_t wakeupstatus          : 1; /*!< Wake-up event status */
  uint32_t stepstatus            : 1; /*!< Step event status */
  uint32_t tiltstatus            : 1; /*!< Tilt event status */
  uint32_t d6dorientationstatus  : 1; /*!< 6D orientation status */
  uint32_t sleepstatus           : 1; /*!< Sleep change status */
} lsm6dsv16x_event_status_t;

/**
  * @brief  LSM6DSV16X object structure.
  */
struct lsm6dsv16x_object_s
{
  lsm6dsv16x_io_t        io_ctx;         /*!< Bus I/O context */
  stmdev_ctx_t           ctx;            /*!< Register driver context */
  uint8_t                is_initialized; /*!< Driver initialization status */
  uint8_t                acc_is_enabled; /*!< Accelerometer enable status */
  uint8_t                gyro_is_enabled; /*!< Gyroscope enable status */
  lsm6dsv16x_data_rate_t acc_odr;        /*!< Accelerometer output data rate */
  lsm6dsv16x_data_rate_t gyro_odr;       /*!< Gyroscope output data rate */
#if defined (LSM6DSV16X_CALLBACKS) && (LSM6DSV16X_CALLBACKS == 1)
  lsm6dsv16x_cb_ctx_t    cb_ctx_irq1;    /*!< INT1 callback context */
  lsm6dsv16x_cb_ctx_t    cb_ctx_irq2;    /*!< INT2 callback context */
#endif /* LSM6DSV16X_CALLBACKS */
};


/**
  * @brief  3-axis 16-bit data union.
  */
typedef union
{
  int16_t i16bit[3]; /*!< 3-axis data as 16-bit values */
  uint8_t u8bit[6];  /*!< 3-axis data as bytes */
} lsm6dsv16x_axis3bit16_t;

/**
  * @brief  single-axis 16-bit data union.
  */
typedef union
{
  int16_t i16bit;   /*!< Axis data as 16-bit value */
  uint8_t u8bit[2]; /*!< Axis data as bytes */
} lsm6dsv16x_axis1bit16_t;

/**
  * @brief  3-axis 32-bit data union.
  */
typedef union
{
  int32_t i32bit[3]; /*!< 3-axis data as 32-bit values */
  uint8_t u8bit[12]; /*!< 3-axis data as bytes */
} lsm6dsv16x_axis3bit32_t;

/**
  * @brief  single-axis 32-bit data union.
  */
typedef union
{
  int32_t i32bit;   /*!< Axis data as 32-bit value */
  uint8_t u8bit[4]; /*!< Axis data as bytes */
} lsm6dsv16x_axis1bit32_t;

/**
  * @brief  driver status code.
  */
typedef enum
{
  LSM6DSV16X_OK = 0,    /*!< Operation completed */
  LSM6DSV16X_ERROR = -1 /*!< Operation failed */
} lsm6dsv16x_drv_status_t;

/* Bus types */
#define LSM6DSV16X_I2C_BUS                 0U /*!< I2C bus selection */
#define LSM6DSV16X_SPI_4WIRES_BUS          1U /*!< 4-wire SPI bus selection */
#define LSM6DSV16X_SPI_3WIRES_BUS          2U /*!< 3-wire SPI bus selection */
#define LSM6DSV16X_I3C_BUS                 3U /*!< I3C bus selection */

/* Output data rate in float format */
#define LSM6DSV16X_ODR_OFF_FP 0.0f           /*!< LSM6DSV16X ODR OFF              */
#define LSM6DSV16X_ODR_1HZ875_FP 1.875f      /*!< LSM6DSV16X ODR 1.875 Hz        */
#define LSM6DSV16X_ODR_7HZ5_FP   7.5f        /*!< LSM6DSV16X ODR 7.5 Hz          */
#define LSM6DSV16X_ODR_15HZ_FP   15.0f       /*!< LSM6DSV16X ODR 15 Hz           */
#define LSM6DSV16X_ODR_30HZ_FP   30.0f       /*!< LSM6DSV16X ODR 30 Hz           */
#define LSM6DSV16X_ODR_60HZ_FP   60.0f       /*!< LSM6DSV16X ODR 60 Hz           */
#define LSM6DSV16X_ODR_120HZ_FP  120.0f      /*!< LSM6DSV16X ODR 120 Hz          */
#define LSM6DSV16X_ODR_240HZ_FP  240.0f      /*!< LSM6DSV16X ODR 240 Hz          */
#define LSM6DSV16X_ODR_480HZ_FP  480.0f      /*!< LSM6DSV16X ODR 480 Hz          */
#define LSM6DSV16X_ODR_960HZ_FP  960.0f      /*!< LSM6DSV16X ODR 960 Hz          */
#define LSM6DSV16X_ODR_1920HZ_FP 1920.0f     /*!< LSM6DSV16X ODR 1920 Hz         */
#define LSM6DSV16X_ODR_3840HZ_FP 3840.0f     /*!< LSM6DSV16X ODR 3840 Hz         */
#define LSM6DSV16X_ODR_7680HZ_FP 7680.0f     /*!< LSM6DSV16X ODR 7680 Hz         */
#define LSM6DSV16X_ODR_HA01_15HZ625_FP  15.625f    /*!< LSM6DSV16X ODR HA01 15.625 Hz  */
#define LSM6DSV16X_ODR_HA01_31HZ25_FP   31.25f     /*!< LSM6DSV16X ODR HA01 31.25 Hz   */
#define LSM6DSV16X_ODR_HA01_62HZ5_FP    62.5f      /*!< LSM6DSV16X ODR HA01 62.5 Hz */
#define LSM6DSV16X_ODR_HA01_125HZ_FP    125.0f     /*!< LSM6DSV16X ODR HA01 125 Hz     */
#define LSM6DSV16X_ODR_HA01_250HZ_FP    250.0f     /*!< LSM6DSV16X ODR HA01 250 Hz     */
#define LSM6DSV16X_ODR_HA01_500HZ_FP    500.0f     /*!< LSM6DSV16X ODR HA01 500 Hz     */
#define LSM6DSV16X_ODR_HA01_1000HZ_FP   1000.0f    /*!< LSM6DSV16X ODR HA01 1000 Hz    */
#define LSM6DSV16X_ODR_HA01_2000HZ_FP   2000.0f    /*!< LSM6DSV16X ODR HA01 2000 Hz.   */
#define LSM6DSV16X_ODR_HA01_4000HZ_FP   4000.0f    /*!< LSM6DSV16X ODR HA01 4000 Hz    */
#define LSM6DSV16X_ODR_HA01_8000HZ_FP   8000.0f    /*!< LSM6DSV16X ODR HA01 8000 Hz */
#define LSM6DSV16X_ODR_HA02_12HZ5_FP    12.5f      /*!< LSM6DSV16X ODR HA02 12.5 Hz    */
#define LSM6DSV16X_ODR_HA02_25HZ_FP     25.0f      /*!< LSM6DSV16X ODR HA02 25 Hz      */
#define LSM6DSV16X_ODR_HA02_50HZ_FP     50.0f      /*!< LSM6DSV16X ODR HA02 50 Hz      */
#define LSM6DSV16X_ODR_HA02_100HZ_FP    100.0f     /*!< LSM6DSV16X ODR HA02 100 Hz     */
#define LSM6DSV16X_ODR_HA02_200HZ_FP    200.0f     /*!< LSM6DSV16X ODR HA02 200 Hz.    */
#define LSM6DSV16X_ODR_HA02_400HZ_FP    400.0f     /*!< LSM6DSV16X ODR HA02 400 Hz     */
#define LSM6DSV16X_ODR_HA02_800HZ_FP    800.0f     /*!< LSM6DSV16X ODR HA02 800 Hz */
#define LSM6DSV16X_ODR_HA02_1600HZ_FP   1600.0f    /*!< LSM6DSV16X ODR HA02 1600 Hz    */
#define LSM6DSV16X_ODR_HA02_3200HZ_FP   3200.0f    /*!< LSM6DSV16X ODR HA02 3200 Hz    */
#define LSM6DSV16X_ODR_HA02_6400HZ_FP   6400.0f    /*!< LSM6DSV16X ODR HA02 6400 Hz    */

/* Full scale values */
#define LSM6DSV16X_FS_125DPS   125.0f  /*!< 125 dps full scale */
#define LSM6DSV16X_FS_250DPS   250.0f  /*!< 250 dps full scale */
#define LSM6DSV16X_FS_500DPS   500.0f  /*!< 500 dps full scale */
#define LSM6DSV16X_FS_1000DPS  1000.0f /*!< 1000 dps full scale */
#define LSM6DSV16X_FS_2000DPS  2000.0f /*!< 2000 dps full scale */
#define LSM6DSV16X_FS_4000DPS  4000.0f /*!< 4000 dps full scale */

#define LSM6DSV16X_FS_2G    2.0f  /*!< 2 g full scale */
#define LSM6DSV16X_FS_4G    4.0f  /*!< 4 g full scale */
#define LSM6DSV16X_FS_8G    8.0f  /*!< 8 g full scale */
#define LSM6DSV16X_FS_16G   16.0f /*!< 16 g full scale */

/* Accelerometer sensitivity values (mdps/LSB) */
#define LSM6DSV16X_ACC_SENSITIVITY_FS_2G   0.061f /*!< accelerometer sensitivity at 2 g */
#define LSM6DSV16X_ACC_SENSITIVITY_FS_4G   0.122f /*!< accelerometer sensitivity at 4 g */
#define LSM6DSV16X_ACC_SENSITIVITY_FS_8G   0.244f /*!< accelerometer sensitivity at 8 g */
#define LSM6DSV16X_ACC_SENSITIVITY_FS_16G  0.488f /*!< accelerometer sensitivity at 16 g */

/* Gyroscope sensitivity values (mdps/LSB) */
#define LSM6DSV16X_GYRO_SENSITIVITY_FS_125DPS     4.375f   /*!< gyroscope sensitivity at 125 dps */
#define LSM6DSV16X_GYRO_SENSITIVITY_FS_250DPS     8.750f   /*!< gyroscope sensitivity at 250 dps */
#define LSM6DSV16X_GYRO_SENSITIVITY_FS_500DPS    17.500f   /*!< gyroscope sensitivity at 500 dps */
#define LSM6DSV16X_GYRO_SENSITIVITY_FS_1000DPS   35.000f   /*!< gyroscope sensitivity at 1000 dps */
#define LSM6DSV16X_GYRO_SENSITIVITY_FS_2000DPS   70.000f   /*!< gyroscope sensitivity at 2000 dps */
#define LSM6DSV16X_GYRO_SENSITIVITY_FS_4000DPS  140.000f   /*!< gyroscope sensitivity at 4000 dps */

#define LSM6DSV16X_ZIN_2400_MOHM   2400    /*!< QVAR input impedance 2400 Mohm */
#define LSM6DSV16X_ZIN_730_MOHM     730    /*!< QVAR input impedance 730 Mohm */
#define LSM6DSV16X_ZIN_300_MOHM     300    /*!< QVAR input impedance 300 Mohm */
#define LSM6DSV16X_ZIN_255_MOHM     255    /*!< QVAR input impedance 255 Mohm */

#define LSM6DSV16X_QVAR_GAIN  78.000f /*!< QVAR gain factor */

/* Driver function prototypes */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_init(lsm6dsv16x_object_t *p_obj, uint32_t id);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_deinit(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_readid(lsm6dsv16x_object_t *p_obj, uint8_t *p_id);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_sensitivity(lsm6dsv16x_object_t *p_obj, float_t *p_sensitivity);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_outputdatarate(lsm6dsv16x_object_t *p_obj, float_t *p_odr);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_outputdatarate(lsm6dsv16x_object_t *p_obj, float_t odr);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_outputdatarate_with_mode(lsm6dsv16x_object_t *p_obj, float_t odr,
                                                                        lsm6dsv16x_acc_operating_mode_t mode);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_fullscale(lsm6dsv16x_object_t *p_obj, float_t *p_fullscale);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_fullscale(lsm6dsv16x_object_t *p_obj, float_t fullscale);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_axesraw(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_axesraw_t *p_value);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_axes(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_axes_t *p_acceleration);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_event_status(lsm6dsv16x_object_t *p_obj,
                                                            lsm6dsv16x_event_status_t *p_status);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_free_fall_detection(lsm6dsv16x_object_t *p_obj,
                                                                      lsm6dsv16x_sensorintpin_t intpin);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_free_fall_detection(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_free_fall_threshold(lsm6dsv16x_object_t *p_obj, uint8_t threshold);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_free_fall_duration(lsm6dsv16x_object_t *p_obj, uint8_t duration);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_wake_up_detection(lsm6dsv16x_object_t *p_obj,
                                                                    lsm6dsv16x_sensorintpin_t intpin);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_wake_up_detection(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_wake_up_threshold(lsm6dsv16x_object_t *p_obj, uint32_t threshold);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_wake_up_duration(lsm6dsv16x_object_t *p_obj, uint8_t duration);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_single_tap_detection(lsm6dsv16x_object_t *p_obj,
                                                                       lsm6dsv16x_sensorintpin_t intpin);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_single_tap_detection(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_double_tap_detection(lsm6dsv16x_object_t *p_obj,
                                                                       lsm6dsv16x_sensorintpin_t intpin);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_double_tap_detection(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_tap_threshold(lsm6dsv16x_object_t *p_obj, uint8_t threshold);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_tap_shock_time(lsm6dsv16x_object_t *p_obj, uint8_t time);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_tap_quiet_time(lsm6dsv16x_object_t *p_obj, uint8_t time);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_tap_duration_time(lsm6dsv16x_object_t *p_obj, uint8_t time);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_6d_orientation(lsm6dsv16x_object_t *p_obj,
                                                                 lsm6dsv16x_sensorintpin_t intpin);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_6d_orientation(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_6d_orientation_threshold(lsm6dsv16x_object_t *p_obj, uint8_t threshold);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_6d_orientation_xl(lsm6dsv16x_object_t *p_obj, uint8_t *p_xlow);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_6d_orientation_xh(lsm6dsv16x_object_t *p_obj, uint8_t *p_xhigh);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_6d_orientation_yl(lsm6dsv16x_object_t *p_obj, uint8_t *p_ylow);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_6d_orientation_yh(lsm6dsv16x_object_t *p_obj, uint8_t *p_yhigh);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_6d_orientation_zl(lsm6dsv16x_object_t *p_obj, uint8_t *p_zlow);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_6d_orientation_zh(lsm6dsv16x_object_t *p_obj, uint8_t *p_zhigh);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_tilt_detection(lsm6dsv16x_object_t *p_obj,
                                                                 lsm6dsv16x_sensorintpin_t intpin);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_tilt_detection(lsm6dsv16x_object_t *p_obj);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_pedometer(lsm6dsv16x_object_t *p_obj,
                                                            lsm6dsv16x_sensorintpin_t intpin);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_pedometer(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_step_count(lsm6dsv16x_object_t *p_obj, uint16_t *p_stepcount);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_step_counter_reset(lsm6dsv16x_object_t *p_obj);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_get_num_samples(lsm6dsv16x_object_t *p_obj, uint16_t *p_numsamples);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_get_full_status(lsm6dsv16x_object_t *p_obj, uint8_t *p_status);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_set_int1_fifo_full(lsm6dsv16x_object_t *p_obj, uint8_t status);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_set_int2_fifo_full(lsm6dsv16x_object_t *p_obj, uint8_t status);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_set_watermark_level(lsm6dsv16x_object_t *p_obj, uint8_t watermark);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_set_stop_on_fth(lsm6dsv16x_object_t *p_obj, uint8_t status);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_set_mode(lsm6dsv16x_object_t *p_obj, uint8_t mode);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_get_tag(lsm6dsv16x_object_t *p_obj, uint8_t *p_tag);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_get_data(lsm6dsv16x_object_t *p_obj, uint8_t *p_data);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_acc_get_axes(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_axes_t *p_acceleration);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_acc_set_bdr(lsm6dsv16x_object_t *p_obj, float_t bdr);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_gyro_get_axes(lsm6dsv16x_object_t *p_obj,
                                                          lsm6dsv16x_axes_t *p_angularvelocity);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_gyro_set_bdr(lsm6dsv16x_object_t *p_obj, float_t bdr);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_enable(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_disable(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_get_sensitivity(lsm6dsv16x_object_t *p_obj, float_t *p_sensitivity);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_get_outputdatarate(lsm6dsv16x_object_t *p_obj, float_t *p_odr);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_set_outputdatarate(lsm6dsv16x_object_t *p_obj, float_t odr);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_set_outputdatarate_with_mode(lsm6dsv16x_object_t *p_obj, float_t odr,
                                                                         lsm6dsv16x_gyro_operating_mode_t mode);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_get_fullscale(lsm6dsv16x_object_t *p_obj, float_t *p_fullscale);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_set_fullscale(lsm6dsv16x_object_t *p_obj, float_t fullscale);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_get_axesraw(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_axesraw_t *p_value);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_get_axes(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_axes_t *p_angularrate);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_read_reg(lsm6dsv16x_object_t *p_obj, uint8_t reg, uint8_t *p_data);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_write_reg(lsm6dsv16x_object_t *p_obj, uint8_t reg, uint8_t data);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_drdy_status(lsm6dsv16x_object_t *p_obj, uint8_t *p_status);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_get_drdy_status(lsm6dsv16x_object_t *p_obj, uint8_t *p_status);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_power_mode(lsm6dsv16x_object_t *p_obj, uint8_t powermode);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_set_power_mode(lsm6dsv16x_object_t *p_obj, uint8_t powermode);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_filter_mode(lsm6dsv16x_object_t *p_obj, uint8_t lowhighpassflag,
                                                           uint8_t filtermode);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_set_filter_mode(lsm6dsv16x_object_t *p_obj, uint8_t lowhighpassflag,
                                                            uint8_t filtermode);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_qvar_get_data(lsm6dsv16x_object_t *p_obj, int16_t *p_data);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_qvar_get_drdy(lsm6dsv16x_object_t *p_obj, uint8_t *p_status);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_qvar_get_zin(lsm6dsv16x_object_t *p_obj, uint16_t *p_zinmohm);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_qvar_set_zin(lsm6dsv16x_object_t *p_obj, uint16_t zinmohm);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_drdy_on_int1(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_drdy_on_int1(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_enable_drdy_on_int2(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_disable_drdy_on_int2(lsm6dsv16x_object_t *p_obj);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_drdy_set_mode(lsm6dsv16x_object_t *p_obj, uint8_t mode);

lsm6dsv16x_drv_status_t lsm6dsv16x_drv_set_mem_bank(lsm6dsv16x_object_t *p_obj, uint8_t val);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_enable_irq(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_sensorintpin_t intpin);
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_disable_irq(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_sensorintpin_t intpin);

#if defined (LSM6DSV16X_CALLBACKS) && (LSM6DSV16X_CALLBACKS == 1)
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_register_callback(lsm6dsv16x_object_t *pobj, lsm6dsv16x_callback_t cb, void *arg,
                                                         lsm6dsv16x_sensorintpin_t intpin);
#endif /* LSM6DSV16X_CALLBACKS */
#ifdef __cplusplus
}
#endif

#endif /* LSM6DSV16X_H */

