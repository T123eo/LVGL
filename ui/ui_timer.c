#include "ui_timer.h"
#include <time.h>
#include <stdio.h>
#include "lvgl.h"
//你的SquareLine生成的时间标签
extern lv_obj_t * ui_uiTime;
//更新时间
void Time_Update(void)
{
    time_t now;
    struct tm *timeinfo;
    char buf[20];
    //获取系统时间
    time(&now);
    //转换为本地时间
    timeinfo = localtime(&now);
    sprintf(buf,"时间:%02d:%02d:%02d",
        timeinfo->tm_hour,
        timeinfo->tm_min,
        timeinfo->tm_sec);
    lv_label_set_text(ui_uiTime,buf);
}

//LVGL定时器回调
static void Time_Timer_Callback(lv_timer_t * timer)
{
    Time_Update();
}

//时间模块初始化
void Time_Init(void)
{
    lv_timer_create(Time_Timer_Callback,1000,NULL);
}