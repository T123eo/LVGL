#ifndef USER_UI_H
#define USER_UI_H

#include "ui.h"
#define WATER_HEAT_STEP        2.5f
#define WATER_COOL_STEP        0.3f
#define WATER_COOL_PERIOD      500
#define WATER_TEMP_MIN        25.0f
#define WATER_TEMP_MAX       100.0f
void Speed_add_anim(void);
void Speed_down_anim(void);
void turn_timer_cb(lv_timer_t * timer);
void turn_left_event(lv_event_t * e);
void turn_right_event(lv_event_t * e);
void Shift_Gear(lv_event_t * e);
void rpm_warning_cb(lv_timer_t * timer);
void Safe_warning_timer_cb(lv_timer_t * timer);
void Oil_Update(void);
void change_navigation_callback(lv_event_t *e);
void switch_auto_close_cb(lv_timer_t *timer);
void Set_All_Text_Color(lv_obj_t *parent, lv_color_t color);
void Theme_Apply(uint8_t day_mode);
void Water_Temp_Init(void);
void Water_Temp_Refresh(void);
#endif