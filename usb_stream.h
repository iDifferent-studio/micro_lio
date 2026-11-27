#ifndef USB_STREAM_H
#define USB_STREAM_H

#include "ux_api.h"
#include "raw2pcd.h"
#include <stdbool.h>
#include <stdint.h>

typedef enum
{
  USB_STREAM_MODE_RAW = 0,
  USB_STREAM_MODE_POINTCLOUD = 1
} usb_stream_mode_t;

/* CDC byte stream, protocol v1; all multibyte values are little-endian.
 * Header: magic "MLIO"(0x4D 0x4C 0x49 0x4F) (4), version (1), type (1), payload bytes (u16),
 * sequence (u32), timestamp_ms (u32), IMU drops (u32), ToF drops (u32).
 * Type 1: accel XYZ and gyro XYZ as six signed 16-bit raw values (current
 * sensor full scales: +/-2 g and +/-2000 dps), followed by SFLP game-rotation
 * quaternion X, Y, Z, W as four little-endian IEEE-754 float32 values.
 * IMU vectors are rotated from the chip axes to the ToF axes by yaw -90 degrees:
 * output XYZ = input (Y, -X, Z), with -INT16_MIN saturated to INT16_MAX.
 * The quaternion is adjusted assuming the SFLP rotation maps IMU axes into its
 * world reference; physical axis and quaternion conventions need verification.
 * The measurement origin remains at the IMU. This changes Type 1 coordinate
 * semantics without changing its layout or protocol version.
 * Type 2: complete 14842-byte VL53L9 raw frame (54 x 42).
 * Type 3: 18144 bytes, 54 x 42 row-major points, each int16 x, int16 y, uint16 z in mm,
 * followed by uint16 raw amplitude. z == 0 marks an invalid point.
 * Amplitude is not normalized confidence or reflectance. Coordinates follow
 * the sensor pixel axes; physical mounting orientation must be verified.
 * Packets have no checksum trailer; use the payload length and sequence number
 * to frame and detect missing packets.
 * IMU timestamp_ms is the MCU tick of an approximately paired gyro DRDY
 * interrupt; accel, gyro, and quaternion in one packet share this time. DRDY
 * and FIFO records have no shared sequence number, so startup races, missed
 * edges and SFLP latency can shift the pairing by one or more sample periods.
 * A timestamp queue overflow or missing interrupt timeout stops processing;
 * imu_timestamp_status identifies these errors in the debugger. ToF timestamp_ms
 * is HAL_GetTick at SYNC trigger, not exposure or USB transmission time.
 * Both timestamps have 1 ms resolution and wrap modulo 2^32.
 * Sequences and drop counters also wrap modulo 2^32.
 * Validate length when resynchronizing after a partial packet.
 * The ToF counter tracks dropped raw/pointcloud frames. ToF sequence is shared
 * across both ToF types; IMU sequence is independent. A busy or disconnected USB drops new frames.
 * Trigger opportunities skipped while ToF processing is busy are not counted.
 * Host control: magic "MLIO", then one address byte. Address 0x82 writes the
 * ToF mode register and requires one value byte: 0x00 for pointcloud (default),
 * 0x01 for raw. Commands are in the 0xA0-0xFF address range; 0xAF has no
 * value byte and requests the system USB DFU bootloader. Unsupported addresses
 * and mode values set usb_stream_control_error_code without changing mode.
 * A partial register write waits for its value until received or disconnected.
 * Raw mode triggers at up to 30 Hz; pointcloud at up to 15 Hz. IMU packets
 * continue in both modes. There is no
 * command acknowledgement. RDP level 0 and a boot configuration accepting the
 * EMPTY flag are required. The request disconnects USB and resets the MCU.
 * EMPTY survives system reset; a power cycle may be needed after programming to
 * return to the application. Keep SWD available for recovery.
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
bool usb_stream_take_dfu_request(void);
void usb_stream_imu(uint32_t timestamp_ms, const int16_t acc[3], const int16_t gyro[3], const float quaternion[4]);
raw2pcd_status_t usb_stream_raw(uint32_t timestamp_ms, const uint8_t *frame, uint16_t size);
raw2pcd_status_t usb_stream_pointcloud(uint32_t timestamp_ms, const uint8_t *frame, uint16_t size);
void usb_stream_process(void);

#endif
