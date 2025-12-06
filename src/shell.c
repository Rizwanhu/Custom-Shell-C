#include "../include/shell.h"
#include <termios.h>

// Global variables
job_t jobs[MAX_JOBS];
int job_count = 0;
history_t history;
pid_t shell_pgid;
int last_exit_status = 0;

// Local helper for line editing
static void redraw_input_line(const char *buffer);
static void handle_autocomplete(char *buffer, int *len);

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
    struct termios oldt, raw;
    if (tcgetattr(STDIN_FILENO, &oldt) == -1) {
        perror("tcgetattr");
        return NULL;
    }

    raw = oldt;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) == -1) {
        perror("tcsetattr");
        return NULL;
    }

    char *buffer = (char *)malloc(MAX_INPUT * sizeof(char));
    if (!buffer) {
        fprintf(stderr, "Memory allocation error\n");
        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        return NULL;
    }

    int len = 0;
    int history_mode = 0;

    while (1) {
        char c;
        ssize_t nread = read(STDIN_FILENO, &c, 1);
        if (nread <= 0) {
            free(buffer);
            tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
            return NULL;
        }

        // Enter key
        if (c == '\n' || c == '\r') {
            printf("\n");
            break;
        }

        // Ctrl-D (EOF) on empty line: exit shell
        if (c == 4) { // EOT
            if (len == 0) {
                printf("\n");
                free(buffer);
                tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                exit(0);
            }
            continue;
        }

        // Backspace or DEL
        if (c == 127 || c == '\b') {
            if (len > 0) {
                len--;
                buffer[len] = '\0';
                printf("\b \b");
                fflush(stdout);
            }
            continue;
        }

        // Handle escape sequences (arrows)
        if (c == '\x1b') {
            char seq[2];
            if (read(STDIN_FILENO, &seq[0], 1) <= 0) continue;
            if (read(STDIN_FILENO, &seq[1], 1) <= 0) continue;

            if (seq[0] == '[') {
                // Up arrow
                if (seq[1] == 'A') {
                    if (history.count > 0) {
                        if (!history_mode) {
                            history.current = history.count;
                            history_mode = 1;
                        }
                        if (history.current > 0) {
                            history.current--;
                        }
                        if (history.current >= 0 && history.current < history.count) {
                            int index = history.current % MAX_HISTORY;
                            strncpy(buffer, history.commands[index], MAX_INPUT - 1);
                            buffer[MAX_INPUT - 1] = '\0';
                            len = (int)strlen(buffer);
                        }
                        redraw_input_line(buffer);
                    }
                }
                // Down arrow
                else if (seq[1] == 'B') {
                    if (history_mode) {
                        if (history.current < history.count) {
                            history.current++;
                        }
                        if (history.current >= history.count) {
                            // Back to empty new line
                            len = 0;
                            buffer[0] = '\0';
                        } else {
                            int index = history.current % MAX_HISTORY;
                            strncpy(buffer, history.commands[index], MAX_INPUT - 1);
                            buffer[MAX_INPUT - 1] = '\0';
                            len = (int)strlen(buffer);
                        }
                        redraw_input_line(buffer);
                    }
                }
            }
            continue;
        }

        // Tab for auto-complete
        if (c == '\t') {
            handle_autocomplete(buffer, &len);
            redraw_input_line(buffer);
            continue;
        }

        // Regular printable characters
        if (isprint((unsigned char)c)) {
            if (len < MAX_INPUT - 1) {
                buffer[len++] = c;
                buffer[len] = '\0';
                putchar(c);
                fflush(stdout);
                history_mode = 0; // reset history navigation after editing
            }
            continue;
        }
    }

    buffer[len] = '\0';
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return buffer;
}

// Clear current line and redraw prompt + buffer
static void redraw_input_line(const char *buffer) {
    printf("\r\033[K"); // move to start of line and clear
    print_prompt();
    if (buffer && buffer[0] != '\0') {
        printf("%s", buffer);
    }
    fflush(stdout);
}

// Very simple filename auto-completion in current or specified directory
static void handle_autocomplete(char *buffer, int *len) {
    if (!buffer || !len || *len == 0) {
        return;
    }

    int i = *len - 1;
    while (i >= 0 && !isspace((unsigned char)buffer[i])) {
        i--;
    }
    int start = i + 1;
    if (start >= *len) {
        return;
    }

    char token[MAX_INPUT];
    strncpy(token, buffer + start, *len - start);
    token[*len - start] = '\0';

    char dirpath[MAX_INPUT];
    char prefix[MAX_INPUT];
    char *slash = strrchr(token, '/');
    if (slash) {
        size_t dirlen = slash - token + 1;
        strncpy(dirpath, token, dirlen);
        dirpath[dirlen] = '\0';
        strncpy(prefix, slash + 1, sizeof(prefix) - 1);
        prefix[sizeof(prefix) - 1] = '\0';
    } else {
        strcpy(dirpath, "./");
        strncpy(prefix, token, sizeof(prefix) - 1);
        prefix[sizeof(prefix) - 1] = '\0';
    }

    DIR *dir = opendir(dirpath);
    if (!dir) {
        return;
    }

    struct dirent *entry;
    char matches[256][MAX_INPUT];
    int match_count = 0;

    size_t prefix_len = strlen(prefix);
    while ((entry = readdir(dir)) != NULL && match_count < 256) {
        if (prefix_len == 0 || strncmp(entry->d_name, prefix, prefix_len) == 0) {
            strncpy(matches[match_count], entry->d_name, MAX_INPUT - 1);
            matches[match_count][MAX_INPUT - 1] = '\0';
            match_count++;
        }
    }
    closedir(dir);

    if (match_count == 0) {
        return;
    }

    // Compute common prefix among matches
    char common[MAX_INPUT];
    strncpy(common, matches[0], sizeof(common) - 1);
    common[sizeof(common) - 1] = '\0';
    for (int m = 1; m < match_count; m++) {
        int j = 0;
        while (common[j] && matches[m][j] && common[j] == matches[m][j]) {
            j++;
        }
        common[j] = '\0';
    }

    // Replace token with completion
    if (strlen(common) > prefix_len) {
        int new_token_len = (int)strlen(common);
        int new_len = start + (int)strlen(dirpath) + new_token_len;
        if (new_len >= MAX_INPUT) {
            return;
        }

        // rebuild buffer: text before token + dirpath + common
        char new_buffer[MAX_INPUT];
        memcpy(new_buffer, buffer, start);
        new_buffer[start] = '\0';
        strcat(new_buffer, dirpath);
        strcat(new_buffer, common);

        strcpy(buffer, new_buffer);
        *len = (int)strlen(buffer);
    }

    // If multiple matches, list them
    if (match_count > 1) {
        printf("\n");
        for (int m = 0; m < match_count; m++) {
            printf("%s%s\n", dirpath, matches[m]);
        }
    }
}

