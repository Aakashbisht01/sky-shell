#define _POSIX_C_SOURCE 200809L

#include "shell.h"
#include <signal.h> // <-- NEW: For signal()

void shell_loop(void) {
    char *line = NULL;
    char *line_copy = NULL;
    char **args;
    int status = 1; 

    while (status) {
        line = readline("my_shell> "); 

        if (line == NULL) { // Ctrl+D (EOF)
            printf("\nExiting shell...\n");
            break; 
        }

        if (line && *line) {
            add_history(line);
        }

        if (strlen(line) == 0) {
            free(line);
            continue;
        }

        // We must pass a copy, as sh_parse_line is destructive
        line_copy = strdup(line);
        if (line_copy == NULL) {
             perror("my_shell: strdup");
             free(line);
             continue;
        }
        
        args = sh_parse_line(line_copy);
        status = sh_execute(args); 

        // CRITICAL CLEANUP
        free(args);       
        free(line_copy);  
        free(line);       
    }
    
    free(line); // Final cleanup in case loop was broken
    free(line_copy);
}

int main(void) {
    // --- NEW: Signal Handling ---
    // Tell the main shell (parent) to IGNORE the SIGINT signal (Ctrl+C).
    // Child processes will reset this to the default (SIG_DFL) in sh_launch.
    signal(SIGINT, SIG_IGN);

    shell_loop();
    return EXIT_SUCCESS;
}
