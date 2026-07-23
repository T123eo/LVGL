#include "user_fork.h"

#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>
/*
 * execve需要使用当前环境变量。
 */
extern char **environ;

/*
 * 对方程序的目录和可执行文件。
 */
#define OTHER_APP_DIR       "/workdir/zmn"
#define OTHER_APP_PATH      "/workdir/zmn/main"

/*
 * 对方程序运行时间，单位：秒。
 * 可以修改为其他时间。
 */
#define OTHER_APP_RUN_TIME  10

/*
 * 当前启动的子进程PID。
 */
static pid_t other_pid = -1;

/*
 * 防止用户连续点击按钮，重复创建子进程。
 */
static uint8_t other_app_running = 0;
static void Parent_Screen_Full_Refresh(void);

/*
 * 等待子进程结束。
 *
 * 返回值：
 * 1：子进程已经结束
 * 0：子进程还没有结束
 */
static int Other_App_Check_Exited(pid_t pid, int *status)
{
    pid_t result;

    result = waitpid(pid, status, WNOHANG);

    if(result == pid)
    {
        return 1;
    }

    if(result == 0)
    {
        return 0;
    }

    if(result == -1)
    {
        if(errno == ECHILD)
        {
            return 1;
        }

        perror("waitpid");
        return 1;
    }

    return 0;
}


/*
 * 结束对方程序。
 *
 * 首先发送SIGTERM。
 * 如果1秒后还没有退出，则发送SIGKILL强制结束。
 */
static void Other_App_Stop(pid_t pid)
{
    int status = 0;
    int exited = 0;

    if(pid <= 0)
    {
        return;
    }

    printf("准备结束对方程序，PID=%d\n", (int)pid);

    /*
     * pid前面加负号，表示向整个进程组发送信号。
     * 如果对方程序又创建了音乐、视频等子进程，
     * 也能一起结束。
     */
    if(kill(-pid, SIGTERM) == -1)
    {
        if(errno != ESRCH)
        {
            perror("kill SIGTERM");
        }
    }

    /*
     * 最多等待1秒。
     * 每次等待100毫秒，共检查10次。
     */
    for(int i = 0; i < 10; i++)
    {
        if(Other_App_Check_Exited(pid, &status))
        {
            exited = 1;
            break;
        }

        usleep(100000);
    }

    /*
     * SIGTERM没有结束时，强制杀死整个进程组。
     */
    if(!exited)
    {
        printf("对方程序没有响应SIGTERM，使用SIGKILL\n");

        if(kill(-pid, SIGKILL) == -1)
        {
            if(errno != ESRCH)
            {
                perror("kill SIGKILL");
            }
        }

        /*
         * 阻塞等待主子进程被系统回收。
         */
        while(waitpid(pid, &status, 0) == -1)
        {
            if(errno != EINTR)
            {
                if(errno != ECHILD)
                {
                    perror("waitpid SIGKILL");
                }

                break;
            }
        }
    }

    if(WIFEXITED(status))
    {
        printf(
            "对方程序正常退出，退出码=%d\n",
            WEXITSTATUS(status)
        );
    }
    else if(WIFSIGNALED(status))
    {
        printf(
            "对方程序被信号结束，信号=%d\n",
            WTERMSIG(status)
        );
    }
}


void Open_Other_App_Callback(lv_event_t *e)
{
    LV_UNUSED(e);

    /*
     * 防止重复启动。
     */
    if(other_app_running)
    {
        printf("对方程序已经在运行\n");
        return;
    }

    other_app_running = 1;

    other_pid = fork();

    if(other_pid < 0)
    {
        perror("fork");

        other_pid = -1;
        other_app_running = 0;

        return;
    }

    if(other_pid == 0)
    {
        /*
         * 子进程创建独立进程组。
         */
        if(setpgid(0, 0) == -1)
        {
            perror("setpgid child");
        }

        /*
         * 进入对方程序目录。
         */
        if(chdir(OTHER_APP_DIR) == -1)
        {
            perror("chdir /workdir/zmn");
            _exit(126);
        }

        char *argv[] =
        {
            "./main",
            NULL
        };

        /*
         * 执行对方程序。
         */
        execve(
            OTHER_APP_PATH,
            argv,
            environ
        );

        /*
         * execve成功不会执行到这里。
         */
        perror("execve /workdir/zmn/main");
        _exit(127);
    }

    /*
     * 父进程设置子进程的进程组。
     */
    if(setpgid(other_pid, other_pid) == -1)
    {
        if(errno != EACCES && errno != ESRCH)
        {
            perror("setpgid parent");
        }
    }

    printf(
        "对方程序启动成功,PID=%d,运行时间=%d秒\n",
        (int)other_pid,
        OTHER_APP_RUN_TIME
    );
printf("父进程开始等待%d秒\n", OTHER_APP_RUN_TIME);
fflush(stdout);

sleep(OTHER_APP_RUN_TIME);

printf("等待结束，准备停止子进程\n");
fflush(stdout);

Other_App_Stop(other_pid);

printf("子进程停止函数执行完成\n");
fflush(stdout);

other_pid = -1;
other_app_running = 0;

/*
 * 等待子进程彻底停止操作LCD。
 */
usleep(200000);

printf("准备重新刷新父进程页面\n");
fflush(stdout);

Parent_Screen_Full_Refresh();

printf("已经返回原来的汽车仪表盘页面\n");
fflush(stdout);

 
}

/*
 * 强制父进程重新绘制整个LCD画面
 */
/*
 * 强制父进程重新绘制整个LCD画面
 */
static void Parent_Screen_Full_Refresh(void)
{
    lv_display_t *disp = lv_display_get_default();
    lv_obj_t *screen = lv_screen_active();

    if(disp == NULL)
    {
        printf("无法获取LVGL显示设备\n");
        return;
    }

    if(screen == NULL)
    {
        printf("无法获取当前LVGL页面\n");
        return;
    }

    /*
     * 当前Screen覆盖整个800×480显示区域。
     * 将整个Screen标记为需要重新绘制。
     */
    lv_obj_invalidate(screen);

    /*
     * 立即刷新已标记的区域。
     */
    lv_refr_now(disp);

    printf(
        "父进程全屏刷新完成，分辨率：%ldx%ld\n",
        (long)lv_display_get_horizontal_resolution(disp),
        (long)lv_display_get_vertical_resolution(disp)
    );

    fflush(stdout);
}