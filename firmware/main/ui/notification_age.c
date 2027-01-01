#include "ui/notification_age.h"

#include <stdio.h>
#include <time.h>

#define S_PER_MINUTE   60
#define S_PER_HOUR     (60 * S_PER_MINUTE)
#define S_PER_DAY      (24 * S_PER_HOUR)

void notification_age_format(uint32_t utc_s, char *out_text)
{
    const uint32_t now_s = time(NULL);
    const uint32_t age_s = now_s > utc_s ? now_s - utc_s : 0;   // Đồng hồ trên box có thể chậm hơn PC

    if (age_s < S_PER_MINUTE) {
        snprintf(out_text, NOTIFICATION_AGE_SIZE, "Vừa xong");
    } else if (age_s < S_PER_HOUR) {
        snprintf(out_text, NOTIFICATION_AGE_SIZE, "%u phút", (unsigned)(age_s / S_PER_MINUTE));
    } else if (age_s < S_PER_DAY) {
        snprintf(out_text, NOTIFICATION_AGE_SIZE, "%u giờ", (unsigned)(age_s / S_PER_HOUR));
    } else {
        snprintf(out_text, NOTIFICATION_AGE_SIZE, "%u ngày", (unsigned)(age_s / S_PER_DAY));
    }
}

uint32_t notification_age_get_minute(void)
{
    return time(NULL) / S_PER_MINUTE;
}
