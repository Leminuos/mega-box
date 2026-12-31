#pragma once

#include <stdbool.h>
#include <stdint.h>

#define MEDIA_TEXT_MAX_LEN   96   /**< Độ dài tối đa của tên bài, nghệ sĩ và album, byte */

/**
 * @brief Trạng thái phát, giá trị theo trường state trong MEDIA của docs/protocol.md
 */
typedef enum {
    MEDIA_NONE,          /**< Không có bài */
    MEDIA_PLAYING,       /**< Đang phát */
    MEDIA_PAUSED,        /**< Tạm dừng */
    MEDIA_STATE_COUNT,   /**< Số trạng thái */
} media_state_t;

/**
 * @brief Lệnh điều khiển nhạc, giá trị theo trường command trong MEDIA_COMMAND của docs/protocol.md
 */
typedef enum {
    MEDIA_COMMAND_PLAY = 1,       /**< Phát */
    MEDIA_COMMAND_PAUSE = 2,      /**< Tạm dừng */
    MEDIA_COMMAND_NEXT = 3,       /**< Bài tiếp theo */
    MEDIA_COMMAND_PREVIOUS = 4,   /**< Bài trước */
} media_command_t;

/**
 * @brief Bài đang phát trên PC
 */
typedef struct {
    media_state_t state;                   /**< Trạng thái phát, MEDIA_NONE thì bỏ qua các trường khác */
    bool can_previous;                     /**< Lùi bài được */
    bool can_next;                         /**< Chuyển bài được */
    char title[MEDIA_TEXT_MAX_LEN + 1];    /**< Tên bài, rỗng nếu không biết */
    char artist[MEDIA_TEXT_MAX_LEN + 1];   /**< Nghệ sĩ, rỗng nếu không biết */
    char album[MEDIA_TEXT_MAX_LEN + 1];    /**< Album, rỗng nếu không biết */
} media_t;

/**
 * @brief Lưu bài đang phát vừa nhận. Gọi được từ mọi task.
 *
 * @param[in] media  Bài đang phát
 */
void media_set(const media_t *media);

/**
 * @brief Bỏ bài đang có, dùng khi mất kết nối. Gọi được từ mọi task.
 */
void media_clear(void);

/**
 * @brief Lấy bài đang phát. Gọi được từ mọi task.
 *
 * @param[out] out_media  Bản nhận gần nhất, state là MEDIA_NONE khi chưa nhận được
 */
void media_get(media_t *out_media);

/**
 * @brief Lấy số đếm tăng lên mỗi khi bài đang phát thay đổi. Gọi được từ mọi task.
 *
 * @return Số đếm, khác lần trước thì cần đọc lại
 */
uint32_t media_get_revision(void);
