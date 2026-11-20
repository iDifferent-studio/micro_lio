/**
  ******************************************************************************
  * file           : main.c
  * brief          : Main program body
  *                  Calls target system initialization then loop in main.
  ******************************************************************************
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "mx_gpio_default.h"
#include "mx_lsm6dsv16x.h"
#include "mx_usb_drd_fs.h"
#include "mx_usbx_device.h"
#include "ux_dcd_stm32.h"
#include "vl53l9_device.h"
#include "vl53l9_utils.h"
#include "vl53l9_interface.h"
#include "usb_stream.h"

/* Private typedef -----------------------------------------------------------*/
typedef struct
{
  lsm6dsv16x_axesraw_t gyro;
  lsm6dsv16x_axesraw_t acc;
  int16_t temperature; /* Raw temperature: 25 + value / 256 degrees C. */
} imu_sample_t;

typedef enum
{
  TOF_TRIGGER_DISABLED,
  TOF_TRIGGER_READY,
  TOF_TRIGGER_WAIT_FRAME
} tof_trigger_state_t;
/* Private define ------------------------------------------------------------*/
#define TOF_RAW_FRAME_CAPACITY ((54U * 42U * 6U) + (54U * 42U / 2U) + VL53L9_STATUS_SIZE)
#define USBX_MEMORY_SIZE (24U * 1024U)
#define IMU_SPI_TRANSFER_SIZE 15U
#define IMU_SPI_TIMEOUT_MS 10U
#define TOF_DMA_TIMEOUT_MS 1000U
#define TOF_DMA_ABORT_TIMEOUT_MS 100U
#define TOF_FRAME_TIMEOUT_MS 1000U
#define TOF_RAW_IMU_TRIGGER_DIVIDER 4U
#define TOF_POINTCLOUD_IMU_TRIGGER_DIVIDER 8U
#define LED_RAW_MODE_INTERVAL_MS 250U
#define LED_POINTCLOUD_MODE_INTERVAL_MS 500U
#define TOF_SYNC_HIGH_TICKS 2U
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
static __ALIGNED(4) uint8_t tof_raw_frame[TOF_RAW_FRAME_CAPACITY];
static volatile uint8_t tof_frame_pending;
static volatile tof_trigger_state_t tof_trigger_state = TOF_TRIGGER_DISABLED;
static volatile uint32_t tof_trigger_tick;
static volatile uint32_t tof_sync_high_tick;
static volatile bool tof_sync_low;
static volatile usb_stream_mode_t tof_capture_mode = USB_STREAM_MODE_POINTCLOUD;
static uint8_t imu_trigger_count;
static volatile imu_sample_t imu_sample;
static volatile hal_status_t imu_spi_status;
static volatile raw2pcd_status_t pointcloud_status;
static hal_spi_handle_t *imu_spi;
static const uint8_t imu_spi_tx[IMU_SPI_TRANSFER_SIZE] = { LSM6DSV16X_OUT_TEMP_L | 0x80U };
static uint8_t imu_spi_rx[IMU_SPI_TRANSFER_SIZE];
static __ALIGNED(4) UCHAR usb_memory[USBX_MEMORY_SIZE];
/* Private functions prototype -----------------------------------------------*/
static void tof_trigger_disable(void);

/* Miscellaneous functions ---------------*/
static int16_t imu_decode_i16(uint8_t low, uint8_t high)
{
  uint16_t value = (uint16_t)low | ((uint16_t)high << 8);
  return (value < 0x8000U) ? (int16_t)value : (int16_t)((int32_t)value - 65536);
}

static void imu_read_sample(void)
{
  HAL_GPIO_WritePin(LSM6DSV16X_0_CS_PORT, LSM6DSV16X_0_CS_PIN, HAL_GPIO_PIN_RESET);
  imu_spi_status = HAL_SPI_TransmitReceive(imu_spi, imu_spi_tx, imu_spi_rx, IMU_SPI_TRANSFER_SIZE, IMU_SPI_TIMEOUT_MS);
  HAL_GPIO_WritePin(LSM6DSV16X_0_CS_PORT, LSM6DSV16X_0_CS_PIN, HAL_GPIO_PIN_SET);
  if(imu_spi_status != HAL_OK)
  {
    tof_trigger_disable();
    HAL_CORTEX_NVIC_DisableIRQ(EXTI3_IRQn);
    return;
  }
  imu_sample.temperature = imu_decode_i16(imu_spi_rx[1], imu_spi_rx[2]);
  imu_sample.gyro.x_axis = imu_decode_i16(imu_spi_rx[3], imu_spi_rx[4]);
  imu_sample.gyro.y_axis = imu_decode_i16(imu_spi_rx[5], imu_spi_rx[6]);
  imu_sample.gyro.z_axis = imu_decode_i16(imu_spi_rx[7], imu_spi_rx[8]);
  imu_sample.acc.x_axis = imu_decode_i16(imu_spi_rx[9], imu_spi_rx[10]);
  imu_sample.acc.y_axis = imu_decode_i16(imu_spi_rx[11], imu_spi_rx[12]);
  imu_sample.acc.z_axis = imu_decode_i16(imu_spi_rx[13], imu_spi_rx[14]);
}

static void tof_trigger_disable(void)
{
  uint32_t irq_state = __get_PRIMASK();
  __disable_irq();
  tof_trigger_state = TOF_TRIGGER_DISABLED;
  HAL_GPIO_WritePin(TOF_SYNC_PORT, TOF_SYNC_PIN, HAL_GPIO_PIN_SET);
  tof_sync_low = false;
  __set_PRIMASK(irq_state);
}

static int tof_start(uint16_t *tof_frame_size)
{
  if(vl53l9_start(&device[0]) != VL53L9_ERROR_NONE)
  {
    return (-1);
  }

  platform_i3c_speed_status_t speed_status = platform_i3c_set_speed(PLATFORM_I3C_12_MHZ);

  if(speed_status != PLATFORM_I3C_SPEED_OK)
  {
    return (-1);
  }

  int tof_status = vl53l9_get_raw_buffer_size(g_ranging_profiles[VL53L9_USECASE_AR_RANGE].binning, tof_frame_size);
  if(tof_status != VL53L9_ERROR_NONE)
  {
    return (-1);
  }
  if((*tof_frame_size != RAW2PCD_FRAME_SIZE) || (*tof_frame_size > sizeof(tof_raw_frame)))
  {
    return (-1);
  }

  return 0;
}

static int tof_dma_failure(void)
{
  tof_trigger_disable();
  if(platform_i3c_async_abort(&device[0]) == VL53L9_ERROR_NONE)
  {
    uint32_t start = HAL_GetTick();
    while (!platform_i3c_async_stopped(&device[0]))
    {
      if((uint32_t)(HAL_GetTick() - start) >= TOF_DMA_ABORT_TIMEOUT_MS)
      {
        break;
      }
      HAL_Delay(1);
    }
  }
  /* The bus and static frame buffer remain reserved even if abort times out. */
  return (-1);
}

/* Interrupt handlers ---------------*/
static void imu_gyro_interrupt(hal_exti_handle_t *exti, hal_exti_trigger_t trigger)
{
  static usb_stream_mode_t previous_mode = USB_STREAM_MODE_POINTCLOUD;
  (void)exti;
  if(trigger == HAL_EXTI_TRIGGER_RISING)
  {
    uint32_t sample_tick = HAL_GetTick();
    usb_stream_mode_t mode = usb_stream_get_mode();
    if(mode != previous_mode)
    {
      previous_mode = mode;
      imu_trigger_count = 0U;
    }
    uint8_t trigger_divider = (mode == USB_STREAM_MODE_POINTCLOUD) ?
                              TOF_POINTCLOUD_IMU_TRIGGER_DIVIDER : TOF_RAW_IMU_TRIGGER_DIVIDER;
    if(++imu_trigger_count >= trigger_divider)
    {
      imu_trigger_count = 0U;
      if((tof_trigger_state == TOF_TRIGGER_READY) && !tof_sync_low &&
          ((uint32_t)(HAL_GetTick() - tof_sync_high_tick) >= TOF_SYNC_HIGH_TICKS))
      {
        tof_capture_mode = mode;
        tof_trigger_tick = HAL_GetTick();
        tof_trigger_state = TOF_TRIGGER_WAIT_FRAME;
        tof_sync_low = true;
        HAL_GPIO_WritePin(TOF_SYNC_PORT, TOF_SYNC_PIN, HAL_GPIO_PIN_RESET);
      }
    }
    imu_read_sample();
    if(imu_spi_status == HAL_OK)
    {
      int16_t values[7] = { imu_sample.temperature,
                            imu_sample.gyro.x_axis, imu_sample.gyro.y_axis, imu_sample.gyro.z_axis,
                            imu_sample.acc.x_axis, imu_sample.acc.y_axis, imu_sample.acc.z_axis };
      usb_stream_imu(sample_tick, values);
    }
  }
}

static void tof_interrupt(hal_exti_handle_t *exti, hal_exti_trigger_t trigger)
{
  (void)exti;
  if(trigger == HAL_EXTI_TRIGGER_FALLING)
  {
    if(tof_sync_low)
    {
      HAL_GPIO_WritePin(TOF_SYNC_PORT, TOF_SYNC_PIN, HAL_GPIO_PIN_SET);
      tof_sync_high_tick = HAL_GetTick();
      tof_sync_low = false;
    }
    tof_frame_pending = 1U;
  }
}

/* Initialization functions ---------------*/
static int imu_sensor_init(lsm6dsv16x_object_t *imu)
{
  if(lsm6dsv16x_drv_init(imu, LSM6DSV16X_0) != LSM6DSV16X_OK)
  {
    return (-1);
  }

  if((lsm6dsv16x_drv_acc_enable(imu) != LSM6DSV16X_OK) ||
      (lsm6dsv16x_drv_gyro_enable(imu) != LSM6DSV16X_OK))
  {
    return (-1);
  }

  return 0;
}

static int imu_interrupt_init(lsm6dsv16x_object_t *imu)
{
  uint8_t bdu_enabled = 0U;
  if((lsm6dsv16x_block_data_update_get(&imu->ctx, &bdu_enabled) != 0) ||
      (bdu_enabled != 1U))
  {
    return (-1);
  }

  imu_spi = imu->io_ctx.hspi;
  /* The blocking SPI timeout needs SysTick to preempt the EXTI3 handler. */
  HAL_CORTEX_NVIC_SetPriority(SysTick_IRQn, HAL_CORTEX_NVIC_PREEMP_PRIORITY_0, HAL_CORTEX_NVIC_SUB_PRIORITY_0);

  hal_exti_handle_t *imu_exti = mx_gpio_default_exti3_gethandle();
  hal_status_t imu_exti_status = HAL_EXTI_Disable(imu_exti);
  if(imu_exti_status != HAL_OK)
  {
    return (-1);
  }
  imu_exti_status = HAL_EXTI_RegisterTriggerCallback(imu_exti, imu_gyro_interrupt);
  if(imu_exti_status != HAL_OK)
  {
    return (-1);
  }
  HAL_EXTI_ClearPending(imu_exti, HAL_EXTI_TRIGGER_RISING);

  lsm6dsv16x_pin_int_route_t imu_int_route = {0};
  imu_int_route.drdy_g = 1U;
  if((lsm6dsv16x_fifo_mode_set(&imu->ctx, LSM6DSV16X_BYPASS_MODE) != 0) ||
      (lsm6dsv16x_data_ready_mode_set(&imu->ctx, LSM6DSV16X_DRDY_LATCHED) != 0) ||
      (lsm6dsv16x_pin_int1_route_set(&imu->ctx, &imu_int_route) != 0))
  {
    return (-1);
  }

  imu_read_sample();
  if(imu_spi_status != HAL_OK)
  {
    return (-1);
  }
  tof_trigger_state = TOF_TRIGGER_READY;
  imu_exti_status = HAL_EXTI_Enable(imu_exti, HAL_EXTI_MODE_INTERRUPT);
  if(imu_exti_status != HAL_OK)
  {
    tof_trigger_disable();
    return (-1);
  }

  return 0;
}

static int tof_sensor_init(void)
{
  vl53l9_profile_t profile = g_ranging_profiles[VL53L9_USECASE_AR_RANGE];
  profile.sync = VL53L9_SYNC_SLAVE;
  if((platform_power_reset(0U) != 0) ||
      (platform_assign_dynamic_address() != 0) ||
      (vl53l9_init(&device[0]) != VL53L9_ERROR_NONE) ||
      (vl53l9_utils_set_profile(&device[0], &profile) != 0))
  {
    return (-1);
  }

  vl53l9_hw_config_t hw_config;
  if(vl53l9_get_hw_config(&device[0], &hw_config) != VL53L9_ERROR_NONE)
  {
    return (-1);
  }
  hw_config.output_interface = VL53L9_OUTPUT_I3C;
  hw_config.signaling_mode = true;
  hw_config.interrupt_pad_mode = false;
  if(vl53l9_set_hw_config(&device[0], hw_config) != VL53L9_ERROR_NONE)
  {
    return (-1);
  }

  if(vl53l9_get_calib_data(&device[0], tof_raw_frame) != VL53L9_ERROR_NONE)
  {
    return (-1);
  }
  pointcloud_status = raw2pcd_init(tof_raw_frame, VL53L9_CALIB_DATA_SIZE);
  if(pointcloud_status != RAW2PCD_OK)
  {
    return (-1);
  }
  return 0;
}

static int tof_interrupt_init(void)
{
  hal_exti_handle_t *tof_exti = mx_gpio_default_exti4_gethandle();
  if((HAL_EXTI_Disable(tof_exti) != HAL_OK) ||
      (HAL_EXTI_RegisterTriggerCallback(tof_exti, tof_interrupt) != HAL_OK))
  {
    return (-1);
  }

  HAL_EXTI_ClearPending(tof_exti, HAL_EXTI_TRIGGER_FALLING);
  /* Check once even if a frame was already ready when the interrupt was enabled. */
  tof_frame_pending = 1U;
  if(HAL_EXTI_Enable(tof_exti, HAL_EXTI_MODE_INTERRUPT) != HAL_OK)
  {
    return (-1);
  }

  return 0;
}

static void tof_trigger_init(void)
{
  HAL_GPIO_WritePin(TOF_SYNC_PORT, TOF_SYNC_PIN, HAL_GPIO_PIN_SET);
  tof_sync_high_tick = HAL_GetTick();
  tof_sync_low = false;
}

static int usb_init(void)
{
  UINT usb_status = ux_system_initialize(usb_memory, sizeof(usb_memory), UX_NULL, 0U);
  if(usb_status != UX_SUCCESS)
  {
    return (-1);
  }
  usb_status = app_usbx_device_init();
  if(usb_status != UX_SUCCESS)
  {
    return (-1);
  }
  hal_pcd_handle_t *usb_pcd = mx_usb_drd_fs_device_init();
  if((usb_pcd == NULL) || (HAL_PCD_GetState(usb_pcd) != HAL_PCD_STATE_IDLE))
  {
    return (-1);
  }
  if((HAL_PCD_PMAConfig(usb_pcd, 0x00U, HAL_PCD_SNG_BUF, 0x40U) != HAL_OK) ||
      (HAL_PCD_PMAConfig(usb_pcd, 0x80U, HAL_PCD_SNG_BUF, 0x80U) != HAL_OK) ||
      (HAL_PCD_PMAConfig(usb_pcd, 0x01U, HAL_PCD_SNG_BUF, 0xC0U) != HAL_OK) ||
      (HAL_PCD_PMAConfig(usb_pcd, 0x82U, HAL_PCD_SNG_BUF, 0x100U) != HAL_OK) ||
      (HAL_PCD_PMAConfig(usb_pcd, 0x83U, HAL_PCD_SNG_BUF, 0x140U) != HAL_OK))
  {
    return (-1);
  }
  usb_status = ux_dcd_stm32_initialize(0U, (ULONG)(uintptr_t)usb_pcd);
  if((usb_status != UX_SUCCESS) || (HAL_PCD_GetState(usb_pcd) != HAL_PCD_STATE_ACTIVE))
  {
    return (-1);
  }

  return 0;
}

/**
  * brief:  The application entry point.
  * retval: none but we specify int to comply with C99 standard
  */
int main(void)
{
  /** System Init: this code placed in targets folder initializes your system.
    * It calls the initialization (and sets the initial configuration) of the peripherals.
    * You can use STM32CubeMX to generate and call this code or not in this project.
    * It also contains the HAL initialization and the initial clock configuration.
    */
  if(mx_system_init() != SYSTEM_OK)
  {
    return (-1);
  }
  lsm6dsv16x_object_t *imu = MX_LSM6DSV16X_getobject();
  uint16_t tof_frame_size = 0U;
  tof_trigger_init();
  if((imu_sensor_init(imu) != 0) ||
      (tof_sensor_init() != 0) ||
      (tof_interrupt_init() != 0) ||
      (tof_start(&tof_frame_size) != 0) ||
      (usb_init() != 0) ||
      (imu_interrupt_init(imu) != 0))
  {
    return (-1);
  }

  uint32_t led_tick = HAL_GetTick();
  usb_stream_mode_t led_mode = usb_stream_get_mode();
  uint32_t tof_dma_tick = 0U;
  bool tof_dma_active = false;
  while (1)
  {
    (void)ux_device_stack_tasks_run();
    usb_stream_process();
    if(imu_spi_status != HAL_OK)
    {
      if(tof_dma_active)
      {
        return tof_dma_failure();
      }
      return (-1);
    }

    if(tof_dma_active)
    {
      platform_i3c_async_status_t dma_status = platform_i3c_async_poll(&device[0]);
      if((dma_status == PLATFORM_I3C_ASYNC_ERROR) ||
          ((dma_status == PLATFORM_I3C_ASYNC_BUSY) &&
           ((uint32_t)(HAL_GetTick() - tof_dma_tick) >= TOF_DMA_TIMEOUT_MS)))
      {
        return tof_dma_failure();
      }
      if(dma_status == PLATFORM_I3C_ASYNC_COMPLETE)
      {
        tof_dma_active = false;
        if(vl53l9_get_frame_async_ack(&device[0], tof_raw_frame, tof_frame_size) != VL53L9_ERROR_NONE)
        {
          tof_trigger_disable();
          return (-1);
        }
        if(tof_sync_low)
        {
          tof_trigger_disable();
          return (-1);
        }
        pointcloud_status = (tof_capture_mode == USB_STREAM_MODE_RAW) ?
                            usb_stream_raw(tof_trigger_tick, tof_raw_frame, tof_frame_size) :
                            usb_stream_pointcloud(tof_trigger_tick, tof_raw_frame, tof_frame_size);
        if(pointcloud_status != RAW2PCD_OK)
        {
          tof_trigger_disable();
          return (-1);
        }
        uint32_t irq_state = __get_PRIMASK();
        __disable_irq();
        bool trigger_ready = (imu_spi_status == HAL_OK) &&
                             (tof_trigger_state == TOF_TRIGGER_WAIT_FRAME);
        if(trigger_ready)
        {
          tof_trigger_state = TOF_TRIGGER_READY;
        }
        __set_PRIMASK(irq_state);
        if(!trigger_ready)
        {
          tof_trigger_disable();
          return (-1);
        }
      }
    }

    if(!tof_dma_active)// Check if TOF DMA is not active before polling for new frame
    {
      if((tof_trigger_state == TOF_TRIGGER_WAIT_FRAME) &&
          ((uint32_t)(HAL_GetTick() - tof_trigger_tick) >= TOF_FRAME_TIMEOUT_MS))// When TOF frame times out
      {
        tof_trigger_disable();
        return (-1);
      }
      uint32_t irq_state = __get_PRIMASK();
      __disable_irq();
      uint8_t check_tof_frame = tof_frame_pending;
      tof_frame_pending = 0U;
      __set_PRIMASK(irq_state);
      if(check_tof_frame != 0U)
      {
        uint8_t frame_ready = 0U;
        int tof_status = vl53l9_poll_frame(&device[0], &frame_ready);
        if(tof_status != VL53L9_ERROR_NONE)
        {
          tof_trigger_disable();
          return (-1);
        }
        if(frame_ready != 0U)
        {
          if(tof_trigger_state != TOF_TRIGGER_WAIT_FRAME)
          {
            tof_trigger_disable();
            return (-1);
          }
          tof_status = vl53l9_get_frame_async(&device[0], tof_raw_frame, tof_frame_size);
          if(tof_status != VL53L9_ERROR_NONE)
          {
            return tof_dma_failure();
          }
          tof_dma_tick = HAL_GetTick();
          tof_dma_active = true;
        }
      }
    }

    usb_stream_mode_t current_mode = usb_stream_get_mode();
    if(current_mode != led_mode)
    {
      led_mode = current_mode;
      led_tick = HAL_GetTick();
    }
    uint32_t led_interval = (led_mode == USB_STREAM_MODE_POINTCLOUD) ?
                            LED_POINTCLOUD_MODE_INTERVAL_MS : LED_RAW_MODE_INTERVAL_MS;
    if((uint32_t)(HAL_GetTick() - led_tick) >= led_interval)
    {
      led_tick = HAL_GetTick();
      HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
    }
  }
} /* end main */
