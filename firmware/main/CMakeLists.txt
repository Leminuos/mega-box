set(SOURCES "main.c" "core/sys_info.c" "core/usb_cdc.c")

set(INCLUDE_DIRS ".")

idf_component_register(
    SRCS ${SOURCES}
    INCLUDE_DIRS ${INCLUDE_DIRS}
)
