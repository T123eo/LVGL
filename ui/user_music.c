#include "user_music.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>


static int music_pipe[2];
static pid_t music_pid=-1;
static FILE *music_cmd=NULL;

extern char **environ;
static int music_index=0;
#define MUSIC_NUM 3
char *music_path[MUSIC_NUM]=
{
    "music/1.mp3",
    "music/2.mp3",
    "music/3.mp3"
};
char *music_list[MUSIC_NUM]=
{
    "1.MP3",
    "2.MP3",
    "3.MP3"
};

void music_start(void)
{
    if(music_pid>0)
        return;


    if(pipe(music_pipe)==-1)
    {
        perror("pipe");
        return;
    }


    music_pid=fork();


    if(music_pid==0)
    {
        close(music_pipe[1]);


        // mplayer标准输入连接pipe
        dup2(
            music_pipe[0],
            STDIN_FILENO
        );


        close(music_pipe[0]);
        char *argv[]=
        {
            "mplayer",
            "-slave",
            "-quiet",
            "music/1.mp3",
            NULL
        };
        execve(
            "/usr/bin/mplayer",
            argv,
            environ
        );
        perror("execve");

        exit(1);
    }
    else
    {
        close(music_pipe[0]);


        music_cmd=
        fdopen(
            music_pipe[1],
            "w"
        );
    }
}

void music_pause(void)
{
    if(music_cmd)
    {
        fprintf(
            music_cmd,
            "pause\n"
        );

        fflush(music_cmd);
    }
}

void music_set_volume(int volume)
{
    if(music_cmd)
    {
        fprintf(
            music_cmd,
            "volume %d 1\n",
            volume
        );

        fflush(music_cmd);
    }
}

void music_stop(void)
{
    if(music_cmd)
    {
        fprintf(
            music_cmd,
            "quit\n"
        );

        fflush(music_cmd);
    }


    if(music_pid>0)
    {
        waitpid(
            music_pid,
            NULL,
            0
        );

        music_pid=-1;
    }


    if(music_cmd)
    {
        fclose(music_cmd);
        music_cmd=NULL;
    }
}

char *music_get_name(void)
{
    return music_list[music_index];
}
void music_change(int index)
{
    if(music_cmd==NULL)
        return;


    fprintf(
        music_cmd,
        "loadfile %s\n",
        music_path[index]
    );

    fflush(music_cmd);
}
void music_last(void)
{
    if(music_index>0)
    {
        music_index--;
    }
    else
    {
        music_index=MUSIC_NUM-1;
    }


    music_change(music_index);
}
void music_next(void)
{
    music_index++;

    if(music_index>=MUSIC_NUM)
    {
        music_index=0;
    }


    music_change(music_index);
}