#
# A simple makefile for managing build of project composed of C source files.
# Adapted from https://web.stanford.edu/class/archive/cs/cs107/cs107.1174/guide_make.html.
#

# Set the C compiler as gcc.
# It is likely that default C compiler is already gcc,
# but explicitly set, just to be sure.
CC = gcc

# The CFLAGS variable sets compile flags for gcc:
#  -g        compile with debug information
#  -Wall     give verbose compiler warnings
CFLAGS = -g -Wall

# Declare directory macros to be used throughout the rest of the makefile.
ROOT_DIR = ./source
SRC_DIR = $(ROOT_DIR)/system_programs
BIN_DIR = ./bin

# This section lists the files that are part of the project.
# Edit the makefile here if any files are created / renamed.
SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(BIN_DIR)/%)

MAIN_SRC = $(ROOT_DIR)/shell.c
BUILTIN_SRC = $(ROOT_DIR)/builtin.c
OUTPUT_SRC = $(ROOT_DIR)/output.c
TRIE_SRC = $(ROOT_DIR)/trie.c
RC_SRC = $(ROOT_DIR)/rc.c
MAIN_EXEC = cseshell

# Special rule for main executable
all: $(OBJECTS) $(MAIN_EXEC)

$(BIN_DIR)/%: $(SRC_DIR)/%.c $(OUTPUT_SRC)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $^

$(MAIN_EXEC): $(MAIN_SRC) $(BUILTIN_SRC) $(OUTPUT_SRC) $(TRIE_SRC) $(RC_SRC)
	$(CC) $(CFLAGS) -o $@ $^

# Phony means not a "real" target, it doesn't build anything.
# The phony target "clean" is used to remove all compiled object files and the executable.
.PHONY: clean

clean:
	rm -f $(OBJECTS) $(MAIN_EXEC)
