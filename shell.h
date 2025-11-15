#ifndef SHELL_H
#define SHELL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <dirent.h> 
#include <sys/stat.h>
#include <fcntl.h> 
#include <signal.h> // <-- NEW: For signal handling

// --- NEW HEADERS FOR READLINE ---
#include <readline/readline.h>
#include <readline/history.h>

// --- MACROS ---
#define SH_TOK_BUFSIZE 64
#define SH_TOK_DELIM " \t\r\n\a" 

// --- FUNCTION PROTOTYPES ---

// 1. Core Loop (in main.c)
void shell_loop(void);

// 2. Parsing (in execution.c)
char **sh_parse_line(char *line); 

// 3. Execution (in execution.c)
int sh_execute(char **args);
int sh_launch(char **args); // For compile/run

// 4. Built-ins & Advanced Execution (in execution.c)
int sh_my_cd(char **args);
int sh_my_exit(char **args);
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

// --- ADVANCED COMMANDS ---
int sh_my_redirect(char **args); 
int sh_my_pipe(char **args);     

#endif // SHELL_H
