#include "../include/shell.h"

void setup_signal_handlers(void) {
    signal(SIGINT, sigint_handler);
    signal(SIGTSTP, sigtstp_handler);
    signal(SIGCHLD, sigchld_handler);
}

void sigint_handler(int sig) {
    (void)sig;
    // Ignore SIGINT in shell itself
    // It will be handled by foreground process group
    printf("\n");
    fflush(stdout);
}

void sigtstp_handler(int sig) {
    (void)sig;
    // Ignore SIGTSTP in shell itself
    printf("\n");
    fflush(stdout);
}

void sigchld_handler(int sig) {
    (void)sig;
    // Reap zombie processes
    pid_t pid;
    int status;
    
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        // Check if this was a job
        for (int i = 0; i < job_count; i++) {
            if (jobs[i].pid == pid) {
                if (WIFEXITED(status) || WIFSIGNALED(status)) {
                    jobs[i].state = JOB_DONE;
                } else if (WIFSTOPPED(status)) {
                    jobs[i].state = JOB_STOPPED;
                    printf("\n[%d] %d stopped\n", jobs[i].job_id, pid);
                }
                break;
            }
        }
    }
}

