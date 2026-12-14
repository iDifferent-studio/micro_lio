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
#include "mx_tim2.h"
#include "mx_usb_drd_fs.h"
#include "mx_usbx_device.h"
#include "ux_dcd_stm32.h"
#include "vl53l9_device.h"
#include "vl53l9_utils.h"
#include "vl53l9_interface.h"
#include "usb_stream.h"
#include "stm32c5xx_ll_flash.h"
#include <math.h>

/* Private typedef -----------------------------------------------------------*/
typedef struct
{
  int16_t acc[3];
  int16_t gyro[3];
  uint32_t gyro_tick;
  uint32_t gyro_stream_generation;
  bool acc_valid;
  bool gyro_valid;
} imu_fifo_sample_t;

typedef struct
{
  uint32_t tick;
  uint32_t stream_generation;
} imu_timestamp_t;

typedef enum
{
  IMU_FIFO_READ,
  IMU_FIFO_WAIT_GYRO_TIMESTAMP
} imu_fifo_state_t;

typedef enum
{
  IMU_TIMESTAMP_OK,
  IMU_TIMESTAMP_QUEUE_OVERFLOW,
  IMU_TIMESTAMP_WAIT_TIMEOUT
} imu_timestamp_status_t;

typedef enum
{
  TOF_TRIGGER_DISABLED,
  TOF_TRIGGER_READY,
  TOF_TRIGGER_WAIT_FRAME
} tof_trigger_state_t;

typedef enum
{
  TOF_DMA_IDLE,
  TOF_DMA_READING
} tof_dma_state_t;

typedef enum
{
  DFU_REQUEST_IDLE,
  DFU_REQUEST_UNSUPPORTED_RDP,
  DFU_REQUEST_EMPTY_SET_FAILED,
  DFU_REQUEST_USB_STOP_FAILED,
  DFU_REQUEST_RESETTING
} dfu_request_status_t;

/* Private define ------------------------------------------------------------*/
#define TOF_RAW_FRAME_CAPACITY ((54U * 42U * 6U) + (54U * 42U / 2U) + VL53L9_STATUS_SIZE)
#define USBX_MEMORY_SIZE (24U * 1024U)
#define TOF_DMA_TIMEOUT_MS 1000U
#define TOF_DMA_ABORT_TIMEOUT_MS 100U
#define TOF_FRAME_TIMEOUT_MS 1000U
#define TOF_RAW_IMU_TRIGGER_DIVIDER 4U
#define TOF_POINTCLOUD_IMU_TRIGGER_DIVIDER 8U
#define LED_RAW_MODE_INTERVAL_MS 250U
#define LED_POINTCLOUD_MODE_INTERVAL_MS 500U
#define IMU_TIMESTAMP_QUEUE_SIZE 256U
#define IMU_TIMESTAMP_WAIT_TIMEOUT_MS 100U
#define DFU_USB_DISCONNECT_MS 100U

/* Private macro -------------------------------------------------------------*/
#define RESULT_CHECK(error_condition) \
  do \
  { \
    if(error_condition) \
      return (-1); \
  } while(0)

#define RESULT_CHECK_TOF_TRG(error_condition) \
  do \
  { \
    if(error_condition) \
    { \
      tof_trigger_disable(); \
      return (-1); \
    } \
  } while(0)

#define ENTER_CRITICAL()  uint32_t primask_bit = __get_PRIMASK(); __disable_irq()
#define EXIT_CRITICAL()   __set_PRIMASK(primask_bit)

/* Private variables ---------------------------------------------------------*/
static __ALIGNED(4) uint8_t tof_raw_frame[TOF_RAW_FRAME_CAPACITY];
static volatile uint8_t tof_frame_pending;
static volatile tof_trigger_state_t tof_trigger_state = TOF_TRIGGER_DISABLED;
static volatile uint32_t tof_trigger_tick;
static volatile uint32_t tof_trigger_tick_ms;
static volatile uint32_t tof_trigger_stream_generation;
static uint32_t tof_exposure_half_us;
static volatile bool tof_sync_low;
static volatile usb_stream_mode_t tof_capture_mode = USB_STREAM_MODE_POINTCLOUD;
static uint8_t imu_trigger_count;
static imu_fifo_sample_t imu_fifo_sample;
static volatile imu_timestamp_t imu_timestamp_queue[IMU_TIMESTAMP_QUEUE_SIZE];
static volatile uint32_t imu_timestamp_head;
static volatile uint32_t imu_timestamp_tail;
volatile imu_timestamp_status_t imu_timestamp_status = IMU_TIMESTAMP_OK;
volatile dfu_request_status_t dfu_request_status = DFU_REQUEST_IDLE;
static volatile raw2pcd_status_t pointcloud_status;
static __ALIGNED(4) UCHAR usb_memory[USBX_MEMORY_SIZE];

/* Private functions prototype -----------------------------------------------*/

/* Miscellaneous functions ---------------*/
static int16_t imu_decode_i16(uint8_t low, uint8_t high)
{
  uint16_t value = (uint16_t)low | ((uint16_t)high << 8);
  return (value < 0x8000U) ? (int16_t)value : (int16_t)((int32_t)value - 65536);
}

static bool imu_timestamp_pop(uint32_t *tick, uint32_t *stream_generation)
{
  ENTER_CRITICAL();
  bool available = (imu_timestamp_tail != imu_timestamp_head);
  if(available)
  {
    *tick = imu_timestamp_queue[imu_timestamp_tail % IMU_TIMESTAMP_QUEUE_SIZE].tick;
    *stream_generation = imu_timestamp_queue[imu_timestamp_tail % IMU_TIMESTAMP_QUEUE_SIZE].stream_generation;
    imu_timestamp_tail++;
  }
  EXIT_CRITICAL();

  return available;
}

static int16_t imu_negate_saturated(int16_t value)
{
  return (value == INT16_MIN) ? INT16_MAX : (int16_t)-value;
}

static void imu_align_to_tof(const int16_t input[3], int16_t output[3])
{
  output[0] = input[1];
  output[1] = imu_negate_saturated(input[0]);
  output[2] = input[2];
}

static void imu_align_quaternion_to_tof(float quaternion[4])
{
  const float x = quaternion[0];
  const float y = quaternion[1];
  const float z = quaternion[2];
  const float w = quaternion[3];

  /* q(-90°) * q_imu * q(+90°) */
  quaternion[0] = y;
  quaternion[1] = -x;
  quaternion[2] = z;
  quaternion[3] = w;
}

static int imu_fifo_process(lsm6dsv16x_object_t *imu)
{
  static imu_fifo_state_t state = IMU_FIFO_READ;
  static lsm6dsv16x_fifo_out_raw_t pending_gyro;
  static uint32_t gyro_wait_tick;

  RESULT_CHECK(imu_timestamp_status != IMU_TIMESTAMP_OK);
  lsm6dsv16x_fifo_status_t fifo_status;
  RESULT_CHECK((lsm6dsv16x_fifo_status_get(&imu->ctx, &fifo_status) != 0) || (fifo_status.fifo_ovr != 0U));
  uint16_t remaining = fifo_status.fifo_level;

  while(1)
  {
    lsm6dsv16x_fifo_out_raw_t fifo_data;
    switch(state)
    {
      case IMU_FIFO_READ:
        if(remaining == 0U)
          return 0;
        RESULT_CHECK(lsm6dsv16x_fifo_out_raw_get(&imu->ctx, &fifo_data) != 0);
        remaining--;
        break;

      case IMU_FIFO_WAIT_GYRO_TIMESTAMP:
        fifo_data = pending_gyro;
        break;

      default:
        return (-1);
    }
    
    if(fifo_data.tag == LSM6DSV16X_XL_NC_TAG)
    {
      for(uint32_t axis = 0U; axis < 3U; axis++)
        imu_fifo_sample.acc[axis] = imu_decode_i16(fifo_data.data[axis * 2U], fifo_data.data[axis * 2U + 1U]);

      imu_fifo_sample.acc_valid = true;
    }
    else if(fifo_data.tag == LSM6DSV16X_GY_NC_TAG)
    {
      uint32_t gyro_tick;
      uint32_t gyro_stream_generation;
      if(!imu_timestamp_pop(&gyro_tick, &gyro_stream_generation))
      {
        if(state == IMU_FIFO_READ)
        {
          pending_gyro = fifo_data;
          gyro_wait_tick = HAL_GetTick();
          state = IMU_FIFO_WAIT_GYRO_TIMESTAMP;
        }
        else if((uint32_t)(HAL_GetTick() - gyro_wait_tick) >= IMU_TIMESTAMP_WAIT_TIMEOUT_MS)
        {
          imu_timestamp_status = IMU_TIMESTAMP_WAIT_TIMEOUT;
          return (-1);
        }
        return 0;
      }
      state = IMU_FIFO_READ;
      for(uint32_t axis = 0U; axis < 3U; axis++)
        imu_fifo_sample.gyro[axis] = imu_decode_i16(fifo_data.data[axis * 2U], fifo_data.data[axis * 2U + 1U]);
      imu_fifo_sample.gyro_tick = gyro_tick;
      imu_fifo_sample.gyro_stream_generation = gyro_stream_generation;
      imu_fifo_sample.gyro_valid = true;
    }
    else if((fifo_data.tag == LSM6DSV16X_SFLP_GAME_ROTATION_VECTOR_TAG) && imu_fifo_sample.acc_valid && imu_fifo_sample.gyro_valid)
    {
      float quaternion[4];
      float sum_squares = 0.0f;
      
      for(uint32_t axis = 0U; axis < 3U; axis++)
      {
        union
        {
          uint32_t bits;
          float value;
        } converted;
        uint16_t half = (uint16_t)fifo_data.data[axis * 2U] | ((uint16_t)fifo_data.data[axis * 2U + 1U] << 8);
        
        converted.bits = lsm6dsv16x_from_f16_to_f32(half);
        quaternion[axis] = converted.value;
        sum_squares += quaternion[axis] * quaternion[axis];
      }
      RESULT_CHECK(!isfinite(sum_squares));
      if(sum_squares > 1.0f)
      {
        float norm = sqrtf(sum_squares);
        for(uint32_t axis = 0U; axis < 3U; axis++)
          quaternion[axis] /= norm;
        sum_squares = 1.0f;
      }
      quaternion[3] = sqrtf(1.0f - sum_squares);
      int16_t aligned_acc[3];
      int16_t aligned_gyro[3];
      imu_align_to_tof(imu_fifo_sample.acc, aligned_acc);
      imu_align_to_tof(imu_fifo_sample.gyro, aligned_gyro);
      imu_align_quaternion_to_tof(quaternion);
      if(imu_fifo_sample.gyro_stream_generation == usb_stream_generation())
        usb_stream_imu(imu_fifo_sample.gyro_tick, aligned_acc, aligned_gyro, quaternion);
      imu_fifo_sample.acc_valid = false;
      imu_fifo_sample.gyro_valid = false;
    }
  }
}

static void tof_trigger_disable(void)
{
  ENTER_CRITICAL();
  tof_trigger_state = TOF_TRIGGER_DISABLED;
  HAL_GPIO_WritePin(TOF_SYNC_PORT, TOF_SYNC_PIN, HAL_GPIO_PIN_SET);
  tof_sync_low = false;
  EXIT_CRITICAL();
}

static int tof_start(uint16_t *tof_frame_size)
{
  RESULT_CHECK(vl53l9_start(&device[0]) != VL53L9_ERROR_NONE);

  platform_i3c_speed_status_t speed_status = platform_i3c_set_speed(PLATFORM_I3C_12_MHZ);

  RESULT_CHECK(speed_status != PLATFORM_I3C_SPEED_OK);

  int tof_status = vl53l9_get_raw_buffer_size(g_ranging_profiles[VL53L9_USECASE_AR_RANGE].binning, tof_frame_size);
  RESULT_CHECK(tof_status != VL53L9_ERROR_NONE);
  RESULT_CHECK((*tof_frame_size != RAW2PCD_FRAME_SIZE) || (*tof_frame_size > sizeof(tof_raw_frame)));

  return 0;
}

static int tof_dma_failure_handler(void)
{
  tof_trigger_disable();
  if(platform_i3c_async_abort(&device[0]) == VL53L9_ERROR_NONE)
  {
    uint32_t start = HAL_GetTick();
    while (!platform_i3c_async_stopped(&device[0]))
    {
      if((uint32_t)(HAL_GetTick() - start) >= TOF_DMA_ABORT_TIMEOUT_MS)
        break;
      HAL_Delay(1);
    }
  }
  /* The bus and DMA destination remain reserved even if abort times out. */
  return (-1);
}

static void dfu_enter(void)// Enter DFU mode
{
  if(LL_FLASH_OB_GetRDPLevel(FLASH) != LL_FLASH_OB_RDP_LEVEL_0)
  {
    dfu_request_status = DFU_REQUEST_UNSUPPORTED_RDP;
    return;
  }

  uint32_t previous_empty_flag = LL_FLASH_GetEmptyBootLocation(FLASH);
  LL_FLASH_SetEmptyBootLocation(FLASH, LL_FLASH_BOOT_LOCATION_EMPTY);
  if(LL_FLASH_GetEmptyBootLocation(FLASH) != LL_FLASH_BOOT_LOCATION_EMPTY)
  {
    dfu_request_status = DFU_REQUEST_EMPTY_SET_FAILED;
    return;
  }

  if(HAL_PCD_Stop(mx_usb_drd_fs_device_gethandle()) != HAL_OK)
  {
    LL_FLASH_SetEmptyBootLocation(FLASH, previous_empty_flag);
    dfu_request_status = DFU_REQUEST_USB_STOP_FAILED;
    return;
  }

  tof_trigger_disable();
  dfu_request_status = DFU_REQUEST_RESETTING;
  HAL_Delay(DFU_USB_DISCONNECT_MS);
  __DSB();
  NVIC_SystemReset();
}

/* Interrupt handlers ---------------*/
static void imu_gyro_interrupt(hal_exti_handle_t *exti, hal_exti_trigger_t trigger)
{
  static usb_stream_mode_t previous_mode = USB_STREAM_MODE_POINTCLOUD;
  (void)exti;
  if(trigger == HAL_EXTI_TRIGGER_RISING)
  {
    uint32_t tick = HAL_TIM_GetCounter(mx_tim2_gethandle());
    uint32_t head = imu_timestamp_head;

    if((uint32_t)(head - imu_timestamp_tail) >= IMU_TIMESTAMP_QUEUE_SIZE)
      imu_timestamp_status = IMU_TIMESTAMP_QUEUE_OVERFLOW;
    else
    {
      imu_timestamp_queue[head % IMU_TIMESTAMP_QUEUE_SIZE].tick = tick;
      imu_timestamp_queue[head % IMU_TIMESTAMP_QUEUE_SIZE].stream_generation = usb_stream_generation();
      __DMB();
      imu_timestamp_head = head + 1U;
    }

    usb_stream_mode_t mode = usb_stream_get_mode();
    if(mode != previous_mode)
    {
      previous_mode = mode;
      imu_trigger_count = 0U;
    }
    uint8_t trigger_divider = (mode == USB_STREAM_MODE_POINTCLOUD) ?
                              TOF_POINTCLOUD_IMU_TRIGGER_DIVIDER : TOF_RAW_IMU_TRIGGER_DIVIDER;

    imu_trigger_count++;              

    if(imu_trigger_count >= trigger_divider)// trigger the ToF sensor for a new frame
    {
      imu_trigger_count = 0U;
      if(usb_stream_is_running() && (tof_trigger_state == TOF_TRIGGER_READY) && !tof_sync_low)
      {
        tof_capture_mode = mode;
        tof_trigger_tick = tick;
        tof_trigger_tick_ms = HAL_GetTick();
        tof_trigger_stream_generation = usb_stream_generation();
        tof_trigger_state = TOF_TRIGGER_WAIT_FRAME;
        tof_sync_low = true;
        HAL_GPIO_WritePin(TOF_SYNC_PORT, TOF_SYNC_PIN, HAL_GPIO_PIN_RESET);
      }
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
      HAL_GPIO_WritePin(TOF_SYNC_PORT, TOF_SYNC_PIN, HAL_GPIO_PIN_SET);// reset the ToF sync pin to high for the next trigger
      tof_sync_low = false;
    }
    tof_frame_pending = 1U;
  }
}

/* Initialization functions ---------------*/
static int imu_sensor_init(lsm6dsv16x_object_t *imu)
{
  RESULT_CHECK(lsm6dsv16x_drv_init(imu, LSM6DSV16X_0) != LSM6DSV16X_OK);

  RESULT_CHECK((lsm6dsv16x_drv_acc_enable(imu) != LSM6DSV16X_OK) ||
      (lsm6dsv16x_drv_gyro_enable(imu) != LSM6DSV16X_OK));

  return 0;
}

static int imu_fifo_init(lsm6dsv16x_object_t *imu)
{
  uint8_t bdu_enabled = 0U;
  RESULT_CHECK((lsm6dsv16x_block_data_update_get(&imu->ctx, &bdu_enabled) != 0) ||
      (bdu_enabled != 1U));

  hal_exti_handle_t *imu_exti = mx_gpio_default_exti3_gethandle();
  hal_status_t imu_exti_status = HAL_EXTI_Disable(imu_exti);
  RESULT_CHECK(imu_exti_status != HAL_OK);
  imu_exti_status = HAL_EXTI_RegisterTriggerCallback(imu_exti, imu_gyro_interrupt);
  RESULT_CHECK(imu_exti_status != HAL_OK);
  HAL_EXTI_ClearPending(imu_exti, HAL_EXTI_TRIGGER_RISING);

  lsm6dsv16x_pin_int_route_t imu_int_route = {0};
  imu_int_route.drdy_g = 1U;
  lsm6dsv16x_fifo_sflp_raw_t sflp_batch = {0};
  sflp_batch.game_rotation = 1U;
  RESULT_CHECK((lsm6dsv16x_fifo_mode_set(&imu->ctx, LSM6DSV16X_BYPASS_MODE) != 0) ||
      (lsm6dsv16x_fifo_xl_batch_set(&imu->ctx, LSM6DSV16X_XL_BATCHED_AT_120Hz) != 0) ||
      (lsm6dsv16x_fifo_gy_batch_set(&imu->ctx, LSM6DSV16X_GY_BATCHED_AT_120Hz) != 0) ||
      (lsm6dsv16x_fifo_sflp_batch_set(&imu->ctx, sflp_batch) != 0) ||
      (lsm6dsv16x_sflp_data_rate_set(&imu->ctx, LSM6DSV16X_SFLP_120Hz) != 0) ||
      (lsm6dsv16x_sflp_game_rotation_set(&imu->ctx, PROPERTY_ENABLE) != 0) ||
      (lsm6dsv16x_data_ready_mode_set(&imu->ctx, LSM6DSV16X_DRDY_PULSED) != 0) ||
      (lsm6dsv16x_pin_int1_route_set(&imu->ctx, &imu_int_route) != 0));

  tof_trigger_state = TOF_TRIGGER_READY;
  imu_exti_status = HAL_EXTI_Enable(imu_exti, HAL_EXTI_MODE_INTERRUPT);
  RESULT_CHECK_TOF_TRG(imu_exti_status != HAL_OK);
  RESULT_CHECK_TOF_TRG(lsm6dsv16x_fifo_mode_set(&imu->ctx, LSM6DSV16X_STREAM_MODE) != 0);
  return 0;
}

static int tof_sensor_init(void)
{
  vl53l9_profile_t profile = g_ranging_profiles[VL53L9_USECASE_AR_RANGE];
  profile.sync = VL53L9_SYNC_SLAVE;
  RESULT_CHECK((platform_power_reset(0U) != 0) ||
               (platform_assign_dynamic_address() != 0) ||
               (vl53l9_init(&device[0]) != VL53L9_ERROR_NONE) ||
               (vl53l9_utils_set_profile(&device[0], &profile) != 0));
  tof_exposure_half_us = (uint32_t)profile.exposure_ms * 500U;

  vl53l9_hw_config_t hw_config;
  RESULT_CHECK(vl53l9_get_hw_config(&device[0], &hw_config) != VL53L9_ERROR_NONE);
  hw_config.output_interface = VL53L9_OUTPUT_I3C;
  hw_config.signaling_mode = true;
  hw_config.interrupt_pad_mode = false;
  RESULT_CHECK(vl53l9_set_hw_config(&device[0], hw_config) != VL53L9_ERROR_NONE);

  RESULT_CHECK(vl53l9_get_calib_data(&device[0], tof_raw_frame) != VL53L9_ERROR_NONE);
  RESULT_CHECK(usb_stream_set_calibration(tof_raw_frame, VL53L9_CALIB_DATA_SIZE) != 0);
  pointcloud_status = raw2pcd_init(tof_raw_frame, VL53L9_CALIB_DATA_SIZE);
  RESULT_CHECK(pointcloud_status != RAW2PCD_OK);
  return 0;
}

static int tof_interrupt_init(void)
{
  hal_exti_handle_t *tof_exti = mx_gpio_default_exti4_gethandle();
  RESULT_CHECK((HAL_EXTI_Disable(tof_exti) != HAL_OK) ||
               (HAL_EXTI_RegisterTriggerCallback(tof_exti, tof_interrupt) != HAL_OK));

  HAL_EXTI_ClearPending(tof_exti, HAL_EXTI_TRIGGER_FALLING);
  /* Check once even if a frame was already ready when the interrupt was enabled. */
  tof_frame_pending = 1U;
  RESULT_CHECK(HAL_EXTI_Enable(tof_exti, HAL_EXTI_MODE_INTERRUPT) != HAL_OK);

  return 0;
}

static void tof_trigger_init(void)
{
  HAL_GPIO_WritePin(TOF_SYNC_PORT, TOF_SYNC_PIN, HAL_GPIO_PIN_SET);
  tof_sync_low = false;
}

static int usb_init(void)
{
  UINT usb_status = ux_system_initialize(usb_memory, sizeof(usb_memory), UX_NULL, 0U);
  RESULT_CHECK(usb_status != UX_SUCCESS);
  usb_status = app_usbx_device_init();
  RESULT_CHECK(usb_status != UX_SUCCESS);
  usb_status = usb_stream_init();
  RESULT_CHECK(usb_status != UX_SUCCESS);
  hal_pcd_handle_t *usb_pcd = mx_usb_drd_fs_device_init();
  RESULT_CHECK((usb_pcd == NULL) || (HAL_PCD_GetState(usb_pcd) != HAL_PCD_STATE_IDLE));
  RESULT_CHECK((HAL_PCD_PMAConfig(usb_pcd, 0x00U, HAL_PCD_SNG_BUF, 0x40U) != HAL_OK) ||
               (HAL_PCD_PMAConfig(usb_pcd, 0x80U, HAL_PCD_SNG_BUF, 0x80U) != HAL_OK) ||
               (HAL_PCD_PMAConfig(usb_pcd, 0x01U, HAL_PCD_SNG_BUF, 0xC0U) != HAL_OK) ||
               (HAL_PCD_PMAConfig(usb_pcd, 0x82U, HAL_PCD_SNG_BUF, 0x100U) != HAL_OK) ||
               (HAL_PCD_PMAConfig(usb_pcd, 0x83U, HAL_PCD_SNG_BUF, 0x140U) != HAL_OK));
  usb_status = ux_dcd_stm32_initialize(0U, (ULONG)(uintptr_t)usb_pcd);
  RESULT_CHECK((usb_status != UX_SUCCESS) || (HAL_PCD_GetState(usb_pcd) != HAL_PCD_STATE_ACTIVE));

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
  RESULT_CHECK(mx_system_init() != SYSTEM_OK);
  HAL_GPIO_WritePin(LED_PORT, LED_PIN, HAL_GPIO_PIN_SET);
  RESULT_CHECK(usb_stream_crc_selftest() != 0);
  RESULT_CHECK(HAL_TIM_Start(mx_tim2_gethandle()) != HAL_OK);

  lsm6dsv16x_object_t *imu = MX_LSM6DSV16X_getobject();
  uint16_t tof_frame_size = 0U;

  tof_trigger_init();
  RESULT_CHECK((imu_sensor_init(imu) != 0) ||
      (tof_sensor_init() != 0) ||
      (tof_interrupt_init() != 0) ||
      (tof_start(&tof_frame_size) != 0) ||
      (usb_init() != 0) ||
      (imu_fifo_init(imu) != 0));

  uint32_t led_tick = HAL_GetTick();
  usb_stream_mode_t led_mode = usb_stream_get_mode();
  
  uint32_t tof_dma_tick = 0U;
  tof_dma_state_t tof_dma_state = TOF_DMA_IDLE;
  uint8_t *tof_dma_buffer = tof_raw_frame;
  bool tof_dma_raw_reserved = false;

  while (1)
  {
    // Run USB device stack tasks and process USB stream data
    (void)ux_device_stack_tasks_run();
    usb_stream_process();
    if(usb_stream_take_dfu_request())
      dfu_enter();

    // Process IMU FIFO data and handle errors
    if(imu_fifo_process(imu) != 0)
    {
      tof_trigger_disable();
      if(tof_dma_state == TOF_DMA_READING)
        return tof_dma_failure_handler();
      return (-1);
    }

    // Handle TOF DMA state machine and timeouts
    switch(tof_dma_state)
    {
      case TOF_DMA_IDLE:
      {
        RESULT_CHECK_TOF_TRG((tof_trigger_state == TOF_TRIGGER_WAIT_FRAME) &&
            ((uint32_t)(HAL_GetTick() - tof_trigger_tick_ms) >= TOF_FRAME_TIMEOUT_MS));

        ENTER_CRITICAL();
        uint8_t check_tof_frame = tof_frame_pending;
        tof_frame_pending = 0U;
        EXIT_CRITICAL();

        if(check_tof_frame != 0U)
        {
          uint8_t frame_ready = 0U;
          RESULT_CHECK_TOF_TRG(vl53l9_poll_frame(&device[0], &frame_ready) != VL53L9_ERROR_NONE);
          if(frame_ready != 0U)
          {
            RESULT_CHECK_TOF_TRG(tof_trigger_state != TOF_TRIGGER_WAIT_FRAME);
            tof_dma_buffer = tof_raw_frame;
            tof_dma_raw_reserved = false;
            if((tof_capture_mode == USB_STREAM_MODE_RAW) && usb_stream_is_running() &&
               (tof_trigger_stream_generation == usb_stream_generation()))
            {
              uint8_t *raw_buffer = usb_stream_raw_reserve();
              if(raw_buffer != NULL)
              {
                tof_dma_buffer = raw_buffer;
                tof_dma_raw_reserved = true;
              }
            }
            if(vl53l9_get_frame_async(&device[0], tof_dma_buffer, tof_frame_size) != VL53L9_ERROR_NONE)
              return tof_dma_failure_handler();
            tof_dma_tick = HAL_GetTick();
            tof_dma_state = TOF_DMA_READING;
          }
        }
        break;
      }

      case TOF_DMA_READING:
      {
        platform_i3c_async_status_t dma_status = platform_i3c_async_poll(&device[0]);
        if((dma_status == PLATFORM_I3C_ASYNC_ERROR) || ((dma_status == PLATFORM_I3C_ASYNC_BUSY) 
            && ((uint32_t)(HAL_GetTick() - tof_dma_tick) >= TOF_DMA_TIMEOUT_MS)))
          return tof_dma_failure_handler();
        if(dma_status == PLATFORM_I3C_ASYNC_COMPLETE)
        {
          tof_dma_state = TOF_DMA_IDLE;
          RESULT_CHECK_TOF_TRG(vl53l9_get_frame_async_ack(&device[0], tof_dma_buffer, tof_frame_size) != VL53L9_ERROR_NONE);
          RESULT_CHECK_TOF_TRG(tof_sync_low);
          if(usb_stream_is_running() && tof_trigger_stream_generation == usb_stream_generation())
          {
            uint32_t tof_timestamp_us = tof_trigger_tick + tof_exposure_half_us;
            if(tof_capture_mode == USB_STREAM_MODE_RAW)
            {
              if(tof_dma_raw_reserved)
                pointcloud_status = usb_stream_raw(tof_timestamp_us, tof_frame_size);
              else
              {
                usb_stream_raw_drop();
                pointcloud_status = RAW2PCD_OK;
              }
            }
            else
              pointcloud_status = usb_stream_pointcloud(tof_timestamp_us, tof_dma_buffer, tof_frame_size);
            RESULT_CHECK_TOF_TRG(pointcloud_status != RAW2PCD_OK);
          }
          if(tof_dma_raw_reserved)
            usb_stream_raw_release();

          ENTER_CRITICAL();
          bool trigger_ready_bool_result = (tof_trigger_state == TOF_TRIGGER_WAIT_FRAME);
          if(trigger_ready_bool_result)
            tof_trigger_state = TOF_TRIGGER_READY;
          EXIT_CRITICAL();

          RESULT_CHECK_TOF_TRG(!trigger_ready_bool_result);
        }
        break;
      }

      default:
        return tof_dma_failure_handler();
    }

    usb_stream_mode_t current_mode = usb_stream_get_mode();// flashy led indicator for USB stream mode
    if(!usb_stream_is_running())
    {
      HAL_GPIO_WritePin(LED_PORT, LED_PIN, HAL_GPIO_PIN_SET);
      led_tick = HAL_GetTick();
    }
    else if(current_mode != led_mode)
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
