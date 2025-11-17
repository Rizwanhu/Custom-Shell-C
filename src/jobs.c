#include "../include/shell.h"

void add_job(pid_t pid, char *command, int background) {
    if (job_count >= MAX_JOBS) {
        return;
    }
    
    job_t *job = &jobs[job_count];
    job->pid = pid;
    job->job_id = job_count + 1;
    strncpy(job->command, command, MAX_INPUT - 1);
    job->command[MAX_INPUT - 1] = '\0';
    job->state = background ? JOB_RUNNING : JOB_STOPPED;
    
    job_count++;
}

void remove_job(pid_t pid) {
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].pid == pid) {
            // Shift remaining jobs
            for (int j = i; j < job_count - 1; j++) {
                jobs[j] = jobs[j + 1];
                jobs[j].job_id = j + 1;
            }
            job_count--;
            break;
        }
    }
}

void update_jobs(void) {
    for (int i = 0; i < job_count; i++) {
        int status;
        pid_t result = waitpid(jobs[i].pid, &status, WNOHANG | WUNTRACED);
        
        if (result == 0) {
            // Process still running
            jobs[i].state = JOB_RUNNING;
        } else if (result > 0) {
            if (WIFEXITED(status) || WIFSIGNALED(status)) {
                jobs[i].state = JOB_DONE;
            } else if (WIFSTOPPED(status)) {
                jobs[i].state = JOB_STOPPED;
            }
        } else {
            // Process not found
            jobs[i].state = JOB_DONE;
        }
    }
    
    // Remove done jobs
    for (int i = job_count - 1; i >= 0; i--) {
        if (jobs[i].state == JOB_DONE) {
            remove_job(jobs[i].pid);
        }
    }
}

void print_jobs(void) {
    update_jobs();
    
    for (int i = 0; i < job_count; i++) {
        const char *state_str;
        switch (jobs[i].state) {
            case JOB_RUNNING:
                state_str = "Running";
                break;
            case JOB_STOPPED:
                state_str = "Stopped";
                break;
            case JOB_DONE:
                state_str = "Done";
                break;
        }
        
        printf("[%d] %d %s %s\n",
               jobs[i].job_id,
               jobs[i].pid,
               state_str,
               jobs[i].command);
    }
}

job_t *find_job(int job_id) {
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].job_id == job_id) {
            return &jobs[i];
        }
    }
    return NULL;
}

void wait_for_job(job_t *job) {
    int status;
    waitpid(job->pid, &status, WUNTRACED);
    
    if (WIFSTOPPED(status)) {
        job->state = JOB_STOPPED;
    } else {
        remove_job(job->pid);
    }
}

