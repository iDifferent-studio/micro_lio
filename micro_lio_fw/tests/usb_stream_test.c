#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define MAIN_H
#define MX_CRC_H
#define UX_API_H
#define UX_DEVICE_CLASS_CDC_ACM_H
#define UX_STATE_RESET 0U
#define UX_STATE_NEXT 2U
#define UX_SUCCESS 0U
typedef unsigned int UINT;
typedef unsigned long ULONG;
typedef struct {
  UINT ux_device_class_cdc_acm_write_state, ux_device_class_cdc_acm_read_state;
  UINT ux_device_class_cdc_acm_write_status, ux_device_class_cdc_acm_read_status;
} UX_SLAVE_CLASS_CDC_ACM;
static uint32_t __get_PRIMASK(void) { return 0; }
static void __disable_irq(void) {}
static void __set_PRIMASK(uint32_t x) { (void)x; }
static void __DMB(void) {}
#define HAL_OK 0
static bool hold_write, fail_crc;
static int mx_crc_gethandle(void) { return 0; }
static uint32_t sw_crc(const uint8_t *p, size_t n) {
  uint32_t x = 0xffffffffU;
  while (n--) {
    x ^= *p++;
    for (unsigned i = 0; i < 8; i++) x = (x >> 1) ^ (0xedb88320U & (0U - (x & 1U)));
  }
  return x ^ 0xffffffffU;
}
static int HAL_CRC_Calculate(int handle, const uint8_t *p, uint32_t n, uint32_t *out) {
  (void)handle;
  if (fail_crc) return 1;
  *out = sw_crc(p, n) ^ 0xffffffffU; return HAL_OK;
}
static uint8_t input[1024], output[32][20000];
static size_t input_size, output_count, output_sizes[32];
static UINT ux_device_class_cdc_acm_read_run(UX_SLAVE_CLASS_CDC_ACM *cdc, uint8_t *buf, ULONG n, ULONG *actual) {
  (void)cdc;
  if (!input_size) return 3;
  size_t take = input_size < n ? input_size : n;
  memcpy(buf, input, take); memmove(input, input + take, input_size - take); input_size -= take;
  *actual = (ULONG)take; return UX_STATE_NEXT;
}
static UINT ux_device_class_cdc_acm_write_run(UX_SLAVE_CLASS_CDC_ACM *cdc, uint8_t *buf, ULONG n, ULONG *actual) {
  (void)cdc;
  if (hold_write) return 3;
  assert(output_count < 32 && n <= sizeof(output[0]));
  memcpy(output[output_count], buf, n); output_sizes[output_count++] = n;
  *actual = n; return UX_STATE_NEXT;
}
#include "usb_stream.c"
raw2pcd_status_t raw2pcd_convert(const uint8_t *frame, size_t size, uint8_t *out, size_t outsize) {
  (void)frame; (void)size; memset(out, 0, outsize); return RAW2PCD_OK;
}
static void enqueue(const uint8_t *p, size_t n) {
  assert(input_size + n <= sizeof(input)); memcpy(input + input_size, p, n); input_size += n;
}
static size_t cmd(uint8_t *p, uint8_t c, uint8_t a) {
  memcpy(p, "MLIO", 4); p[4] = 2; p[5] = c;
  size_t n = 6;
  if (c < 0xa0) p[n++] = a;
  put_u32(p + n, sw_crc(p, n));
  return n + 4;
}
static void pump(unsigned n) { while (n--) usb_stream_process(); }
static void check_packet(size_t i, uint8_t type, uint8_t command, uint8_t status) {
  uint8_t *p = output[i]; size_t n = output_sizes[i];
  assert(n >= 28 && p[4] == 2 && p[5] == type && n == (size_t)get_u16(p + 6) + 28);
  uint32_t c = (uint32_t)p[n-4] | (uint32_t)p[n-3] << 8 | (uint32_t)p[n-2] << 16 | (uint32_t)p[n-1] << 24;
  assert(c == sw_crc(p, n - 4));
  if (type == 4) assert(p[24] == command && p[25] == status);
}
int main(void) {
  uint8_t cal[RAW2PCD_CALIB_SIZE], cmds[44];
  static const struct {
    uint8_t address, argument;
    uint8_t crc[4];
  } vectors[] = {
    {0x82, 0x00, {0x24, 0x5d, 0x8f, 0x5c}},
    {0x82, 0x01, {0xb2, 0x6d, 0x88, 0x2b}},
    {0x83, 0x01, {0xf3, 0x5c, 0x93, 0x32}},
    {0xa0, 0x00, {0x79, 0x11, 0x3d, 0xe6}},
    {0xa1, 0x00, {0xef, 0x21, 0x3a, 0x91}},
    {0xaf, 0x00, {0xe8, 0x0c, 0x82, 0x76}},
  };
  for (size_t i = 0; i < sizeof(vectors) / sizeof(vectors[0]); i++) {
    size_t size = cmd(cmds, vectors[i].address, vectors[i].argument);
    assert(size == (vectors[i].address < 0xa0 ? 11U : 10U));
    assert(memcmp(cmds + size - 4, vectors[i].crc, 4) == 0);
  }
  for (size_t i = 0; i < sizeof(cal); i++) cal[i] = (uint8_t)i;
  assert(sw_crc((const uint8_t *)"123456789", 9) == 0xcbf43926U);
  assert(usb_stream_crc_selftest() == 0 && usb_stream_set_calibration(cal, sizeof(cal)) == 0);
  UX_SLAVE_CLASS_CDC_ACM cdc = {0};
  usb_stream_activate(&cdc); pump(1);
  assert(!usb_stream_is_running());
  cmd(cmds, 0x83, 0x01);
  enqueue(cmds, 5); pump(3); assert(output_count == 0);
  enqueue(cmds + 5, 6); pump(3);
  assert(output_count == 1); check_packet(0, 4, 0x83, 0);
  assert(output[0][26] == 1);
  assert(output_sizes[0] == 2363 && memcmp(output[0] + 27, cal, sizeof(cal)) == 0);
  size_t n = cmd(cmds, 0x82, 1);
  n += cmd(cmds + n, 0xa0, 0);
  n += cmd(cmds + n, 0x82, 0);
  n += cmd(cmds + n, 0xa1, 0);
  enqueue(cmds, n); pump(12);
  assert(output_count == 5 && !usb_stream_is_running());
  check_packet(1, 4, 0x82, 0); check_packet(2, 4, 0xa0, 0);
  check_packet(3, 4, 0x82, 0); check_packet(4, 4, 0xa1, 0);
  assert(usb_stream_get_mode() == USB_STREAM_MODE_POINTCLOUD);
  n = cmd(cmds, 0xa0, 0); cmds[6] ^= 1; enqueue(cmds, n);
  n = cmd(cmds, 0xa0, 0); enqueue(cmds, n); pump(8);
  assert(output_count == 6 && usb_stream_is_running()); check_packet(5, 4, 0xa0, 0);
  int16_t v[3] = {1, 2, 3}; float q[4] = {0, 0, 0, 1};
  hold_write = true; usb_stream_imu(5, v, v, q); pump(1);
  usb_stream_imu(6, v, v, q);
  n = cmd(cmds, 0xa1, 0); enqueue(cmds, n); pump(2);
  assert(!usb_stream_is_running()); hold_write = false; pump(6);
  assert(output_count == 8); check_packet(6, 1, 0, 0); check_packet(7, 4, 0xa1, 0);
  n = cmd(cmds, 0xaf, 0); enqueue(cmds, n); hold_write = true; pump(3);
  assert(!usb_stream_take_dfu_request()); hold_write = false; pump(1);
  assert(usb_stream_take_dfu_request()); check_packet(8, 4, 0xaf, 0);
  n = cmd(cmds, 0xa0, 0); enqueue(cmds, n); pump(3); assert(usb_stream_is_running());
  usb_stream_deactivate(&cdc); assert(!usb_stream_is_running());
  usb_stream_activate(&cdc); pump(2); assert(!usb_stream_is_running());
  n = cmd(cmds, 0xa0, 0); enqueue(cmds, 4); pump(2);
  enqueue(cmds + 4, n - 4); pump(3);
  size_t first_raw_packet = output_count;
  static uint8_t raw[RAW2PCD_FRAME_SIZE];
  memset(raw, 0x5a, sizeof(raw));
  assert(usb_stream_raw(42, raw, sizeof(raw)) == RAW2PCD_OK);
  hold_write = true; pump(2);
  n = cmd(cmds, 0xa1, 0); enqueue(cmds, n); pump(2);
  hold_write = false; pump(4);
  assert(output_count == first_raw_packet + 2);
  check_packet(first_raw_packet, 2, 0, 0);
  assert(memcmp(output[first_raw_packet] + 24, raw, sizeof(raw)) == 0);
  check_packet(first_raw_packet + 1, 4, 0xa1, 0);
  n = cmd(cmds, 0x83, 0); enqueue(cmds, n); pump(3);
  check_packet(output_count - 1, 4, 0x83, 1);
  assert(output_sizes[output_count - 1] == 31);
  n = cmd(cmds, 0xa2, 0); enqueue(cmds, n); pump(3);
  check_packet(output_count - 1, 4, 0xa2, 1);
  fail_crc = true;
  n = cmd(cmds, 0xa0, 0); enqueue(cmds, n); pump(1);
  assert(usb_stream_status == USB_STREAM_ERROR && !usb_stream_is_running());
  puts("USB protocol tests passed");
  return 0;
}
