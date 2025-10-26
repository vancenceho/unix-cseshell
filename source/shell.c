#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include "builtin.h"
#include "output.h"
#include "rc.h"
#include "trie.h"

#define LOGIN_MSG \
  TEXT_GREEN \
  "==================================\n" \
  "    🐚 Welcome to " SHELL_NAME " 🐚     \n" \
  " "        SUGGEST_HELP          " \n" \
  "==================================" \
  COLOR_RESET
#define BIN_PATH "/bin/"

/* Handling terminal output */

struct termios orig_termios;        // The general terminal interface object
char prev_cmd[MAX_LINE_LENGTH];     // Holds the previous (valid) command and its arguments

/**
 * Disables reading of input character-by-character without echoing to terminal.
 */
void disable_raw_mode(void)
{
  tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}

/**
 * Allow reading of input character-by-character without echoing to terminal.
 */
void enable_raw_mode(void)
{
  tcgetattr(STDIN_FILENO, &orig_termios);
  atexit(disable_raw_mode);

  struct termios raw = orig_termios;
  raw.c_lflag &= ~(ECHO | ICANON);
  tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

/* Handles command processing */

/**
 * Tokenizes command string into command keyword and its argument(s).
 *
 * @details
 * The function performs tokenization on whitespaces, except when escaped (i.e. "\ ").
 * For escaped space characters, the function replaces "\ " with "\033" before tokenization,
 * and reverts the replacement after tokenization.
 *
 * @param cmd Resultant tokenized array of command and argument(s).
 * @param line Command string to tokenize.
 */
void tokenize_command(char **cmd, char *line)
{
  const char *delims = " \n";
  const char temp = '\033';

  // Replace "\ " with temp
  const size_t length = strlen(line);
  char new_line[length + 1];
  int j = 0;
  for (int i = 0; i < length; i++, j++)
  {
    int skip = line[i] == '\\' && i + 1 < length && line[i + 1] == ' ';
    new_line[j] = skip ? temp : line[i];
    i += skip;
  }
  new_line[j] = '\0';

  // Parse the command line into words and store them
  char *command_token = strtok(new_line, delims);
  int tokens = 0;
  while (command_token != NULL)
  {
    cmd[tokens] = strdup(command_token); // Duplicate the token

    // Replace temp with ' '
    for (int i = 0; i < strlen(cmd[tokens]); i++)
    {
      cmd[tokens][i] = cmd[tokens][i] == temp ? ' ' : cmd[tokens][i];
    }

    command_token = strtok(NULL, delims);
    if (++tokens == MAX_ARGS - 1)
    {
      print_error("Maximum number of arguments reached.");
      break;
    }
  }
  cmd[tokens] = NULL; // Null-terminate the cmd array to mark the end of arguments
  memset(&new_line[0], 0, sizeof(new_line)); // Clean up
}

/**
 * Reads and parses user input to obtain user command.
 *
 * @details
 * The function reads each user input character by character.
 * If it encounters special characters (see below), it handles it accordingly.
 * Else, it stores the input to a character array representing the command line.
 * The command line is later tokenized (by spaces) into the resultant command and argument(s).
 *
 * Special characters and their respective behaviours include:
 *    NEWLINE     '\n'              Terminates prompting for user input and processes command.
 *    BACKSPACE   '\b'              Removes the previous character from the user input.
 *    TAB         '\t'              Auto-completes user input, if possible.
 *    UP ARROW    '\033', '[', 'A'  Overwrites user input with the previous command, if available.
 *
 * @param cmd Resultant tokenized array of command and argument(s).
 */
void read_command(char **cmd)
{
  char line[MAX_LINE_LENGTH]; // Stores the current command line input
  int count = 0;              // Keeps track of the number of characters read
  char current_char;          // Stores the current character being processed

  enable_raw_mode();
  do
  {
    current_char = (char) getchar();

    // Check if command has exceeded the maximum length
    if (count == MAX_LINE_LENGTH)
    {
      print_error("Command is too long, unable to process.");
      continue;
    }

    switch (current_char)
    {
      // Handle UP ARROW
      case '\033':
        clear_predictions();

        getchar(); // ignore '['
        if (strlen(prev_cmd) && (char) getchar() == 'A')
        {
          // Overwrite the stored user input
          memcpy(line, prev_cmd, sizeof(line));
          count = strlen(line);
          rewrite_prompt(line);
        }

        // Other arrow keys not supported; ignore them
        break;

      // Handle BACKSPACE
      case 8:
      case 127:
        clear_predictions();

        if (count > 0)
        {
          line[--count] = '\0';
          printf("\b \b");
          fflush(stdout);
        }
        break;

      // Handle TAB
      case 9:
        // Pre-emptively obtain command argument(s)
        line[count] = '\0';
        char *curr_args[MAX_ARGS];
        tokenize_command(curr_args, line);

        /**
         * Description: Commands requiring auto-completion
         * Behaviour: auto-completes until the first split / valid word.
         *
         * `curr_args[0]` - completing command keyword
         * Possible keywords are all built-in and system commands.
         *
         * `curr_args[1]` - completing first argument
         * Only `cd` and `usage` should support this feature;
         * `setenv` and `unsetenv` do not require auto-completion.
         *
         * Case `usage`: complete command keyword
         * Same as `curr_args[0]` case as described above.
         *
         * Case `cd`: complete path (one level deep)
         * Suggest current-level file / directory names to complete to.
         */

        // Determine how many arguments
        int tokens = 0;
        for (; curr_args[tokens] != NULL; tokens++);

        switch (tokens)
        {
          // Handle command keyword auto-completion
          case 1:
            // Process predictions if not predicted yet
            if (has_predictions() == 0)
            {
              predict(TRIE_COMMAND, curr_args[0]);
            }

            if (has_predictions())
            {
              curr_args[0] = get_prediction();

              // Overwrite the stored user input
              memcpy(line, curr_args[0], sizeof(line));
              count = strlen(line);
              rewrite_prompt(line);
            }
            break;

          case 2:
            // Handle built-in command keyword auto-completion
            if (strcmp(curr_args[0], BUILTIN_CMD_USAGE) == 0)
            {
              // Process predictions if not predicted yet
              if (has_predictions() == 0)
              {
                predict(TRIE_BUILTIN, curr_args[1]);
              }

              if (has_predictions())
              {
                curr_args[1] = get_prediction();

                // Overwrite the stored user input
                snprintf(line, sizeof(line), "%s %s", curr_args[0], curr_args[1]);
                count = strlen(line);
                rewrite_prompt(line);
              }
            }

            // Handle path auto-completion
            else if (strcmp(curr_args[0], BUILTIN_CMD_CD) == 0)
            {
              // Obtain target directory and prefix to predict
              char *prefix = strrchr(curr_args[1], '/');
              char check_dir[PATH_MAX] = "."; // Directory name to check
              char print_dir[PATH_MAX] = "";  // Directory name to print
              if (prefix == NULL)
              {
                prefix = strdup(curr_args[1]);
              }
              else
              {
                const size_t size = strlen(curr_args[1]) - strlen(++prefix);
                memcpy(check_dir, curr_args[1], size);
                int j = 0;
                for (int i = 0; i < size; i++)
                {
                  if (curr_args[1][i] == ' ')
                  {
                    print_dir[j++] = '\\';
                  }
                  print_dir[j++] = curr_args[1][i];
                }
                check_dir[size] = '\0';
                print_dir[j] = '\0';
              }

              // Remove all escape (\) characters from prefix
              const size_t size = strlen(prefix);
              int j = 0;
              for (int i = 0; i < size; i++)
              {
                j += prefix[i] == '\\';
                prefix[i - j] = i + j >= size ? '\0' : prefix[i];
              }

              // Process predictions if not predicted yet
              if (has_predictions() == 0)
              {
                free_path_trie();
                build_path_trie(check_dir);
                predict(TRIE_PATH, prefix);
              }

              if (has_predictions())
              {
                // Add escape (\) characters to prediction
                char *prediction = get_prediction();
                char new_prediction[PATH_MAX];
                int j = 0;
                for (int i = 0; i < strlen(prediction); i++)
                {
                  if (prediction[i] == ' ')
                  {
                    new_prediction[j++] = '\\';
                  }
                  new_prediction[j++] = prediction[i];
                }
                new_prediction[j] = '\0';

                // Overwrite the stored user input
                snprintf(line, sizeof(line), "%s %s%s", curr_args[0], print_dir, new_prediction);
                count = strlen(line);
                rewrite_prompt(line);

                memset(&new_prediction[0], 0, PATH_MAX);
              }

              memset(&print_dir[0], 0, PATH_MAX);
              memset(&check_dir[0], 0, PATH_MAX);
            }
        }

        // Ignore all other cases as auto-completion is not supported
        break;

      default:
        clear_predictions();

        // Store the character in the line array and increment count
        line[count++] = (char) current_char;
        putchar(current_char);
    }
  }
  while (current_char != '\n');

  line[--count] = '\0'; // Null-terminate the command line string and remove newline
  if (count == 0)
  {
    // If only the newline character was entered, return without processing
    return;
  }
  memcpy(prev_cmd, line, sizeof(prev_cmd)); // Store the command for future use
  tokenize_command(cmd, line);
  memset(&line[0], 0, sizeof(line)); // Clean up
}

/* Handles overall shell execution */

/**
 * Performs exactly one cycle of the shell's execution.
 *
 * The following sequence of instructions consitute one cycle of the shell's execution:
 *    1. Call `type_prompt()` to display the shell prompt and
 *       `read_command()` to read and parse a command from the user.
 *    2. Skip execution if the command is empty.
 *    3. Exits the loop (and the shell) if the command is “exit”.
 *    4. For other commands, it attempts to execute them by first forking the shell process using `fork()`
 *       then using `execv` in the child process to replace its image with the one specified by the command path.
 *    5. The parent process (shell) should wait (block) for the child to complete
 *       before continuing using `waitpid`, and inspect child process’ exit status.
 *    6. Handles process creation errors and command not found errors.
 *    7. Cleans up by freeing allocated memory for the command arguments.
 *
 * @param cmd An array to hold the command input from user.
 * @param full_path An array to hold the full path to the command to be executed
 *
 * @returns `CMD_EXIT` if the shell is to be terminated (command "exit" received),
 *          `CMD_OTHR` if the shell is to be cleaned, and
 *          `CMD_BLNK` if the shell does not require cleaning (command is empty).
 */
int run_shell_cycle(char **cmd, char *full_path)
{
  int child_status;
  pid_t pid;

  // If the command is empty, continue shell execution
  if (cmd[0] == NULL || strcmp(cmd[0], "") == 0)
  {
    return CMD_BLNK;
  }

  // For built-in commands, refer to builtin.c's implementations
  for (int command_index = 0; command_index < num_builtin_commands(); command_index++)
  {
    if (strcmp(cmd[0], builtin_commands[command_index]) == 0)
    {
      // Built-in functions are to be handled by the shell process
      return (*builtin_command_func[command_index])(cmd);
    }
  }

  // For all other commands, create child process via fork()
  pid = fork();
  if (pid < 0)
  {
    // Handle fork() failed: terminal has to continue execution
    print_error("Fork has failed. Please try again.");
  }
  else if (pid == 0)
  {
    memcpy(full_path + strlen(full_path), cmd[0], strlen(cmd[0]) + 1); // Append command to end of path
    execv(full_path, cmd);

    // If execv returns, command execution has failed
    print_error("Command %s not found.", cmd[0]);
    exit(EXIT_SUCCESS); // Child process handled failed execution, return normally
  }
  else
  {
    waitpid(pid, &child_status, WUNTRACED);
    if (WIFEXITED(child_status))
    {
      int exit_status = WEXITSTATUS(child_status);
      if (exit_status != EXIT_SUCCESS)
      {
        print_error("Child process exited abnormally.");
      }
    }
    else
    {
      print_error("Child process terminated abnormally.");
    }
  }

  return CMD_OTHR;
}

// The main function where the shell's execution begins
int main(int argc, char const *argv[]) {
  char *cmd[MAX_ARGS];      // Holds the command and its arguments
  char bin_path[PATH_MAX];  // Holds the path to the /bin directory
  char full_path[PATH_MAX]; // Holds the full path to the command to be executed
  int cmd_result;           // Holds the result after executing the command

  // Formulate the full path of the system commands to be executed
  if (getcwd(bin_path, sizeof(bin_path)) != NULL)
  {
    memcpy(bin_path + strlen(bin_path), BIN_PATH, strlen(BIN_PATH) + 1);
  }
  else
  {
    print_error("Failed to get current working directory.");
    return EXIT_FAILURE;
  }

  // Execute the following commands once
  build_command_trie();
  build_builtin_trie();
  clear_screen();
  exec_rc_file();
  print_line(LOGIN_MSG);

  do
  {
    memcpy(full_path, bin_path, sizeof(full_path)); // Duplicate bin_path for modification later
    show_info();       // Display CPU information
    show_prompt();     // Display the prompt
    read_command(cmd); // Read a command from the user
    cmd_result = run_shell_cycle(cmd, full_path);
    switch (cmd_result)
    {
      case CMD_EXIT:
      case CMD_OTHR:
        // Perform clean-up
        for (int i = 0; cmd[i] != NULL; i++)
        {
          free(cmd[i]);
        }
        memset(&full_path[0], 0, sizeof(full_path));
      case CMD_BLNK:
        break;
      default:
        print_error("Unrecognised output: %d", cmd_result);
    }
  }
  while (cmd_result != CMD_EXIT);

  // Clean up
  free_command_trie();
  free_builtin_trie();
  free_path_trie();
  memset(&bin_path[0], 0, sizeof(bin_path));
  memset(&prev_cmd[0], 0, sizeof(prev_cmd));

  return EXIT_SUCCESS;
}
