#include "crc32.h"

uint32_t crc32_begin(void)
{
    return 0xFFFFFFFFu;
}

uint32_t crc32_update(uint32_t state, const void *data, size_t length)
{
    const uint8_t *bytes = (const uint8_t *)data;
    for (size_t i = 0u; i < length; ++i) {
        state ^= bytes[i];
        for (uint8_t bit = 0u; bit < 8u; ++bit) {
            const uint32_t mask = 0u - (state & 1u);
            state = (state >> 1u) ^ (0xEDB88320u & mask);
        }
    }
    return state;
}

uint32_t crc32_finish(uint32_t state)
{
    return state ^ 0xFFFFFFFFu;
}

uint32_t crc32_compute(const void *data, size_t length)
{
    return crc32_finish(crc32_update(crc32_begin(), data, length));
}
