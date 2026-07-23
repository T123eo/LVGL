#include "user_video.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

static int video_pipe[2];
static pid_t video_pid=-1;
static FILE *video_cmd=NULL;
extern char **environ;
void video_start(void)
{

    if(video_pid>0)return;
    if(pipe(video_pipe)==-1)
    {
        perror("pipe");
        return;
    }
    video_pid=fork();
    if(video_pid==0)
    {
        close(video_pipe[1]);
        /*将读端绑定到标准输入*/
        dup2(video_pipe[0],STDIN_FILENO);
        close(video_pipe[0]);
        char *argv[]={"mplayer","-slave","-quiet","-geometry","300:0","-zoom","-x","400","-y","260",
                    "2.avi", NULL};
        execve("/usr/bin/mplayer",argv,environ);
        perror("execve");
        exit(1);
    }
    else
    {
        close(video_pipe[0]);
        /*
            写端转换为FILE*
            方便发送字符串
        */
        video_cmd=fdopen(video_pipe[1],"w");
    }
}
void video_set_volume(int volume)
{
    if(video_cmd==NULL)
    {
        return;
    }
    fprintf(
        video_cmd,
        "volume %d 1\n",
        volume
    );
    fflush(video_cmd);
    //printf("send mplayer: volume %d\n",volume);
}
void video_stop(void)
{
    if(video_cmd)
    {
        fprintf(
            video_cmd,
            "quit\n"
        );
        fflush(video_cmd);
    }
    if(video_pid>0)
    {
        waitpid(video_pid,NULL,0);
        video_pid=-1;
    }
    if(video_cmd)
    {
        fclose(video_cmd);
        video_cmd=NULL;
    }
}
/*void Volume_Slider_Callback(lv_event_t *e)
{
    lv_obj_t *slider = lv_event_get_target(e);
    int value = lv_slider_get_value(slider);
    video_set_volume(value);
}*/