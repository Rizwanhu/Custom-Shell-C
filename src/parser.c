#include "../include/shell.h"

// Local helper to duplicate strings without relying on non-standard strdup
static char *copy_string(const char *src) {
    if (!src) {
        return NULL;
    }
    size_t len = strlen(src) + 1;
    char *dest = (char *)malloc(len);
    if (!dest) {
        return NULL;
    }
    memcpy(dest, src, len);
    return dest;
}

char **parse_with_quotes(char *input, int *argc) {
    char **args = (char **)malloc(MAX_ARGS * sizeof(char *));
    if (!args) {
        return NULL;
    }
    
    *argc = 0;
    int len = strlen(input);
    int i = 0;
    int in_quotes = 0;
    int quote_char = 0;
    int escape_next = 0;
    char *current_arg = (char *)malloc(MAX_INPUT * sizeof(char));
    int arg_pos = 0;
    
    if (!current_arg) {
        free(args);
        return NULL;
    }
    
    while (i < len && *argc < MAX_ARGS - 1) {
        char c = input[i];
        
        if (escape_next) {
            if (c == 'n') {
                current_arg[arg_pos++] = '\n';
            } else if (c == 't') {
                current_arg[arg_pos++] = '\t';
            } else if (c == '\\') {
                current_arg[arg_pos++] = '\\';
            } else if (c == '"') {
                current_arg[arg_pos++] = '"';
            } else if (c == '\'') {
                current_arg[arg_pos++] = '\'';
            } else {
                current_arg[arg_pos++] = c;
            }
            escape_next = 0;
            i++;
            continue;
        }
        
        if (c == '\\' && in_quotes) {
            escape_next = 1;
            i++;
            continue;
        }
        
        if ((c == '"' || c == '\'') && !escape_next) {
            if (!in_quotes) {
                in_quotes = 1;
                quote_char = c;
            } else if (c == quote_char) {
                in_quotes = 0;
                quote_char = 0;
            } else {
                current_arg[arg_pos++] = c;
            }
            i++;
            continue;
        }
        
        if (!in_quotes && (c == ' ' || c == '\t')) {
            if (arg_pos > 0) {
                current_arg[arg_pos] = '\0';
                args[*argc] = copy_string(current_arg);
                if (!args[*argc]) {
                    free(current_arg);
                    free_args(args, *argc);
                    return NULL;
                }
                (*argc)++;
                arg_pos = 0;
            }
            i++;
            continue;
        }
        
        current_arg[arg_pos++] = c;
        i++;
    }
    
    // Add last argument
    if (arg_pos > 0) {
        current_arg[arg_pos] = '\0';
        args[*argc] = copy_string(current_arg);
        if (!args[*argc]) {
            free(current_arg);
            free_args(args, *argc);
            return NULL;
        }
        (*argc)++;
    }
    
    args[*argc] = NULL;
    free(current_arg);
    return args;
}

int count_pipes(char **args, int argc) {
    int count = 0;
    for (int i = 0; i < argc; i++) {
        if (strcmp(args[i], "|") == 0) {
            count++;
        }
    }
    return count;
}

char ***split_pipes(char **args, int argc, int *num_commands) {
    int pipe_count = count_pipes(args, argc);
    *num_commands = pipe_count + 1;
    
    char ***commands = (char ***)malloc(*num_commands * sizeof(char **));
    if (!commands) {
        return NULL;
    }
    
    int cmd_start = 0;
    int cmd_idx = 0;
    
    for (int i = 0; i <= argc; i++) {
        if (i == argc || strcmp(args[i], "|") == 0) {
            int cmd_argc = i - cmd_start;
            commands[cmd_idx] = (char **)malloc((cmd_argc + 1) * sizeof(char *));
            
            for (int j = 0; j < cmd_argc; j++) {
                commands[cmd_idx][j] = args[cmd_start + j];
            }
            commands[cmd_idx][cmd_argc] = NULL;
            
            cmd_start = i + 1;
            cmd_idx++;
        }
    }
    
    return commands;
}

command_t *parse_redirection(char **args, int argc) {
    command_t *cmd = (command_t *)malloc(sizeof(command_t));
    if (!cmd) {
        return NULL;
    }
    
    cmd->args = (char **)malloc(MAX_ARGS * sizeof(char *));
    cmd->argc = 0;
    cmd->input_file = NULL;
    cmd->output_file = NULL;
    cmd->append_mode = 0;
    cmd->background = 0;
    
    for (int i = 0; i < argc; i++) {
        if (strcmp(args[i], "<") == 0) {
            if (i + 1 < argc) {
                cmd->input_file = copy_string(args[i + 1]);
                i++;
            }
        } else if (strcmp(args[i], ">") == 0) {
            if (i + 1 < argc) {
                cmd->output_file = copy_string(args[i + 1]);
                cmd->append_mode = 0;
                i++;
            }
        } else if (strcmp(args[i], ">>") == 0) {
            if (i + 1 < argc) {
                cmd->output_file = copy_string(args[i + 1]);
                cmd->append_mode = 1;
                i++;
            }
        } else if (strcmp(args[i], "&") == 0) {
            cmd->background = 1;
        } else {
            cmd->args[cmd->argc] = copy_string(args[i]);
            cmd->argc++;
        }
    }
    
    cmd->args[cmd->argc] = NULL;
    return cmd;
}

void free_args(char **args, int argc) {
    if (args) {
        for (int i = 0; i < argc; i++) {
            if (args[i]) {
                free(args[i]);
            }
        }
        free(args);
    }
}

