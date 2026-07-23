#include "ui.h"
#include "user_ui.h"
#include "user_video.h"
#include "user_music.h"
#include"user_fork.h"
static int pointer_angle = 2050;
float TRIPdata = 0;
size_t ODOdate=0;
extern int oil_volume;
static uint8_t music_state = 0;
static uint8_t music_running = 0;
extern bool water_button_pressed ;
extern float water_temperature;


void Speed_add(lv_event_t * e)
{
    Speed_add_anim();
}

void slow_down(lv_event_t * e)
{
    Speed_down_anim();
}

void Turn_Left_cb(lv_event_t * e)
{
    turn_left_event(e);
}

void Turn_Right_cb(lv_event_t * e)
{
    turn_right_event(e);
}

void Shift_Gear_callback(lv_event_t * e)
{
    Shift_Gear(e);
}

void Video_show_callback(lv_event_t * e)
{
    video_start();
}

void slider_callback(lv_event_t * e)
{
    lv_obj_t *slider = lv_event_get_target(e);
    int value = lv_slider_get_value(slider);
    video_set_volume(value);
    music_set_volume(value);
}

void video_stop_callback(lv_event_t * e)
{
    video_stop();
}

void TRIP_Clear(lv_event_t * e)
{
     TRIPdata = 0;
    lv_label_set_text(ui_TRIPdata,"0.00Km");
}

void Add_Oil_callback(lv_event_t * e)
{
    oil_volume+=5;
    if(oil_volume>55)oil_volume=55;
    Oil_Update();
}

void TRIP_add_callback(lv_event_t * e)
{
    char buf[30];
    TRIPdata += 10;
    sprintf(buf,"%.2fKm",TRIPdata);
    lv_label_set_text(ui_TRIPdata,buf);
    ODOdate+=10;
    sprintf(buf,"%ldKm",ODOdate);
    lv_label_set_text(ui_ODOdata,buf);
}

void Oil_consume_cb(lv_event_t * e)
{
    oil_volume-=5;
    if(oil_volume<5)oil_volume=5;
    Oil_Update();
}

void Dropdown2_callback(lv_event_t * e)
{
    lv_obj_t * dropdown = lv_event_get_target(e);

    uint16_t id = lv_dropdown_get_selected(dropdown);


    switch(id)
    {
        case 0:     // clear 恢复所有胎压

            lv_label_set_text(ui_Leftup,"240Kpa");
            lv_label_set_text(ui_Rightup,"240Kpa");
            lv_label_set_text(ui_Leftdown,"240Kpa");
            lv_label_set_text(ui_Rightdown,"240Kpa");


            //恢复白色
            lv_obj_set_style_text_color(
                ui_Leftup,
                lv_color_hex(0xffffff),
                0
            );

            lv_obj_set_style_text_color(
                ui_Rightup,
                lv_color_hex(0xffffff),
                0
            );

            lv_obj_set_style_text_color(
                ui_Leftdown,
                lv_color_hex(0xffffff),
                0
            );

            lv_obj_set_style_text_color(
                ui_Rightdown,
                lv_color_hex(0xffffff),
                0
            );

            break;


        case 1:     // LU

            lv_label_set_text(
                ui_Leftup,
                "180Kpa"
            );

            lv_obj_set_style_text_color(
                ui_Leftup,
                lv_color_hex(0xff0000),
                0
            );

            break;


        case 2:     // LD

            lv_label_set_text(
                ui_Leftdown,
                "180Kpa"
            );

            lv_obj_set_style_text_color(
                ui_Leftdown,
                lv_color_hex(0xff0000),
                0
            );

            break;


        case 3:     // RU

            lv_label_set_text(
                ui_Rightup,
                "180Kpa"
            );

            lv_obj_set_style_text_color(
                ui_Rightup,
                lv_color_hex(0xff0000),
                0
            );

            break;


        case 4:     // RD

            lv_label_set_text(
                ui_Rightdown,
                "180Kpa"
            );

            lv_obj_set_style_text_color(
                ui_Rightdown,
                lv_color_hex(0xff0000),
                0
            );

            break;
    }
}
void Music_play_callback(lv_event_t * e)
{
    music_stop();
    music_running=0;
    music_state=0;
}

void music_change_callback(lv_event_t * e)
{
    lv_label_set_text(ui_Name,music_get_name());
    if(music_running == 0)
    {
        music_start();
        music_running = 1;
        music_state = 1;
    }
    else
    {
        music_pause();
        music_state = !music_state;
    }
    if(!music_state)
    {
        lv_imagebutton_set_src(
            ui_start,
            LV_IMAGEBUTTON_STATE_RELEASED,
            NULL,
            &ui_img_next_png,
            NULL
        );
        lv_imagebutton_set_src(
            ui_start,
            LV_IMAGEBUTTON_STATE_PRESSED,
            NULL,
            &ui_img_next_png,
            NULL
        );
    }
    else
    {
        //显示播放图标
        lv_imagebutton_set_src(
            ui_start,
            LV_IMAGEBUTTON_STATE_RELEASED,
            NULL,
            &ui_img_st1_png,
            NULL
        );
        lv_imagebutton_set_src(
            ui_start,
            LV_IMAGEBUTTON_STATE_PRESSED,
            NULL,
            &ui_img_st1_png,
            NULL
        );
    }
}

void music_last_cb(lv_event_t * e)
{
    music_last();
    lv_label_set_text(ui_Name,music_get_name());
    music_state=1;
}

void music_next_cb(lv_event_t * e)
{
    music_next();
    lv_label_set_text(ui_Name,music_get_name());
    music_state=1;
}
void change_navigation_mode(lv_event_t * e)
{
    change_navigation_callback(e);
}

void Theme_Switch_callback(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED)
    {
        return;
    }
    lv_obj_t *sw = lv_event_get_target(e);
    if(lv_obj_has_state(sw, LV_STATE_CHECKED))
    {
        lv_label_set_text(ui_subjectmode, "夜间模式");
        Theme_Apply(1);
    }
    else
    {
        lv_label_set_text(ui_subjectmode, "日间模式");
        Theme_Apply(0);
    }
}

void Time_Mode_Switch_callback(lv_event_t * e)
{
        if(lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED)
    {
        return;
    }

    lv_obj_t *sw = lv_event_get_target(e);

    if(lv_obj_has_state(sw, LV_STATE_CHECKED))
    {
        lv_label_set_text(ui_timemode, "24小时制");
    }
    else
    {
        lv_label_set_text(ui_timemode, "12小时制");
    }
}

void Drive_Assist_Switch_callback(lv_event_t * e)
{
        if(lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED)
    {
        return;
    }

    lv_obj_t *sw = lv_event_get_target(e);

    if(lv_obj_has_state(sw, LV_STATE_CHECKED))
    {
        lv_label_set_text(ui_drivemode, "开");
    }
    else
    {
        lv_label_set_text(ui_drivemode, "关");
    }
}

void Check_System_Switch_callback(lv_event_t * e)
{
        if(lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED)
    {
        return;
    }

    lv_obj_t *sw = lv_event_get_target(e);

    if(lv_obj_has_state(sw, LV_STATE_CHECKED))
    {
        lv_timer_create(
            switch_auto_close_cb,
            2000,
            sw
        );
    }
}

void Factory_Reset_Switch_callback(lv_event_t * e)
{
        if(lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED)
    {
        return;
    }

    lv_obj_t *sw = lv_event_get_target(e);

    if(lv_obj_has_state(sw, LV_STATE_CHECKED))
    {
        lv_timer_create(
            switch_auto_close_cb,
            2000,
            sw
        );
    }
}

void Water_Temp_Add_callback(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);

    switch(code)
    {
        /* 按键刚刚按下，暂停自动降温 */
        case LV_EVENT_PRESSED:
            water_button_pressed = true;
            break;

        /* 长按后持续升温 */
        case LV_EVENT_LONG_PRESSED_REPEAT:
            water_temperature += WATER_HEAT_STEP;

            if(water_temperature > WATER_TEMP_MAX)
            {
                water_temperature = WATER_TEMP_MAX;
            }

            Water_Temp_Refresh();
            break;

        /* 松开按键，恢复自动降温 */
        case LV_EVENT_RELEASED:
        case LV_EVENT_PRESS_LOST:
            water_button_pressed = false;
            break;

        default:
            break;
    }
}

void create_operation(lv_event_t * e)
{
	Open_Other_App_Callback(e);
}
