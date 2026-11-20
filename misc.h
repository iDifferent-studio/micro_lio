#ifndef MISC_H
#define MISC_H

#include <stdint.h>

uint16_t misc_get_u16(const uint8_t *data);
void misc_put_u16(uint8_t *data, uint16_t value);
void misc_put_u32(uint8_t *data, uint32_t value);

#endif
