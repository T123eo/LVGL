#include "lvgl/lvgl.h"
#include "lvgl/demos/lv_demos.h"
#include "lvgl/examples/widgets/lv_example_widgets.h"
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include "ui/ui.h"
#include "ui/user_ui.h"
#include "ui/ui_timer.h"
static const char * getenv_default(const char * name, const char * dflt)
{
    return getenv(name) ?: dflt;
}

#if LV_USE_LINUX_FBDEV
static void lv_linux_disp_init(void)
{
    const char * device = getenv_default("LV_LINUX_FBDEV_DEVICE", "/dev/fb0");
    lv_display_t * disp = lv_linux_fbdev_create();

    lv_linux_fbdev_set_file(disp, device);
}
#elif LV_USE_LINUX_DRM
static void lv_linux_disp_init(void)
{
    const char * device = getenv_default("LV_LINUX_DRM_CARD", "/dev/dri/card0");
    lv_display_t * disp = lv_linux_drm_create();

    lv_linux_drm_set_file(disp, device, -1);
}
#elif LV_USE_SDL
static void lv_linux_disp_init(void)
{
    const int width  = atoi(getenv("LV_SDL_VIDEO_WIDTH") ?: "800");
    const int height = atoi(getenv("LV_SDL_VIDEO_HEIGHT") ?: "480");

    lv_sdl_window_create(width, height);
}
#else
#error Unsupported configuration
#endif

int main(void)
{
  
    lv_init();
    lv_linux_disp_init();
   lv_indev_t * touch_screen = lv_evdev_create(LV_INDEV_TYPE_POINTER, "/dev/input/event0");
    if(touch_screen == NULL) {
        fprintf(stderr, "Failed to initialize touch screen input device\n");
        return -1;
    }
    lv_evdev_set_calibration(touch_screen, 0, 0, 1024, 600); 


#if LV_USE_SDL
    lv_sdl_mouse_create();     
    lv_sdl_keyboard_create();  
    lv_sdl_mousewheel_create();
#endif

    
    ui_init();
    Time_Init();
    lv_dropdown_set_symbol(ui_ShiftGear, NULL);
    lv_obj_add_flag(ui_TurnLeftL,LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_TurnRightL,LV_OBJ_FLAG_HIDDEN);
    lv_timer_create(turn_timer_cb,500,NULL);
    lv_timer_create(rpm_warning_cb,400,NULL);
    lv_timer_create(Safe_warning_timer_cb,500,NULL);
    Time_Update();
    Water_Temp_Init();
    /*Handle LVGL tasks*/
    while(1)
    {
        lv_timer_handler(); 
        usleep(5000);
    }
    return 0;
}
