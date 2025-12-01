#ifndef SHELL_H
#define SHELL_H

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <ctype.h>
#include <dirent.h>

// Maximum input length
#define MAX_INPUT 1024
#define MAX_ARGS 64
#define MAX_HISTORY 100
#define MAX_JOBS 100

// Job states
typedef enum {
    JOB_RUNNING,
    JOB_STOPPED,
    JOB_DONE
} job_state_t;

// Job structure
typedef struct {
    pid_t pid;
    int job_id;
    char command[MAX_INPUT];
    job_state_t state;
} job_t;

// Command structure
typedef struct {
    char **args;
    int argc;
    char *input_file;
    char *output_file;
    int append_mode;
    int background;
} command_t;

// History structure
typedef struct {
    char commands[MAX_HISTORY][MAX_INPUT];
    int count;
    int current;
} history_t;

// Global variables
extern job_t jobs[MAX_JOBS];
extern int job_count;
extern history_t history;
extern pid_t shell_pgid;
extern int last_exit_status;

// Function declarations
void init_shell(void);
void print_prompt(void);
char *read_input(void);
char **parse_with_quotes(char *input, int *argc);
int execute_command(char **args, int argc);
int execute_builtin(char **args, int argc);
int execute_external(char **args, int argc);
int execute_pipeline(char ***commands, int num_commands);
int execute_with_redirection(command_t *cmd);

// Built-in commands
int builtin_cd(char **args, int argc);
int builtin_pwd(char **args, int argc);
int builtin_mkdir(char **args, int argc);
int builtin_touch(char **args, int argc);
int builtin_rm(char **args, int argc);
int builtin_ls(char **args, int argc);
int builtin_echo(char **args, int argc);
int builtin_exit(char **args, int argc);
int builtin_jobs(char **args, int argc);
int builtin_fg(char **args, int argc);
int builtin_bg(char **args, int argc);
int builtin_history(char **args, int argc);

// Job control
void add_job(pid_t pid, char *command, int background);
void remove_job(pid_t pid);
void update_jobs(void);
void print_jobs(void);
job_t *find_job(int job_id);
void wait_for_job(job_t *job);

// History
void add_to_history(char *command);
void print_history(void);
char *get_history_command(int offset);

// Signal handling
void setup_signal_handlers(void);
void sigint_handler(int sig);
void sigtstp_handler(int sig);
void sigchld_handler(int sig);

// Utility functions
int is_builtin(char *command);
void free_args(char **args, int argc);
command_t *parse_redirection(char **args, int argc);
int count_pipes(char **args, int argc);
char ***split_pipes(char **args, int argc, int *num_commands);

#endif // SHELL_H

