#include "rc.h"
#include "builtin.h"
#include <string.h>

#define RC_FILE_NAME ".cseshellrc"

// Function to read a command from one line in .rc file
void read_command_from_rc(char **cmd, char *line)
{
  // Initialize count to keep track of the number of characters read
  int i = 0;
  // Array to hold pointers to the parsed command arguments
  char *array[MAX_ARGS], *command_token;

  // If PATH is specified, put it as first argument and NULL terminate it
  // pass cmd to process_command to call setenv builtin function
  if (strncmp(line, "PATH=", 5) == 0) {
      cmd[0] = strtok(line, "\n");
      cmd[1] = NULL;
      return;
  }

  // Use strtok to parse the first token (word) of the command
  command_token = strtok(line, " \n");

  // Continue parsing the line into words and store them in the array
  while (command_token != NULL)
  {
    array[i++] = strdup(command_token);  // Duplicate the token and store it
    command_token = strtok(NULL, " \n"); // Get the next token
  }

  // Copy the parsed command and its parameters to the cmd array
  for (int j = 0; j < i; j++)
  {
    cmd[j] = array[j];
  }
  // Null-terminate the cmd array to mark the end of arguments
  cmd[i] = NULL;
}

int process_command(char **cmd) {
  int child_status;
  pid_t pid;

  // If the command is empty, continue shell execution
  if (cmd[0] == NULL || strcmp(cmd[0], "") == 0)
  {
    return CMD_BLNK;
  }

  // If PATH is declared, use setenv builtin function
  if (strncmp(cmd[0], "PATH=", 5) == 0) {
    cmd[2] = NULL;
    cmd[1] = cmd[0]; // set cmd[1] to "PATH=some_path"
    cmd[0] = "setenv"; // set cmd[0] to "setenv" to mimic user command
    return set_env_var(cmd); // set path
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
    execvp(cmd[0], cmd);

    // If execv returns, command execution has failed
    print_error("Command %s not found.", cmd[0]);
    _exit(EXIT_SUCCESS); // Child process handled failed execution, return normally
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

int exec_rc_file() {
    const char *filePath = RC_FILE_NAME; // Specify the path to your text file
    char *cmd[MAX_ARGS];      // Holds the command and its arguments

    // Open file and check if it exists
    FILE *file = fopen(filePath, "r");
    if (file == NULL)
    {
        perror("Failed to open file");
        return EXIT_FAILURE;
    }

    char line[MAX_LINE_LENGTH];
    while (fgets(line, sizeof(line), file)) { // Read each line in .rc file
        read_command_from_rc(cmd, line); // covert line string it into cmd array
        process_command(cmd); // ecec cmd
    }
    return 1;
}
