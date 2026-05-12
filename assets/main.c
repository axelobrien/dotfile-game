#define _POSIX_C_SOURCE 200809L

#include <sys/stat.h>
#include <string.h>
#include <raylib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#define TB_IMPL
#include "termbox2.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdlib.h>

static pid_t child_pid = 0;

static void cleanup(int _sig) {
    if (child_pid > 0) {
        kill(child_pid, SIGTERM);
        waitpid(child_pid, NULL, 0);
    }
    tb_shutdown();
    _exit(0);
}

int main(void) {

    child_pid = fork();

    if (child_pid == -1) {
        printf("Something has gone terribly wrong\n");
        return false;
    }

    if (child_pid == 0) {
        prctl(PR_SET_PDEATHSIG, SIGTERM);
        SetTraceLogLevel(LOG_NONE);
        InitAudioDevice();
        Music song = LoadMusicStream("./assets/song.wav");
        PlayMusicStream(song);

        // Is an infinite loop in a child process the best way to have background music?
        while (1) {
            UpdateMusicStream(song);
        }

        UnloadMusicStream(song);
        CloseAudioDevice();
        return 0;
    }

    signal(SIGINT, cleanup);
    signal(SIGTERM, cleanup);
    signal(SIGHUP, cleanup);

    // Load the dotfile from home
    const char *dotfile_of_interest = "/.bashrc";
    const char *home_dir = getenv("HOME");
    struct stat dotfile_stat;

    if (home_dir == NULL) {
        fprintf(stderr, "HOME is not set\n");
        cleanup(SIGTERM);
    }

    size_t path_size = strlen(home_dir) + strlen(dotfile_of_interest) + 1;
    char *path = malloc(path_size);

    if (path == NULL) {
        perror("malloc failed");
        cleanup(SIGTERM);
    }

    snprintf(path, path_size, "%s%s", home_dir, dotfile_of_interest);
    
    if (stat(path, &dotfile_stat) != 0) {
        printf("Failed to load %s", dotfile_of_interest);
    }

    // Finally start the actual game
    if (tb_init() != 0) {
        printf("termbox2 failed to initialize\n");
        return -1;
    }

    int y = 0;
    struct tb_event ev;

    tb_clear();

    tb_printf(0, y++, TB_RED, 0, "If you want your dotfiles back... then you have to earn them!");
    tb_printf(0, y++, TB_RED, 0, "Type out your .bashrc at a speed of at least 70wpm to prove you are worthy.");
    tb_present();

    sleep(2);

    y++;
    tb_printf(0, y++, 0, 0, "Are you ready to start? [y/n]");
    tb_printf(0, y++, 0, 0, "Size: %lld bytes\n", (long long)dotfile_stat.st_size);
    tb_present();

    tb_poll_event(&ev);

    if (ev.ch != 'y') {
        cleanup(SIGTERM);
    }

    tb_poll_event(&ev);

    if (tb_shutdown() != 0) {
        printf("Something has gone terribly wrong. termbox2 cannot be shut down\n");
    }

    // Kill the audio child on normal exit too
    if (child_pid > 0) {
        kill(child_pid, SIGTERM);
        waitpid(child_pid, NULL, 0);
    }

    return 0;
}

