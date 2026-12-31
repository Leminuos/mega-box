#include "ui/song_time.h"

#include <stdio.h>

#define S_PER_MIN    60
#define S_PER_HOUR   3600

void song_time_format(uint32_t seconds, char *out_text)
{
    const unsigned hours = seconds / S_PER_HOUR;
    const unsigned minutes = seconds % S_PER_HOUR / S_PER_MIN;
    const unsigned rest = seconds % S_PER_MIN;
    if (hours > 0) {
        snprintf(out_text, SONG_TIME_SIZE, "%u:%02u:%02u", hours, minutes, rest);
    } else {
        snprintf(out_text, SONG_TIME_SIZE, "%u:%02u", minutes, rest);
    }
}
