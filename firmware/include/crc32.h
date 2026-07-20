#pragma once
#include <stddef.h>
#include <stdint.h>
uint32_t crc32_begin(void);
uint32_t crc32_update(uint32_t state, const void *data, size_t length);
uint32_t crc32_finish(uint32_t state);
uint32_t crc32_compute(const void *data, size_t length);
