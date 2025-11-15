MyShell - A Custom C Shell for Linux

This is a custom, sandboxed POSIX-like shell written in C as an operating systems project. It does not run external Linux commands by default (like ls or cat). Instead, it provides its own complete ecosystem of built-in commands, including file management, an editor, and wrappers for the gcc and g++ compilers.

This shell demonstrates core OS concepts like process management (fork, execvp, waitpid), file system manipulation (opendir, stat, unlink), I/O redirection (dup2, open), piping (pipe), and signal handling.

Features

Command History: Uses the GNU readline library for Up-Arrow history and line editing.

Custom File System Commands:

my_ls: A powerful ls implementation with sorting by name, size, or modification date (mf), including reverse (-r) order.

my_cd: Changes directory and displays the new path.

my_pwd: Displays the current path in a formatted tree.

my_cat: Prints file contents to the screen.

my_touch: Creates new empty files.

my_mkdir / my_rmdir: Creates and removes directories.

my_rm: Deletes files.

Built-in Utilities:

my_nano: A simple line-by-line text editor to create and save files.

my_clear: Clears the terminal screen.

my_help: Displays a list of all available commands.

Compiler & Runner:

my_compile: A wrapper for gcc to compile C programs.

my_compile_cpp: A wrapper for g++ to compile C++ programs.

my_run: A wrapper to execute compiled programs.

Advanced OS Features:

my_pipe: Pipes the output of one built-in command to the input of another (e.g., my_pipe my_ls my_wc).

my_redirect: Redirects the output of a built-in command to a file (e.g., my_redirect my_ls name files.txt).

Signal Handling: Correctly handles Ctrl+C (SIGINT) by terminating the running child process (like my_run ./game) without killing the shell itself.

How to Build and Run

This project is built for a Linux (Debian/Ubuntu-based) environment.

1. Install Dependencies

The readline library is required for command history.

sudo apt-get update
sudo apt-get install libreadline-dev


2. Compile

A Makefile is included. Simply run make to compile the project.

make


This will create the my_shell executable.

3. Run

Execute the compiled program to start the shell.

./my_shell


You will be greeted with the my_shell>  prompt. Type my_help to see all available commands.

Command Reference

Command

Usage

Description

Navigation





my_cd [dir]

my_cd ..

Changes the current directory and prints the new path.

my_pwd

my_pwd

Prints the current working directory in a formatted list.

my_ls

my_ls [name|size|mf] [-r]

Lists files with indexing. Sorts by name, size, or modification date.

File Management





my_cat [file]

my_cat hello.c

Prints the contents of a file to the screen.

my_rm [file]

my_rm hello.c

Deletes a file.

my_touch [file]

my_touch new.txt

Creates a new, empty file.

my_mkdir [dir]

my_mkdir new_folder

Creates a new directory.

my_rmdir [dir]

my_rmdir new_folder

Removes an empty directory.

Utilities





my_nano [file]

my_nano file.txt

Opens a simple line-by-line editor to write to a file. (Ctrl+D to save).

my_help

my_help

Shows the help message with all commands.

my_clear

my_clear

Clears the terminal screen.

my_exit

my_exit

Exits the shell.

Compiling





my_compile ...

my_compile test.c -o test

Compiles C code using gcc. Requires -o flag.

my_compile_cpp ...

my_compile_cpp test.cpp -o test

Compiles C++ code using g++. Requires -o flag.

my_run ...

my_run ./test

Runs a compiled executable.

Advanced





my_pipe ...

my_pipe my_ls my_wc

Pipes output of command 1 to input of command 2.

my_redirect ...

my_redirect my_ls files.txt

Redirects output of a command to a file.
