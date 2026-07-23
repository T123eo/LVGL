#include<stdio.h>
#include<stdlib.h>
#include<fcntl.h>
#include<unistd.h>
#include <linux/input.h>
#include<sys/mman.h>
#define TOUCH_PATH "/dev/input/event0"

void get_pos(int*x,int*y)
{
    struct input_event ev;
    int fd=open(TOUCH_PATH,O_RDONLY);
    if(fd==-1)
    {
        perror("Error");
        exit(EXIT_FAILURE);
    }
    else
    {
    while (1)
    {
        int reval=read(fd,&ev,sizeof(ev));
        if(reval!=sizeof(ev))
        {
            perror("read error");
            break;
        }
        if(ev.type==EV_ABS)
        {
            switch (ev.code)
            {
            case ABS_X:
                *x=ev.value*800/1024.0f;
                break;
                
            case ABS_Y:
                *y=ev.value*480/600.0f;
                break;
            default:
                break;
            }
        }
        if(ev.type==EV_KEY)
        {
            if(ev.code==BTN_TOUCH)
            {
                break;
            }
        }
        }

    }
}
