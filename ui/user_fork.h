#ifndef __USER_FORK_H
#define __USER_FORK_H
#include "lvgl/lvgl.h"
/*
 * 按键回调：
 * 创建子进程并执行另一个可执行程序
 */
void Open_Other_App_Callback(lv_event_t *e);

#endif /* __USER_FORK_H */