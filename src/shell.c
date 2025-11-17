#include "../include/shell.h"

// Global variables
job_t jobs[MAX_JOBS];
int job_count = 0;
history_t history;
pid_t shell_pgid;
int last_exit_status = 0;

int main(void) {
    init_shell();
    
    char *input;
    char **args;
    int argc;
    
    while (1) {
        print_prompt();
        input = read_input();
        
        if (!input) {
            continue;
        }
        
        // Skip empty input
        if (strlen(input) == 0) {
            free(input);
            continue;
        }
        
        // Add to history (skip if it's the same as last command)
        if (history.count == 0 || strcmp(history.commands[(history.count - 1) % MAX_HISTORY], input) != 0) {
            add_to_history(input);
        }
        
        // Parse input
        args = parse_with_quotes(input, &argc);
        
        if (args == NULL || argc == 0) {
            free(input);
            continue;
        }
        
        // Execute command
        last_exit_status = execute_command(args, argc);
        
        // Free memory
        free_args(args, argc);
        free(input);
    }
    
    return 0;
}

void init_shell(void) {
    shell_pgid = getpgrp();
    history.count = 0;
    history.current = 0;
    job_count = 0;
    
    // Set up signal handlers
    setup_signal_handlers();
    
    // Ignore SIGTTOU and SIGTTIN
    signal(SIGTTOU, SIG_IGN);
    signal(SIGTTIN, SIG_IGN);
}

void print_prompt(void) {
    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        printf("\033[1;32m%s\033[0m$ ", cwd);
    } else {
        printf("\033[1;32m$ \033[0m");
    }
    fflush(stdout);
}

char *read_input(void) {
    char *input = (char *)malloc(MAX_INPUT * sizeof(char));
    if (!input) {
        fprintf(stderr, "Memory allocation error\n");
        return NULL;
    }
    
    if (fgets(input, MAX_INPUT, stdin) == NULL) {
        if (feof(stdin)) {
            printf("\n");
            exit(0);
        }
        free(input);
        return NULL;
    }
    
    // Remove newline
    input[strcspn(input, "\n")] = 0;
    
    return input;
}

