set(SOURCES
    "main.c"
    "boards/es3c28p/board.c"
    "core/battery.c"
    "core/clock.c"
    "core/macro_icons.c"
    "core/macro_keys.c"
    "core/media.c"
    "core/media_cover.c"
    "core/notifications.c"
    "core/pc_stats.c"
    "core/pc_volume.c"
    "core/settings.c"
    "core/sound.c"
    "core/sys_info.c"
    "core/usb_cdc.c"
    "core/weather.c"
    "protocol/cobs.c"
    "protocol/frame.c"
    "protocol/link.c"
    "protocol/transfer.c"
    "ui/auto_dim.c"
    "ui/clock_text.c"
    "ui/dock.c"
    "ui/history_chart.c"
    "ui/key.c"
    "ui/logo.c"
    "ui/mirror.c"
    "ui/monitor_cpu.c"
    "ui/monitor_gpu.c"
    "ui/monitor_memory.c"
    "ui/monitor_network.c"
    "ui/monitor_overview.c"
    "ui/monitor_parts.c"
    "ui/notification_age.c"
    "ui/page_dots.c"
    "ui/quick_panel.c"
    "ui/remote.c"
    "ui/screens.c"
    "ui/settings_page.c"
    "ui/song_time.c"
    "ui/splash.c"
    "ui/status_bar.c"
    "ui/swipe_hint.c"
    "ui/toast.c"
    "ui/touch_sound.c"
    "ui/ui.c"
    "ui/weather_card.c"
    "ui/widgets.c"
)

file(GLOB ICON_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/ui/icons/icon_*.c)
file(GLOB SCREEN_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/ui/screens/screen_*.c)
list(APPEND SOURCES ${ICON_SOURCES} ${SCREEN_SOURCES})

if(CONFIG_MEGA_BOX_FONT_MANROPE)
    file(GLOB FONT_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/ui/fonts/manrope_*.c)
    list(APPEND SOURCES ${FONT_SOURCES})
endif()

set(INCLUDE_DIRS ".")

idf_component_register(
    SRCS ${SOURCES}
    INCLUDE_DIRS ${INCLUDE_DIRS}
    EMBED_FILES
        "assets/sounds/chime_ting.wav"
        "assets/sounds/chime_tap.wav"
        "assets/sounds/startup.wav"
        "assets/sounds/touch.wav"
)
