# Compiler
CC = gcc

# Compiler flags
# -Wall -Wextra = Show all important warnings
# -std=c99 = Use the C99 standard
# -g = Include debugging symbols
CFLAGS = -Wall -Wextra -std=c99 -g

# Linker flags
# -lreadline = Link the GNU Readline library
LDFLAGS = -lreadline

# Target executable name
TARGET = my_shell

# Source files
SRCS = main.c execution.c

# Object files (derived from source files)
OBJS = $(SRCS:.c=.o)

# The default 'all' target builds the final program
all: $(TARGET)

# Rule to link the final program
$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

# Rule to compile a .c file into a .o file
%.o: %.c shell.h
	$(CC) $(CFLAGS) -c $< -o $@

# Rule to clean up old build files
clean:
	rm -f $(OBJS) $(TARGET)

# Phony targets aren't actual files
.PHONY: all clean
