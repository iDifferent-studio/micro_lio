#include "main.h"
#include "misc.h"
#include "usb_stream.h"
#include "ux_device_class_cdc_acm.h"
#include <stdbool.h>
#include <string.h>

#define STREAM_HEADER_SIZE 24U
#define STREAM_IMU_BYTES 28U
#define STREAM_RAW_BYTES RAW2PCD_FRAME_SIZE
#define STREAM_POINTCLOUD_BYTES RAW2PCD_OUTPUT_SIZE
#define STREAM_TOF_PAYLOAD_CAPACITY ((STREAM_RAW_BYTES > STREAM_POINTCLOUD_BYTES) ? STREAM_RAW_BYTES : STREAM_POINTCLOUD_BYTES)
#define STREAM_CONTROL_READ_SIZE 64U
#define STREAM_IMU_QUEUE_SIZE 64U
#define STREAM_TYPE_IMU 1U
#define STREAM_TYPE_RAW 2U
#define STREAM_TYPE_POINTCLOUD 3U
#define STREAM_CONTROL_TOF_MODE_REGISTER 0x82U
#define STREAM_CONTROL_TOF_MODE_POINTCLOUD 0x00U
#define STREAM_CONTROL_TOF_MODE_RAW 0x01U
#define STREAM_CONTROL_ENTER_DFU 0xAFU
#define STREAM_SHORT_WRITE_ERROR 0xFFFFFFFFUL
#define STREAM_TOF_FORMAT_ERROR 0xFFFFFFFEUL
#define STREAM_CONTROL_ERROR 0xFFFFFFFDU

_Static_assert(sizeof(float) == sizeof(uint32_t), "IMU quaternion requires 32-bit float");

typedef struct
{
  uint32_t sequence;
  uint32_t timestamp_ms;
  int16_t acc[3];
  int16_t gyro[3];
  float quaternion[4];
} stream_imu_t;

typedef enum
{
  CONTROL_WAIT_MAGIC,
  CONTROL_WAIT_ADDRESS,
  CONTROL_WAIT_TOF_MODE
} control_state_t;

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
static uint8_t imu_packet[STREAM_HEADER_SIZE + STREAM_IMU_BYTES];
static uint8_t depth_packet[STREAM_HEADER_SIZE + STREAM_TOF_PAYLOAD_CAPACITY];
static bool depth_pending;
static uint32_t pending_depth_sequence;
static uint32_t pending_depth_timestamp;
static uint16_t pending_depth_size;
static uint8_t pending_depth_type;
static uint8_t *active_packet;
static ULONG active_length;
static uint8_t active_type;
static uint32_t active_generation;
static uint8_t control_read_buffer[STREAM_CONTROL_READ_SIZE];
static uint8_t control_magic_index;
static control_state_t control_state;
static bool dfu_requested;

static void packet_header(uint8_t *packet, uint8_t type, uint16_t length,
                          uint32_t sequence, uint32_t timestamp_ms)
{
  packet[0] = 'M';
  packet[1] = 'L';
  packet[2] = 'I';
  packet[3] = 'O';
  packet[4] = 1U;
  packet[5] = type;
  put_u16(packet + 6U, length);
  put_u32(packet + 8U, sequence);
  put_u32(packet + 12U, timestamp_ms);
  put_u32(packet + 16U, imu_dropped);
  put_u32(packet + 20U, depth_dropped);
}

void usb_stream_activate(void *instance)
{
  UX_SLAVE_CLASS_CDC_ACM *cdc = (UX_SLAVE_CLASS_CDC_ACM *)instance;
  cdc->ux_device_class_cdc_acm_write_state = UX_STATE_RESET;
  cdc->ux_device_class_cdc_acm_read_state = UX_STATE_RESET;
  stream_generation++;
  stream_cdc = cdc;
  control_magic_index = 0U;
  control_state = CONTROL_WAIT_MAGIC;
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
    usb_stream_status = USB_STREAM_DISCONNECTED;
  }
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

static void accept_tof_mode(uint8_t value)
{
  if(value == STREAM_CONTROL_TOF_MODE_RAW)
  {
    usb_stream_mode = USB_STREAM_MODE_RAW;
    usb_stream_control_error_code = 0U;
  }
  else if(value == STREAM_CONTROL_TOF_MODE_POINTCLOUD)
  {
    usb_stream_mode = USB_STREAM_MODE_POINTCLOUD;
    usb_stream_control_error_code = 0U;
  }
  else
    usb_stream_control_error_code = STREAM_CONTROL_ERROR;
}

static void consume_control_bytes(const uint8_t *data, ULONG length)
{
  static const uint8_t magic[4] = { 'M', 'L', 'I', 'O' };
  for(ULONG i = 0U; i < length; i++)
  {
    uint8_t byte = data[i];
    if(control_state == CONTROL_WAIT_TOF_MODE)
    {
      accept_tof_mode(byte);
      control_state = CONTROL_WAIT_MAGIC;
    }
    else if(control_state == CONTROL_WAIT_ADDRESS)
    {
      if(byte == STREAM_CONTROL_TOF_MODE_REGISTER)
        control_state = CONTROL_WAIT_TOF_MODE;
      else
      {
        control_state = CONTROL_WAIT_MAGIC;
        if(byte == STREAM_CONTROL_ENTER_DFU)
        {
          dfu_requested = true;
          usb_stream_control_error_code = 0U;
          return;
        }
        usb_stream_control_error_code = STREAM_CONTROL_ERROR;
        control_magic_index = (byte == magic[0]) ? 1U : 0U;
      }
    }
    else if(byte == magic[control_magic_index])
    {
      control_magic_index++;
      if(control_magic_index == sizeof(magic))
      {
        control_magic_index = 0U;
        control_state = CONTROL_WAIT_ADDRESS;
      }
    }
    else
      control_magic_index = (byte == magic[0]) ? 1U : 0U;
  }
}

static void process_control(UX_SLAVE_CLASS_CDC_ACM *cdc)
{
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
    consume_control_bytes(control_read_buffer, actual_length);
  }
  else if(state < UX_STATE_NEXT)
  {
    usb_stream_control_error_code = (cdc->ux_device_class_cdc_acm_read_status != UX_SUCCESS) ?
                                    cdc->ux_device_class_cdc_acm_read_status : STREAM_CONTROL_ERROR;
    cdc->ux_device_class_cdc_acm_read_state = UX_STATE_RESET;
  }
}

void usb_stream_imu(uint32_t timestamp_ms, const int16_t acc[3], const int16_t gyro[3], const float quaternion[4])
{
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
  sample->timestamp_ms = timestamp_ms;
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
  packet_header(imu_packet, STREAM_TYPE_IMU, STREAM_IMU_BYTES, sample.sequence, sample.timestamp_ms);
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

static raw2pcd_status_t submit_tof(uint32_t timestamp_ms, const uint8_t *payload, uint16_t size, uint8_t type)
{
  uint32_t sequence = depth_sequence++;
  if((payload == NULL) || (size == 0U) || (size > STREAM_TOF_PAYLOAD_CAPACITY))
  {
    depth_dropped++;
    usb_stream_error_code = STREAM_TOF_FORMAT_ERROR;
    usb_stream_status = USB_STREAM_ERROR;
    return RAW2PCD_INVALID_ARGUMENT;
  }
  if ((usb_stream_status != USB_STREAM_CONNECTED) || depth_pending)
  {
    depth_dropped++;
    return RAW2PCD_OK;
  }
  (void)memcpy(depth_packet + STREAM_HEADER_SIZE, payload, size);
  pending_depth_sequence = sequence;
  pending_depth_timestamp = timestamp_ms;
  pending_depth_size = size;
  pending_depth_type = type;
  depth_pending = true;
  return RAW2PCD_OK;
}

raw2pcd_status_t usb_stream_raw(uint32_t timestamp_ms, const uint8_t *frame, uint16_t size)
{
  if(size != STREAM_RAW_BYTES)
    return submit_tof(timestamp_ms, NULL, size, STREAM_TYPE_RAW);
  return submit_tof(timestamp_ms, frame, size, STREAM_TYPE_RAW);
}

raw2pcd_status_t usb_stream_pointcloud(uint32_t timestamp_ms, const uint8_t *frame, uint16_t size)
{
  uint32_t sequence = depth_sequence++;
  if ((size != RAW2PCD_FRAME_SIZE) || (frame == NULL))
  {
    depth_dropped++;
    usb_stream_error_code = STREAM_TOF_FORMAT_ERROR;
    usb_stream_status = USB_STREAM_ERROR;
    return RAW2PCD_INVALID_ARGUMENT;
  }
  if ((usb_stream_status != USB_STREAM_CONNECTED) || depth_pending)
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
  pending_depth_timestamp = timestamp_ms;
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
  if(prefer_imu && prepare_imu_packet())
  {
    active_packet = imu_packet;
    active_length = sizeof(imu_packet);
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
    active_length = sizeof(imu_packet);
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
    seen_generation = generation;
  }
  __set_PRIMASK(irq_state);
  if ((cdc == NULL) || (usb_stream_status != USB_STREAM_CONNECTED))
    return;
  process_control(cdc);
  if((usb_stream_status != USB_STREAM_CONNECTED) || dfu_requested)
    return;

  if (active_packet == NULL)
  {
    if(!start_pending_packet(prefer_imu))
      return;
  }
  prefer_imu = (active_type != STREAM_TYPE_IMU);
  active_generation = generation;
}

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
