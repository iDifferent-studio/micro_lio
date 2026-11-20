#ifndef USB_STREAM_H
#define USB_STREAM_H

#include "ux_api.h"
#include "raw2pcd.h"
#include <stdint.h>

typedef enum
{
  USB_STREAM_MODE_RAW = 0,
  USB_STREAM_MODE_POINTCLOUD = 1
} usb_stream_mode_t;

/* CDC byte stream, protocol v1; all multibyte values are little-endian.
 * Header: magic "MLIO" (4), version (1), type (1), payload bytes (u16),
 * sequence (u32), timestamp_ms (u32), IMU drops (u32), ToF drops (u32).
 * Type 1: seven signed 16-bit raw values: temperature, gyro XYZ, accel XYZ.
 * Type 2: complete 14842-byte VL53L9 raw frame (54 x 42).
 * Type 3: 18144 bytes, 54 x 42 row-major points, each int16 x, int16 y, uint16 z in mm,
 * followed by uint16 raw amplitude. z == 0 marks an invalid point.
 * Amplitude is not normalized confidence or reflectance. Coordinates follow
 * the sensor pixel axes; physical mounting orientation must be verified.
 * Packets have no checksum trailer; use the payload length and sequence number
 * to frame and detect missing packets.
 * Timestamp is HAL_GetTick at IMU interrupt or ToF SYNC trigger, not exposure
 * or USB transmission time. Sequences and drop counters wrap modulo 2^32.
 * Validate length when resynchronizing after a partial packet.
 * The ToF counter tracks dropped raw/pointcloud frames. ToF sequence is shared
 * across both ToF types; IMU sequence is independent. A busy or disconnected USB drops new frames.
 * Trigger opportunities skipped while ToF processing is busy are not counted.
 * Host mode command: five bytes "MLIO" followed by 0x82 for raw mode or 0x83
 * for pointcloud mode. Raw mode triggers at up to 30 Hz; pointcloud at up to
 * 15 Hz. IMU packets continue in both modes.
 */
typedef enum
{
  USB_STREAM_DISCONNECTED,
  USB_STREAM_CONNECTED,
  USB_STREAM_ERROR
} usb_stream_status_t;

extern volatile usb_stream_status_t usb_stream_status;
extern volatile uint32_t usb_stream_error_code;
extern volatile usb_stream_mode_t usb_stream_mode;
extern volatile uint32_t usb_stream_control_error_code;

void usb_stream_activate(void *instance);
void usb_stream_deactivate(void *instance);
usb_stream_mode_t usb_stream_get_mode(void);
void usb_stream_imu(uint32_t timestamp_ms, const int16_t values[7]);
raw2pcd_status_t usb_stream_raw(uint32_t timestamp_ms, const uint8_t *frame, uint16_t size);
raw2pcd_status_t usb_stream_pointcloud(uint32_t timestamp_ms, const uint8_t *frame, uint16_t size);
void usb_stream_process(void);

#endif
