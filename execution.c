#define _POSIX_C_SOURCE 200809L

#include "shell.h"
#include <sys/stat.h> 
#include <limits.h>   
#include <time.h>     
#include <fcntl.h> 
#include <signal.h> // <-- NEW: For child signal handling

// --- File Metadata Structure for Sorting ---
typedef struct {
// ... (existing code) ...
    char name[256]; 
    off_t size;
    time_t mtime; 
} FileEntry;

static int reverse_sort = 0;

/*********************************
 * BUILT-IN LOOKUP STRUCTURE
 *********************************/
typedef struct {
// ... (existing code) ...
    char *name;
    int (*func)(char **);
} builtin_t;

// Forward declarations
int sh_my_exit(char **args);
int sh_my_cd(char **args);
int sh_my_pwd(char **args);
int sh_my_ls(char **args);
int sh_my_help(char **args); 
int sh_my_mkdir(char **args); 
int sh_my_rmdir(char **args); 
int sh_my_touch(char **args);
int sh_my_wc(char **args);
int sh_my_clear(char **args);
int sh_my_nano(char **args);
int sh_my_compile(char **args); 
int sh_my_compile_cpp(char **args);
int sh_my_run(char **args);     
int sh_my_cat(char **args); // <-- NEW
int sh_my_rm(char **args);  // <-- NEW

// This array maps command names (strings) to C function pointers
builtin_t builtin_commands[] = {
    {"my_exit", sh_my_exit},
    {"my_cd", sh_my_cd},
    {"my_pwd", sh_my_pwd},
    {"my_ls", sh_my_ls},
    {"my_help", sh_my_help},
    {"my_mkdir", sh_my_mkdir},
    {"my_rmdir", sh_my_rmdir},
    {"my_touch", sh_my_touch},
    {"my_wc", sh_my_wc},
    {"my_clear", sh_my_clear},
    {"my_nano", sh_my_nano},
    {"my_compile", sh_my_compile}, 
    {"my_compile_cpp", sh_my_compile_cpp},
    {"my_run", sh_my_run},
    {"my_cat", sh_my_cat}, // <-- NEW
    {"my_rm", sh_my_rm},   // <-- NEW
    {NULL, NULL} 
};

// Helper function to find the built-in function pointer
static int (*sh_get_builtin_func(char *name))(char **args) {
// ... (existing code) ...
    for (int i = 0; builtin_commands[i].name != NULL; i++) {
        if (strcmp(name, builtin_commands[i].name) == 0) {
            return builtin_commands[i].func;
        }
    }
    return NULL;
}


/*********************************
 * COMPARISON FUNCTIONS for qsort()
 *********************************/
static int compare_by_name(const void *a, const void *b) {
// ... (existing code) ...
    int result = strcmp(((FileEntry *)a)->name, ((FileEntry *)b)->name);
    return reverse_sort ? -result : result;
}

static int compare_by_size(const void *a, const void *b) {
// ... (existing code) ...
    off_t size_a = ((FileEntry *)a)->size;
    off_t size_b = ((FileEntry *)b)->size;
    long result;

    if (size_a > size_b) result = -1;
    else if (size_a < size_b) result = 1;
    else result = 0;
    
    return reverse_sort ? -result : result;
}

static int compare_by_time(const void *a, const void *b) {
// ... (existing code) ...
    time_t time_a = ((FileEntry *)a)->mtime;
    time_t time_b = ((FileEntry *)b)->mtime;
    long result;

    if (time_a > time_b) result = -1;
    else if (time_a < time_b) result = 1;
    else result = 0;
    
    return reverse_sort ? -result : result;
}


/*********************************
 * 1. PARSING FUNCTION (Unchanged)
 *********************************/
char **sh_parse_line(char *line) {
// ... (existing code) ...
    int bufsize = SH_TOK_BUFSIZE, position = 0;
    char **tokens = malloc(bufsize * sizeof(char*));
    char *token;

    if (!tokens) {
        perror("my_shell: allocation error");
        exit(EXIT_FAILURE);
    }

    token = strtok(line, SH_TOK_DELIM); 
    while (token != NULL) {
        tokens[position] = token;
        position++;

        if (position >= bufsize) {
            bufsize += SH_TOK_BUFSIZE;
            tokens = realloc(tokens, bufsize * sizeof(char*));
            if (!tokens) {
                perror("my_shell: reallocation error");
                exit(EXIT_FAILURE);
            }
        }
        
        token = strtok(NULL, SH_TOK_DELIM);
    }
    tokens[position] = NULL;
    return tokens;
}

/*********************************
 * 2. HELPER FUNCTION (Unchanged)
 *********************************/
static void sh_print_path(char *path) {
// ... (existing code) ...
    if (strcmp(path, "/") == 0) {
        printf("  -> (root)\n");
        return;
    }

    char *path_copy = strdup(path); 
    if (path_copy == NULL) {
        perror("my_shell: strdup");
        return;
    }

    char *token = strtok(path_copy, "/");
    if (token == NULL && strcmp(path, "/") == 0) {
         printf("  -> (root)\n");
    }

    while (token != NULL) {
        printf("  -> %s\n", token);
        token = strtok(NULL, "/");
    }

    free(path_copy); 
}

/*********************************
 * 3. BUILT-IN COMMANDS
 *********************************/
// ... (sh_my_exit, sh_my_cd, sh_my_pwd, sh_my_ls are unchanged) ...
int sh_my_exit(char **args) {
    (void)args; 
    return 0; 
}
int sh_my_cd(char **args) {
    char cwd[1024]; 
    if (args[1] == NULL) {
        char *home_dir = getenv("HOME");
        if (home_dir == NULL) {
            fprintf(stderr, "my_shell: my_cd: HOME not set\n");
        } else {
            if (chdir(home_dir) != 0) {
                perror("my_shell: my_cd");
            }
        }
    } else {
        if (chdir(args[1]) != 0) {
            perror("my_shell: my_cd");
            return 1; 
        }
    }
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        sh_print_path(cwd);
    } else {
        perror("my_shell: getcwd");
    }
    return 1; 
}
int sh_my_pwd(char **args) {
    (void)args; 
    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        sh_print_path(cwd);
    } else {
        perror("my_shell: my_pwd");
    }
    return 1; 
}
int sh_my_ls(char **args) {
    DIR *d;
    struct dirent *dir;
    struct stat st;
    int (*comparator)(const void *, const void *) = compare_by_name; 
    size_t capacity = 10, count = 0;
    FileEntry *files = malloc(capacity * sizeof(FileEntry));
    reverse_sort = 0; 
    if (files == NULL) {
        perror("my_shell: my_ls: malloc");
        return 1;
    }
    if (args[1] != NULL) {
        if (strcmp(args[1], "size") == 0) {
            comparator = compare_by_size;
        } else if (strcmp(args[1], "mf") == 0) {
            comparator = compare_by_time;
        } else if (strcmp(args[1], "name") != 0) {
             fprintf(stderr, "my_shell: my_ls: invalid sort type '%s'. Using 'name' default.\n", args[1]);
        }
        if (args[2] != NULL && strcmp(args[2], "-r") == 0) {
            reverse_sort = 1;
        }
    }
    d = opendir(".");
    if (d == NULL) {
        perror("my_shell: my_ls: cannot open directory");
        free(files);
        return 1; 
    }
    while ((dir = readdir(d)) != NULL) {
        if (dir->d_name[0] != '.') { 
            if (count >= capacity) {
                capacity *= 2;
                files = realloc(files, capacity * sizeof(FileEntry));
                if (files == NULL) {
                    perror("my_shell: realloc");
                    closedir(d);
                    return 1;
                }
            }
            strncpy(files[count].name, dir->d_name, sizeof(files[count].name) - 1);
            files[count].name[sizeof(files[count].name) - 1] = '\0';
            if (stat(files[count].name, &st) == 0) {
                files[count].size = st.st_size;
                files[count].mtime = st.st_mtime;
            } else {
                files[count].size = 0;
                files[count].mtime = 0;
            }
            count++;
        }
    }
    closedir(d);
    if (count > 0) {
        qsort(files, count, sizeof(FileEntry), comparator);
    }
    printf("\n--- Directory Listing (%s, %s) ---\n", 
        args[1] ? args[1] : "name (default)", reverse_sort ? "Reverse" : "Normal");
    for (size_t i = 0; i < count; i++) {
        printf("%zu. %s\n", i + 1, files[i].name);
    }
    printf("-------------------------------------------\n");
    free(files);
    return 1; 
}
// ... (my_touch, my_mkdir, my_rmdir, my_wc, my_clear, my_nano are unchanged) ...
int sh_my_touch(char **args) {
    if (args[1] == NULL) {
        fprintf(stderr, "my_shell: my_touch: expected argument (file name)\n");
        return 1;
    }
    int fd = open(args[1], O_CREAT | O_WRONLY, S_IRUSR | S_IWUSR);
    if (fd == -1) {
        perror("my_shell: my_touch");
    } else {
        printf("File created or timestamp updated: %s\n", args[1]);
        close(fd);
    }
    return 1;
}
int sh_my_mkdir(char **args) {
    if (args[1] == NULL) {
        fprintf(stderr, "my_shell: my_mkdir: expected argument (directory name)\n");
        return 1;
    }
    if (mkdir(args[1], 0777) == 0) {
        printf("Directory created: %s\n", args[1]);
    } else {
        perror("my_shell: my_mkdir");
    }
    return 1;
}
int sh_my_rmdir(char **args) {
    if (args[1] == NULL) {
        fprintf(stderr, "my_shell: my_rmdir: expected argument (directory name)\n");
        return 1;
    }
    if (rmdir(args[1]) == 0) {
        printf("Directory removed: %s\n", args[1]);
    } else {
        perror("my_shell: my_rmdir");
    }
    return 1;
}
int sh_my_wc(char **args) {
    (void)args; 
    char buffer[256];
    size_t line_count = 0;
    while (fgets(buffer, sizeof(buffer), stdin) != NULL) {
        line_count++;
    }
    printf("\n--- Word Count ---\n");
    printf("Lines received: %zu\n", line_count);
    printf("------------------\n");
    clearerr(stdin);
    return 1;
}
int sh_my_clear(char **args) {
    (void)args;
    printf("\033[H\033[2J");
    fflush(stdout); 
    return 1;
}
int sh_my_nano(char **args) {
    if (args[1] == NULL) {
        fprintf(stderr, "my_shell: my_nano: expected file name\n");
        return 1;
    }
    char *filename = args[1];
    FILE *fp = fopen(filename, "w"); 
    if (fp == NULL) {
        perror("my_shell: my_nano: fopen");
        return 1;
    }
    printf("--- MyNano Editor ---\n");
    printf("Enter text. Press [Ctrl+D] on a new line to save and exit.\n");
    printf("---------------------\n");
    char *line = NULL;
    size_t len = 0;
    ssize_t nread;
    while ((nread = getline(&line, &len, stdin)) != -1) {
        if (fputs(line, fp) == EOF) {
            perror("my_shell: my_nano: fputs");
            break; 
        }
    }
    printf("---------------------\n");
    printf("File saved: %s\n", filename);
    free(line);
    fclose(fp);
    clearerr(stdin); 
    return 1;
}

// --- NEW BUILT-INS ---

/**
 * Built-in command: my_cat (print file contents)
 */
int sh_my_cat(char **args) {
    if (args[1] == NULL) {
        fprintf(stderr, "my_shell: my_cat: expected argument (file name)\n");
        return 1;
    }

    FILE *fp = fopen(args[1], "r");
    if (fp == NULL) {
        perror("my_shell: my_cat");
        return 1;
    }

    char buffer[4096];
    // Read and print file contents in chunks
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        printf("%s", buffer);
    }
    
    // Check if loop ended on an error
    if (ferror(fp)) {
        perror("my_shell: my_cat: read error");
    }

    fclose(fp);
    return 1;
}

/**
 * Built-in command: my_rm (delete a file)
 */
int sh_my_rm(char **args) {
    if (args[1] == NULL) {
        fprintf(stderr, "my_shell: my_rm: expected argument (file name)\n");
        return 1;
    }

    // unlink() is the system call to remove a file
    if (unlink(args[1]) != 0) {
        perror("my_shell: my_rm");
    } else {
        printf("File removed: %s\n", args[1]);
    }
    return 1;
}


// --- UPDATED: Help Message ---
int sh_my_help(char **args) {
    (void)args; 
    printf("--- MyShell Help ---\n");
    printf("These are the only commands available:\n");
    printf("  my_help           - Shows this help message.\n");
    printf("  my_clear          - Clears the terminal screen.\n");
    printf("  my_cd [dir]       - Changes the current directory.\n");
    printf("  my_pwd            - Prints the current working directory.\n");
    printf("  my_ls [option]    - Lists files with indexing and sorting.\n");
    printf("    Options: name [-r], size [-r], mf [-r]\n");
    printf("  my_mkdir [dir]    - Creates a new, empty directory.\n");
    printf("  my_rmdir [dir]    - Removes an empty directory.\n");
    printf("  my_touch [file]   - Creates a new file or updates its timestamp.\n");
    printf("  my_cat [file]     - Prints the contents of a file.\n"); // <-- NEW
    printf("  my_rm [file]      - Deletes a file.\n"); // <-- NEW
    printf("  my_nano [file]    - Simple text editor (overwrites file).\n");
    printf("  my_wc             - Counts lines received from input (useful for piping).\n"); 
    printf("\n");
    printf("  --- Advanced Commands ---\n");
    printf("  my_redirect       - Redirects output to a file (cmd > file).\n"); 
    printf("  my_pipe           - Pipes output from one command to another (cmd1 | cmd2).\n"); 
    printf("  my_compile ...    - Compiles C code using 'gcc'. (Usage: my_compile file.c -o file)\n");
    printf("  my_compile_cpp ...- Compiles C++ code using 'g++'. (Usage: my_compile_cpp file.cpp -o file)\n");
    printf("  my_run ./prog     - Runs a compiled program. (e.g., my_run ./file)\n");
    printf("\n");
    printf("  my_exit           - Exits the shell (or use Ctrl+D).\n");
    printf("--------------------\n");
    return 1; 
}

/*********************************
 * 4. EXTERNAL & ADVANCED EXECUTION
 *********************************/

int sh_launch(char **args) {
    pid_t pid, wpid;
    int status;

    if (args[0] == NULL) {
        return 1;
    }

    pid = fork(); 
    if (pid == 0) {
        // --- CHILD PROCESS ---
        // NEW: Reset signal handler for Ctrl+C to the default (terminate)
        signal(SIGINT, SIG_DFL); 
        
        if (execvp(args[0], args) == -1) {
            perror("my_shell"); 
        }
        exit(EXIT_FAILURE);

    } else if (pid < 0) {
        // PARENT PROCESS: Error forking
        perror("my_shell: fork");
    } else {
        // PARENT PROCESS: Wait for child
        do {
            wpid = waitpid(pid, &status, WUNTRACED);
            (void)wpid; 
        } while (!WIFEXITED(status) && !WIFSIGNALED(status));
    }

    return 1; // Continue looping
}

// ... (my_compile and my_compile_cpp are unchanged) ...
int sh_my_compile(char **args) {
    if (args[1] == NULL) {
        fprintf(stderr, "my_shell: my_compile: expected arguments for gcc\n");
        fprintf(stderr, "Usage: my_compile [file.c] -o [output_file] ...\n");
        return 1;
    }
    int i = 0;
    char *output_filename = NULL;
    while (args[i] != NULL) {
        if (strcmp(args[i], "-o") == 0 && args[i+1] != NULL) {
            output_filename = args[i+1];
        }
        i++;
    }
    char *gcc_args[i + 1]; 
    gcc_args[0] = "gcc";
    for (int j = 1; j < i; j++) {
        gcc_args[j] = args[j];
    }
    gcc_args[i] = NULL; 
    printf("--- Running GCC Compiler ---\n");
    int status = sh_launch(gcc_args);
    printf("--- Compilation Finished ---\n");
    if (status == 1 && output_filename != NULL) {
        if (chmod(output_filename, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH) == 0) {
            printf("Made '%s' executable.\n", output_filename);
        } else {
            perror("my_shell: chmod failed");
        }
    } else if (output_filename == NULL) {
        fprintf(stderr, "my_shell: my_compile: Warning: No '-o' flag found. Output file (a.out) may not be executable.\n");
    }
    return status;
}
int sh_my_compile_cpp(char **args) {
    if (args[1] == NULL) {
        fprintf(stderr, "my_shell: my_compile_cpp: expected arguments for g++\n");
        fprintf(stderr, "Usage: my_compile_cpp [file.cpp] -o [output_file] ...\n");
        return 1;
    }
    int i = 0;
    char *output_filename = NULL;
    while (args[i] != NULL) {
        if (strcmp(args[i], "-o") == 0 && args[i+1] != NULL) {
            output_filename = args[i+1];
        }
        i++;
    }
    char *gpp_args[i + 1]; 
    gpp_args[0] = "g++"; 
    for (int j = 1; j < i; j++) {
        gpp_args[j] = args[j];
    }
    gpp_args[i] = NULL; 
    printf("--- Running G++ (C++) Compiler ---\n");
    int status = sh_launch(gpp_args);
    printf("--- Compilation Finished ---\n");
    if (status == 1 && output_filename != NULL) {
        if (chmod(output_filename, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH) == 0) {
            printf("Made '%s' executable.\n", output_filename);
        } else {
            perror("my_shell: chmod failed");
        }
    } else if (output_filename == NULL) {
        fprintf(stderr, "my_shell: my_compile_cpp: Warning: No '-o' flag found. Output file (a.out) may not be executable.\n");
    }
    return status;
}

int sh_my_run(char **args) {
// ... (existing code, note the signal handler is in sh_launch) ...
    if (args[1] == NULL) {
        fprintf(stderr, "my_shell: my_run: expected program to run\n");
        fprintf(stderr, "Usage: my_run ./[program_name]\n");
        return 1;
    }
    printf("--- Running Program: %s ---\n", args[1]);
    int status = sh_launch(args + 1);
    printf("--- Program Finished ---\n");
    return status;
}

int sh_my_redirect(char **args) {
// ... (existing code) ...
    if (args[1] == NULL || args[2] == NULL) {
        fprintf(stderr, "my_shell: my_redirect: Usage: my_redirect [command] [file]\n");
        return 1;
    }
    char *command = args[1];
    char *filename = args[2];
    char **cmd_args = &args[1]; 
    int i = 1;
    while(args[i+1] != NULL) {
        i++;
    }
    filename = args[i];
    args[i] = NULL; 
    int (*builtin_func)(char **) = sh_get_builtin_func(command);
    if (builtin_func == NULL) {
         fprintf(stderr, "my_shell: my_redirect: command '%s' is not a redirectable built-in.\n", command);
         return 1;
    }
    pid_t pid, wpid;
    int status;
    int fd;
    pid = fork();
    if (pid == 0) {
        // --- CHILD PROCESS ---
        signal(SIGINT, SIG_DFL); // NEW: Reset Ctrl+C handler
        fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644); 
        if (fd < 0) {
            perror("my_shell: open");
            exit(EXIT_FAILURE);
        }
        if (dup2(fd, STDOUT_FILENO) < 0) {
            perror("my_shell: dup2");
            close(fd);
            exit(EXIT_FAILURE);
        }
        close(fd); 
        builtin_func(cmd_args);
        exit(EXIT_SUCCESS); 
    } else if (pid < 0) {
        perror("my_shell: fork");
    } else {
        // PARENT PROCESS
        do {
            wpid = waitpid(pid, &status, WUNTRACED);
            (void)wpid; 
        } while (!WIFEXITED(status) && !WIFSIGNALED(status));
    }
    return 1;
}

int sh_my_pipe(char **args) {
// ... (existing code) ...
    if (args[1] == NULL || args[2] == NULL) {
        fprintf(stderr, "my_shell: my_pipe: Usage: my_pipe [command1] [command2]\n");
        return 1;
    }
    char *cmd1 = args[1];
    char *cmd2 = args[2];
    char **cmd1_args = &args[1];
    char **cmd2_args = &args[2];
    args[2] = NULL; // Temporarily terminate cmd1's arg list
    int (*func1)(char **) = sh_get_builtin_func(cmd1);
    args[2] = cmd2; // Restore arg list
    int (*func2)(char **) = sh_get_builtin_func(cmd2);
    if (func1 == NULL || func2 == NULL) {
         fprintf(stderr, "my_shell: my_pipe: Both commands must be supported built-ins.\n");
         return 1;
    }
    int pipefd[2]; 
    pid_t pid1, pid2;
    int status;
    if (pipe(pipefd) == -1) {
        perror("my_shell: pipe");
        return 1;
    }
    // --- 1. Fork First Command (Writer) ---
    pid1 = fork();
    if (pid1 == 0) {
        // CHILD 1 (Writer)
        signal(SIGINT, SIG_DFL); // NEW: Reset Ctrl+C handler
        close(pipefd[0]); 
        if (dup2(pipefd[1], STDOUT_FILENO) == -1) {
            perror("my_shell: dup2 cmd1");
            exit(EXIT_FAILURE);
        }
        close(pipefd[1]); 
        args[2] = NULL;
        func1(cmd1_args);
        exit(EXIT_SUCCESS); 
    } else if (pid1 < 0) {
        perror("my_shell: fork cmd1");
        return 1;
    }
    // --- 2. Fork Second Command (Reader) ---
    pid2 = fork();
    if (pid2 == 0) {
        // CHILD 2 (Reader)
        signal(SIGINT, SIG_DFL); // NEW: Reset Ctrl+C handler
        close(pipefd[1]); 
        if (dup2(pipefd[0], STDIN_FILENO) == -1) {
            perror("my_shell: dup2 cmd2");
            exit(EXIT_FAILURE);
        }
        close(pipefd[0]); 
        func2(cmd2_args);
        exit(EXIT_SUCCESS); 
    } else if (pid2 < 0) {
        perror("my_shell: fork cmd2");
        return 1;
    }
    // --- 3. Parent Process ---
    close(pipefd[0]);
    close(pipefd[1]);
    waitpid(pid1, &status, 0);
    waitpid(pid2, &status, 0);
    return 1;
}


/*********************************
 * 5. COMMAND ROUTER (Unchanged)
 *********************************/
int sh_execute(char **args) {
    if (args[0] == NULL) {
        return 1;
    }
    
    // Check for "special" commands first
    if (strcmp(args[0], "my_redirect") == 0) { return sh_my_redirect(args); }
    if (strcmp(args[0], "my_pipe") == 0) { return sh_my_pipe(args); }
    if (strcmp(args[0], "my_compile") == 0) { return sh_my_compile(args); } 
    if (strcmp(args[0], "my_compile_cpp") == 0) { return sh_my_compile_cpp(args); }
    if (strcmp(args[0], "my_run") == 0) { return sh_my_run(args); }         

    // Check for simple built-in commands
    int (*builtin_func)(char **) = sh_get_builtin_func(args[0]);
    if (builtin_func != NULL) {
        return builtin_func(args);
    }
    
    // Not a command
    fprintf(stderr, "my_shell: command not found: %s\n", args[0]);
    fprintf(stderr, "Type 'my_help' for a list of available commands.\n");
    return 1; 
}
