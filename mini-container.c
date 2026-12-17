#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sched.h>
#include <signal.h>
#include <sys/mount.h>

#define STACK_SIZE (1024 * 1024)

int child_main(void *arg) {
    char **command = (char **)arg;

    if (sethostname("mini-container", strlen("mini-container")) == -1) {
        perror("sethostname");
        _exit(1);
    }

    printf("Inside container!\n");
    printf("Container PID: %d\n", getpid());

    if (mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL) == -1) {
        perror("mount private");
        _exit(1);
    }

    if (mount("proc", "/proc", "proc", 0, NULL) == -1) {
        perror("mount proc");
        _exit(1);
    }

    execvp(command[0], command);

    perror("execvp");
    _exit(127);
}

int main(int argc, char *argv[]) {
    if (argc < 3 || strcmp(argv[1], "run") != 0) {
        fprintf(stderr, "Usage: %s run <command> [args...]\n", argv[0]);
        return 2;
    }

    char *stack = malloc(STACK_SIZE);

    if (stack == NULL) {
        perror("malloc");
        return 1;
    }

    void *stack_top = stack + STACK_SIZE;

    pid_t child = clone(
        child_main,
        stack_top,
        CLONE_NEWPID | CLONE_NEWNS | CLONE_NEWUTS | SIGCHLD,
        &argv[2]
    );

    if (child == -1) {
        perror("clone");
        return 1;
    }

    int status;
    if (waitpid(child, &status, 0) == -1) {
        perror("waitpid");
        return 1;
    }

    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }

    if (WIFSIGNALED(status)) {
        return 128 + WTERMSIG(status);
    }

    free(stack);

    return 1;
}