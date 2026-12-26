set(SOURCES
    "main.c"
    "boards/es3c28p/board.c"
    "core/sys_info.c"
    "core/usb_cdc.c"
)

set(INCLUDE_DIRS ".")

idf_component_register(
    SRCS ${SOURCES}
    INCLUDE_DIRS ${INCLUDE_DIRS}
)
