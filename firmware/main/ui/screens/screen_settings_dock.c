#include "ui/screens/screen_list.h"

#include "ui/settings_page.h"

lv_obj_t *screen_settings_dock_create(void)
{
    return settings_page_create("Biểu tượng trên dock");
}
