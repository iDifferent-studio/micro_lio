/**
  ******************************************************************************
  * @file    lsm6dsv16x.c
  * @author  STMicroelectronics
  * @brief   LSM6DSV16X driver file.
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
#include "lsm6dsv16x.h"
static lsm6dsv16x_drv_status_t lsm6dsv16x_acc_setoutputdatarate_when_enabled(lsm6dsv16x_object_t *p_obj, float_t odr);
static lsm6dsv16x_drv_status_t lsm6dsv16x_acc_setoutputdatarate_when_disabled(lsm6dsv16x_object_t *p_obj, float_t odr);
static lsm6dsv16x_drv_status_t lsm6dsv16x_gyro_setoutputdatarate_when_enabled(lsm6dsv16x_object_t *p_obj, float_t odr);
static lsm6dsv16x_drv_status_t lsm6dsv16x_gyro_setoutputdatarate_when_disabled(lsm6dsv16x_object_t *p_obj, float_t odr);
/**
  * @brief  initialize the LSM6DSV16X sensor.
  * @param  p_obj the device instance object
  * @param  id the device instance id
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_init(lsm6dsv16x_object_t *p_obj, uint32_t id)
{
  p_obj->ctx.handle = p_obj;
  p_obj->io_ctx.id = id;
  if (lsm6dsv16x_io_init(&(p_obj->io_ctx)) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }
  /* Set main memory bank */
  if (lsm6dsv16x_drv_set_mem_bank(p_obj, (uint8_t)LSM6DSV16X_MAIN_MEM_BANK) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Enable register address automatically incremented during a multiple byte
  access with a serial interface */
  if (lsm6dsv16x_auto_increment_set(&(p_obj->ctx), PROPERTY_ENABLE) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Enable BDU */
  if (lsm6dsv16x_block_data_update_set(&(p_obj->ctx), PROPERTY_ENABLE) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* WAKE_UP mode selection */
  if (lsm6dsv16x_fifo_mode_set(&(p_obj->ctx), LSM6DSV16X_BYPASS_MODE) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Select default output data rate */
  p_obj->acc_odr = LSM6DSV16X_ODR_AT_120Hz;

  /* Output data rate selection - power down */
  if (lsm6dsv16x_xl_data_rate_set(&(p_obj->ctx), LSM6DSV16X_ODR_OFF) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Full scale selection */
  if (lsm6dsv16x_xl_full_scale_set(&(p_obj->ctx), LSM6DSV16X_2g) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Select default output data rate */
  p_obj->gyro_odr = LSM6DSV16X_ODR_AT_120Hz;

  /* Output data rate selection - power down */
  if (lsm6dsv16x_gy_data_rate_set(&(p_obj->ctx), LSM6DSV16X_ODR_OFF) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Full scale selection */
  if (lsm6dsv16x_gy_full_scale_set(&(p_obj->ctx), LSM6DSV16X_2000dps) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Enable Qvar functionality */
  lsm6dsv16x_ah_qvar_mode_t mode;
  mode.ah_qvar_en = 1;

  if (lsm6dsv16x_ah_qvar_mode_set(&(p_obj->ctx), mode) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  p_obj->is_initialized = 1;

  return LSM6DSV16X_OK;
}

/**
  * @brief  deinitialize the LSM6DSV16X sensor.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_deinit(lsm6dsv16x_object_t *p_obj)
{
  /* Disable the component */
  if (lsm6dsv16x_drv_acc_disable(p_obj) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_drv_gyro_disable(p_obj) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Reset output data rate */
  p_obj->acc_odr = LSM6DSV16X_ODR_OFF;
  p_obj->gyro_odr = LSM6DSV16X_ODR_OFF;

  /* Disable Qvar functionality */
  lsm6dsv16x_ah_qvar_mode_t mode;
  mode.ah_qvar_en = 0;

  if (lsm6dsv16x_ah_qvar_mode_set(&(p_obj->ctx), mode) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  p_obj->is_initialized = 0;

  return LSM6DSV16X_OK;
}

/**
  * @brief  read component ID.
  * @param  p_obj the device instance object
  * @param  id the WHO_AM_I value
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_readid(lsm6dsv16x_object_t *p_obj, uint8_t *id)
{
  if (lsm6dsv16x_device_id_get(&(p_obj->ctx), id) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}
/**
  * @brief  enable the LSM6DSV16X accelerometer sensor.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable(lsm6dsv16x_object_t *p_obj)
{
  /* Check if the component is already enabled */
  if (p_obj->acc_is_enabled == 1U)
  {
    return LSM6DSV16X_OK;
  }

  /* Output data rate selection */
  if (lsm6dsv16x_xl_data_rate_set(&(p_obj->ctx), p_obj->acc_odr) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  p_obj->acc_is_enabled = 1;

  return LSM6DSV16X_OK;
}

/**
  * @brief  disable the LSM6DSV16X accelerometer sensor.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable(lsm6dsv16x_object_t *p_obj)
{
  /* Check if the component is already disabled */
  if (p_obj->acc_is_enabled == 0U)
  {
    return LSM6DSV16X_OK;
  }

  /* Get current output data rate */
  if (lsm6dsv16x_xl_data_rate_get(&(p_obj->ctx), &p_obj->acc_odr) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Output data rate selection - power down */
  if (lsm6dsv16x_xl_data_rate_set(&(p_obj->ctx), LSM6DSV16X_ODR_OFF) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  p_obj->acc_is_enabled = 0;

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the LSM6DSV16X accelerometer sensor sensitivity.
  * @param  p_obj device instance object
  * @param  sensitivity pointer
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_sensitivity(lsm6dsv16x_object_t *p_obj, float_t *sensitivity)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_xl_full_scale_t full_scale;

  /* Read actual full scale selection from sensor */
  if (lsm6dsv16x_xl_full_scale_get(&(p_obj->ctx), &full_scale) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Store the Sensitivity based on actual full scale */
  switch (full_scale)
  {
    case LSM6DSV16X_2g:
      *sensitivity = LSM6DSV16X_ACC_SENSITIVITY_FS_2G;
      break;

    case LSM6DSV16X_4g:
      *sensitivity = LSM6DSV16X_ACC_SENSITIVITY_FS_4G;
      break;

    case LSM6DSV16X_8g:
      *sensitivity = LSM6DSV16X_ACC_SENSITIVITY_FS_8G;
      break;

    case LSM6DSV16X_16g:
      *sensitivity = LSM6DSV16X_ACC_SENSITIVITY_FS_16G;
      break;

    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  return ret;
}

/**
  * @brief  get the LSM6DSV16X accelerometer sensor output data rate.
  * @param  p_obj the device instance object
  * @param  odr pointer where the output data rate is written
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_outputdatarate(lsm6dsv16x_object_t *p_obj, float_t *odr)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_data_rate_t odr_low_level;

  /* Get current output data rate */
  if (lsm6dsv16x_xl_data_rate_get(&(p_obj->ctx), &odr_low_level) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  switch (odr_low_level)
  {
    case LSM6DSV16X_ODR_OFF:
      *odr = LSM6DSV16X_ODR_OFF_FP;
      break;

    case LSM6DSV16X_ODR_AT_1Hz875:
      *odr = LSM6DSV16X_ODR_1HZ875_FP;
      break;

    case LSM6DSV16X_ODR_AT_7Hz5:
      *odr = LSM6DSV16X_ODR_7HZ5_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_12Hz5:
      *odr = LSM6DSV16X_ODR_HA02_12HZ5_FP;
      break;

    case LSM6DSV16X_ODR_AT_15Hz:
      *odr = LSM6DSV16X_ODR_15HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_15Hz625:
      *odr = LSM6DSV16X_ODR_HA01_15HZ625_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_25Hz:
      *odr = LSM6DSV16X_ODR_HA02_25HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_30Hz:
      *odr = LSM6DSV16X_ODR_30HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_31Hz25:
      *odr = LSM6DSV16X_ODR_HA01_31HZ25_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_50Hz:
      *odr = LSM6DSV16X_ODR_HA02_50HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_60Hz:
      *odr = LSM6DSV16X_ODR_60HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_62Hz5:
      *odr = LSM6DSV16X_ODR_HA01_62HZ5_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_100Hz:
      *odr = LSM6DSV16X_ODR_HA02_100HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_120Hz:
      *odr = LSM6DSV16X_ODR_120HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_125Hz:
      *odr = LSM6DSV16X_ODR_HA01_125HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_200Hz:
      *odr = LSM6DSV16X_ODR_HA02_200HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_240Hz:
      *odr = LSM6DSV16X_ODR_240HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_250Hz:
      *odr = LSM6DSV16X_ODR_HA01_250HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_400Hz:
      *odr = LSM6DSV16X_ODR_HA02_400HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_480Hz:
      *odr = LSM6DSV16X_ODR_480HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_500Hz:
      *odr = LSM6DSV16X_ODR_HA01_500HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_800Hz:
      *odr = LSM6DSV16X_ODR_HA02_800HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_960Hz:
      *odr = LSM6DSV16X_ODR_960HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_1000Hz:
      *odr = LSM6DSV16X_ODR_HA01_1000HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_1600Hz:
      *odr = LSM6DSV16X_ODR_HA02_1600HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_1920Hz:
      *odr = LSM6DSV16X_ODR_1920HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_2000Hz:
      *odr = LSM6DSV16X_ODR_HA01_2000HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_3200Hz:
      *odr = LSM6DSV16X_ODR_HA02_3200HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_3840Hz:
      *odr = LSM6DSV16X_ODR_3840HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_4000Hz:
      *odr = LSM6DSV16X_ODR_HA01_4000HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_6400Hz:
      *odr = LSM6DSV16X_ODR_HA02_6400HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_7680Hz:
      *odr = LSM6DSV16X_ODR_7680HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_8000Hz:
      *odr = LSM6DSV16X_ODR_HA01_8000HZ_FP;
      break;

    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  return ret;
}

/**
  * @brief  set the LSM6DSV16X accelerometer sensor output data rate.
  * @param  p_obj the device instance object
  * @param  odr the output data rate value to be set
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_outputdatarate(lsm6dsv16x_object_t *p_obj, float_t odr)
{
  if (p_obj->acc_is_enabled == 1U)
  {
    return lsm6dsv16x_acc_setoutputdatarate_when_enabled(p_obj, odr);
  }
  else
  {
    return lsm6dsv16x_acc_setoutputdatarate_when_disabled(p_obj, odr);
  }
}

/**
  * @brief  Set the LSM6DSV16X accelerometer sensor output data rate with operating mode.
  * @param  p_obj the device instance object
  * @param  odr the output data rate value to be set
  * @param  mode the accelerometer operating mode
  * @note   This function switches off the gyroscope if Ultra Low Power Mode is set
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_outputdatarate_with_mode(lsm6dsv16x_object_t *p_obj, float_t odr,
                                                                        lsm6dsv16x_acc_operating_mode_t mode)
{
  switch (mode)
  {
    case LSM6DSV16X_ACC_HIGH_PERFORMANCE_MODE:
    {
      if (lsm6dsv16x_xl_mode_set(&(p_obj->ctx), LSM6DSV16X_XL_HIGH_PERFORMANCE_MD) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Valid ODR: 7.5Hz <= Odr <= 7.68kHz */
      odr = (odr <    7.5f) ?    7.5f
            : (odr > 7680.0f) ? 7680.0f
            :                       odr;
      break;
    }

    case LSM6DSV16X_ACC_HIGH_ACCURACY_MODE:
      return LSM6DSV16X_ERROR;

    case LSM6DSV16X_ACC_NORMAL_MODE:
    {
      if (lsm6dsv16x_xl_mode_set(&(p_obj->ctx), LSM6DSV16X_XL_NORMAL_MD) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Valid ODR: 7.5Hz <= Odr <= 1.92kHz */
      odr = (odr <    7.5f) ?    7.5f
            : (odr > 1920.0f) ? 1920.0f
            :                       odr;
      break;
    }

    case LSM6DSV16X_ACC_LOW_POWER_MODE1:
    {
      if (lsm6dsv16x_xl_mode_set(&(p_obj->ctx), LSM6DSV16X_XL_LOW_POWER_2_AVG_MD) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Valid ODR: 1.875Hz;  15Hz <= Odr <= 240kHz */
      odr = (odr ==  1.875f) ?      odr
            : (odr <  15.000f) ?  15.0f
            : (odr > 240.000f) ? 240.0f
            :                       odr;
      break;
    }

    case LSM6DSV16X_ACC_LOW_POWER_MODE2:
    {
      if (lsm6dsv16x_xl_mode_set(&(p_obj->ctx), LSM6DSV16X_XL_LOW_POWER_4_AVG_MD) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Valid ODR: 1.875Hz;  15Hz <= Odr <= 240kHz */
      odr = (odr ==  1.875f) ?      odr
            : (odr <  15.000f) ?  15.0f
            : (odr > 240.000f) ? 240.0f
            :                       odr;
      break;
    }

    case LSM6DSV16X_ACC_LOW_POWER_MODE3:
    {
      if (lsm6dsv16x_xl_mode_set(&(p_obj->ctx), LSM6DSV16X_XL_LOW_POWER_8_AVG_MD) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Valid ODR: 1.875Hz;  15Hz <= Odr <= 240kHz */
      odr = (odr ==  1.875f) ?      odr
            : (odr <  15.000f) ?  15.0f
            : (odr > 240.000f) ? 240.0f
            :                       odr;
      break;
    }

    default:
      return LSM6DSV16X_ERROR;
  }

  if (p_obj->acc_is_enabled == 1U)
  {
    return lsm6dsv16x_acc_setoutputdatarate_when_enabled(p_obj, odr);
  }
  else
  {
    return lsm6dsv16x_acc_setoutputdatarate_when_disabled(p_obj, odr);
  }
}

/**
  * @brief  get the LSM6DSV16X accelerometer sensor full scale.
  * @param  p_obj the device instance object
  * @param  fullscale pointer where the full scale is written
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_fullscale(lsm6dsv16x_object_t *p_obj, float_t *fullscale)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_xl_full_scale_t fs_low_level;

  /* Read actual full scale selection from sensor */
  if (lsm6dsv16x_xl_full_scale_get(&(p_obj->ctx), &fs_low_level) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  switch (fs_low_level)
  {
    case LSM6DSV16X_2g:
      *fullscale = LSM6DSV16X_FS_2G;
      break;

    case LSM6DSV16X_4g:
      *fullscale = LSM6DSV16X_FS_4G;
      break;

    case LSM6DSV16X_8g:
      *fullscale = LSM6DSV16X_FS_8G;
      break;

    case LSM6DSV16X_16g:
      *fullscale = LSM6DSV16X_FS_16G;
      break;

    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  return ret;
}

/**
  * @brief  Set the LSM6DSV16X accelerometer sensor full scale.
  * @param  p_obj the device instance object
  * @param  fullscale the functional full scale to be set
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_fullscale(lsm6dsv16x_object_t *p_obj, float_t fullscale)
{
  lsm6dsv16x_xl_full_scale_t new_fs;

  /* Seems like MISRA C-2012 rule 14.3a violation but only from single file statical analysis point of view because
     the parameter passed to the function is not known at the moment of analysis */
  new_fs = (fullscale <= LSM6DSV16X_FS_2G) ? LSM6DSV16X_2g
           : (fullscale <= LSM6DSV16X_FS_4G) ? LSM6DSV16X_4g
           : (fullscale <= LSM6DSV16X_FS_8G) ? LSM6DSV16X_8g
           :                                    LSM6DSV16X_16g;

  if (lsm6dsv16x_xl_full_scale_set(&(p_obj->ctx), new_fs) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the LSM6DSV16X accelerometer sensor raw axes.
  * @param  p_obj the device instance object
  * @param  value pointer where the raw values of the axes are written
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_axesraw(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_axesraw_t *value)
{
  lsm6dsv16x_axis3bit16_t data_raw;

  /* Read raw data values */
  if (lsm6dsv16x_acceleration_raw_get(&(p_obj->ctx), data_raw.i16bit) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Format the data */
  value->x_axis = data_raw.i16bit[0];
  value->y_axis = data_raw.i16bit[1];
  value->z_axis = data_raw.i16bit[2];

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the LSM6DSV16X accelerometer sensor axes.
  * @param  p_obj the device instance object
  * @param  acceleration pointer where the values of the axes are written
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_axes(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_axes_t *acceleration)
{
  lsm6dsv16x_axis3bit16_t data_raw;
  float_t sensitivity = 0.0f;

  /* Read raw data values */
  if (lsm6dsv16x_acceleration_raw_get(&(p_obj->ctx), data_raw.i16bit) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Get LSM6DSV16X actual sensitivity */
  if (lsm6dsv16x_drv_acc_get_sensitivity(p_obj, &sensitivity) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Calculate the data */
  acceleration->x_axis = (int32_t)((float)((float)data_raw.i16bit[0] * sensitivity));
  acceleration->y_axis = (int32_t)((float)((float)data_raw.i16bit[1] * sensitivity));
  acceleration->z_axis = (int32_t)((float)((float)data_raw.i16bit[2] * sensitivity));

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the status of all hardware events.
  * @param  p_obj the device instance object
  * @param  status the status of all hardware events
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_event_status(lsm6dsv16x_object_t *p_obj,
                                                            lsm6dsv16x_event_status_t *status)
{

  lsm6dsv16x_emb_func_status_t emb_func_status;
  lsm6dsv16x_wake_up_src_t wake_up_src;
  lsm6dsv16x_tap_src_t tap_src;
  lsm6dsv16x_d6d_src_t d6d_src;
  lsm6dsv16x_emb_func_src_t func_src;

  lsm6dsv16x_md1_cfg_t md1_cfg;
  lsm6dsv16x_md2_cfg_t md2_cfg;

  lsm6dsv16x_emb_func_int1_t int1_ctrl;
  lsm6dsv16x_emb_func_int2_t int2_ctrl;
  (void)memset((void *)status, 0x0, sizeof(lsm6dsv16x_event_status_t));

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_WAKE_UP_SRC, (uint8_t *)&wake_up_src, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_SRC, (uint8_t *)&tap_src, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_D6D_SRC, (uint8_t *)&d6d_src, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), LSM6DSV16X_EMBED_FUNC_MEM_BANK) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_SRC, (uint8_t *)&func_src, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT1, (uint8_t *)&int1_ctrl, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT2, (uint8_t *)&int2_ctrl, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_STATUS, (uint8_t *)&emb_func_status, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), LSM6DSV16X_MAIN_MEM_BANK) != 0)
  {
    return LSM6DSV16X_ERROR;
  }
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&md1_cfg, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&md2_cfg, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }
  if ((md1_cfg.int1_ff == 1U) || (md2_cfg.int2_ff == 1U))
  {
    if (wake_up_src.ff_ia == 1U)
    {
      status->freefallstatus = 1;
    }
  }

  if ((md1_cfg.int1_wu == 1U) || (md2_cfg.int2_wu == 1U))
  {
    if (wake_up_src.wu_ia == 1U)
    {
      status->wakeupstatus = 1;
    }
  }

  if ((md1_cfg.int1_single_tap == 1U) || (md2_cfg.int2_single_tap == 1U))
  {
    if (tap_src.single_tap == 1U)
    {
      status->tapstatus = 1;
    }
  }

  if ((md1_cfg.int1_double_tap == 1U) || (md2_cfg.int2_double_tap == 1U))
  {
    if (tap_src.double_tap == 1U)
    {
      status->doubletapstatus = 1;
    }
  }

  if ((md1_cfg.int1_6d == 1U) || (md2_cfg.int2_6d == 1U))
  {
    if (d6d_src.d6d_ia == 1U)
    {
      status->d6dorientationstatus = 1;
    }
  }

  if (int1_ctrl.int1_step_detector == 1U || int2_ctrl.int2_step_detector == 1U)
  {
    if (func_src.step_detected == 1U)
    {
      status->stepstatus = 1;
    }
  }

  if ((int1_ctrl.int1_tilt == 1U) || (int2_ctrl.int2_tilt == 1U))
  {
    if (emb_func_status.is_tilt == 1U)
    {
      status->tiltstatus = 1;
    }
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  enable free fall detection.
  * @param  p_obj the device instance object
  * @param  intpin interrupt pin line to be used
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_free_fall_detection(lsm6dsv16x_object_t *p_obj,
                                                                      lsm6dsv16x_sensorintpin_t intpin)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_md1_cfg_t val1;
  lsm6dsv16x_md2_cfg_t val2;
  lsm6dsv16x_functions_enable_t functions_enable;

  /* Output Data Rate selection */
  if (lsm6dsv16x_drv_acc_set_outputdatarate(p_obj, 480.0f) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Full scale selection */
  if (lsm6dsv16x_drv_acc_set_fullscale(p_obj, 2) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /*  Set free fall duration */
  if (lsm6dsv16x_drv_acc_set_free_fall_duration(p_obj, 3) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Set free fall threshold */
  if (lsm6dsv16x_drv_acc_set_free_fall_threshold(p_obj, 3) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Enable free fall event on either INT1 or INT2 pin */
  switch (intpin)
  {
    case LSM6DSV16X_INT1_PIN:
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      val1.int1_ff = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                              (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      functions_enable.interrupts_enable = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                               (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }
      break;

    case LSM6DSV16X_INT2_PIN:
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      val2.int2_ff = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                              (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      functions_enable.interrupts_enable = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                               (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }
      break;

    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  return ret;
}

/**
  * @brief  disable free fall detection.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_free_fall_detection(lsm6dsv16x_object_t *p_obj)
{
  lsm6dsv16x_md1_cfg_t val1;
  lsm6dsv16x_md2_cfg_t val2;

  /* Disable free fall event on both INT1 and INT2 pins */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  val1.int1_ff = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  val2.int2_ff = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Reset free fall threshold */
  if (lsm6dsv16x_drv_acc_set_free_fall_threshold(p_obj, 0) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Reset free fall duration */
  if (lsm6dsv16x_drv_acc_set_free_fall_duration(p_obj, 0) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  Set free fall threshold.
  * @param  p_obj the device instance object
  * @param  threshold free fall detection threshold
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_free_fall_threshold(lsm6dsv16x_object_t *p_obj, uint8_t threshold)
{
  lsm6dsv16x_ff_thresholds_t val;
  switch (threshold)
  {
    case LSM6DSV16X_156_mg:
      val = LSM6DSV16X_156_mg;
      break;

    case LSM6DSV16X_219_mg:
      val = LSM6DSV16X_219_mg;
      break;

    case LSM6DSV16X_250_mg:
      val = LSM6DSV16X_250_mg;
      break;

    case LSM6DSV16X_312_mg:
      val = LSM6DSV16X_312_mg;
      break;

    case LSM6DSV16X_344_mg:
      val = LSM6DSV16X_344_mg;
      break;

    case LSM6DSV16X_406_mg:
      val = LSM6DSV16X_406_mg;
      break;

    case LSM6DSV16X_469_mg:
      val = LSM6DSV16X_469_mg;
      break;

    case LSM6DSV16X_500_mg:
      val = LSM6DSV16X_500_mg;
      break;

    default:
      val = LSM6DSV16X_156_mg;
      break;
  }

  /* Set free fall threshold */
  if (lsm6dsv16x_ff_thresholds_set(&(p_obj->ctx), val) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  set free fall duration.
  * @param  p_obj the device instance object
  * @param  duration free fall detection duration
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_free_fall_duration(lsm6dsv16x_object_t *p_obj, uint8_t duration)
{
  /* Set free fall duration */
  if (lsm6dsv16x_ff_time_windows_set(&(p_obj->ctx), duration) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }
  return LSM6DSV16X_OK;
}

/**
  * @brief  enable tilt detection.
  * @param  p_obj the device instance object
  * @param  intpin interrupt pin line to be used
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_tilt_detection(lsm6dsv16x_object_t *p_obj,
                                                                 lsm6dsv16x_sensorintpin_t intpin)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_md1_cfg_t val1;
  lsm6dsv16x_md2_cfg_t val2;

  lsm6dsv16x_emb_func_en_a_t emb_func_en_a;
  lsm6dsv16x_emb_func_int1_t emb_func_int1;
  lsm6dsv16x_emb_func_int2_t emb_func_int2;

  /* Output Data Rate selection */
  if (lsm6dsv16x_drv_acc_set_outputdatarate(p_obj, 30.0f) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Full scale selection */
  if (lsm6dsv16x_drv_acc_set_fullscale(p_obj, 2) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  switch (intpin)
  {
    case LSM6DSV16X_INT1_PIN:
      /* Enable access to embedded functions registers */
      if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), LSM6DSV16X_EMBED_FUNC_MEM_BANK) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Enable tilt detection */
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_EN_A, (uint8_t *)&emb_func_en_a, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      emb_func_en_a.tilt_en = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_EN_A, (uint8_t *)&emb_func_en_a, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Tilt interrupt driven to INT1 pin */
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT1, (uint8_t *)&emb_func_int1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      emb_func_int1.int1_tilt = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT1, (uint8_t *)&emb_func_int1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Disable access to embedded functions registers */
      if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), LSM6DSV16X_MAIN_MEM_BANK) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Enable routing the embedded functions interrupt */
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      val1.int1_emb_func = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }
      break;

    case LSM6DSV16X_INT2_PIN:
      /* Enable access to embedded functions registers */
      if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), LSM6DSV16X_EMBED_FUNC_MEM_BANK) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Enable tilt detection */
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_EN_A, (uint8_t *)&emb_func_en_a, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      emb_func_en_a.tilt_en = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_EN_A, (uint8_t *)&emb_func_en_a, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Tilt interrupt driven to INT2 pin */
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT2, (uint8_t *)&emb_func_int2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      emb_func_int2.int2_tilt = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT2, (uint8_t *)&emb_func_int2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Disable access to embedded functions registers */
      if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), LSM6DSV16X_MAIN_MEM_BANK) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Enable routing the embedded functions interrupt */
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      val2.int2_emb_func = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }
      break;

    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  return ret;
}

/**
  * @brief  disable tilt detection.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_tilt_detection(lsm6dsv16x_object_t *p_obj)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_md1_cfg_t val1;
  lsm6dsv16x_md2_cfg_t val2;

  lsm6dsv16x_emb_func_en_a_t emb_func_en_a;
  lsm6dsv16x_emb_func_int1_t emb_func_int1;
  lsm6dsv16x_emb_func_int2_t emb_func_int2;

  /* Disable emb func event on either INT1 or INT2 pin */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  val1.int1_emb_func = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  val2.int2_emb_func = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Enable access to embedded functions registers */
  if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), LSM6DSV16X_EMBED_FUNC_MEM_BANK) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Disable tilt detection */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_EN_A, (uint8_t *)&emb_func_en_a, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  emb_func_en_a.tilt_en = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_EN_A, (uint8_t *)&emb_func_en_a, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Reset interrupt driven to INT1 pin */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT1, (uint8_t *)&emb_func_int1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  emb_func_int1.int1_tilt = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT1, (uint8_t *)&emb_func_int1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Reset interrupt driven to INT2 pin */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT2, (uint8_t *)&emb_func_int2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  emb_func_int2.int2_tilt = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT2, (uint8_t *)&emb_func_int2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Disable access to embedded functions registers */
  if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), LSM6DSV16X_MAIN_MEM_BANK) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return ret;
}

/**
  * @brief  enable pedometer.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_pedometer(lsm6dsv16x_object_t *p_obj,
                                                            lsm6dsv16x_sensorintpin_t intpin)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_stpcnt_mode_t mode;
  lsm6dsv16x_md1_cfg_t val1;
  lsm6dsv16x_md2_cfg_t val2;
  lsm6dsv16x_emb_func_int1_t emb_func_int1;
  lsm6dsv16x_emb_func_int2_t emb_func_int2;

  /* Output Data Rate selection */
  if (lsm6dsv16x_drv_acc_set_outputdatarate(p_obj, 30.0f) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Full scale selection */
  if (lsm6dsv16x_drv_acc_set_fullscale(p_obj, 8) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_stpcnt_mode_get(&(p_obj->ctx), &mode) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Enable pedometer algorithm */
  mode.step_counter_enable = PROPERTY_ENABLE;
  mode.false_step_rej = PROPERTY_DISABLE;

  /* Turn on embedded features */
  if (lsm6dsv16x_stpcnt_mode_set(&(p_obj->ctx), mode) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Enable free fall event on either INT1 or INT2 pin */
  switch (intpin)
  {
    case LSM6DSV16X_INT1_PIN:
      /* Enable access to embedded functions registers */
      if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), LSM6DSV16X_EMBED_FUNC_MEM_BANK) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Step detector interrupt driven to INT1 pin */
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT1, (uint8_t *)&emb_func_int1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      emb_func_int1.int1_step_detector = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT1, (uint8_t *)&emb_func_int1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Disable access to embedded functions registers */
      if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), LSM6DSV16X_MAIN_MEM_BANK) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      val1.int1_emb_func = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }
      break;

    case LSM6DSV16X_INT2_PIN:
      /* Enable access to embedded functions registers */
      if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), LSM6DSV16X_EMBED_FUNC_MEM_BANK) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Step detector interrupt driven to INT1 pin */
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT2, (uint8_t *)&emb_func_int2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      emb_func_int2.int2_step_detector = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT2, (uint8_t *)&emb_func_int2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Disable access to embedded functions registers */
      if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), LSM6DSV16X_MAIN_MEM_BANK) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      val2.int2_emb_func = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }
      break;

    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  return ret;
}

/**
  * @brief  disable pedometer.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_pedometer(lsm6dsv16x_object_t *p_obj)
{
  lsm6dsv16x_md1_cfg_t val1;
  lsm6dsv16x_md2_cfg_t val2;

  lsm6dsv16x_emb_func_int1_t emb_func_int1;
  lsm6dsv16x_emb_func_int2_t emb_func_int2;

  lsm6dsv16x_stpcnt_mode_t mode;
  if (lsm6dsv16x_stpcnt_mode_get(&(p_obj->ctx), &mode) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Enable pedometer algorithm */
  mode.step_counter_enable = PROPERTY_DISABLE;
  mode.false_step_rej = PROPERTY_DISABLE;

  /* Turn off embedded features */
  if (lsm6dsv16x_stpcnt_mode_set(&(p_obj->ctx), mode) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Disable emb func event on either INT1 or INT2 pin */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  val1.int1_emb_func = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  val2.int2_emb_func = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Enable access to embedded functions registers */
  if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), LSM6DSV16X_EMBED_FUNC_MEM_BANK) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Reset interrupt driven to INT1 pin */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT1, (uint8_t *)&emb_func_int1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  emb_func_int1.int1_step_detector = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT1, (uint8_t *)&emb_func_int1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Reset interrupt driven to INT2 pin */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT2, (uint8_t *)&emb_func_int2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  emb_func_int2.int2_step_detector = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_EMB_FUNC_INT2, (uint8_t *)&emb_func_int2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Disable access to embedded functions registers */
  if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), LSM6DSV16X_MAIN_MEM_BANK) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }
  return LSM6DSV16X_OK;
}

/**
  * @brief  get step count.
  * @param  p_obj the device instance object
  * @param  stepcount step counter
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_step_count(lsm6dsv16x_object_t *p_obj, uint16_t *stepcount)
{
  if (lsm6dsv16x_stpcnt_steps_get(&(p_obj->ctx), stepcount) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  enable step counter reset.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_step_counter_reset(lsm6dsv16x_object_t *p_obj)
{
  if (lsm6dsv16x_stpcnt_rst_step_set(&(p_obj->ctx), PROPERTY_ENABLE) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}
/**
  * @brief  enable wake up detection.
  * @param  p_obj the device instance object
  * @param  intpin interrupt pin line to be used
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_wake_up_detection(lsm6dsv16x_object_t *p_obj,
                                                                    lsm6dsv16x_sensorintpin_t intpin)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_md1_cfg_t val1;
  lsm6dsv16x_md2_cfg_t val2;
  lsm6dsv16x_functions_enable_t functions_enable;

  /* Output Data Rate selection */
  if (lsm6dsv16x_drv_acc_set_outputdatarate(p_obj, 480.0f) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Full scale selection */
  if (lsm6dsv16x_drv_acc_set_fullscale(p_obj, 2) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Set wake-up threshold */
  if (lsm6dsv16x_drv_acc_set_wake_up_threshold(p_obj, 63) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Set wake-up durantion */
  if (lsm6dsv16x_drv_acc_set_wake_up_duration(p_obj, 0) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Enable wake up event on either INT1 or INT2 pin */
  switch (intpin)
  {
    case LSM6DSV16X_INT1_PIN:
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      val1.int1_wu = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                              (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      functions_enable.interrupts_enable = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                               (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }
      break;

    case LSM6DSV16X_INT2_PIN:
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      val2.int2_wu = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                              (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      functions_enable.interrupts_enable = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                               (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }
      break;

    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  return ret;
}

/**
  * @brief  disable wake up detection.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_wake_up_detection(lsm6dsv16x_object_t *p_obj)
{
  lsm6dsv16x_md1_cfg_t val1;
  lsm6dsv16x_md2_cfg_t val2;

  /* Disable wake up event on both INT1 and INT2 pins */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  val1.int1_wu = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  val2.int2_wu = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Reset wake-up threshold */
  if (lsm6dsv16x_drv_acc_set_wake_up_threshold(p_obj, 0) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Reset wake-up durantion */
  if (lsm6dsv16x_drv_acc_set_wake_up_duration(p_obj, 0) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  Set wake-up threshold.
  * @param  p_obj the device instance object
  * @param  threshold wake-up detection threshold
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_wake_up_threshold(lsm6dsv16x_object_t *p_obj, uint32_t threshold)
{
  lsm6dsv16x_act_thresholds_t wake_up_ths;

  if (lsm6dsv16x_act_thresholds_get(&(p_obj->ctx), &wake_up_ths) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  wake_up_ths.threshold = threshold;

  if (lsm6dsv16x_act_thresholds_set(&(p_obj->ctx), &wake_up_ths) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  Set wake-up duration.
  * @param  p_obj the device instance object
  * @param  duration wake-up detection duration
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_wake_up_duration(lsm6dsv16x_object_t *p_obj, uint8_t duration)
{
  lsm6dsv16x_act_wkup_time_windows_t dur_t;

  if (lsm6dsv16x_act_wkup_time_windows_get(&(p_obj->ctx), &dur_t) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  dur_t.shock = duration;

  if (lsm6dsv16x_act_wkup_time_windows_set(&(p_obj->ctx), dur_t) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  enable single tap detection.
  * @param  p_obj the device instance object
  * @param  intpin interrupt pin line to be used
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_single_tap_detection(lsm6dsv16x_object_t *p_obj,
                                                                       lsm6dsv16x_sensorintpin_t intpin)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_md1_cfg_t val1;
  lsm6dsv16x_md2_cfg_t val2;
  lsm6dsv16x_functions_enable_t functions_enable;

  lsm6dsv16x_tap_dur_t tap_dur;
  lsm6dsv16x_tap_cfg0_t tap_cfg0;
  lsm6dsv16x_tap_ths_6d_t tap_ths_6d;

  /* Output Data Rate selection */
  if (lsm6dsv16x_drv_acc_set_outputdatarate(p_obj, 480.0f) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Full scale selection */
  if (lsm6dsv16x_drv_acc_set_fullscale(p_obj, 8) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Enable tap detection on Z-axis */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_CFG0, (uint8_t *)&tap_cfg0, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_cfg0.tap_z_en = 0x01U;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_CFG0, (uint8_t *)&tap_cfg0, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Set Z-axis threshold */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_THS_6D, (uint8_t *)&tap_ths_6d, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_ths_6d.tap_ths_z = 0x2U;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_THS_6D, (uint8_t *)&tap_ths_6d, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Set quiet and shock time windows */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_DUR, (uint8_t *)&tap_dur, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_dur.quiet = (uint8_t)0x02U;
  tap_dur.shock = (uint8_t)0x01U;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_DUR, (uint8_t *)&tap_dur, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Set tap mode */
  if (lsm6dsv16x_tap_mode_set(&(p_obj->ctx), LSM6DSV16X_ONLY_SINGLE) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Enable single tap event on either INT1 or INT2 pin */
  switch (intpin)
  {
    case LSM6DSV16X_INT1_PIN:
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      val1.int1_single_tap = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                              (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      functions_enable.interrupts_enable = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                               (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }
      break;

    case LSM6DSV16X_INT2_PIN:
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      val2.int2_single_tap = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                              (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      functions_enable.interrupts_enable = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                               (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }
      break;

    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  return ret;
}

/**
  * @brief  disable single tap detection.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_single_tap_detection(lsm6dsv16x_object_t *p_obj)
{
  lsm6dsv16x_md1_cfg_t val1;
  lsm6dsv16x_md2_cfg_t val2;

  lsm6dsv16x_tap_dur_t tap_dur;
  lsm6dsv16x_tap_cfg0_t tap_cfg0;
  lsm6dsv16x_tap_ths_6d_t tap_ths_6d;
  /* Disable single tap event on both INT1 and INT2 pins */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  val1.int1_single_tap = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  val2.int2_single_tap = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Disable tap detection on Z-axis */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_CFG0, (uint8_t *)&tap_cfg0, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_cfg0.tap_z_en = 0x0U;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_CFG0, (uint8_t *)&tap_cfg0, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Reset Z-axis threshold */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_THS_6D, (uint8_t *)&tap_ths_6d, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_ths_6d.tap_ths_z = 0x0U;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_THS_6D, (uint8_t *)&tap_ths_6d, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Reset quiet and shock time windows */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_DUR, (uint8_t *)&tap_dur, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_dur.quiet = (uint8_t)0x0U;
  tap_dur.shock = (uint8_t)0x0U;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_DUR, (uint8_t *)&tap_dur, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  enable double tap detection.
  * @param  p_obj the device instance object
  * @param  intpin interrupt pin line to be used
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_double_tap_detection(lsm6dsv16x_object_t *p_obj,
                                                                       lsm6dsv16x_sensorintpin_t intpin)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_md1_cfg_t val1;
  lsm6dsv16x_md2_cfg_t val2;
  lsm6dsv16x_functions_enable_t functions_enable;

  lsm6dsv16x_tap_dur_t tap_dur;
  lsm6dsv16x_tap_cfg0_t tap_cfg0;
  lsm6dsv16x_tap_ths_6d_t tap_ths_6d;
  /* Enable tap detection on Z-axis */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_CFG0, (uint8_t *)&tap_cfg0, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_cfg0.tap_z_en = 0x01U;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_CFG0, (uint8_t *)&tap_cfg0, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Set Z-axis threshold */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_THS_6D, (uint8_t *)&tap_ths_6d, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_ths_6d.tap_ths_z = 0x03U;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_THS_6D, (uint8_t *)&tap_ths_6d, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Set quiet shock and duration */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_DUR, (uint8_t *)&tap_dur, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_dur.dur = (uint8_t)0x03U;
  tap_dur.quiet = (uint8_t)0x02U;
  tap_dur.shock = (uint8_t)0x02U;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_DUR, (uint8_t *)&tap_dur, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Set tap mode */
  if (lsm6dsv16x_tap_mode_set(&(p_obj->ctx), LSM6DSV16X_BOTH_SINGLE_DOUBLE) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Output Data Rate selection */
  if (lsm6dsv16x_drv_acc_set_outputdatarate(p_obj, 480.0f) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Full scale selection */
  if (lsm6dsv16x_drv_acc_set_fullscale(p_obj, 8) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Enable double tap event on either INT1 or INT2 pin */
  switch (intpin)
  {
    case LSM6DSV16X_INT1_PIN:
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      val1.int1_double_tap = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                              (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      functions_enable.interrupts_enable = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                               (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }
      break;

    case LSM6DSV16X_INT2_PIN:
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      val2.int2_double_tap = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                              (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      functions_enable.interrupts_enable = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                               (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }
      break;

    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  return ret;
}

/**
  * @brief  disable double tap detection.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_double_tap_detection(lsm6dsv16x_object_t *p_obj)
{
  lsm6dsv16x_md1_cfg_t val1;
  lsm6dsv16x_md2_cfg_t val2;

  lsm6dsv16x_tap_dur_t tap_dur;
  lsm6dsv16x_tap_cfg0_t tap_cfg0;
  lsm6dsv16x_tap_ths_6d_t tap_ths_6d;

  /* Disable double tap event on both INT1 and INT2 pins */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  val1.int1_ff = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  val2.int2_ff = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Disable tap detection on Z-axis */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_CFG0, (uint8_t *)&tap_cfg0, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_cfg0.tap_z_en = 0x0U;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_CFG0, (uint8_t *)&tap_cfg0, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Reset Z-axis threshold */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_THS_6D, (uint8_t *)&tap_ths_6d, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_ths_6d.tap_ths_z = 0x0U;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_THS_6D, (uint8_t *)&tap_ths_6d, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Reset quiet shock and duration */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_DUR, (uint8_t *)&tap_dur, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_dur.dur = (uint8_t)0x0U;
  tap_dur.quiet = (uint8_t)0x0U;
  tap_dur.shock = (uint8_t)0x0U;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_DUR, (uint8_t *)&tap_dur, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Set tap mode */
  if (lsm6dsv16x_tap_mode_set(&(p_obj->ctx), LSM6DSV16X_ONLY_SINGLE) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }
  return LSM6DSV16X_OK;
}

/**
  * @brief  set tap threshold.
  * @param  p_obj the device instance object
  * @param  threshold tap threshold
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_tap_threshold(lsm6dsv16x_object_t *p_obj, uint8_t threshold)
{
  lsm6dsv16x_tap_ths_6d_t tap_ths_6d;

  /* Set Z-axis threshold */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_THS_6D, (uint8_t *)&tap_ths_6d, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_ths_6d.tap_ths_z = threshold;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_THS_6D, (uint8_t *)&tap_ths_6d, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  set tap duration time.
  * @param  p_obj the device instance object
  * @param  time shock duration time
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_tap_shock_time(lsm6dsv16x_object_t *p_obj, uint8_t time)
{
  lsm6dsv16x_tap_dur_t tap_dur;

  /* Set shock time */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_DUR, (uint8_t *)&tap_dur, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_dur.shock = time;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_DUR, (uint8_t *)&tap_dur, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }
  return LSM6DSV16X_OK;
}

/**
  * @brief  Set tap duration time.
  * @param  p_obj the device instance object
  * @param  time tap quiet time
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_tap_quiet_time(lsm6dsv16x_object_t *p_obj, uint8_t time)
{
  lsm6dsv16x_tap_dur_t tap_dur;

  /* Set quiet time */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_DUR, (uint8_t *)&tap_dur, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_dur.quiet = time;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_DUR, (uint8_t *)&tap_dur, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }
  return LSM6DSV16X_OK;
}
/**
  * @brief  set tap duration time.
  * @param  p_obj the device instance object
  * @param  time tap duration time
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_tap_duration_time(lsm6dsv16x_object_t *p_obj, uint8_t time)
{
  lsm6dsv16x_tap_dur_t tap_dur;

  /* Set duration time */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_TAP_DUR, (uint8_t *)&tap_dur, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  tap_dur.dur = time;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_TAP_DUR, (uint8_t *)&tap_dur, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }
  return LSM6DSV16X_OK;
}
/**
  * @brief  enable 6d orientation.
  * @param  p_obj the device instance object
  * @param  intpin interrupt pin line to be used
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_6d_orientation(lsm6dsv16x_object_t *p_obj,
                                                                 lsm6dsv16x_sensorintpin_t intpin)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_md1_cfg_t val1;
  lsm6dsv16x_md2_cfg_t val2;
  lsm6dsv16x_functions_enable_t functions_enable;

  /* Output Data Rate selection */
  if (lsm6dsv16x_drv_acc_set_outputdatarate(p_obj, 480.0f) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Full scale selection */
  if (lsm6dsv16x_drv_acc_set_fullscale(p_obj, 2) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Threshold selection */
  if (lsm6dsv16x_drv_acc_set_6d_orientation_threshold(p_obj, 2) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Enable 6D orientation event on either INT1 or INT2 pin */
  switch (intpin)
  {
    case LSM6DSV16X_INT1_PIN:
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      val1.int1_6d = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                              (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      functions_enable.interrupts_enable = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                               (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }
      break;

    case LSM6DSV16X_INT2_PIN:
      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      val2.int2_6d = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                              (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      functions_enable.interrupts_enable = PROPERTY_ENABLE;

      if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_FUNCTIONS_ENABLE,
                               (uint8_t *)&functions_enable, 1) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }
      break;

    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  return ret;

}
/**
  * @brief  disable 6D orientation detection.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_6d_orientation(lsm6dsv16x_object_t *p_obj)
{
  lsm6dsv16x_md1_cfg_t val1;
  lsm6dsv16x_md2_cfg_t val2;

  /* Reset threshold */
  if (lsm6dsv16x_drv_acc_set_6d_orientation_threshold(p_obj, 0) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Disable 6D orientation event on both INT1 and INT2 pins */
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  val1.int1_6d = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD1_CFG, (uint8_t *)&val1, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  val2.int2_6d = PROPERTY_DISABLE;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_MD2_CFG, (uint8_t *)&val2, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  Set 6D orientation threshold.
  * @param  p_obj the device instance object
  * @param  threshold 6D orientation threshold
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_6d_orientation_threshold(lsm6dsv16x_object_t *p_obj, uint8_t threshold)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_6d_threshold_t newthreshold = LSM6DSV16X_DEG_80;

  switch (threshold)
  {
    case 0:
      newthreshold = LSM6DSV16X_DEG_80;
      break;
    case 1:
      newthreshold = LSM6DSV16X_DEG_70;
      break;
    case 2:
      newthreshold = LSM6DSV16X_DEG_60;
      break;
    case 3:
      newthreshold = LSM6DSV16X_DEG_50;
      break;
    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  if (ret == LSM6DSV16X_ERROR)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_6d_threshold_set(&(p_obj->ctx), newthreshold) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;

}

/**
  * @brief  get the status of XLow orientation.
  * @param  p_obj the device instance object
  * @param  xlow the status of XLow orientation
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_6d_orientation_xl(lsm6dsv16x_object_t *p_obj, uint8_t *xlow)
{
  lsm6dsv16x_d6d_src_t data;

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_D6D_SRC, (uint8_t *)&data, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  *xlow = data.xl;

  return LSM6DSV16X_OK;
}

/**
  * @brief  Get the status of XHigh orientation.
  * @param  p_obj the device instance object
  * @param  xhigh the status of XHigh orientation
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_6d_orientation_xh(lsm6dsv16x_object_t *p_obj, uint8_t *xhigh)
{
  lsm6dsv16x_d6d_src_t data;

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_D6D_SRC, (uint8_t *)&data, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  *xhigh = data.xh;

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the status of YLow orientation.
  * @param  p_obj the device instance object
  * @param  ylow the status of YLow orientation
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_6d_orientation_yl(lsm6dsv16x_object_t *p_obj, uint8_t *ylow)
{
  lsm6dsv16x_d6d_src_t data;

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_D6D_SRC, (uint8_t *)&data, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  *ylow = data.yl;

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the status of YHigh orientation.
  * @param  p_obj the device instance object
  * @param  yhigh the status of YHigh orientation
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_6d_orientation_yh(lsm6dsv16x_object_t *p_obj, uint8_t *yhigh)
{
  lsm6dsv16x_d6d_src_t data;

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_D6D_SRC, (uint8_t *)&data, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  *yhigh = data.yh;

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the status of ZLow orientation.
  * @param  p_obj the device instance object
  * @param  zlow the status of ZLow orientation
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_6d_orientation_zl(lsm6dsv16x_object_t *p_obj, uint8_t *zlow)
{
  lsm6dsv16x_d6d_src_t data;

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_D6D_SRC, (uint8_t *)&data, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  *zlow = data.zl;

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the status of ZHigh orientation.
  * @param  p_obj the device instance object
  * @param  zhigh the status of ZHigh orientation
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_6d_orientation_zh(lsm6dsv16x_object_t *p_obj, uint8_t *zhigh)
{
  lsm6dsv16x_d6d_src_t data;

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_D6D_SRC, (uint8_t *)&data, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  *zhigh = data.zh;

  return LSM6DSV16X_OK;
}
/**
  * @brief  get the LSM6DSV16X FIFO number of samples.
  * @param  p_obj the device instance object
  * @param  numsamples number of samples
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_get_num_samples(lsm6dsv16x_object_t *p_obj, uint16_t *numsamples)
{
  lsm6dsv16x_fifo_status_t val;

  if (lsm6dsv16x_fifo_status_get(&(p_obj->ctx), &val) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  *numsamples = val.fifo_level;

  return LSM6DSV16X_OK;

}

/**
  * @brief  get the LSM6DSV16X FIFO full status.
  * @param  p_obj the device instance object
  * @param  status FIFO full status
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_get_full_status(lsm6dsv16x_object_t *p_obj, uint8_t *status)
{
  lsm6dsv16x_fifo_status_t val;

  if (lsm6dsv16x_fifo_status_get(&(p_obj->ctx), &val) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  *status = val.fifo_full;

  return LSM6DSV16X_OK;
}

/**
  * @brief  set the LSM6DSV16X FIFO full interrupt on the INT1 pin.
  * @param  p_obj the device instance object
  * @param  status FIFO full interrupt on the INT1 pin status
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_set_int1_fifo_full(lsm6dsv16x_object_t *p_obj, uint8_t status)
{
  lsm6dsv16x_int1_ctrl_t reg;

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_INT1_CTRL, (uint8_t *)&reg, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  reg.int1_fifo_full = status;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_INT1_CTRL, (uint8_t *)&reg, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  Set the LSM6DSV16X FIFO full interrupt on INT2 pin.
  * @param  p_obj the device instance object
  * @param  status FIFO full interrupt on INT2 pin status
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_set_int2_fifo_full(lsm6dsv16x_object_t *p_obj, uint8_t status)
{
  lsm6dsv16x_int2_ctrl_t reg;

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_INT2_CTRL, (uint8_t *)&reg, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  reg.int2_fifo_full = status;

  if (lsm6dsv16x_write_reg(&(p_obj->ctx), LSM6DSV16X_INT2_CTRL, (uint8_t *)&reg, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  set the LSM6DSV16X FIFO watermark level.
  * @param  p_obj the device instance object
  * @param  watermark FIFO watermark level
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_set_watermark_level(lsm6dsv16x_object_t *p_obj, uint8_t watermark)
{
  if (lsm6dsv16x_fifo_watermark_set(&(p_obj->ctx), watermark) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  set the LSM6DSV16X FIFO stop on watermark.
  * @param  p_obj the device instance object
  * @param  status FIFO stop on watermark status
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_set_stop_on_fth(lsm6dsv16x_object_t *p_obj, uint8_t status)
{
  lsm6dsv16x_fifo_event_t val = (lsm6dsv16x_fifo_event_t)status;
  if (lsm6dsv16x_fifo_stop_on_wtm_set(&(p_obj->ctx), val) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  set the LSM6DSV16X FIFO mode.
  * @param  p_obj the device instance object
  * @param  mode FIFO mode
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_set_mode(lsm6dsv16x_object_t *p_obj, uint8_t mode)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_fifo_mode_t newmode = LSM6DSV16X_BYPASS_MODE;

  switch (mode)
  {
    case 0:
      newmode = LSM6DSV16X_BYPASS_MODE;
      break;
    case 1:
      newmode = LSM6DSV16X_FIFO_MODE;
      break;
    case 3:
      newmode = LSM6DSV16X_STREAM_TO_FIFO_MODE;
      break;
    case 4:
      newmode = LSM6DSV16X_BYPASS_TO_STREAM_MODE;
      break;
    case 6:
      newmode = LSM6DSV16X_STREAM_MODE;
      break;
    case 7:
      newmode = LSM6DSV16X_BYPASS_TO_FIFO_MODE;
      break;
    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  if (ret == LSM6DSV16X_ERROR)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_fifo_mode_set(&(p_obj->ctx), newmode) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return ret;
}

/**
  * @brief  Get the LSM6DSV16X FIFO tag.
  * @param  p_obj the device instance object
  * @param  tag FIFO tag
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_get_tag(lsm6dsv16x_object_t *p_obj, uint8_t *tag)
{
  lsm6dsv16x_fifo_data_out_tag_t tag_local;

  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_FIFO_DATA_OUT_TAG, (uint8_t *)&tag_local, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  *tag = (uint8_t)tag_local.tag_sensor;

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the LSM6DSV16X FIFO raw data.
  * @param  p_obj the device instance object
  * @param  data FIFO raw data array [6]
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_get_data(lsm6dsv16x_object_t *p_obj, uint8_t *data)
{
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), LSM6DSV16X_FIFO_DATA_OUT_X_L, data, 6) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  Get the LSM6DSV16X FIFO accelerometer single sample (16-bit data per 3 axes)
  *         and calculate the acceleration [mg].
  * @param  p_obj the device instance object
  * @param  acceleration FIFO accelerometer axes [mg]
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_acc_get_axes(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_axes_t *acceleration)
{
  lsm6dsv16x_axis3bit16_t data_raw;
  float_t sensitivity = 0.0f;
  float_t acceleration_float_t[3];

  if (lsm6dsv16x_drv_fifo_get_data(p_obj, data_raw.u8bit) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_drv_acc_get_sensitivity(p_obj, &sensitivity) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }
  acceleration_float_t[0] = (float_t)data_raw.i16bit[0] * sensitivity;
  acceleration_float_t[1] = (float_t)data_raw.i16bit[1] * sensitivity;
  acceleration_float_t[2] = (float_t)data_raw.i16bit[2] * sensitivity;

  acceleration->x_axis = (int32_t)acceleration_float_t[0];
  acceleration->y_axis = (int32_t)acceleration_float_t[1];
  acceleration->z_axis = (int32_t)acceleration_float_t[2];

  return LSM6DSV16X_OK;
}

/**
  * @brief  set the LSM6DSV16X FIFO accelero BDR value.
  * @param  p_obj the device instance object
  * @param  bdr FIFO accelero BDR value
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_acc_set_bdr(lsm6dsv16x_object_t *p_obj, float_t bdr)
{
  lsm6dsv16x_fifo_xl_batch_t new_bdr;

  new_bdr = (bdr <=    0.0f) ? LSM6DSV16X_XL_NOT_BATCHED
            : (bdr <=    1.8f) ? LSM6DSV16X_XL_BATCHED_AT_1Hz875
            : (bdr <=    7.5f) ? LSM6DSV16X_XL_BATCHED_AT_7Hz5
            : (bdr <=   15.0f) ? LSM6DSV16X_XL_BATCHED_AT_15Hz
            : (bdr <=   30.0f) ? LSM6DSV16X_XL_BATCHED_AT_30Hz
            : (bdr <=   60.0f) ? LSM6DSV16X_XL_BATCHED_AT_60Hz
            : (bdr <=  120.0f) ? LSM6DSV16X_XL_BATCHED_AT_120Hz
            : (bdr <=  240.0f) ? LSM6DSV16X_XL_BATCHED_AT_240Hz
            : (bdr <=  480.0f) ? LSM6DSV16X_XL_BATCHED_AT_480Hz
            : (bdr <=  960.0f) ? LSM6DSV16X_XL_BATCHED_AT_960Hz
            : (bdr <= 1920.0f) ? LSM6DSV16X_XL_BATCHED_AT_1920Hz
            : (bdr <= 3840.0f) ? LSM6DSV16X_XL_BATCHED_AT_3840Hz
            :                    LSM6DSV16X_XL_BATCHED_AT_7680Hz;

  if (lsm6dsv16x_fifo_xl_batch_set(&(p_obj->ctx), new_bdr) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the LSM6DSV16X FIFO gyro single sample (16-bit data for 3 axes) and calculate angular velocity [mDPS].
  * @param  p_obj the device instance object
  * @param  angularvelocity FIFO gyro axes [mDPS]
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_gyro_get_axes(lsm6dsv16x_object_t *p_obj,
                                                          lsm6dsv16x_axes_t *angularvelocity)
{
  lsm6dsv16x_axis3bit16_t data_raw;
  float_t sensitivity = 0.0f;
  float_t angular_velocity_float_t[3];

  if (lsm6dsv16x_drv_fifo_get_data(p_obj, data_raw.u8bit) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  if (lsm6dsv16x_drv_gyro_get_sensitivity(p_obj, &sensitivity) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  angular_velocity_float_t[0] = (float_t)data_raw.i16bit[0] * sensitivity;
  angular_velocity_float_t[1] = (float_t)data_raw.i16bit[1] * sensitivity;
  angular_velocity_float_t[2] = (float_t)data_raw.i16bit[2] * sensitivity;

  angularvelocity->x_axis = (int32_t)angular_velocity_float_t[0];
  angularvelocity->y_axis = (int32_t)angular_velocity_float_t[1];
  angularvelocity->z_axis = (int32_t)angular_velocity_float_t[2];

  return LSM6DSV16X_OK;
}

/**
  * @brief  set the LSM6DSV16X FIFO gyro BDR value.
  * @param  p_obj the device instance object
  * @param  bdr FIFO gyro BDR value
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_fifo_gyro_set_bdr(lsm6dsv16x_object_t *p_obj, float_t bdr)
{
  lsm6dsv16x_fifo_gy_batch_t new_bdr;

  new_bdr = (bdr <=    0.0f) ? LSM6DSV16X_GY_NOT_BATCHED
            : (bdr <=    1.8f) ? LSM6DSV16X_GY_BATCHED_AT_1Hz875
            : (bdr <=    7.5f) ? LSM6DSV16X_GY_BATCHED_AT_7Hz5
            : (bdr <=   15.0f) ? LSM6DSV16X_GY_BATCHED_AT_15Hz
            : (bdr <=   30.0f) ? LSM6DSV16X_GY_BATCHED_AT_30Hz
            : (bdr <=   60.0f) ? LSM6DSV16X_GY_BATCHED_AT_60Hz
            : (bdr <=  120.0f) ? LSM6DSV16X_GY_BATCHED_AT_120Hz
            : (bdr <=  240.0f) ? LSM6DSV16X_GY_BATCHED_AT_240Hz
            : (bdr <=  480.0f) ? LSM6DSV16X_GY_BATCHED_AT_480Hz
            : (bdr <=  960.0f) ? LSM6DSV16X_GY_BATCHED_AT_960Hz
            : (bdr <= 1920.0f) ? LSM6DSV16X_GY_BATCHED_AT_1920Hz
            : (bdr <= 3840.0f) ? LSM6DSV16X_GY_BATCHED_AT_3840Hz
            :                    LSM6DSV16X_GY_BATCHED_AT_7680Hz;

  if (lsm6dsv16x_fifo_gy_batch_set(&(p_obj->ctx), new_bdr) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  enable the LSM6DSV16X gyroscope sensor.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_enable(lsm6dsv16x_object_t *p_obj)
{
  /* Check if the component is already enabled */
  if (p_obj->gyro_is_enabled == 1U)
  {
    return LSM6DSV16X_OK;
  }

  /* Output data rate selection */
  if (lsm6dsv16x_gy_data_rate_set(&(p_obj->ctx), p_obj->gyro_odr) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  p_obj->gyro_is_enabled = 1;

  return LSM6DSV16X_OK;
}

/**
  * @brief  disable the LSM6DSV16X gyroscope sensor.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_disable(lsm6dsv16x_object_t *p_obj)
{
  /* Check if the component is already disabled */
  if (p_obj->gyro_is_enabled == 0U)
  {
    return LSM6DSV16X_OK;
  }

  /* Get current output data rate */
  if (lsm6dsv16x_gy_data_rate_get(&(p_obj->ctx), &p_obj->gyro_odr) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Output data rate selection - power down */
  if (lsm6dsv16x_gy_data_rate_set(&(p_obj->ctx), LSM6DSV16X_ODR_OFF) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  p_obj->gyro_is_enabled = 0;

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the LSM6DSV16X gyroscope sensor sensitivity.
  * @param  p_obj the device instance object
  * @param  sensitivity pointer
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_get_sensitivity(lsm6dsv16x_object_t *p_obj, float_t *sensitivity)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_gy_full_scale_t full_scale;

  /* Read actual full scale selection from sensor */
  if (lsm6dsv16x_gy_full_scale_get(&(p_obj->ctx), &full_scale) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Store the sensitivity based on actual full scale */
  switch (full_scale)
  {
    case LSM6DSV16X_125dps:
      *sensitivity = LSM6DSV16X_GYRO_SENSITIVITY_FS_125DPS;
      break;

    case LSM6DSV16X_250dps:
      *sensitivity = LSM6DSV16X_GYRO_SENSITIVITY_FS_250DPS;
      break;

    case LSM6DSV16X_500dps:
      *sensitivity = LSM6DSV16X_GYRO_SENSITIVITY_FS_500DPS;
      break;

    case LSM6DSV16X_1000dps:
      *sensitivity = LSM6DSV16X_GYRO_SENSITIVITY_FS_1000DPS;
      break;

    case LSM6DSV16X_2000dps:
      *sensitivity = LSM6DSV16X_GYRO_SENSITIVITY_FS_2000DPS;
      break;

    case LSM6DSV16X_4000dps:
      *sensitivity = LSM6DSV16X_GYRO_SENSITIVITY_FS_4000DPS;
      break;

    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  return ret;
}

/**
  * @brief  get the LSM6DSV16X gyroscope sensor output data rate.
  * @param  p_obj the device instance object
  * @param  odr pointer where the output data rate is written
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_get_outputdatarate(lsm6dsv16x_object_t *p_obj, float_t *odr)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_data_rate_t odr_low_level;

  /* Get current output data rate */
  if (lsm6dsv16x_gy_data_rate_get(&(p_obj->ctx), &odr_low_level) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  switch (odr_low_level)
  {
    case LSM6DSV16X_ODR_OFF:
      *odr = LSM6DSV16X_ODR_OFF_FP;
      break;

    case LSM6DSV16X_ODR_AT_1Hz875:
      *odr = LSM6DSV16X_ODR_1HZ875_FP;
      break;

    case LSM6DSV16X_ODR_AT_7Hz5:
      *odr = LSM6DSV16X_ODR_7HZ5_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_12Hz5:
      *odr = LSM6DSV16X_ODR_HA02_12HZ5_FP;
      break;

    case LSM6DSV16X_ODR_AT_15Hz:
      *odr = LSM6DSV16X_ODR_15HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_15Hz625:
      *odr = LSM6DSV16X_ODR_HA01_15HZ625_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_25Hz:
      *odr = LSM6DSV16X_ODR_HA02_25HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_30Hz:
      *odr = LSM6DSV16X_ODR_30HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_31Hz25:
      *odr = LSM6DSV16X_ODR_HA01_31HZ25_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_50Hz:
      *odr = LSM6DSV16X_ODR_HA02_50HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_60Hz:
      *odr = LSM6DSV16X_ODR_60HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_62Hz5:
      *odr = LSM6DSV16X_ODR_HA01_62HZ5_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_100Hz:
      *odr = LSM6DSV16X_ODR_HA02_100HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_120Hz:
      *odr = LSM6DSV16X_ODR_120HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_125Hz:
      *odr = LSM6DSV16X_ODR_HA01_125HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_200Hz:
      *odr = LSM6DSV16X_ODR_HA02_200HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_240Hz:
      *odr = LSM6DSV16X_ODR_240HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_250Hz:
      *odr = LSM6DSV16X_ODR_HA01_250HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_400Hz:
      *odr = LSM6DSV16X_ODR_HA02_400HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_480Hz:
      *odr = LSM6DSV16X_ODR_480HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_500Hz:
      *odr = LSM6DSV16X_ODR_HA01_500HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_800Hz:
      *odr = LSM6DSV16X_ODR_HA02_800HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_960Hz:
      *odr = LSM6DSV16X_ODR_960HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_1000Hz:
      *odr = LSM6DSV16X_ODR_HA01_1000HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_1600Hz:
      *odr = LSM6DSV16X_ODR_HA02_1600HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_1920Hz:
      *odr = LSM6DSV16X_ODR_1920HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_2000Hz:
      *odr = LSM6DSV16X_ODR_HA01_2000HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_3200Hz:
      *odr = LSM6DSV16X_ODR_HA02_3200HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_3840Hz:
      *odr = LSM6DSV16X_ODR_3840HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_4000Hz:
      *odr = LSM6DSV16X_ODR_HA01_4000HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA02_AT_6400Hz:
      *odr = LSM6DSV16X_ODR_HA02_6400HZ_FP;
      break;

    case LSM6DSV16X_ODR_AT_7680Hz:
      *odr = LSM6DSV16X_ODR_7680HZ_FP;
      break;

    case LSM6DSV16X_ODR_HA01_AT_8000Hz:
      *odr = LSM6DSV16X_ODR_HA01_8000HZ_FP;
      break;

    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  return ret;
}

/**
  * @brief  set the LSM6DSV16X gyroscope sensor output data rate.
  * @param  p_obj the device instance object
  * @param  odr the output data rate value to be set
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_set_outputdatarate(lsm6dsv16x_object_t *p_obj, float_t odr)
{
  if (p_obj->gyro_is_enabled == 1U)
  {
    return lsm6dsv16x_gyro_setoutputdatarate_when_enabled(p_obj, odr);
  }
  else
  {
    return lsm6dsv16x_gyro_setoutputdatarate_when_disabled(p_obj, odr);
  }
}

/**
  * @brief  Set the LSM6DSV16X gyroscope sensor output data rate with operating mode.
  * @param  p_obj the device instance object
  * @param  odr the output data rate value to be set
  * @param  mode the gyroscope operating mode
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_set_outputdatarate_with_mode(lsm6dsv16x_object_t *p_obj, float_t odr,
                                                                         lsm6dsv16x_gyro_operating_mode_t mode)
{
  switch (mode)
  {
    case LSM6DSV16X_GYRO_HIGH_PERFORMANCE_MODE:
    {
      if (lsm6dsv16x_gy_mode_set(&(p_obj->ctx), LSM6DSV16X_GY_HIGH_PERFORMANCE_MD) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Valid ODR: 7.5Hz <= Odr <= 7.68kHz */
      odr = (odr <    LSM6DSV16X_ODR_7HZ5_FP) ?    LSM6DSV16X_ODR_7HZ5_FP
            : (odr > LSM6DSV16X_ODR_7680HZ_FP) ? LSM6DSV16X_ODR_7680HZ_FP
            :                       odr;
      break;
    }

    case LSM6DSV16X_GYRO_HIGH_ACCURACY_MODE:
      return LSM6DSV16X_ERROR;

    case LSM6DSV16X_GYRO_SLEEP_MODE:
      return LSM6DSV16X_ERROR;

    case LSM6DSV16X_GYRO_LOW_POWER_MODE:
    {
      if (lsm6dsv16x_gy_mode_set(&(p_obj->ctx), LSM6DSV16X_GY_LOW_POWER_MD) != LSM6DSV16X_OK)
      {
        return LSM6DSV16X_ERROR;
      }

      /* Valid ODR: 7.5Hz <= Odr <= 240Hz */
      odr = (odr <   LSM6DSV16X_ODR_7HZ5_FP) ?   LSM6DSV16X_ODR_7HZ5_FP
            : (odr > LSM6DSV16X_ODR_240HZ_FP) ? LSM6DSV16X_ODR_240HZ_FP
            :                     odr;
      break;
    }

    default:
      return LSM6DSV16X_ERROR;
  }

  if (p_obj->gyro_is_enabled == 1U)
  {
    return lsm6dsv16x_gyro_setoutputdatarate_when_enabled(p_obj, odr);
  }
  else
  {
    return lsm6dsv16x_gyro_setoutputdatarate_when_disabled(p_obj, odr);
  }
}

/**
  * @brief  get the LSM6DSV16X gyroscope sensor full scale.
  * @param  p_obj the device instance object
  * @param  fullscale pointer where the full scale is written
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_get_fullscale(lsm6dsv16x_object_t *p_obj, float_t  *fullscale)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_gy_full_scale_t fs_low_level;

  /* Read actual full scale selection from sensor */
  if (lsm6dsv16x_gy_full_scale_get(&(p_obj->ctx), &fs_low_level) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  switch (fs_low_level)
  {
    case LSM6DSV16X_125dps:
      *fullscale = LSM6DSV16X_FS_125DPS;
      break;

    case LSM6DSV16X_250dps:
      *fullscale = LSM6DSV16X_FS_250DPS;
      break;

    case LSM6DSV16X_500dps:
      *fullscale = LSM6DSV16X_FS_500DPS;
      break;

    case LSM6DSV16X_1000dps:
      *fullscale = LSM6DSV16X_FS_1000DPS;
      break;

    case LSM6DSV16X_2000dps:
      *fullscale = LSM6DSV16X_FS_2000DPS;
      break;

    case LSM6DSV16X_4000dps:
      *fullscale = LSM6DSV16X_FS_4000DPS;
      break;

    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  return ret;
}

/**
  * @brief  set the LSM6DSV16X gyroscope sensor full scale.
  * @param  p_obj the device instance object
  * @param  fullscale the functional full scale to be set
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_set_fullscale(lsm6dsv16x_object_t *p_obj, float_t fullscale)
{
  lsm6dsv16x_gy_full_scale_t new_fs;

  new_fs = (fullscale <= LSM6DSV16X_FS_125DPS)  ? LSM6DSV16X_125dps
           : (fullscale <= LSM6DSV16X_FS_250DPS)  ? LSM6DSV16X_250dps
           : (fullscale <= LSM6DSV16X_FS_500DPS)  ? LSM6DSV16X_500dps
           : (fullscale <= LSM6DSV16X_FS_1000DPS) ? LSM6DSV16X_1000dps
           : (fullscale <= LSM6DSV16X_FS_2000DPS) ? LSM6DSV16X_2000dps
           :                       LSM6DSV16X_4000dps;

  if (lsm6dsv16x_gy_full_scale_set(&(p_obj->ctx), new_fs) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the LSM6DSV16X gyroscope sensor raw axes.
  * @param  p_obj the device instance object
  * @param  value pointer where the raw axis values are written
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_get_axesraw(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_axesraw_t *value)
{
  lsm6dsv16x_axis3bit16_t data_raw;

  /* Read raw data values */
  if (lsm6dsv16x_angular_rate_raw_get(&(p_obj->ctx), data_raw.i16bit) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Format the data */
  value->x_axis = data_raw.i16bit[0];
  value->y_axis = data_raw.i16bit[1];
  value->z_axis = data_raw.i16bit[2];

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the LSM6DSV16X gyroscope sensor axes.
  * @param  p_obj the device instance object
  * @param  angularrate pointer where the axis values are written
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_get_axes(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_axes_t *angularrate)
{
  lsm6dsv16x_axis3bit16_t data_raw;
  float_t sensitivity = 0.0f;

  /* Read raw data values */
  if (lsm6dsv16x_angular_rate_raw_get(&(p_obj->ctx), data_raw.i16bit) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Get LSM6DSV16X actual sensitivity */
  if (lsm6dsv16x_drv_gyro_get_sensitivity(p_obj, &sensitivity) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Calculate the data */
  angularrate->x_axis = (int32_t)((float)((float)data_raw.i16bit[0] * sensitivity));
  angularrate->y_axis = (int32_t)((float)((float)data_raw.i16bit[1] * sensitivity));
  angularrate->z_axis = (int32_t)((float)((float)data_raw.i16bit[2] * sensitivity));

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the LSM6DSV16X register value.
  * @param  p_obj the device instance object
  * @param  reg address to be read
  * @param  data pointer where the value is written
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_read_reg(lsm6dsv16x_object_t *p_obj, uint8_t reg, uint8_t *data)
{
  if (lsm6dsv16x_read_reg(&(p_obj->ctx), reg, data, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  set the LSM6DSV16X register value.
  * @param  p_obj the device instance object
  * @param  reg address to be written
  * @param  data value to be written
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_write_reg(lsm6dsv16x_object_t *p_obj, uint8_t reg, uint8_t data)
{
  if (lsm6dsv16x_write_reg(&(p_obj->ctx), reg, &data, 1) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the LSM6DSV16X ACC data-ready bit value.
  * @param  p_obj the device instance object
  * @param  status the status of the data-ready bit
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_get_drdy_status(lsm6dsv16x_object_t *p_obj, uint8_t *status)
{
  lsm6dsv16x_data_ready_t val;

  if (lsm6dsv16x_flag_data_ready_get(&(p_obj->ctx), &val) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  *status = val.drdy_xl;
  return LSM6DSV16X_OK;
}

/**
  * @brief  get the LSM6DSV16X GYRO data-ready bit value.
  * @param  p_obj the device instance object
  * @param  status the status of the data-ready bit
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_get_drdy_status(lsm6dsv16x_object_t *p_obj, uint8_t *status)
{
  lsm6dsv16x_data_ready_t val;

  if (lsm6dsv16x_flag_data_ready_get(&(p_obj->ctx), &val) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  *status = val.drdy_gy;
  return LSM6DSV16X_OK;
}

/**
  * @brief  set the LSM6DSV16X accelerometer power mode.
  * @param  p_obj the device instance object
  * @param  powermode value of the power mode
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_power_mode(lsm6dsv16x_object_t *p_obj, uint8_t powermode)
{
  if (lsm6dsv16x_xl_mode_set(&(p_obj->ctx), (lsm6dsv16x_xl_mode_t)powermode) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  set the LSM6DSV16X gyroscope power mode.
  * @param  p_obj the device instance object
  * @param  powermode value of the power mode
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_set_power_mode(lsm6dsv16x_object_t *p_obj, uint8_t powermode)
{
  if (lsm6dsv16x_gy_mode_set(&(p_obj->ctx), (lsm6dsv16x_gy_mode_t)powermode) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  set the LSM6DSV16X accelerometer filter mode.
  * @param  p_obj the device instance object
  * @param  lowhighpassflag 0/1 to set low-pass/high-pass filter mode
  * @param  filtermode value of the filter mode
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_set_filter_mode(lsm6dsv16x_object_t *p_obj, uint8_t lowhighpassflag,
                                                           uint8_t filtermode)
{
  if (lowhighpassflag == 0)
  {
    /* Set accelerometer low_pass filter-mode */
    if (lsm6dsv16x_filt_xl_lp2_set(&(p_obj->ctx), 1) != LSM6DSV16X_OK)
    {
      return LSM6DSV16X_ERROR;
    }
    if (lsm6dsv16x_filt_xl_lp2_bandwidth_set(&(p_obj->ctx),
                                             (lsm6dsv16x_filt_xl_lp2_bandwidth_t)filtermode) != LSM6DSV16X_OK)
    {
      return LSM6DSV16X_ERROR;
    }
  }
  else
  {
    /* Set accelerometer high_pass filter-mode */
    if (lsm6dsv16x_filt_xl_lp2_set(&(p_obj->ctx), 0) != LSM6DSV16X_OK)
    {
      return LSM6DSV16X_ERROR;
    }
    if (lsm6dsv16x_filt_xl_lp2_bandwidth_set(&(p_obj->ctx),
                                             (lsm6dsv16x_filt_xl_lp2_bandwidth_t)filtermode) != LSM6DSV16X_OK)
    {
      return LSM6DSV16X_ERROR;
    }
  }
  return LSM6DSV16X_OK;
}

/**
  * @brief  set the LSM6DSV16X gyroscope filter mode.
  * @param  p_obj the device instance object
  * @param  lowhighpassflag 0/1 to set low-pass/high-pass filter mode
  * @param  filtermode value of the filter mode
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_set_filter_mode(lsm6dsv16x_object_t *p_obj, uint8_t lowhighpassflag,
                                                            uint8_t filtermode)
{
  if (lowhighpassflag == 0)
  {
    /* Set gyroscope low_pass 1 filter-mode */
    if (lsm6dsv16x_filt_gy_lp1_set(&(p_obj->ctx), 1) != LSM6DSV16X_OK)
    {
      return LSM6DSV16X_ERROR;
    }
    if (lsm6dsv16x_filt_gy_lp1_bandwidth_set(&(p_obj->ctx),
                                             (lsm6dsv16x_filt_gy_lp1_bandwidth_t)filtermode) != LSM6DSV16X_OK)
    {
      return LSM6DSV16X_ERROR;
    }
  }
  else
  {
    /* Set gyroscope high_pass filter-mode */
    if (lsm6dsv16x_filt_gy_lp1_set(&(p_obj->ctx), 0) != LSM6DSV16X_OK)
    {
      return LSM6DSV16X_ERROR;
    }
    if (lsm6dsv16x_filt_gy_lp1_bandwidth_set(&(p_obj->ctx),
                                             (lsm6dsv16x_filt_gy_lp1_bandwidth_t)filtermode) != LSM6DSV16X_OK)
    {
      return LSM6DSV16X_ERROR;
    }
  }
  return LSM6DSV16X_OK;
}

/**
  * @brief  get the LSM6DSV16X QVAR sensor data.
  * @param  p_obj the device instance object
  * @param  data pointer where the value is written
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_qvar_get_data(lsm6dsv16x_object_t *p_obj, int16_t *data)
{
  if (lsm6dsv16x_ah_qvar_raw_get(&(p_obj->ctx), data) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  get the LSM6DSV16X QVAR DRDY status.
  * @param  p_obj the device instance object
  * @param  status pointer where the DRDY status is written
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_qvar_get_drdy(lsm6dsv16x_object_t *p_obj, uint8_t *status)
{
  lsm6dsv16x_all_sources_t val;

  /* Read all statuses */
  if (lsm6dsv16x_all_sources_get(&(p_obj->ctx), &val) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Store QVAR DRDY status */
  *status = val.drdy_ah_qvar;

  return LSM6DSV16X_OK;
}

/**
  * @brief  Get the LSM6DSV16X equivalent input impedance of the AH_QVAR buffers in [MOhm].
  * @param  p_obj the device instance object
  * @param  zinmohm pointer where the equivalent input impedance of the AH_QVAR buffers in [MOhm] is written
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_qvar_get_zin(lsm6dsv16x_object_t *p_obj, uint16_t *zinmohm)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_ah_qvar_zin_t val;

  /* Read ZInMOhm value */
  if (lsm6dsv16x_ah_qvar_zin_get(&(p_obj->ctx), &val) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  switch (val)
  {
    case LSM6DSV16X_2400MOhm:
      *zinmohm = LSM6DSV16X_ZIN_2400_MOHM;
      break;

    case LSM6DSV16X_730MOhm:
      *zinmohm = LSM6DSV16X_ZIN_730_MOHM;
      break;

    case LSM6DSV16X_300MOhm:
      *zinmohm = LSM6DSV16X_ZIN_300_MOHM;
      break;

    case LSM6DSV16X_255MOhm:
      *zinmohm = LSM6DSV16X_ZIN_255_MOHM;
      break;

    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }
  return ret;
}

/**
  * @brief  set the LSM6DSV16X equivalent input impedance of the AH_QVAR buffers in [MOhm].
  * @param  p_obj the device instance object
  * @param  zinmohm the equivalent input impedance of the AH_QVAR buffers in [MOhm]
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_qvar_set_zin(lsm6dsv16x_object_t *p_obj, uint16_t zinmohm)
{
  lsm6dsv16x_ah_qvar_zin_t val;

  val = (zinmohm <= LSM6DSV16X_ZIN_255_MOHM) ? LSM6DSV16X_255MOhm
        : (zinmohm <= LSM6DSV16X_ZIN_300_MOHM) ? LSM6DSV16X_300MOhm
        : (zinmohm <= LSM6DSV16X_ZIN_730_MOHM) ? LSM6DSV16X_730MOhm
        :                                         LSM6DSV16X_2400MOhm;

  if (lsm6dsv16x_ah_qvar_zin_set(&(p_obj->ctx), val) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  enable LSM6DSV16X accelerometer DRDY interrupt on INT1.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_enable_drdy_on_int1(lsm6dsv16x_object_t *p_obj)
{
  lsm6dsv16x_pin_int_route_t pin_int1_route;

  /* Enable accelerometer DRDY Interrupt on INT1 */
  if (lsm6dsv16x_pin_int1_route_get(&(p_obj->ctx), &pin_int1_route) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }
  pin_int1_route.drdy_xl = 1;
  pin_int1_route.drdy_g = 0;
  if (lsm6dsv16x_pin_int1_route_set(&(p_obj->ctx), &pin_int1_route) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  disable LSM6DSV16X accelerometer DRDY interrupt on INT1.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_acc_disable_drdy_on_int1(lsm6dsv16x_object_t *p_obj)
{
  lsm6dsv16x_pin_int_route_t pin_int1_route;

  /* Disable accelerometer DRDY Interrupt on INT1 */
  if (lsm6dsv16x_pin_int1_route_get(&(p_obj->ctx), &pin_int1_route) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }
  pin_int1_route.drdy_xl = 0;
  if (lsm6dsv16x_pin_int1_route_set(&(p_obj->ctx), &pin_int1_route) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  enable LSM6DSV16X gyroscope DRDY interrupt on INT2.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_enable_drdy_on_int2(lsm6dsv16x_object_t *p_obj)
{
  lsm6dsv16x_pin_int_route_t pin_int2_route;

  /* Enable gyroscope DRDY Interrupts on INT2 */
  if (lsm6dsv16x_pin_int2_route_get(&(p_obj->ctx), &pin_int2_route) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }
  pin_int2_route.drdy_xl = 0;
  pin_int2_route.drdy_g = 1;
  if (lsm6dsv16x_pin_int2_route_set(&(p_obj->ctx), &pin_int2_route) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  Disable LSM6DSV16X gyroscope DRDY interrupt on INT2.
  * @param  p_obj the device instance object
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_gyro_disable_drdy_on_int2(lsm6dsv16x_object_t *p_obj)
{
  lsm6dsv16x_pin_int_route_t pin_int2_route;

  /* Disable gyroscope DRDY Interrupt on INT2 */
  if (lsm6dsv16x_pin_int2_route_get(&(p_obj->ctx), &pin_int2_route) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }
  pin_int2_route.drdy_g = 0;
  if (lsm6dsv16x_pin_int2_route_set(&(p_obj->ctx), &pin_int2_route) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  Set LSM6DSV16X DRDY mode.
  * @param  p_obj the device instance object
  * @param  mode DRDY mode
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_drdy_set_mode(lsm6dsv16x_object_t *p_obj, uint8_t mode)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_data_ready_mode_t newmode = LSM6DSV16X_DRDY_LATCHED;

  switch (mode)
  {
    case 0:
      newmode = LSM6DSV16X_DRDY_LATCHED;
      break;
    case 1:
      newmode = LSM6DSV16X_DRDY_PULSED;
      break;
    default:
      ret = LSM6DSV16X_ERROR;
      break;
  }

  if (ret == LSM6DSV16X_ERROR)
  {
    return LSM6DSV16X_ERROR;
  }

  /* Set DRDY mode */
  if (lsm6dsv16x_data_ready_mode_set(&(p_obj->ctx), newmode) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  set memory bank.
  * @param  p_obj the device instance object
  * @param  val the value of the memory bank in reg FUNC_CFG_ACCESS
  *         0 - LSM6DSV16X_MAIN_MEM_BANK, 1 - LSM6DSV16X_EMBED_FUNC_MEM_BANK, 2 - LSM6DSV16X_SENSOR_HUB_MEM_BANK
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_set_mem_bank(lsm6dsv16x_object_t *p_obj, uint8_t val)
{
  lsm6dsv16x_drv_status_t ret = LSM6DSV16X_OK;
  lsm6dsv16x_mem_bank_t reg;

  reg = (val == 1U) ? LSM6DSV16X_EMBED_FUNC_MEM_BANK
        : (val == 2U) ? LSM6DSV16X_SENSOR_HUB_MEM_BANK
        :               LSM6DSV16X_MAIN_MEM_BANK;

  if (lsm6dsv16x_mem_bank_set(&(p_obj->ctx), reg) != LSM6DSV16X_OK)
  {
    ret = LSM6DSV16X_ERROR;
  }

  return ret;
}
/**
  * @brief  set the LSM6DSV16X accelerometer sensor output data rate when enabled.
  * @param  p_obj the device instance object
  * @param  odr the functional output data rate to be set
  * @retval 0 in case of success, an error code otherwise
  */
static lsm6dsv16x_drv_status_t lsm6dsv16x_acc_setoutputdatarate_when_enabled(lsm6dsv16x_object_t *p_obj, float_t odr)
{
  lsm6dsv16x_data_rate_t new_odr;

  new_odr = (odr <=  1.875f) ? LSM6DSV16X_ODR_AT_1Hz875
            : (odr <=    7.5f) ? LSM6DSV16X_ODR_AT_7Hz5
            : (odr <=   15.0f) ? LSM6DSV16X_ODR_AT_15Hz
            : (odr <=   30.0f) ? LSM6DSV16X_ODR_AT_30Hz
            : (odr <=   60.0f) ? LSM6DSV16X_ODR_AT_60Hz
            : (odr <=  120.0f) ? LSM6DSV16X_ODR_AT_120Hz
            : (odr <=  240.0f) ? LSM6DSV16X_ODR_AT_240Hz
            : (odr <=  480.0f) ? LSM6DSV16X_ODR_AT_480Hz
            : (odr <=  960.0f) ? LSM6DSV16X_ODR_AT_960Hz
            : (odr <= 1920.0f) ? LSM6DSV16X_ODR_AT_1920Hz
            : (odr <= 3840.0f) ? LSM6DSV16X_ODR_AT_3840Hz
            :                    LSM6DSV16X_ODR_AT_7680Hz;

  /* Output data rate selection */
  if (lsm6dsv16x_xl_data_rate_set(&(p_obj->ctx), new_odr) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  set the LSM6DSV16X accelerometer sensor output data rate when disabled.
  * @param  p_obj the device instance object
  * @param  odr the functional output data rate to be set
  * @retval 0 in case of success, an error code otherwise
  */
static lsm6dsv16x_drv_status_t lsm6dsv16x_acc_setoutputdatarate_when_disabled(lsm6dsv16x_object_t *p_obj, float_t odr)
{
  p_obj->acc_odr = (odr <=  1.875f) ? LSM6DSV16X_ODR_AT_1Hz875
                   : (odr <=    7.5f) ? LSM6DSV16X_ODR_AT_7Hz5
                   : (odr <=   15.0f) ? LSM6DSV16X_ODR_AT_15Hz
                   : (odr <=   30.0f) ? LSM6DSV16X_ODR_AT_30Hz
                   : (odr <=   60.0f) ? LSM6DSV16X_ODR_AT_60Hz
                   : (odr <=  120.0f) ? LSM6DSV16X_ODR_AT_120Hz
                   : (odr <=  240.0f) ? LSM6DSV16X_ODR_AT_240Hz
                   : (odr <=  480.0f) ? LSM6DSV16X_ODR_AT_480Hz
                   : (odr <=  960.0f) ? LSM6DSV16X_ODR_AT_960Hz
                   : (odr <= 1920.0f) ? LSM6DSV16X_ODR_AT_1920Hz
                   : (odr <= 3840.0f) ? LSM6DSV16X_ODR_AT_3840Hz
                   :                    LSM6DSV16X_ODR_AT_7680Hz;

  return LSM6DSV16X_OK;
}

/**
  * @brief  Set the LSM6DSV16X gyroscope sensor output data rate when enabled.
  * @param  p_obj the device instance object
  * @param  odr the functional output data rate to be set
  * @retval 0 in case of success, an error code otherwise
  */
static lsm6dsv16x_drv_status_t lsm6dsv16x_gyro_setoutputdatarate_when_enabled(lsm6dsv16x_object_t *p_obj, float_t odr)
{
  lsm6dsv16x_data_rate_t new_odr;

  new_odr = (odr <=    7.5f) ? LSM6DSV16X_ODR_AT_7Hz5
            : (odr <=   15.0f) ? LSM6DSV16X_ODR_AT_15Hz
            : (odr <=   30.0f) ? LSM6DSV16X_ODR_AT_30Hz
            : (odr <=   60.0f) ? LSM6DSV16X_ODR_AT_60Hz
            : (odr <=  120.0f) ? LSM6DSV16X_ODR_AT_120Hz
            : (odr <=  240.0f) ? LSM6DSV16X_ODR_AT_240Hz
            : (odr <=  480.0f) ? LSM6DSV16X_ODR_AT_480Hz
            : (odr <=  960.0f) ? LSM6DSV16X_ODR_AT_960Hz
            : (odr <= 1920.0f) ? LSM6DSV16X_ODR_AT_1920Hz
            : (odr <= 3840.0f) ? LSM6DSV16X_ODR_AT_3840Hz
            :                    LSM6DSV16X_ODR_AT_7680Hz;

  /* Output data rate selection */
  if (lsm6dsv16x_gy_data_rate_set(&(p_obj->ctx), new_odr) != LSM6DSV16X_OK)
  {
    return LSM6DSV16X_ERROR;
  }

  return LSM6DSV16X_OK;
}

/**
  * @brief  Set the LSM6DSV16X gyroscope sensor output data rate when disabled.
  * @param  p_obj the device instance object
  * @param  odr the functional output data rate to be set
  * @retval 0 in case of success, an error code otherwise
  */
static lsm6dsv16x_drv_status_t lsm6dsv16x_gyro_setoutputdatarate_when_disabled(lsm6dsv16x_object_t *p_obj, float_t odr)
{
  p_obj->gyro_odr = (odr <=    7.5f) ? LSM6DSV16X_ODR_AT_7Hz5
                    : (odr <=   15.0f) ? LSM6DSV16X_ODR_AT_15Hz
                    : (odr <=   30.0f) ? LSM6DSV16X_ODR_AT_30Hz
                    : (odr <=   60.0f) ? LSM6DSV16X_ODR_AT_60Hz
                    : (odr <=  120.0f) ? LSM6DSV16X_ODR_AT_120Hz
                    : (odr <=  240.0f) ? LSM6DSV16X_ODR_AT_240Hz
                    : (odr <=  480.0f) ? LSM6DSV16X_ODR_AT_480Hz
                    : (odr <=  960.0f) ? LSM6DSV16X_ODR_AT_960Hz
                    : (odr <= 1920.0f) ? LSM6DSV16X_ODR_AT_1920Hz
                    : (odr <= 3840.0f) ? LSM6DSV16X_ODR_AT_3840Hz
                    :                    LSM6DSV16X_ODR_AT_7680Hz;

  return LSM6DSV16X_OK;
}
/**
  * @brief  Override the LSM6DSV16X read register weak function.
  * @param  p_ctx the context of the reg file
  * @param  reg the device register to read
  * @param  p_data the read data
  * @param  len the length of the read buffer
  * @retval 0 in case of success, an error code otherwise
  */
int32_t lsm6dsv16x_read_reg(const stmdev_ctx_t *p_ctx, uint8_t reg, uint8_t *p_data, uint16_t len)
{
  int32_t ret;
  lsm6dsv16x_object_t *p_handle = (lsm6dsv16x_object_t *)(p_ctx->handle);
  ret = lsm6dsv16x_io_read_reg(&(p_handle->io_ctx), reg, p_data, len);
  return ret;
}
/**
  * @brief override the LSM6DSV16X write register weak function.
  * @param  p_ctx the context of the reg file
  * @param  reg the device register to write
  * @param  p_data the data to write
  * @param  len the length of the write buffer
  * @retval 0 in case of success, an error code otherwise
  */
int32_t lsm6dsv16x_write_reg(const stmdev_ctx_t *p_ctx, uint8_t reg, uint8_t *p_data, uint16_t len)
{
  int32_t ret;
  lsm6dsv16x_object_t *p_handle = (lsm6dsv16x_object_t *)(p_ctx->handle);
  ret = lsm6dsv16x_io_write_reg(&(p_handle->io_ctx), reg, p_data, len);
  return ret;
}


/**
  * @brief  enable the interrupt.
  * @param  p_obj the device instance object
  * @param  intpin the interrupt pin
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_enable_irq(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_sensorintpin_t intpin)
{
  lsm6dsv16x_drv_status_t ret_val = LSM6DSV16X_OK;
  if (intpin == LSM6DSV16X_INT1_PIN)
  {
    if (lsm6dsv16x_io_enable_irq(&(p_obj->io_ctx), LSM6DSV16X_IO_INT1_PIN) != 0)
    {
      ret_val = LSM6DSV16X_ERROR;
    }
  }

  if (intpin == LSM6DSV16X_INT2_PIN)
  {
    if (lsm6dsv16x_io_enable_irq(&(p_obj->io_ctx), LSM6DSV16X_IO_INT2_PIN) != 0)
    {
      ret_val = LSM6DSV16X_ERROR;
    }
  }

  return ret_val;
}

/**
  * @brief  disable the interrupt.
  * @param  p_obj the device instance object
  * @param  intpin the interrupt pin
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_disable_irq(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_sensorintpin_t intpin)
{
  lsm6dsv16x_drv_status_t ret_val = LSM6DSV16X_OK;
  if (intpin == LSM6DSV16X_INT1_PIN)
  {
    if (lsm6dsv16x_io_disable_irq(&(p_obj->io_ctx), LSM6DSV16X_IO_INT1_PIN) != 0)
    {
      ret_val = LSM6DSV16X_ERROR;
    }
  }

  if (intpin == LSM6DSV16X_INT2_PIN)
  {
    if (lsm6dsv16x_io_disable_irq(&(p_obj->io_ctx), LSM6DSV16X_IO_INT2_PIN) != 0)
    {
      ret_val = LSM6DSV16X_ERROR;
    }
  }

  return ret_val;
}

#if defined (LSM6DSV16X_CALLBACKS) && (LSM6DSV16X_CALLBACKS == 1)

static void lsm6dsv16x_io_callback1(lsm6dsv16x_io_t *io_ctx, void *arg)
{
  (void)io_ctx;
  lsm6dsv16x_object_t *pobj = (lsm6dsv16x_object_t *)arg;

  pobj->cb_ctx_irq1.callback(pobj, pobj->cb_ctx_irq1.arg);
}

static void lsm6dsv16x_io_callback2(lsm6dsv16x_io_t *io_ctx, void *arg)
{
  (void)io_ctx;
  lsm6dsv16x_object_t *pobj = (lsm6dsv16x_object_t *)arg;

  pobj->cb_ctx_irq2.callback(pobj, pobj->cb_ctx_irq2.arg);
}

/**
  * @brief  Register the callback function for interrupt events.
  * @param  p_obj the device instance object
  * @param  cb the callback function
  * @param  arg the optional argument given to the callback
  * @param  intpin the interrupt pin
  * @retval 0 in case of success, an error code otherwise
  */
lsm6dsv16x_drv_status_t lsm6dsv16x_drv_register_callback(lsm6dsv16x_object_t *p_obj, lsm6dsv16x_callback_t cb,
                                                         void *arg,
                                                         lsm6dsv16x_sensorintpin_t intpin)
{
  lsm6dsv16x_drv_status_t ret_val = LSM6DSV16X_ERROR;
  if (intpin == LSM6DSV16X_INT1_PIN)
  {
    p_obj->cb_ctx_irq1.callback = cb;
    p_obj->cb_ctx_irq1.arg = arg;

    if (lsm6dsv16x_io_register_callback(&(p_obj->io_ctx),
                                        lsm6dsv16x_io_callback1,
                                        (void *)p_obj,
										LSM6DSV16X_IO_INT1_PIN) == 0)
    {
      ret_val = LSM6DSV16X_OK;
    }
  }

  if (intpin == LSM6DSV16X_INT2_PIN)
  {
    p_obj->cb_ctx_irq2.callback = cb;
    p_obj->cb_ctx_irq2.arg = arg;

    if (lsm6dsv16x_io_register_callback(&(p_obj->io_ctx),
                                        lsm6dsv16x_io_callback2,
                                        (void *)p_obj,
										LSM6DSV16X_IO_INT2_PIN) == 0)
    {
      ret_val = LSM6DSV16X_OK;
    }
  }

  return ret_val;
}
#endif /* LSM6DSV16X_CALLBACKS */

