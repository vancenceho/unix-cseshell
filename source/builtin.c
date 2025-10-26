#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "builtin.h"
#include "output.h"

#define USAGE_CD \
  TEXT_YELLOW "\nOverview\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_CD COLOR_RESET " [dir_name]\n\n" \
  TEXT_YELLOW "Description\n" COLOR_RESET \
  "    Changes the current working directory (CWD) of " SHELL_NAME " to the specified directory.\n" \
  "    Uses the same syntax (e.g. \"..\", \"~\", etc.) as a normal command-line cd.\n\n" \
  TEXT_YELLOW "Examples\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_CD COLOR_RESET " ~           " \
  TEXT_GREEN "    - Specifies the home directory as the new CWD (same for leaving dir_name blank).\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_CD COLOR_RESET " -           " \
  TEXT_GREEN "    - Specifies the previous directory as the new CWD.\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_CD COLOR_RESET " path/to/dir " \
  TEXT_GREEN "    - Specifies the relative directory as the new CWD.\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_CD COLOR_RESET " /path/to/dir" \
  TEXT_GREEN "    - Specifies the absolute directory as the new CWD.\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_CD COLOR_RESET " \"/some dir\" " \
  TEXT_GREEN "    - Specifies the space-containing directory as the new CWD (note: quotation (\") marks)." \
  COLOR_RESET

#define USAGE_HELP \
  TEXT_YELLOW "\nOverview\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_HELP "\n\n" \
  TEXT_YELLOW "Description\n" COLOR_RESET \
  "    Displays the general overview of supported commands for " SHELL_NAME ".\n" \
  "    Includes both supported built-in and system commands.\n\n" \
  TEXT_YELLOW "See Also\n" \
  "    " TEXT_CYAN BUILTIN_CMD_USAGE COLOR_RESET " - Check how to use each built-in command."

#define USAGE_EXIT \
  TEXT_YELLOW "\nOverview\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_EXIT "\n\n" \
  TEXT_YELLOW "Description\n" COLOR_RESET \
  "    Terminates " SHELL_NAME " gracefully."

#define USAGE_USAGE \
  TEXT_YELLOW "\nOverview\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_USAGE COLOR_RESET " cmd_name\n\n" \
  TEXT_YELLOW "Description\n" COLOR_RESET \
  "    Provides a brief description of how to use a built-in command.\n" \
  "    If you're seeing this, you already know how to use the command!\n\n" \
  TEXT_YELLOW "Examples\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_USAGE COLOR_RESET " " BUILTIN_CMD_HELP " " \
  TEXT_GREEN "    - Shows how to use the '" BUILTIN_CMD_HELP "' command.\n"\
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_USAGE COLOR_RESET " " BUILTIN_CMD_CD "   " \
  TEXT_GREEN "    - Shows how to use the '" BUILTIN_CMD_CD "' command (note: no additional arguments).\n"\
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_USAGE COLOR_RESET " " BUILTIN_CMD_USAGE \
  TEXT_GREEN "    - Redirects you back to this page.\n\n" \
  TEXT_YELLOW "See Also\n" \
  "    " TEXT_CYAN BUILTIN_CMD_HELP COLOR_RESET " - View all built-in and system commands."

#define USAGE_ENV \
  TEXT_YELLOW "\nOverview\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_ENV "\n\n" \
  TEXT_YELLOW "Description\n" COLOR_RESET \
  "    Lists all system environment variables.\n" \
  "    This includes variables set within " SHELL_NAME " and those already set by the host system.\n\n" \
  TEXT_YELLOW "See Also\n" \
  "    " TEXT_CYAN BUILTIN_CMD_SETENV COLOR_RESET "   - Set session-specific environment variables.\n" \
  "    " TEXT_CYAN BUILTIN_CMD_UNSETENV COLOR_RESET " - Un-set session-specific environment variables."

#define USAGE_SETENV \
  TEXT_YELLOW "\nOverview\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_SETENV COLOR_RESET " ENV=VALUE\n\n" \
  TEXT_YELLOW "Description\n" COLOR_RESET \
  "    Sets or modifies an environment variable for this shell session.\n" \
  "    These environment variables will not persist once " SHELL_NAME " terminates.\n" \
  TEXT_YELLOW "Examples\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_SETENV COLOR_RESET " VALUE=test    " \
  TEXT_GREEN "    - Sets value of 'test' to environment variable VALUE.\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_SETENV COLOR_RESET " NAGUS=\"lovesC\"" \
  TEXT_GREEN "    - Sets value of '\"lovesC\"' to environment variable NAGUS.\n\n" \
  TEXT_YELLOW "See Also\n" \
  "    " TEXT_CYAN BUILTIN_CMD_ENV COLOR_RESET "      - View session-specific environment variables.\n" \
  "    " TEXT_CYAN BUILTIN_CMD_UNSETENV COLOR_RESET " - Un-set session-specific environment variables."

#define USAGE_UNSETENV \
  TEXT_YELLOW "\nOverview\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_UNSETENV COLOR_RESET " ENV\n\n" \
  TEXT_YELLOW "Description\n" COLOR_RESET \
  "    Removes an environment variable for this shell session.\n" \
  "    These changes will not persist once " SHELL_NAME " terminates.\n\n" \
  TEXT_YELLOW "Examples\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_UNSETENV COLOR_RESET " VALUE" \
  TEXT_GREEN "    - Removes VALUE environment variable.\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_UNSETENV COLOR_RESET " NAGUS" \
  TEXT_GREEN "    - Removes NAGUS environment variable.\n\n" \
  TEXT_YELLOW "See Also\n" \
  "    " TEXT_CYAN BUILTIN_CMD_ENV COLOR_RESET "    - View session-specific environment variables.\n" \
  "    " TEXT_CYAN BUILTIN_CMD_SETENV COLOR_RESET " - Set session-specific environment variables."

#define USAGE_CLEAR \
  TEXT_YELLOW "\nOverview\n" \
  COLOR_RESET "    $ " TEXT_CYAN BUILTIN_CMD_CLEAR COLOR_RESET "\n\n" \
  TEXT_YELLOW "Description\n" COLOR_RESET \
  "    Clears (resets) the shell terminal."

#define NO_CMD_ERROR    "Expecting command '%s' but no command received."
#define NO_ARG_WARNING  "'%s' does not support arguments."
#define ONE_ARG_WARNING "'%s' only supports one argument."
#define SUGGEST_USAGE   "Run 'usage %s' for more information."

#define INTRO_MSG \
  TEXT_GREEN "\n" \
  "==================================\n" \
  "        🐚   " SHELL_NAME "   🐚        \n" TEXT_CYAN \
  "    A simple, customised shell    \n" \
  "     for Unix-based systems.      \n" TEXT_GREEN \
  "                                  \n" \
  "            Created by            \n" TEXT_CYAN \
  "   Ashley    Vancence    Zayne    \n" TEXT_GREEN \
  "                                  \n" \
  "             Features             \n" TEXT_CYAN \
  "     Resource Usage Feedback      \n" \
  "        Keyboard Shortcuts        \n" \
  "    Inclusive Error Messaging     \n" TEXT_GREEN \
  "                                  \n" \
  "   Available built-in commands    \n" TEXT_CYAN \
  "   cd    help    usage    clear   \n" \
  "  env   setenv   unsetenv   exit  \n" TEXT_GREEN \
  "                                  \n" \
  "    Available system commands     \n" TEXT_CYAN \
  "  sys   dspawn   dcheck   backup  \n" TEXT_GREEN \
  "==================================" \
  COLOR_RESET

#define LOGOUT_MSG \
  TEXT_BLUE "\n" \
  "==================================\n" \
  " 🐚 Thanks for using " SHELL_NAME " 🐚  \n" \
  "==================================\n" \
  COLOR_RESET

/* List of all supported built-in commands */
const char *builtin_commands[] = {
  BUILTIN_CMD_CD,
  BUILTIN_CMD_HELP,
  BUILTIN_CMD_EXIT,
  BUILTIN_CMD_USAGE,
  BUILTIN_CMD_ENV,
  BUILTIN_CMD_SETENV,
  BUILTIN_CMD_UNSETENV,
  BUILTIN_CMD_CLEAR
};

/* List of all usage descriptions for the built-in commands */
const char *builtin_descriptions[] = {
  USAGE_CD,
  USAGE_HELP,
  USAGE_EXIT,
  USAGE_USAGE,
  USAGE_ENV,
  USAGE_SETENV,
  USAGE_UNSETENV,
  USAGE_CLEAR
};

/**
 * Returns the number of built-in commands declared in `builtin-commands`.
 *
 * @returns The number of supported built-in commands.
 */
int num_builtin_commands(void)
{
  return sizeof(builtin_commands) / sizeof(char *);
}

/* Stores the previous working directory */
char prev_dir[PATH_MAX];

/* Declaration of environ; defined in the C standard library */
extern char **environ;

/**
 * Navigates to the specified directory.
 *
 * @details
 * The "cd" command takes in an optional argument
 * specifying the relative/absolute directory to navigate to.
 * It then changes the current working directory of the shell based on
 * the specified directory, if it exists.
 *
 * @example
 * cd /               // Navigates to the root directory
 * cd /path/to/dir    // Navigates to the absolute path, if it exists
 * cd path/to/dir     // Navigates to the relative path, if it exists
 *
 * @example
 * cd                 // Navigates to the home directory
 * cd ~               // Navigates to the home directory
 * cd ~/path/to/dir   // Navigates to the relative path, if it exists
 *
 * @example
 * cd "dir w spaces"  // Navigates to the directory, if it exists
 * cd -               // Navigates to the previous working directory
 *
 * @param args
 * Additional argument(s) for the "cd" command.
 * Minimally expecting `args[0] = "cd"`.
 * If path is specified and does not contain "", expecting `args[1] = <path>`.
 * If path is specified and contains "", parse `args[1]` to `args[N]` as one argument,
 * where `N >= 1`, `args[1][0] = '"'` and `args[N][-1] = '"'`.
 * All other arguments are ignored.
 *
 * @returns `CMD_OTHR` to signal continuation of shell cycle.
 */
int shell_cd(char **args)
{
  if (args[0] == NULL || strcmp(args[0], BUILTIN_CMD_CD) != 0)
  {
    print_error(NO_CMD_ERROR, BUILTIN_CMD_CD);
    return CMD_OTHR;
  }

  // Determine the path to navigate to
  char path[PATH_MAX] = "~";
  if (args[1] != NULL)
  {
    const int quote = args[1][0] == '"';
    memcpy(path, args[1] + quote, strlen(args[1]) - quote + 1);

    // Handle multiple space-separated "arguments" joined via ""
    if (quote)
    {
      // Concatenate remaining space-separated path argument(s)
      for (int i = 2; args[i] != NULL; i++)
      {
        snprintf(path, strlen(path) + strlen(args[i]) + 2, "%s %s", path, args[i]);
      }

      // Remove end-quote character
      if (path[strlen(path) - 1] != '"')
      {
        print_warning("Expecting closing end-quotes (\") but none found.");
      }
      else
      {
        path[strlen(path) - 1] = '\0';
      }
    }

    // Handle unsupported additional arguments
    else if (args[2] != NULL)
    {
      print_warning(ONE_ARG_WARNING "\n" SUGGEST_USAGE, BUILTIN_CMD_CD, BUILTIN_CMD_CD);
    }
  }

  // Determine current working directory
  char curr_dir[PATH_MAX];
  if (getcwd(curr_dir, sizeof(curr_dir)) == NULL)
  {
    // Current workimg directory is unreachable
    *curr_dir = '\0';
  }

  // Handle special paths ("-" and "~")
  // Relative paths are handled by chdir
  if (strcmp(path, "-") == 0)
  {
    if (*prev_dir == '\0')
    {
      print_error("No previous working directory.");
      return CMD_OTHR;
    }
    memcpy(path, prev_dir, sizeof(path));
  }
  else if (path[0] == '~')
  {
    const char *curr_env = getenv("HOME");
    memcpy(path + strlen(curr_env), path + 1, strlen(path));
    memcpy(path, curr_env, strlen(curr_env));
  }

  // Perform the working directory switch
  if (chdir(path))
  {
    // An error occurred while trying to change working directory
    print_error("Unable to change working directory.\n%s: %s", strerror(errno), path);
  }
  else
  {
    // Working directory successfully changed, update previous working directory
    memcpy(prev_dir, curr_dir, sizeof(prev_dir));
  }

  // Perform cleaning
  memset(&curr_dir[0], 0, PATH_MAX);
  memset(&path, 0, PATH_MAX);

  return CMD_OTHR;
}

/**
 * Prints out all built-in commands to the shell terminal.
 *
 * @param _args Unsupported additional arguments for the "help" command.
 *
 * @returns `CMD_OTHR` to signal continuation of shell cycle.
 */
int shell_help(char **_args)
{
  if (_args[0] == NULL || strcmp(_args[0], BUILTIN_CMD_HELP) != 0)
  {
    print_error(NO_CMD_ERROR, BUILTIN_CMD_HELP);
    return CMD_OTHR;
  }

  // Handle unsupported additional arguments
  else if (_args[1] != NULL)
  {
    print_warning(NO_ARG_WARNING "\n" SUGGEST_USAGE, BUILTIN_CMD_HELP, BUILTIN_CMD_HELP);
  }

  print_line(INTRO_MSG);
  return CMD_OTHR;
}

/**
 * Returns the the command code to terminate the shell on "exit" command.
 *
 * @param _args Unsupported additional arguments for the "exit" command.
 *
 * @returns `CMD_EXIT` to signal shell termination.
 *          `CMD_OTHR` is returned when an unexpected error occurs.
 */
int shell_exit(char **_args)
{
  if (_args[0] == NULL || strcmp(_args[0], BUILTIN_CMD_EXIT) != 0)
  {
    print_error(NO_CMD_ERROR, BUILTIN_CMD_EXIT);
    return CMD_OTHR;
  }

  // Handle unsupported additional arguments
  else if (_args[1] != NULL)
  {
    print_warning(NO_ARG_WARNING "\n" SUGGEST_USAGE, BUILTIN_CMD_EXIT, BUILTIN_CMD_EXIT);
  }

  print_line(LOGOUT_MSG);
  return CMD_EXIT;
}

/**
 * Gives a brief description of how to use a specified built-in command.
 *
 * @details
 * Each description should contain the following information:
 *    1. The name and long form (optional) of the command.
 *    2. The supported arguments and their formats (if applicable).
 *    3. A short description of what the command does.
 *    4. A short description of each argument.
 *    5. Helpful examples, if applicable.
 *
 * @param args
 * Additional argument(s) for the "usage" command.
 * Minimally expecting `args[0] = "usage"` and `args[1]` to be one of the built-in commands.
 * All other arguments are ignored.
 *
 * @returns `CMD_OTHR` to signal continuation of shell cycle.
 */
int shell_usage(char **args)
{
  if (args[0] == NULL || strcmp(args[0], BUILTIN_CMD_USAGE) != 0)
  {
    print_error(NO_CMD_ERROR, BUILTIN_CMD_USAGE);
    return CMD_OTHR;
  }

  // Ensure that args[1] is defined
  else if (args[1] == NULL)
  {
    print_error("Expecting built-in command.\n" SUGGEST_USAGE, BUILTIN_CMD_USAGE);
    return CMD_OTHR;
  }

  // Handle unsupported additional arguments
  else if (args[2] != NULL && strcmp(args[1], BUILTIN_CMD_USAGE))
  {
    print_warning(ONE_ARG_WARNING "\n" SUGGEST_USAGE, BUILTIN_CMD_USAGE, BUILTIN_CMD_USAGE);
  }

  // Find the command from the list of built-in commands
  for (int command_index = 0; command_index < num_builtin_commands(); command_index++)
  {
    if (strcmp(args[1], builtin_commands[command_index]) == 0)
    {
      print_line("%s", builtin_descriptions[command_index]);
      return CMD_OTHR;
    }
  }

  // Otherwise, the built-in command does not exist
  print_warning("%s is not a built-in command.\n" SUGGEST_HELP, args[1]);

  return CMD_OTHR;
}

/**
 * Lists all system environment variables (including those outside of shell).
 *
 * @param _args Unsupported additional arguments for the "env" command.
 *
 * @returns `CMD_OTHR` to signal continuation of shell cycle.
 */
int list_env(char **_args)
{
  if (_args[0] == NULL || strcmp(_args[0], BUILTIN_CMD_ENV) != 0)
  {
    print_error(NO_CMD_ERROR, BUILTIN_CMD_ENV);
    return CMD_OTHR;
  }

  // Handle unsupported additional arguments
  else if (_args[1] != NULL)
  {
    print_warning(NO_ARG_WARNING "\n" SUGGEST_USAGE, BUILTIN_CMD_ENV, BUILTIN_CMD_ENV);
  }

  for (char **env = environ; *env; env++)
  {
    print_line("    %s", *env);
  }
  return CMD_OTHR;
}

/**
 * Sets an environment variable.
 *
 * @details
 * The "setenv" command takes in one argument of the format "<variable>=<value>".
 * If the argument specified is valid, the environment variable is processed.
 * Otherwise, an error is thrown outlining the format.
 *
 * @param args
 * Additional argument(s) for the "setenv" command.
 * Minimally expecting `args[0] = "setenv"` and `args[1]` of the format specified above.
 * All other arguments are ignored.
 *
 * @returns `CMD_OTHR` to signal continuation of shell cycle.
 */
int set_env_var(char **args)
{

  if (args[0] == NULL || strcmp(args[0], BUILTIN_CMD_SETENV) != 0)
  {
    print_error(NO_CMD_ERROR, BUILTIN_CMD_SETENV);
    return CMD_OTHR;
  }

  // Ensure that args[1] follows the required format
  else if (args[1] == NULL || strchr(args[1] + 1, '=') == NULL)
  {
    print_error("Expecting variable name and value to set, formatted as \"ENV=VALUE\".\n" SUGGEST_USAGE, BUILTIN_CMD_SETENV);
    return CMD_OTHR;
  }

  // Handle unsupported additional arguments
  else if (args[2] != NULL)
  {
    print_warning(ONE_ARG_WARNING "\n" SUGGEST_USAGE, BUILTIN_CMD_SETENV, BUILTIN_CMD_SETENV);
  }

  setenv(strtok(args[1], "="), strtok(NULL, "="), 1);
  return CMD_OTHR;
}

/**
 * Unsets an environment variable.
 *
 * @details
 * The "unsetenv" command takes in one argument representing the variable name.
 * The environment variable will be attempted to be unset whether the variable name is valid or not.
 *
 * @param args
 * Additional argument(s) for the "unsetenv" command.
 * Minimally expecting `args[0] = "unsetenv"` and `args[1]` to be defined.
 * All other arguments are ignored.
 *
 * @returns `CMD_OTHR` to signal continuation of shell cycle.
 */
int unset_env_var(char **args)
{
  if (args[0] == NULL || strcmp(args[0], BUILTIN_CMD_UNSETENV) != 0)
  {
    print_error(NO_CMD_ERROR, BUILTIN_CMD_UNSETENV);
    return CMD_OTHR;
  }

  // Ensure that args[1] is defined
  else if (args[1] == NULL)
  {
    print_error("Expecting variable name to un-set.\n" SUGGEST_USAGE, BUILTIN_CMD_UNSETENV);
    return CMD_OTHR;
  }

  // Handle unsupported additional arguments
  else if (args[2] != NULL)
  {
    print_warning(ONE_ARG_WARNING "\n" SUGGEST_USAGE, BUILTIN_CMD_UNSETENV, BUILTIN_CMD_UNSETENV);
  }

  unsetenv(args[1]);
  return CMD_OTHR;
}

/**
 * Clears the shell terminal.
 *
 * @param _args Unsupported additional arguments for the "clear" command.
 *
 * @returns `CMD_OTHR` to signal continuation of shell cycle.
 */
int clear(char **_args)
{
  if (_args[0] == NULL || strcmp(_args[0], BUILTIN_CMD_CLEAR) != 0)
  {
    print_error(NO_CMD_ERROR, BUILTIN_CMD_CLEAR);
    return CMD_OTHR;
  }

  // Handle unsupported additional arguments
  else if (_args[1] != NULL)
  {
    print_warning(NO_ARG_WARNING "\n" SUGGEST_USAGE, BUILTIN_CMD_CLEAR, BUILTIN_CMD_CLEAR);
  }

  clear_screen();
  return CMD_OTHR;
}

/* List of all supported handler functions for built-in commands */
int (*builtin_command_func[])(char **) = {
  &shell_cd,      // builtin_command_func[0]: cd
  &shell_help,    // builtin_command_func[1]: help
  &shell_exit,    // builtin_command_func[2]: exit
  &shell_usage,   // builtin_command_func[3]: usage
  &list_env,      // builtin_command_func[4]: env
  &set_env_var,   // builtin_command_func[5]: setenv
  &unset_env_var, // builtin_command_func[6]: unsetenv
  &clear,         // builtin_command_func[7]: clear
};
