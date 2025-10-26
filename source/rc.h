#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "builtin.h"
#include "output.h"

#define MAX_LINE_LENGTH 1024  // Defines the maximum command line length the user can enter
#define MAX_ARGS 64           // Defines the maximum number of arguments per command

void read_command_from_rc(char **cmd, char *line);
int process_command(char **cmd);
int exec_rc_file();
