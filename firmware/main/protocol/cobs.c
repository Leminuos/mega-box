#include "protocol/cobs.h"

#include <stdbool.h>
#include <string.h>

#define MAX_COUNT   0xFF   /**< Byte đếm của đoạn dài nhất, sau đoạn này không có byte 00 */

size_t cobs_encode(const uint8_t *data, size_t len, uint8_t *out)
{
    size_t count_pos = 0;
    size_t pos = 1;
    uint8_t count = 1;

    for (size_t i = 0; i < len; i++) {
        if (data[i] != 0) {
            out[pos++] = data[i];
            count++;
        }

        const bool is_last = i + 1 == len;
        if (data[i] == 0 || (count == MAX_COUNT && !is_last)) {
            out[count_pos] = count;
            count_pos = pos++;
            count = 1;
        }
    }

    out[count_pos] = count;
    return pos;
}

size_t cobs_decode(uint8_t *data, size_t len)
{
    size_t read = 0;
    size_t write = 0;

    while (read < len) {
        const uint8_t count = data[read++];
        if (count == 0 || count - 1U > len - read) return 0;

        // Vị trí ghi luôn đứng trước vị trí đọc nên không đè lên phần chưa giải mã
        memmove(&data[write], &data[read], count - 1);
        write += count - 1;
        read += count - 1;

        if (count != MAX_COUNT && read < len) {
            data[write++] = 0;
        }
    }

    return write;
}
