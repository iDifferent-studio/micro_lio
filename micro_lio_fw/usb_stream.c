#include "main.h"
#include "misc.h"
#include "mx_crc.h"
#include "usb_stream.h"
#include "ux_device_class_cdc_acm.h"
#include <stdbool.h>
#include <string.h>

#define STREAM_HEADER_SIZE 24U
#define STREAM_CRC_SIZE 4U
#define STREAM_CONTROL_PREFIX_SIZE 6U
#define STREAM_CONTROL_MAX_SIZE 11U
#define STREAM_IMU_BYTES 28U
#define STREAM_RAW_BYTES RAW2PCD_FRAME_SIZE
#define STREAM_POINTCLOUD_BYTES RAW2PCD_OUTPUT_SIZE
#define STREAM_TOF_PAYLOAD_CAPACITY ((STREAM_RAW_BYTES > STREAM_POINTCLOUD_BYTES) ? STREAM_RAW_BYTES : STREAM_POINTCLOUD_BYTES)
#define STREAM_DEPTH_PACKET_SIZE (STREAM_HEADER_SIZE + STREAM_TOF_PAYLOAD_CAPACITY + STREAM_CRC_SIZE)
#define STREAM_CONTROL_READ_SIZE 64U
#define STREAM_IMU_QUEUE_SIZE 64U
#define STREAM_TYPE_IMU 1U
#define STREAM_TYPE_RAW 2U
#define STREAM_TYPE_POINTCLOUD 3U
#define STREAM_TYPE_RESPONSE 4U
#define STREAM_CONTROL_TOF_MODE_REGISTER 0x82U
#define STREAM_CONTROL_CALIBRATION_REGISTER 0x83U
#define STREAM_CONTROL_EXTRINSICS_READ 0x00U
#define STREAM_CONTROL_CALIBRATION_READ 0x01U
#define STREAM_CONTROL_TOF_MODE_POINTCLOUD 0x00U
#define STREAM_CONTROL_TOF_MODE_RAW 0x01U
#define STREAM_CONTROL_ENTER_DFU 0xAFU
#define STREAM_CONTROL_START 0xA0U
#define STREAM_CONTROL_STOP 0xA1U
#define STREAM_CONTROL_COMMAND_MIN 0xA0U
#define STREAM_SHORT_WRITE_ERROR 0xFFFFFFFFUL
#define STREAM_TOF_FORMAT_ERROR 0xFFFFFFFEUL
#define STREAM_CONTROL_ERROR 0xFFFFFFFDU
#define STREAM_CRC_ERROR 0xFFFFFFFCU

_Static_assert(sizeof(float) == sizeof(uint32_t), "IMU quaternion requires 32-bit float");

typedef struct
{
  uint32_t sequence;
  uint32_t timestamp_us;
  int16_t acc[3];
  int16_t gyro[3];
  float quaternion[4];
} stream_imu_t;

volatile usb_stream_status_t usb_stream_status = USB_STREAM_DISCONNECTED;
volatile uint32_t usb_stream_error_code;
volatile usb_stream_mode_t usb_stream_mode = USB_STREAM_MODE_POINTCLOUD;
volatile uint32_t usb_stream_control_error_code;
static UX_SLAVE_CLASS_CDC_ACM *volatile stream_cdc;
static volatile uint32_t stream_generation;
static volatile uint32_t imu_sequence;
static volatile uint32_t imu_dropped;
static uint32_t depth_sequence;
static uint32_t depth_dropped;
static stream_imu_t imu_queue[STREAM_IMU_QUEUE_SIZE];
static volatile uint32_t imu_head;
static volatile uint32_t imu_tail;
static __ALIGNED(4) uint8_t imu_packet[STREAM_HEADER_SIZE + STREAM_IMU_BYTES + STREAM_CRC_SIZE];
static uint8_t *depth_packet;
static __ALIGNED(4) uint8_t response_packet[STREAM_HEADER_SIZE + 3U + RAW2PCD_CALIB_SIZE + STREAM_CRC_SIZE];
static const float extrinsics[6] = { -0.004216F, 0.005643F, -0.002885F, 0.0F, 0.0F, 0.0F };
static uint8_t calibration[RAW2PCD_CALIB_SIZE];
static bool calibration_valid;
static volatile bool stream_running;
static volatile uint32_t stream_epoch;
static bool response_pending;
static bool dfu_after_response;
static bool depth_pending;
static bool raw_capture_reserved;
static uint32_t pending_depth_sequence;
static uint32_t pending_depth_timestamp;
static uint16_t pending_depth_size;
static uint8_t pending_depth_type;
static uint8_t *active_packet;
static ULONG active_length;
static uint8_t active_type;
static uint32_t active_generation;
static __ALIGNED(4) uint8_t control_read_buffer[STREAM_CONTROL_READ_SIZE];
static uint8_t control_buffer[STREAM_CONTROL_READ_SIZE + STREAM_CONTROL_MAX_SIZE];
static size_t control_length;
static bool dfu_requested;

UINT usb_stream_init(void)
{
  depth_packet = ux_utility_memory_allocate(UX_ALIGN_8, UX_REGULAR_MEMORY, STREAM_DEPTH_PACKET_SIZE);
  if(depth_packet == NULL)
  {
    usb_stream_error_code = UX_MEMORY_INSUFFICIENT;
    usb_stream_status = USB_STREAM_ERROR;
    return UX_MEMORY_INSUFFICIENT;
  }
  return UX_SUCCESS;
}

static void packet_header(uint8_t *packet, uint8_t type, uint16_t length,
                          uint32_t sequence, uint32_t timestamp_us)
{
  packet[0] = 'M';
  packet[1] = 'L';
  packet[2] = 'I';
  packet[3] = 'O';
  packet[4] = 2U;
  packet[5] = type;
  put_u16(packet + 6U, length);
  put_u32(packet + 8U, sequence);
  put_u32(packet + 12U, timestamp_us);
  put_u32(packet + 16U, imu_dropped);
  put_u32(packet + 20U, depth_dropped);
}

void usb_stream_activate(void *instance)
{
  UX_SLAVE_CLASS_CDC_ACM *cdc = (UX_SLAVE_CLASS_CDC_ACM *)instance;
  cdc->ux_device_class_cdc_acm_write_state = UX_STATE_RESET;
  cdc->ux_device_class_cdc_acm_read_state = UX_STATE_RESET;
  stream_generation++;
  stream_running = false;
  stream_epoch++;
  stream_cdc = cdc;
  usb_stream_control_error_code = 0U;
  usb_stream_error_code = 0U;
  usb_stream_status = USB_STREAM_CONNECTED;
}

void usb_stream_deactivate(void *instance)
{
  if (stream_cdc == instance)
  {
    stream_cdc = NULL;
    stream_generation++;
    stream_running = false;
    stream_epoch++;
    usb_stream_status = USB_STREAM_DISCONNECTED;
  }
}

bool usb_stream_is_running(void)
{
  return stream_running;
}

uint32_t usb_stream_generation(void)
{
  return stream_epoch;
}

int usb_stream_set_calibration(const uint8_t *data, size_t size)
{
  if((data == NULL) || (size != sizeof(calibration)))
    return -1;
  memcpy(calibration, data, size);
  calibration_valid = true;
  return 0;
}

static bool stream_crc(const uint8_t *data, size_t size, uint32_t *crc)
{
  uint32_t result;
  if(HAL_CRC_Calculate(mx_crc_gethandle(), data, (uint32_t)size, &result) != HAL_OK)
  {
    usb_stream_error_code = STREAM_CRC_ERROR;
    usb_stream_status = USB_STREAM_ERROR;
    return false;
  }
  *crc = result ^ 0xFFFFFFFFUL;
  return true;
}

int usb_stream_crc_selftest(void)
{
  static const uint8_t test[] = "123456789";
  uint32_t crc;
  if(!stream_crc(test, sizeof(test) - 1U, &crc) || crc != 0xCBF43926UL)
  {
    usb_stream_error_code = STREAM_CRC_ERROR;
    usb_stream_status = USB_STREAM_ERROR;
    return -1;
  }
  return 0;
}

usb_stream_mode_t usb_stream_get_mode(void)
{
  return usb_stream_mode;
}

bool usb_stream_take_dfu_request(void)
{
  bool requested = dfu_requested;
  dfu_requested = false;
  return requested;
}

static void discard_queued_samples(void)
{
  imu_dropped += (uint32_t)(imu_head - imu_tail);
  imu_tail = imu_head;
  if(depth_pending && active_packet != depth_packet)
  {
    depth_pending = false;
    depth_dropped++;
  }
}

static bool make_response(uint8_t command, uint8_t argument, uint8_t status)
{
  uint16_t size = 3U;
  if(status == 0U && command == STREAM_CONTROL_CALIBRATION_REGISTER)
  {
    if(argument == STREAM_CONTROL_CALIBRATION_READ)
      size += RAW2PCD_CALIB_SIZE;
    else if(argument == STREAM_CONTROL_EXTRINSICS_READ)
      size += sizeof(extrinsics);
  }
  uint32_t crc;
  packet_header(response_packet, STREAM_TYPE_RESPONSE, size, 0U, 0U);
  response_packet[STREAM_HEADER_SIZE] = command;
  response_packet[STREAM_HEADER_SIZE + 1U] = status;
  response_packet[STREAM_HEADER_SIZE + 2U] = argument;
  if(size == 3U + RAW2PCD_CALIB_SIZE)
    memcpy(response_packet + STREAM_HEADER_SIZE + 3U, calibration, sizeof(calibration));
  else if(size == 3U + sizeof(extrinsics))
  {
    for(size_t i = 0U; i < sizeof(extrinsics) / sizeof(extrinsics[0]); i++)
    {
      uint32_t bits;
      memcpy(&bits, &extrinsics[i], sizeof(bits));
      put_u32(response_packet + STREAM_HEADER_SIZE + 3U + i * sizeof(bits), bits);
    }
  }
  if(!stream_crc(response_packet, STREAM_HEADER_SIZE + size, &crc))
    return false;
  put_u32(response_packet + STREAM_HEADER_SIZE + size, crc);
  response_pending = true;
  return true;
}

static void process_command(uint8_t command, uint8_t argument, uint32_t generation)
{
  uint8_t status = 0U;
  uint32_t irq_state = __get_PRIMASK();
  __disable_irq();
  if(stream_generation != generation || stream_cdc == NULL || usb_stream_status != USB_STREAM_CONNECTED)
  {
    __set_PRIMASK(irq_state);
    return;
  }
  switch(command)
  {
    case STREAM_CONTROL_TOF_MODE_REGISTER:
    {
      if(argument != STREAM_CONTROL_TOF_MODE_RAW && argument != STREAM_CONTROL_TOF_MODE_POINTCLOUD)
        status = 1U;
      else
      {
        usb_stream_mode_t mode = (argument == STREAM_CONTROL_TOF_MODE_RAW) ?
                                 USB_STREAM_MODE_RAW : USB_STREAM_MODE_POINTCLOUD;
        if(mode != usb_stream_mode)
        {
          usb_stream_mode = mode;
          stream_epoch++;
          if(depth_pending && active_packet != depth_packet)
          {
            depth_pending = false;
            depth_dropped++;
          }
        }
      }
      break;
    }

    case STREAM_CONTROL_CALIBRATION_REGISTER:
      if(argument != STREAM_CONTROL_EXTRINSICS_READ &&
         (argument != STREAM_CONTROL_CALIBRATION_READ || !calibration_valid))
        status = 1U;
      break;

    case STREAM_CONTROL_START:
      if(!stream_running)
      {
        stream_epoch++;
        stream_running = true;
      }
      break;

    case STREAM_CONTROL_STOP:
      stream_running = false;
      stream_epoch++;
      discard_queued_samples();
      break;

    case STREAM_CONTROL_ENTER_DFU:
      dfu_after_response = true;
      break;

    default:
      status = 1U;
      break;
  }
  usb_stream_control_error_code = (status == 0U) ? 0U : STREAM_CONTROL_ERROR;
  __set_PRIMASK(irq_state);
  (void)make_response(command, argument, status);
}

static void consume_control_bytes(uint32_t generation)
{
  static const uint8_t magic[] = { 'M', 'L', 'I', 'O' };
  while(control_length >= STREAM_CONTROL_PREFIX_SIZE && !response_pending)
  {
    uint32_t crc;
    if(memcmp(control_buffer, magic, sizeof(magic)) != 0 || control_buffer[4] != 2U)
    {
      memmove(control_buffer, control_buffer + 1U, --control_length);
      continue;
    }
    size_t prefix_size = STREAM_CONTROL_PREFIX_SIZE +
                         ((control_buffer[5] < STREAM_CONTROL_COMMAND_MIN) ? 1U : 0U);
    size_t frame_size = prefix_size + STREAM_CRC_SIZE;
    if(control_length < frame_size)
      return;
    if(!stream_crc(control_buffer, prefix_size, &crc))
      return;
    uint32_t received = (uint32_t)control_buffer[prefix_size] |
                        ((uint32_t)control_buffer[prefix_size + 1U] << 8U) |
                        ((uint32_t)control_buffer[prefix_size + 2U] << 16U) |
                        ((uint32_t)control_buffer[prefix_size + 3U] << 24U);
    if(crc != received)
    {
      usb_stream_control_error_code = STREAM_CONTROL_ERROR;
      memmove(control_buffer, control_buffer + 1U, --control_length);
      continue;
    }
    uint8_t command = control_buffer[5];
    uint8_t argument = (prefix_size > STREAM_CONTROL_PREFIX_SIZE) ? control_buffer[6] : 0U;
    control_length -= frame_size;
    memmove(control_buffer, control_buffer + frame_size, control_length);
    process_command(command, argument, generation);
  }
}

static void process_control(UX_SLAVE_CLASS_CDC_ACM *cdc, uint32_t generation)
{
  if(response_pending || (active_packet != NULL && active_type == STREAM_TYPE_RESPONSE))
    return;
  consume_control_bytes(generation);
  if(response_pending || usb_stream_status != USB_STREAM_CONNECTED)
    return;
  ULONG actual_length = 0U;
  UINT state = ux_device_class_cdc_acm_read_run(cdc, control_read_buffer, sizeof(control_read_buffer), &actual_length);
  if(state == UX_STATE_NEXT)
  {
    if((cdc->ux_device_class_cdc_acm_read_status != UX_SUCCESS) || (actual_length > sizeof(control_read_buffer)))
    {
      usb_stream_control_error_code = (cdc->ux_device_class_cdc_acm_read_status != UX_SUCCESS) ?
                                      cdc->ux_device_class_cdc_acm_read_status : STREAM_CONTROL_ERROR;
      return;
    }
    if(actual_length > sizeof(control_buffer) - control_length)
    {
      usb_stream_control_error_code = STREAM_CONTROL_ERROR;
      usb_stream_status = USB_STREAM_ERROR;
      return;
    }
    memcpy(control_buffer + control_length, control_read_buffer, actual_length);
    control_length += actual_length;
    consume_control_bytes(generation);
  }
  else if(state < UX_STATE_NEXT)
  {
    usb_stream_control_error_code = (cdc->ux_device_class_cdc_acm_read_status != UX_SUCCESS) ?
                                    cdc->ux_device_class_cdc_acm_read_status : STREAM_CONTROL_ERROR;
    cdc->ux_device_class_cdc_acm_read_state = UX_STATE_RESET;
  }
}

void usb_stream_imu(uint32_t timestamp_us, const int16_t acc[3], const int16_t gyro[3], const float quaternion[4])
{
  if(!stream_running)
    return;
  uint32_t sequence = imu_sequence++;
  uint32_t head = imu_head;
  if((acc == NULL) || (gyro == NULL) || (quaternion == NULL))
  {
    imu_dropped++;
    return;
  }
  if ((usb_stream_status != USB_STREAM_CONNECTED) || ((uint32_t)(head - imu_tail) >= STREAM_IMU_QUEUE_SIZE))
  {
    imu_dropped++;
    return;
  }
  stream_imu_t *sample = &imu_queue[head % STREAM_IMU_QUEUE_SIZE];
  sample->sequence = sequence;
  sample->timestamp_us = timestamp_us;
  for(uint32_t i = 0U; i < 3U; i++)
  {
    sample->acc[i] = acc[i];
    sample->gyro[i] = gyro[i];
  }
  for(uint32_t i = 0U; i < 4U; i++)
    sample->quaternion[i] = quaternion[i];

  __DMB();
  imu_head = head + 1U;
}

static bool prepare_imu_packet(void)
{
  uint32_t tail = imu_tail;
  if(tail == imu_head)
    return false;

  __DMB();

  stream_imu_t sample = imu_queue[tail % STREAM_IMU_QUEUE_SIZE];
  imu_tail = tail + 1U;
  packet_header(imu_packet, STREAM_TYPE_IMU, STREAM_IMU_BYTES, sample.sequence, sample.timestamp_us);
  for(uint32_t i = 0U; i < 3U; i++)
  {
    put_u16(imu_packet + STREAM_HEADER_SIZE + 2U * i, (uint16_t)sample.acc[i]);
    put_u16(imu_packet + STREAM_HEADER_SIZE + 6U + 2U * i, (uint16_t)sample.gyro[i]);
  }
  for(uint32_t i = 0U; i < 4U; i++)
  {
    uint32_t value_bits;
    (void)memcpy(&value_bits, &sample.quaternion[i], sizeof(value_bits));
    put_u32(imu_packet + STREAM_HEADER_SIZE + 12U + 4U * i, value_bits);
  }
  return true;
}

uint8_t *usb_stream_raw_reserve(void)
{
  if(!stream_running || usb_stream_status != USB_STREAM_CONNECTED || depth_pending || raw_capture_reserved)
    return NULL;
  raw_capture_reserved = true;
  return depth_packet + STREAM_HEADER_SIZE;
}

void usb_stream_raw_release(void)
{
  raw_capture_reserved = false;
}

void usb_stream_raw_drop(void)
{
  if(stream_running)
  {
    depth_sequence++;
    depth_dropped++;
  }
}

raw2pcd_status_t usb_stream_raw(uint32_t timestamp_us, uint16_t size)
{
  if(!stream_running)
    return RAW2PCD_OK;
  uint32_t sequence = depth_sequence++;
  if((size != STREAM_RAW_BYTES) || !raw_capture_reserved || depth_pending)
  {
    depth_dropped++;
    usb_stream_error_code = STREAM_TOF_FORMAT_ERROR;
    usb_stream_status = USB_STREAM_ERROR;
    return RAW2PCD_INVALID_ARGUMENT;
  }
  if(usb_stream_status != USB_STREAM_CONNECTED)
  {
    depth_dropped++;
    return RAW2PCD_OK;
  }
  pending_depth_sequence = sequence;
  pending_depth_timestamp = timestamp_us;
  pending_depth_size = size;
  pending_depth_type = STREAM_TYPE_RAW;
  depth_pending = true;
  return RAW2PCD_OK;
}

raw2pcd_status_t usb_stream_pointcloud(uint32_t timestamp_us, const uint8_t *frame, uint16_t size)
{
  if(!stream_running)
    return RAW2PCD_OK;
  uint32_t sequence = depth_sequence++;
  if ((size != RAW2PCD_FRAME_SIZE) || (frame == NULL))
  {
    depth_dropped++;
    usb_stream_error_code = STREAM_TOF_FORMAT_ERROR;
    usb_stream_status = USB_STREAM_ERROR;
    return RAW2PCD_INVALID_ARGUMENT;
  }
  if ((usb_stream_status != USB_STREAM_CONNECTED) || depth_pending || raw_capture_reserved)
  {
    depth_dropped++;
    return RAW2PCD_OK;
  }
  uint32_t generation = stream_generation;
  raw2pcd_status_t status = raw2pcd_convert(frame, size, depth_packet + STREAM_HEADER_SIZE, STREAM_POINTCLOUD_BYTES);
  if (status != RAW2PCD_OK)
  {
    depth_dropped++;
    usb_stream_error_code = STREAM_TOF_FORMAT_ERROR;
    usb_stream_status = USB_STREAM_ERROR;
    return status;
  }
  if ((stream_generation != generation) || (usb_stream_status != USB_STREAM_CONNECTED))
  {
    depth_dropped++;
    return RAW2PCD_OK;
  }
  pending_depth_sequence = sequence;
  pending_depth_timestamp = timestamp_us;
  pending_depth_size = STREAM_POINTCLOUD_BYTES;
  pending_depth_type = STREAM_TYPE_POINTCLOUD;
  depth_pending = true;
  return RAW2PCD_OK;
}

static bool prepare_tof_packet(void)
{
  uint16_t size = pending_depth_size;
  uint8_t type = pending_depth_type;
  packet_header(depth_packet, type, size, pending_depth_sequence, pending_depth_timestamp);
  active_packet = depth_packet;
  active_length = STREAM_HEADER_SIZE + size;
  active_type = type;
  return true;
}

static void complete_tof_packet(void)
{
  depth_pending = false;
}

static bool start_pending_packet(bool prefer_imu)
{
  if(response_pending)
  {
    uint16_t length = get_u16(response_packet + 6U);
    active_packet = response_packet;
    active_length = STREAM_HEADER_SIZE + length + STREAM_CRC_SIZE;
    active_type = STREAM_TYPE_RESPONSE;
    response_pending = false;
    return true;
  }
  if(!stream_running)
    return false;
  if(prefer_imu && prepare_imu_packet())
  {
    active_packet = imu_packet;
    active_length = STREAM_HEADER_SIZE + STREAM_IMU_BYTES;
    active_type = STREAM_TYPE_IMU;
    return true;
  }
  if(depth_pending)
  {
    (void)prepare_tof_packet();
    return true;
  }
  if(prepare_imu_packet())
  {
    active_packet = imu_packet;
    active_length = STREAM_HEADER_SIZE + STREAM_IMU_BYTES;
    active_type = STREAM_TYPE_IMU;
    return true;
  }
  return false;
}

void usb_stream_process(void)
{
  static uint32_t seen_generation;
  static bool prefer_imu = true;
  uint32_t irq_state = __get_PRIMASK();
  __disable_irq();
  uint32_t generation = stream_generation;
  UX_SLAVE_CLASS_CDC_ACM *cdc = stream_cdc;
  if (seen_generation != generation)
  {
    imu_dropped += (uint32_t)(imu_head - imu_tail);
    imu_tail = imu_head;
    if (depth_pending)
      depth_dropped++;
    if ((active_packet != NULL) && (active_type == STREAM_TYPE_IMU))
      imu_dropped++;
    depth_pending = false;
    active_packet = NULL;
    control_length = 0U;
    response_pending = false;
    dfu_after_response = false;
    dfu_requested = false;
    seen_generation = generation;
  }
  __set_PRIMASK(irq_state);
  if ((cdc == NULL) || (usb_stream_status != USB_STREAM_CONNECTED))
    return;
  process_control(cdc, generation);
  if((stream_generation != generation) || (usb_stream_status != USB_STREAM_CONNECTED) || dfu_requested)
    return;

  if (active_packet == NULL)
  {
    if(!start_pending_packet(prefer_imu))
      return;
    if(active_type != STREAM_TYPE_RESPONSE)
    {
      uint32_t crc;
      if(!stream_crc(active_packet, active_length, &crc))
        return;
      put_u32(active_packet + active_length, crc);
      active_length += STREAM_CRC_SIZE;
    }
  }
  if(active_type != STREAM_TYPE_RESPONSE)
    prefer_imu = (active_type != STREAM_TYPE_IMU);
  active_generation = generation;

  ULONG actual_length = 0U;
  UINT state = ux_device_class_cdc_acm_write_run(cdc, active_packet, active_length, &actual_length);
  if (stream_generation != active_generation)
    return;
  if (state == UX_STATE_NEXT)
  {
    if ((cdc->ux_device_class_cdc_acm_write_status != UX_SUCCESS) || (actual_length != active_length))
    {
      usb_stream_error_code = (cdc->ux_device_class_cdc_acm_write_status != UX_SUCCESS) ?
                              cdc->ux_device_class_cdc_acm_write_status : STREAM_SHORT_WRITE_ERROR;
      usb_stream_status = USB_STREAM_ERROR;
      return;
    }
    if ((active_type == STREAM_TYPE_RAW) || (active_type == STREAM_TYPE_POINTCLOUD))
      complete_tof_packet();

    if(active_type == STREAM_TYPE_RESPONSE && dfu_after_response)
    {
      dfu_after_response = false;
      dfu_requested = true;
    }
    active_packet = NULL;
  }
  else if (state < UX_STATE_NEXT)
  {
    usb_stream_error_code = cdc->ux_device_class_cdc_acm_write_status;
    if (usb_stream_error_code == UX_SUCCESS)
      usb_stream_error_code = STREAM_SHORT_WRITE_ERROR;

    usb_stream_status = USB_STREAM_ERROR;
  }
}
