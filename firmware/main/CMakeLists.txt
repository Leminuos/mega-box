set(SOURCES
    "main.c"
    "boards/es3c28p/board.c"
    "core/battery.c"
    "core/sound.c"
    "core/sys_info.c"
    "core/usb_cdc.c"
    "ui/fonts/manrope_12_bold.c"
    "ui/fonts/manrope_26_extrabold.c"
    "ui/splash.c"
    "ui/status_bar.c"
    "ui/ui.c"
)

file(GLOB ICON_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/ui/icons/icon_*.c)
list(APPEND SOURCES ${ICON_SOURCES})

set(INCLUDE_DIRS ".")

idf_component_register(
    SRCS ${SOURCES}
    INCLUDE_DIRS ${INCLUDE_DIRS}
    EMBED_FILES "assets/sounds/startup.wav"
)
