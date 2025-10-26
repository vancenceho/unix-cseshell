#ifndef BUILTIN_H
#define BUILTIN_H

#define CMD_EXIT 0  // Denotes the "exit" built-in command
#define CMD_OTHR 1  // Denotes non-exit built-in / system commands
#define CMD_BLNK 2  // Denotes blank input (no command)

#define BUILTIN_CMD_CD        "cd"        // Changes the current directory of the shell to the specified path
                                          // If no path is given, it defaults to the user's home directory.
#define BUILTIN_CMD_HELP      "help"      // List all builtin commands in the shell
#define BUILTIN_CMD_EXIT      "exit"      // Exits the shell
#define BUILTIN_CMD_USAGE     "usage"     // Provides a brief usage guide for the shell and its built-in command
#define BUILTIN_CMD_ENV       "env"       // Lists all the environment variables currently set in the shell
#define BUILTIN_CMD_SETENV    "setenv"    // Sets or modifies an environment variable for this shell session
#define BUILTIN_CMD_UNSETENV  "unsetenv"  // Removes an environment variable from the shell
#define BUILTIN_CMD_CLEAR     "clear"     // Clears the shell terminal

const char *builtin_commands[];         // List of all supported built-in commands.
int (*builtin_command_func[])(char **); // List of all supported handler functions for built-in commands.

/**
 * Returns the number of supported built-in commands.
 *
 * @returns The number of supported built-in commands.
 */
int num_builtin_commands(void);

int set_env_var(char **args);

#endif
