#include "../include/shell.h"

int builtin_cd(char **args, int argc) {
    if (argc > 2) {
        fprintf(stderr, "cd: too many arguments\n");
        return 1;
    }
    
    char *dir = (argc == 1) ? getenv("HOME") : args[1];
    
    if (dir == NULL) {
        fprintf(stderr, "cd: HOME not set\n");
        return 1;
    }
    
    if (chdir(dir) != 0) {
        perror("cd");
        return 1;
    }
    
    return 0;
}

int builtin_pwd(char **args, int argc) {
    (void)args;
    (void)argc;
    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        printf("%s\n", cwd);
        return 0;
    } else {
        perror("pwd");
        return 1;
    }
}

int builtin_mkdir(char **args, int argc) {
    if (argc < 2) {
        fprintf(stderr, "mkdir: missing operand\n");
        return 1;
    }
    
    int status = 0;
    for (int i = 1; i < argc; i++) {
        if (mkdir(args[i], 0755) != 0) {
            perror(args[i]);
            status = 1;
        }
    }
    
    return status;
}

int builtin_touch(char **args, int argc) {
    if (argc < 2) {
        fprintf(stderr, "touch: missing operand\n");
        return 1;
    }
    
    int status = 0;
    for (int i = 1; i < argc; i++) {
        FILE *file = fopen(args[i], "a");
        if (file == NULL) {
            perror(args[i]);
            status = 1;
        } else {
            fclose(file);
        }
    }
    
    return status;
}

int builtin_rm(char **args, int argc) {
    if (argc < 2) {
        fprintf(stderr, "rm: missing operand\n");
        return 1;
    }
    
    int status = 0;
    for (int i = 1; i < argc; i++) {
        if (remove(args[i]) != 0) {
            perror(args[i]);
            status = 1;
        }
    }
    
    return status;
}

int builtin_ls(char **args, int argc) {
    char *dir = ".";
    int show_all = 0;
    int long_format = 0;
    
    // Parse options
    for (int i = 1; i < argc; i++) {
        if (args[i][0] == '-') {
            if (strchr(args[i], 'a')) show_all = 1;
            if (strchr(args[i], 'l')) long_format = 1;
        } else {
            dir = args[i];
        }
    }
    
    DIR *d = opendir(dir);
    if (d == NULL) {
        perror("ls");
        return 1;
    }
    
    struct dirent *entry;
    while ((entry = readdir(d)) != NULL) {
        if (!show_all && entry->d_name[0] == '.') {
            continue;
        }
        
        if (long_format) {
            struct stat st;
            char path[1024];
            snprintf(path, sizeof(path), "%s/%s", dir, entry->d_name);
            if (stat(path, &st) == 0) {
                printf("%c %10ld %s\n",
                       S_ISDIR(st.st_mode) ? 'd' : '-',
                       st.st_size,
                       entry->d_name);
            } else {
                printf("? %10s %s\n", "", entry->d_name);
            }
        } else {
            printf("%s  ", entry->d_name);
        }
    }
    
    if (!long_format) {
        printf("\n");
    }
    
    closedir(d);
    return 0;
}

int builtin_echo(char **args, int argc) {
    for (int i = 1; i < argc; i++) {
        printf("%s", args[i]);
        if (i < argc - 1) {
            printf(" ");
        }
    }
    printf("\n");
    return 0;
}

int builtin_exit(char **args, int argc) {
    int exit_code = 0;
    if (argc > 1) {
        exit_code = atoi(args[1]);
    }
    exit(exit_code);
}

int builtin_jobs(char **args, int argc) {
    (void)args;
    (void)argc;
    update_jobs();
    print_jobs();
    return 0;
}

int builtin_fg(char **args, int argc) {
    if (argc < 2) {
        fprintf(stderr, "fg: job specification required\n");
        return 1;
    }
    
    int job_id = atoi(args[1]);
    job_t *job = find_job(job_id);
    
    if (job == NULL) {
        fprintf(stderr, "fg: job %d not found\n", job_id);
        return 1;
    }
    
    // Bring job to foreground
    tcsetpgrp(STDIN_FILENO, job->pid);
    kill(-job->pid, SIGCONT);
    
    wait_for_job(job);
    
    tcsetpgrp(STDIN_FILENO, shell_pgid);
    return 0;
}

int builtin_bg(char **args, int argc) {
    if (argc < 2) {
        fprintf(stderr, "bg: job specification required\n");
        return 1;
    }
    
    int job_id = atoi(args[1]);
    job_t *job = find_job(job_id);
    
    if (job == NULL) {
        fprintf(stderr, "bg: job %d not found\n", job_id);
        return 1;
    }
    
    // Continue job in background
    kill(-job->pid, SIGCONT);
    job->state = JOB_RUNNING;
    printf("[%d] %d %s &\n", job->job_id, job->pid, job->command);
    
    return 0;
}

int builtin_history(char **args, int argc) {
    (void)args;
    (void)argc;
    print_history();
    return 0;
}

