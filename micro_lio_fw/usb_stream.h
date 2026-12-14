#ifndef USB_STREAM_H
#define USB_STREAM_H

#include "ux_api.h"
#include "raw2pcd.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum
{
  USB_STREAM_MODE_RAW = 0,
  USB_STREAM_MODE_POINTCLOUD = 1
} usb_stream_mode_t;

/* CDC byte stream, protocol v2; all multibyte values are little-endian.
 * Header: magic "MLIO"(0x4D 0x4C 0x49 0x4F) (4), version (1), type (1), payload bytes (u16),
 * sequence (u32), timestamp_us (u32), IMU drops (u32), ToF drops (u32).
 * Type 1: accel XYZ and gyro XYZ as six signed 16-bit raw values (current
 * sensor full scales: +/-2 g and +/-2000 dps), followed by SFLP game-rotation
 * quaternion X, Y, Z, W as four little-endian IEEE-754 float32 values.
 * IMU vectors are rotated from the chip axes to the ToF axes by yaw -90 degrees:
 * output XYZ = input (Y, -X, Z), with -INT16_MIN saturated to INT16_MAX.
 * The quaternion is adjusted assuming the SFLP rotation maps IMU axes into its
 * world reference; physical axis and quaternion conventions need verification.
 * The measurement origin remains at the IMU.
 * Type 2: complete 14842-byte VL53L9 raw frame (54 x 42).
 * Type 3: 18144 bytes, 54 x 42 row-major points, each int16 x, int16 y, uint16 z in mm,
 * followed by uint16 raw amplitude. z == 0 marks an invalid point.
 * Amplitude is not normalized confidence or reflectance. Coordinates follow
 * the sensor pixel axes; physical mounting orientation must be verified.
 * Every packet ends with a CRC-32/ISO-HDLC of the header and payload.
 * Type 4 is a command response: address, status, argument (one byte each;
 * argument is zero for commands). A successful read of register 0x83 returns
 * six float32 values for argument 0, or 2332 calibration bytes for argument 1.
 * The six extrinsic values are translation XYZ in metres then roll, pitch, yaw
 * in radians (Rz * Ry * Rx), describing the output IMU frame in the ToF RX
 * optical-axis frame. The translation is the IMU origin expressed in that frame.
 * IMU timestamp_us is the TIM2 count of an approximately paired gyro DRDY
 * interrupt; accel, gyro, and quaternion in one packet share this time. DRDY
 * and FIFO records have no shared sequence number, so startup races, missed
 * edges and SFLP latency can shift the pairing by one or more sample periods.
 * A timestamp queue overflow or missing interrupt timeout stops processing;
 * imu_timestamp_status identifies these errors in the debugger. ToF timestamp_us
 * is the IMU interrupt timestamp used to schedule SYNC plus half the configured
 * exposure time. This approximates the exposure midpoint and is not measured.
 * Both timestamps have 1 us resolution and wrap modulo 2^32.
 * Sequences and drop counters also wrap modulo 2^32.
 * Validate length when resynchronizing after a partial packet.
 * The ToF counter tracks dropped raw/pointcloud frames. ToF sequence is shared
 * across both ToF types; IMU sequence is independent. A busy or disconnected USB drops new frames.
 * Raw frames are also dropped if the packet buffer is busy when DMA starts.
 * Trigger opportunities skipped while ToF processing is busy are not counted.
 * Host message: "MLIO", version 2, address, argument for addresses below 0xA0,
 * then CRC-32/ISO-HDLC of the preceding bytes (u32). 0x82 writes the ToF mode
 * (0 pointcloud, 1 raw), 0x83 with argument 0 reads extrinsics, argument 1 reads
 * calibration, 0xA0 starts,
 * 0xA1 stops and 0xAF requests DFU. Addresses 0xA0 and above have no argument.
 * Status 0 means accepted, 1 means invalid argument/command.
 * Invalid CRC commands are ignored. Output starts stopped on each connection.
 * A DFU response acknowledges acceptance, not successful entry. RDP level 0 and a boot configuration accepting the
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

/* Call once after USBX system and device initialization, before enabling USB. */
UINT usb_stream_init(void);
void usb_stream_activate(void *instance);
void usb_stream_deactivate(void *instance);
usb_stream_mode_t usb_stream_get_mode(void);
bool usb_stream_take_dfu_request(void);
bool usb_stream_is_running(void);
uint32_t usb_stream_generation(void);
int usb_stream_set_calibration(const uint8_t *data, size_t size);
int usb_stream_crc_selftest(void);
void usb_stream_imu(uint32_t timestamp_us, const int16_t acc[3], const int16_t gyro[3], const float quaternion[4]);
/* Keep the reserved raw payload until DMA and frame acknowledgement finish,
 * even if the stream stops or disconnects. Release it after submit or cancellation.
 * If reservation fails, read elsewhere and count the frame with raw_drop.
 */
uint8_t *usb_stream_raw_reserve(void);
void usb_stream_raw_release(void);
void usb_stream_raw_drop(void);
raw2pcd_status_t usb_stream_raw(uint32_t timestamp_us, uint16_t size);
raw2pcd_status_t usb_stream_pointcloud(uint32_t timestamp_us, const uint8_t *frame, uint16_t size);
void usb_stream_process(void);

#endif
