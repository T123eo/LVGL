#include "user_ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>


#define RPM_HIGH_LIMIT    5000
#define RPM_WARNING_LIMIT 6000
#define RPM_MIN_ANGLE  2100
#define RPM_MAX_ANGLE  4500
#define RPM_MAX_VALUE  8000
#define RPM_NORMAL   0
#define RPM_HIGH     1
#define RPM_WARNING  2

static int16_t current_angle = 2050;   
static int16_t target_angle = 2050;    
static int current_speed = 0;          
static int target_speed = 0;  

static int current_rpm = 800;
static int target_rpm = 800;
static int16_t rpm_current_angle = 2100;
static int16_t rpm_target_angle = 2100;

//转向灯
static uint8_t left_turn = 0;
static uint8_t right_turn = 0;

static uint8_t rpm_state = RPM_NORMAL;

//安全闪烁状态
uint8_t handbrake_warning = 0;
uint8_t door_warning = 0;
uint8_t seatbelt_warning = 0;
static uint8_t warning_flag = 0;

int oil_volume = 5;
int16_t oil_current_angle = -480;
int16_t oil_target_angle = -480;
#define OIL_MAX 55
#define OIL_MIN_ANGLE (-480)
#define OIL_MAX_ANGLE 2600

#define NAVIGATION_NUM 5
static uint8_t navigation_index = 0;

float water_temperature = 28.3f;
/* 记录升温按钮是否被按住 */
bool water_button_pressed = false;
/* 自动降温定时器 */
lv_timer_t *water_temp_timer = NULL;

typedef struct
{
    const void *image;           // 导航图片
    const char *direction;       // 下一转向方向
    uint16_t distance_m;         // 剩余距离，单位：米
    uint16_t time_min;           // 预计时间，单位：分钟
} Navigation_Info_t;
static Navigation_Info_t navigation_list[NAVIGATION_NUM] =
{
    {
        &ui_img_line1_png,
        "直行",
        2500,
        5
    },
    {
        &ui_img_line2_png,
        "右转",
        800,
        2
    },
    {
        &ui_img_line3_png,
        "左转",
        1200,
        3
    },
    {
        &ui_img_line4_png,
        "左转掉头",
        500,
        1
    },
    {
        &ui_img_line5_png,
        "右转掉头",
        600,
        2
    }
};
static const void *navigation_image_list[NAVIGATION_NUM] =
{
    &ui_img_line1_png,
    &ui_img_line2_png,
    &ui_img_line3_png,
    &ui_img_line4_png,
    &ui_img_line5_png
};

void RPM_Update(int speed);
static int Speed_To_RPM(int speed);
// 动画执行函数
static void pointer_anim_cb(void * var, int32_t angle)
{
    lv_image_set_rotation(ui_pointer, angle);
    current_angle = angle;
    current_speed = (angle - 2050) / 10;
    char buf[20];
    sprintf(buf,"%d",current_speed);
    lv_label_set_text(ui_ActualSpeed,buf);
}

// 更新速度显示
static void speed_label_update(void)
{
    char buf[20];
    sprintf(buf,"%d",target_speed);
    lv_label_set_text(ui_TargetSpeed,buf);
}
// 增加速度
void Speed_add_anim(void)
{
    target_speed += 10;
    if(target_speed > 240)target_speed = 240;
    speed_label_update();
    target_angle = 2050 + target_speed * 10;
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, ui_pointer);
    lv_anim_set_values(&anim,current_angle,target_angle);
    lv_anim_set_duration(&anim,300);
    lv_anim_set_exec_cb(&anim,pointer_anim_cb);
    lv_anim_start(&anim);
    RPM_Update(Speed_To_RPM(target_speed));
}

// 减速
void Speed_down_anim(void)
{
    target_speed -= 10;
    if(target_speed < 0)target_speed = 0;
    speed_label_update();
    target_angle = 2050 + target_speed * 10;
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim,ui_pointer);
    lv_anim_set_values(&anim,current_angle,target_angle);
    lv_anim_set_duration(&anim,300);
    lv_anim_set_exec_cb(&anim,pointer_anim_cb);
    lv_anim_start(&anim);
    RPM_Update(Speed_To_RPM(target_speed));
}

static int RPM_To_Angle(int rpm)
{
    if(rpm < 0)
        rpm = 0;

    if(rpm > RPM_MAX_VALUE)
        rpm = RPM_MAX_VALUE;

    return RPM_MIN_ANGLE +
           rpm * (RPM_MAX_ANGLE - RPM_MIN_ANGLE) / RPM_MAX_VALUE;
}

static int Angle_To_RPM(int32_t angle)
{
    if(angle < RPM_MIN_ANGLE)
        angle = RPM_MIN_ANGLE;

    if(angle > RPM_MAX_ANGLE)
        angle = RPM_MAX_ANGLE;

    return (angle - RPM_MIN_ANGLE) *
           RPM_MAX_VALUE /
           (RPM_MAX_ANGLE - RPM_MIN_ANGLE);
}


static int Speed_To_RPM(int speed)
{
    int rpm;
    if(speed == 0)
    {
        rpm = 800;       //怠速
    }
    else
    {
        rpm = 800 + speed * 30;
    }

    if(rpm > 8000)
        rpm = 8000;

    return rpm;
}

static void rpm_pointer_anim_cb(void * var, int32_t angle)
{
    
    char buf[20];
    /* 更新指针角度 */
    lv_image_set_rotation(
        (lv_obj_t *)var,
        angle
    );
    rpm_current_angle = angle;
    /* 根据动画过程中的角度计算实时RPM */
    current_rpm = Angle_To_RPM(angle);
    snprintf(
        buf,
        sizeof(buf),
        "RPM=%d",
        current_rpm
    );
    lv_label_set_text(
        ui_Label7,
        buf
    );
}

void RPM_Update(int rpm)
{
    target_rpm = rpm;

     if(rpm < RPM_HIGH_LIMIT)
    {
        rpm_state = RPM_NORMAL;
        lv_obj_set_style_bg_opa(ui_Panel2,LV_OPA_TRANSP,0);
    }
    else if(rpm < RPM_WARNING_LIMIT)
    {
        rpm_state = RPM_HIGH;
        lv_obj_set_style_bg_color(ui_Panel2,lv_color_hex(0xff0000),0);
        lv_obj_set_style_bg_opa(ui_Panel2,100,0);
    }
    else
    {
        rpm_state = RPM_WARNING;
    }


    int scale = rpm * 3 / 100;
    rpm_target_angle = 2100 + scale * 10;


    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, ui_ponter1);
    lv_anim_set_values(&anim,rpm_current_angle,rpm_target_angle);
    lv_anim_set_duration(&anim,300);
    lv_anim_set_exec_cb(&anim,rpm_pointer_anim_cb);
    lv_anim_start(&anim);
}
//左转灯
void turn_left_event(lv_event_t * e)
{
    lv_obj_t * sw = lv_event_get_target(e);

    if(lv_obj_has_state(sw, LV_STATE_CHECKED))
    {
        left_turn = 1;
    }
    else
    {
        left_turn = 0;

        //关闭时显示暗灯
        lv_obj_clear_flag(
            ui_TurnLeftD,
            LV_OBJ_FLAG_HIDDEN
        );

        //隐藏亮灯
        lv_obj_add_flag(
            ui_TurnLeftL,
            LV_OBJ_FLAG_HIDDEN
        );
    }
}
//右转灯
void turn_right_event(lv_event_t * e)
{
    lv_obj_t * sw = lv_event_get_target(e);

    if(lv_obj_has_state(sw, LV_STATE_CHECKED))
    {
        right_turn = 1;
    }
    else
    {
        right_turn = 0;

        lv_obj_clear_flag(
            ui_TurnRightD,
            LV_OBJ_FLAG_HIDDEN
        );

        lv_obj_add_flag(
            ui_TurnRightL,
            LV_OBJ_FLAG_HIDDEN
        );
    }
}
//时间刷新
void turn_timer_cb(lv_timer_t * timer)
{
    static uint8_t flag = 0;

    flag = !flag;
    //左转
    if(left_turn)
    {
        if(flag)
        {
            //亮
            lv_obj_add_flag(
                ui_TurnLeftD,
                LV_OBJ_FLAG_HIDDEN
            );

            lv_obj_clear_flag(
                ui_TurnLeftL,
                LV_OBJ_FLAG_HIDDEN
            );
        }
        else
        {
            //灭
            lv_obj_clear_flag(
                ui_TurnLeftD,
                LV_OBJ_FLAG_HIDDEN
            );

            lv_obj_add_flag(
                ui_TurnLeftL,
                LV_OBJ_FLAG_HIDDEN
            );
        }
    }


    //右转
    if(right_turn)
    {
        if(flag)
        {
            lv_obj_add_flag(
                ui_TurnRightD,
                LV_OBJ_FLAG_HIDDEN
            );

            lv_obj_clear_flag(
                ui_TurnRightL,
                LV_OBJ_FLAG_HIDDEN
            );
        }
        else
        {
            lv_obj_clear_flag(
                ui_TurnRightD,
                LV_OBJ_FLAG_HIDDEN
            );

            lv_obj_add_flag(
                ui_TurnRightL,
                LV_OBJ_FLAG_HIDDEN
            );
        }
    }
}

//透明度切换
void Set_Background_Visible(lv_obj_t * obj, uint8_t visible)
{
    if(visible)
    {
        lv_obj_set_style_bg_opa(obj,255,0);
    }
    else
    {
        lv_obj_set_style_bg_opa(obj,0,0);
    }
}

void Safe_warning_timer_cb(lv_timer_t * timer)
{
    warning_flag = !warning_flag;
    if(handbrake_warning)
    {
        if(warning_flag)
            lv_obj_set_style_bg_opa(ui_handbrake,255,0);
        else
            lv_obj_set_style_bg_opa(ui_handbrake,0,0);
    }
    else
    {
        lv_obj_set_style_bg_opa(ui_handbrake,0,0);
    }
    if(door_warning)
    {
        if(warning_flag)
            lv_obj_set_style_bg_opa(ui_door,255,0);
        else
            lv_obj_set_style_bg_opa(ui_door,0,0);
    }
    else
    {
        lv_obj_set_style_bg_opa(ui_door,0,0);
    }
    if(seatbelt_warning)
    {
        if(warning_flag)
            lv_obj_set_style_bg_opa(ui_seatbelt,255,0);
        else
            lv_obj_set_style_bg_opa(ui_seatbelt,0,0);
    }
    else
    {
        lv_obj_set_style_bg_opa(ui_seatbelt,0,0);
    }
}

//挂档
void Shift_Gear(lv_event_t * e)
{
    lv_obj_t * dropdown = lv_event_get_target(e);
    uint16_t selected = lv_dropdown_get_selected(dropdown);

    lv_obj_set_style_text_color(ui_gearP,lv_color_hex(0xffffff),LV_PART_MAIN);
    lv_obj_set_style_text_color(ui_gearR,lv_color_hex(0xffffff),LV_PART_MAIN);
    lv_obj_set_style_text_color(ui_gearN,lv_color_hex(0xffffff),LV_PART_MAIN);
    lv_obj_set_style_text_color(ui_gearD,lv_color_hex(0xffffff),LV_PART_MAIN);
    lv_obj_set_style_text_color(ui_gearS,lv_color_hex(0xffffff),LV_PART_MAIN);
    lv_obj_set_style_text_color(ui_gearM,lv_color_hex(0xffffff),LV_PART_MAIN);
   
    switch(selected)
    {
        case 0:
            lv_obj_set_style_text_color(ui_gearP,lv_color_hex(0x00ffff),LV_PART_MAIN);
            break;
        case 1:
            lv_obj_set_style_text_color(ui_gearN,lv_color_hex(0x00ffff),LV_PART_MAIN);
            break;
        case 2:
            lv_obj_set_style_text_color(ui_gearR,lv_color_hex(0x00ffff),LV_PART_MAIN);
            break;
        case 3:
            lv_obj_set_style_text_color(ui_gearD,lv_color_hex(0x00ffff),LV_PART_MAIN);
            break;
        case 4:
            lv_obj_set_style_text_color(ui_gearS,lv_color_hex(0x00ffff),LV_PART_MAIN);
            break;
        case 5:
            lv_obj_set_style_text_color(ui_gearM,lv_color_hex(0x00ffff),LV_PART_MAIN);
            break;
        case 6:Set_Background_Visible(ui_farLED,1);break;
        case 7:Set_Background_Visible(ui_farLED,0);break;
        case 8:Set_Background_Visible(ui_recentLED,1);break;
        case 9:Set_Background_Visible(ui_recentLED,0);break;
        case 10:Set_Background_Visible(ui_fogLED,1);break;
        case 11:Set_Background_Visible(ui_fogLED,0);break;

        case 12:handbrake_warning=1;break;
        case 13:handbrake_warning=0;lv_obj_set_style_bg_opa(ui_handbrake,0,0);break;
        case 14:door_warning=1;break;
        case 15:door_warning=0;lv_obj_set_style_bg_opa(ui_door,0,0);break;
        case 16:seatbelt_warning=1;break;
        case 17:seatbelt_warning=0;lv_obj_set_style_bg_opa(ui_seatbelt,0,0);break;
    }
}
//rpm警告
void rpm_warning_cb(lv_timer_t * timer)
{
    static uint8_t flag = 0;
    if(rpm_state != RPM_WARNING)
    {
        return;
    }
    if(flag)
    {
        lv_obj_set_style_bg_opa(ui_Panel2,100,0);
    }
    else
    {
        lv_obj_set_style_bg_opa(ui_Panel2,0,0);
    }
    flag=!flag;
}

static void oil_pointer_anim_cb(void * var, int32_t angle)
{
    lv_image_set_rotation((lv_obj_t *)var,angle);
    oil_current_angle = angle;
}
static void Oil_Pointer_Anim(int target_angle)
{
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim,ui_needle);
    lv_anim_set_values(&anim,oil_current_angle,target_angle);
    lv_anim_set_time(&anim,800);
    lv_anim_set_path_cb(&anim,lv_anim_path_ease_out);
    lv_anim_set_exec_cb(&anim,oil_pointer_anim_cb);
    lv_anim_start(&anim);
    oil_target_angle = target_angle;
}
void Oil_Update(void)
{
    char buf[30];
    int angle;
    int level;
    sprintf(buf,"剩余油量:%dL",oil_volume);
    lv_label_set_text(ui_oildata,buf);
    level=oil_volume/5;
    if(level<1)level=1;
    if(level>11)level=11;
    angle = OIL_MIN_ANGLE +(level-1) *(OIL_MAX_ANGLE-OIL_MIN_ANGLE)/10;
    Oil_Pointer_Anim(angle);
}

static void navigation_refresh(void)
{
    char buf[128];

    uint8_t current_index = navigation_index;
    uint8_t next_index = (navigation_index + 1) % NAVIGATION_NUM;
    Navigation_Info_t *current =
        &navigation_list[current_index];
    Navigation_Info_t *next =
        &navigation_list[next_index];
    lv_image_set_src(
        ui_straight,
        current->image
    );
    snprintf(
        buf,
        sizeof(buf),
        "剩余距离:%u.%u km\n"
        "预计时间:%u min\n"
        "下一方向:%s",
        current->distance_m / 1000,
        (current->distance_m % 1000) / 100,
        current->time_min,
        next->direction
    );

    lv_label_set_text(ui_NavigationLabel, buf);

    /* 调试输出 */
/*printf(
        "current=%s, next=%s, current_index=%d, next_index=%d\n",
        current->direction,
        next->direction,
        current_index,
        next_index
    );*/   
}


void change_navigation_callback(lv_event_t *e)
{
    if(lv_event_get_code(e) != LV_EVENT_CLICKED)
    {
        return;
    }
    navigation_index++;
    if(navigation_index >= NAVIGATION_NUM)
    {
        navigation_index = 0;
    }
    navigation_refresh();
}

void switch_auto_close_cb(lv_timer_t *timer)
{
    lv_obj_t *sw = lv_timer_get_user_data(timer);

    if(sw != NULL)
    {
        lv_obj_remove_state(sw, LV_STATE_CHECKED);
    }

    lv_timer_delete(timer);
}

void Set_All_Text_Color(lv_obj_t *parent, lv_color_t color)
{
    uint32_t child_count;
    uint32_t i;

    if(parent == NULL)
    {
        return;
    }

    /* 修改当前对象的文字颜色 */
    lv_obj_set_style_text_color(
        parent,
        color,
        LV_PART_MAIN
    );

    /* 继续修改所有子对象 */
    child_count = lv_obj_get_child_count(parent);

    for(i = 0; i < child_count; i++)
    {
        lv_obj_t *child = lv_obj_get_child(parent, i);

        Set_All_Text_Color(child, color);
    }
}
void Theme_Apply(uint8_t day_mode)
{
    if(day_mode)
    {
        /* 日间模式：白色背景 */
        lv_obj_set_style_bg_color(
            ui_Screen4,
            lv_color_hex(0xFFFFFF),
            LV_PART_MAIN
        );

        lv_obj_set_style_bg_opa(
            ui_Screen4,
            LV_OPA_COVER,
            LV_PART_MAIN
        );

        /* 所有文字变成黑色 */
        Set_All_Text_Color(
            ui_Screen4,
            lv_color_hex(0x000000)
        );
    }
    else
    {
        /* 夜间模式：黑色背景 */
        lv_obj_set_style_bg_color(
            ui_Screen4,
            lv_color_hex(0x000000),
            LV_PART_MAIN
        );

        lv_obj_set_style_bg_opa(
            ui_Screen4,
            LV_OPA_COVER,
            LV_PART_MAIN
        );

        /* 所有文字恢复白色 */
        Set_All_Text_Color(
            ui_Screen4,
            lv_color_hex(0xFFFFFF)
        );
    }
}



void Water_Temp_Refresh(void)
{
    char buf[32];
    snprintf(
        buf,
        sizeof(buf),
        "当前水温:%.1f",
        water_temperature
    );
    lv_label_set_text(ui_TempDate, buf);
    lv_bar_set_value(
        ui_WaterBar,
        (int32_t)(water_temperature * 10.0f),
        LV_ANIM_ON
    );
}

static void Water_Temp_Cool_Timer_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    /*
     * 只有按键没有被按住时才降温
     */
    if(!water_button_pressed &&
       water_temperature > WATER_TEMP_MIN)
    {
        water_temperature -= WATER_COOL_STEP;

        if(water_temperature < WATER_TEMP_MIN)
        {
            water_temperature = WATER_TEMP_MIN;
        }

        Water_Temp_Refresh();
    }
}
void Water_Temp_Init(void)
{
    water_temperature = 28.3f;
    water_button_pressed = false;

    /* 扩大10倍，以支持0.1℃精度 */
    lv_bar_set_range(ui_WaterBar, 0, 1000);

    Water_Temp_Refresh();

    if(water_temp_timer == NULL)
    {
        water_temp_timer = lv_timer_create(
            Water_Temp_Cool_Timer_cb,
            WATER_COOL_PERIOD,
            NULL
        );
    }
}