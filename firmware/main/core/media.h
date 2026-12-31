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
 * @brief Kiểu lặp, giá trị theo trường repeat trong MEDIA của docs/protocol.md
 */
typedef enum {
    MEDIA_REPEAT_OFF,     /**< Không lặp */
    MEDIA_REPEAT_LIST,    /**< Lặp danh sách */
    MEDIA_REPEAT_SONG,    /**< Lặp một bài */
    MEDIA_REPEAT_COUNT,   /**< Số kiểu lặp */
} media_repeat_t;

/**
 * @brief Lệnh điều khiển nhạc, giá trị theo trường command trong MEDIA_COMMAND của docs/protocol.md
 */
typedef enum {
    MEDIA_COMMAND_PLAY = 1,       /**< Phát */
    MEDIA_COMMAND_PAUSE = 2,      /**< Tạm dừng */
    MEDIA_COMMAND_NEXT = 3,       /**< Bài tiếp theo */
    MEDIA_COMMAND_PREVIOUS = 4,   /**< Bài trước */
    MEDIA_COMMAND_SEEK = 5,       /**< Tua, giá trị là vị trí mới, giây */
    MEDIA_COMMAND_SHUFFLE = 6,    /**< Trộn bài, giá trị 0: tắt, 1: bật */
    MEDIA_COMMAND_REPEAT = 7,     /**< Đổi kiểu lặp, giá trị là media_repeat_t */
} media_command_t;

/**
 * @brief Bài đang phát trên PC
 */
typedef struct {
    media_state_t state;                   /**< Trạng thái phát, MEDIA_NONE thì bỏ qua các trường khác */
    bool can_previous;                     /**< Lùi bài được */
    bool can_next;                         /**< Chuyển bài được */
    bool can_seek;                         /**< Tua được */
    bool can_shuffle;                      /**< Đổi trộn bài được */
    bool can_repeat;                       /**< Đổi kiểu lặp được */
    bool is_shuffled;                      /**< Đang trộn bài */
    media_repeat_t repeat;                 /**< Kiểu lặp */
    uint32_t position_s;                   /**< Vị trí đang phát, giây */
    uint32_t duration_s;                   /**< Độ dài bài, giây. 0 nếu không biết */
    uint32_t cover_id;                     /**< Mã ảnh bìa, xem media_cover.h. 0 nếu không có */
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
 * @brief Đổi vị trí đang phát mà không chờ app, dùng khi người dùng vừa tua. Gọi được từ mọi task.
 *
 * @param[in] position_s  Vị trí mới, giây
 */
void media_set_position(uint32_t position_s);

/**
 * @brief Lấy bài đang phát, vị trí được tự đếm tiếp từ lần nhận gần nhất. Gọi được từ mọi task.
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
