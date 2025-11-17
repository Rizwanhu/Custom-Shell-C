#include "../include/shell.h"

void add_to_history(char *command) {
    int index = history.count % MAX_HISTORY;
    strncpy(history.commands[index], command, MAX_INPUT - 1);
    history.commands[index][MAX_INPUT - 1] = '\0';
    history.count++;
    history.current = history.count;
}

void print_history(void) {
    int start = (history.count > MAX_HISTORY) ? history.count - MAX_HISTORY : 0;
    int end = history.count;
    
    for (int i = start; i < end; i++) {
        int index = i % MAX_HISTORY;
        printf("%5d  %s\n", i + 1, history.commands[index]);
    }
}

char *get_history_command(int offset) {
    if (history.count == 0) {
        return NULL;
    }
    
    int target = history.current - offset;
    if (target < 0 || target >= history.count) {
        return NULL;
    }
    
    int index = target % MAX_HISTORY;
    return history.commands[index];
}

