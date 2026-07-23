#ifndef __USER_MUSIC_H
#define __USER_MUSIC_H


//开始播放音乐
void music_start(void);
//暂停/继续播放
void music_pause(void);
//设置音量
void music_set_volume(int volume);
//停止播放
void music_stop(void);

char *music_get_name(void);
void music_last(void);
void music_next(void);

#endif