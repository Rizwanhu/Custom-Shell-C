#include "../include/shell.h"

int execute_command(char **args, int argc) {
    if (argc == 0) {
        return 0;
    }
    
    // Check for pipes
    int pipe_count = count_pipes(args, argc);
    if (pipe_count > 0) {
        int num_commands;
        char ***commands = split_pipes(args, argc, &num_commands);
        if (commands) {
            int status = execute_pipeline(commands, num_commands);
            
            // Free commands structure (but not the strings, they're from args)
            for (int i = 0; i < num_commands; i++) {
                free(commands[i]);
            }
            free(commands);
            return status;
        }
    }
    
    // Check for redirection
    command_t *cmd = parse_redirection(args, argc);
    if (!cmd) {
        return 1;
    }
    
    if (cmd->input_file || cmd->output_file || cmd->background) {
        int status = execute_with_redirection(cmd);
        
        // Free command structure
        if (cmd->input_file) free(cmd->input_file);
        if (cmd->output_file) free(cmd->output_file);
        for (int i = 0; i < cmd->argc; i++) {
            if (cmd->args[i]) free(cmd->args[i]);
        }
        free(cmd->args);
        free(cmd);
        return status;
    }
    
    // Regular command execution
    int status;
    if (is_builtin(cmd->args[0])) {
        status = execute_builtin(cmd->args, cmd->argc);
    } else {
        status = execute_external(cmd->args, cmd->argc);
    }
    
    // Free command structure
    for (int i = 0; i < cmd->argc; i++) {
        if (cmd->args[i]) free(cmd->args[i]);
    }
    free(cmd->args);
    free(cmd);
    
    return status;
}

int execute_builtin(char **args, int argc) {
    if (argc == 0) {
        return 0;
    }
    
    char *command = args[0];
    
    if (strcmp(command, "cd") == 0) {
        return builtin_cd(args, argc);
    } else if (strcmp(command, "pwd") == 0) {
        return builtin_pwd(args, argc);
    } else if (strcmp(command, "mkdir") == 0) {
        return builtin_mkdir(args, argc);
    } else if (strcmp(command, "touch") == 0) {
        return builtin_touch(args, argc);
    } else if (strcmp(command, "rm") == 0) {
        return builtin_rm(args, argc);
    } else if (strcmp(command, "ls") == 0) {
        return builtin_ls(args, argc);
    } else if (strcmp(command, "echo") == 0) {
        return builtin_echo(args, argc);
    } else if (strcmp(command, "exit") == 0) {
        return builtin_exit(args, argc);
    } else if (strcmp(command, "jobs") == 0) {
        return builtin_jobs(args, argc);
    } else if (strcmp(command, "fg") == 0) {
        return builtin_fg(args, argc);
    } else if (strcmp(command, "bg") == 0) {
        return builtin_bg(args, argc);
    } else if (strcmp(command, "history") == 0) {
        return builtin_history(args, argc);
    }
    
    return 0;
}

int execute_external(char **args, int argc) {
    (void)argc;
    pid_t pid = fork();
    
    if (pid == 0) {
        // Child process
        setpgid(0, 0);
        execvp(args[0], args);
        fprintf(stderr, "Error: Command '%s' not found\n", args[0]);
        exit(1);
    } else if (pid < 0) {
        fprintf(stderr, "Error: Fork failed\n");
        return 1;
    } else {
        // Parent process
        setpgid(pid, pid);
        tcsetpgrp(STDIN_FILENO, pid);
        
        int status;
        waitpid(pid, &status, WUNTRACED);
        
        tcsetpgrp(STDIN_FILENO, shell_pgid);
        
        if (WIFEXITED(status)) {
            return WEXITSTATUS(status);
        } else if (WIFSIGNALED(status)) {
            return 128 + WTERMSIG(status);
        } else if (WIFSTOPPED(status)) {
            add_job(pid, args[0], 0);
            return 0;
        }
        
        return status;
    }
}

int execute_pipeline(char ***commands, int num_commands) {
    int pipes[num_commands - 1][2];
    pid_t pids[num_commands];
    
    // Create pipes
    for (int i = 0; i < num_commands - 1; i++) {
        if (pipe(pipes[i]) == -1) {
            perror("pipe");
            return 1;
        }
    }
    
    // Execute commands
    for (int i = 0; i < num_commands; i++) {
        pids[i] = fork();
        
        if (pids[i] == 0) {
            // Child process
            setpgid(0, 0);
            
            // Set up input
            if (i > 0) {
                dup2(pipes[i - 1][0], STDIN_FILENO);
            }
            
            // Set up output
            if (i < num_commands - 1) {
                dup2(pipes[i][1], STDOUT_FILENO);
            }
            
            // Close all pipes
            for (int j = 0; j < num_commands - 1; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }
            
            // Execute command
            int cmd_argc = 0;
            while (commands[i][cmd_argc] != NULL) {
                cmd_argc++;
            }
            
            if (is_builtin(commands[i][0])) {
                execute_builtin(commands[i], cmd_argc);
                exit(0);
            } else {
                execvp(commands[i][0], commands[i]);
                fprintf(stderr, "Error: Command '%s' not found\n", commands[i][0]);
                exit(1);
            }
        } else if (pids[i] < 0) {
            fprintf(stderr, "Error: Fork failed\n");
            return 1;
        } else {
            setpgid(pids[i], pids[0]);
        }
    }
    
    // Close pipes in parent
    for (int i = 0; i < num_commands - 1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
    
    // Wait for all processes
    int status = 0;
    for (int i = 0; i < num_commands; i++) {
        int child_status;
        waitpid(pids[i], &child_status, 0);
        if (i == num_commands - 1) {
            status = child_status;
        }
    }
    
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    
    return 0;
}

int execute_with_redirection(command_t *cmd) {
    if (cmd->argc == 0) {
        return 0;
    }
    
    pid_t pid = fork();
    
    if (pid == 0) {
        // Child process
        setpgid(0, 0);
        
        // Input redirection
        if (cmd->input_file) {
            int fd = open(cmd->input_file, O_RDONLY);
            if (fd < 0) {
                perror("open input file");
                exit(1);
            }
            dup2(fd, STDIN_FILENO);
            close(fd);
        }
        
        // Output redirection
        if (cmd->output_file) {
            int flags = O_WRONLY | O_CREAT;
            if (cmd->append_mode) {
                flags |= O_APPEND;
            } else {
                flags |= O_TRUNC;
            }
            
            int fd = open(cmd->output_file, flags, 0644);
            if (fd < 0) {
                perror("open output file");
                exit(1);
            }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        }
        
        // Execute command
        if (is_builtin(cmd->args[0])) {
            int status = execute_builtin(cmd->args, cmd->argc);
            exit(status);
        } else {
            execvp(cmd->args[0], cmd->args);
            fprintf(stderr, "Error: Command '%s' not found\n", cmd->args[0]);
            exit(1);
        }
    } else if (pid < 0) {
        fprintf(stderr, "Error: Fork failed\n");
        return 1;
    } else {
        // Parent process
        setpgid(pid, pid);
        
        if (cmd->background) {
            add_job(pid, cmd->args[0], 1);
            printf("[%d] %d\n", job_count, pid);
            return 0;
        } else {
            tcsetpgrp(STDIN_FILENO, pid);
            
            int status;
            waitpid(pid, &status, WUNTRACED);
            
            tcsetpgrp(STDIN_FILENO, shell_pgid);
            
            if (WIFEXITED(status)) {
                return WEXITSTATUS(status);
            } else if (WIFSIGNALED(status)) {
                return 128 + WTERMSIG(status);
            } else if (WIFSTOPPED(status)) {
                add_job(pid, cmd->args[0], 0);
                return 0;
            }
            
            return status;
        }
    }
}

int is_builtin(char *command) {
    if (!command) {
        return 0;
    }
    
    char *builtins[] = {
        "cd", "pwd", "mkdir", "touch", "rm", "ls",
        "echo", "exit", "jobs", "fg", "bg", "history"
    };
    
    int num_builtins = sizeof(builtins) / sizeof(builtins[0]);
    
    for (int i = 0; i < num_builtins; i++) {
        if (strcmp(command, builtins[i]) == 0) {
            return 1;
        }
    }
    
    return 0;
}

