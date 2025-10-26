#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>
#include <unistd.h>
#include "output.h"

#define ERROR_FMT "Error: "
#define WARNING_FMT "Warning: "

/**
 * Indents all new lines in a given string with a specified number of spaces.
 *
 * @param str The string to indent.
 * @param spaces Number of spaces to indent (left-pad) the string with.
 *
 * @returns Pointer to the newly-formatted string.
 *          The returned pointer **must** be freed after use.
 */
char *indent_newline(char *str, size_t spaces)
{
  // Count the number of newline characters to replace
  int num_newlines = 0;
  for (int i = 0; str[i]; i++)
  {
    num_newlines += str[i] == '\n';
  }

  // Create a new string with enough memory to store the newly-formatted string
  char *res = malloc(strlen(str) + num_newlines * (spaces + 1) + 1);
  char *ptr = res;
  for (char *ch = str; *ch; ch++)
  {
    *ptr++ = *ch;
    if (*ch == '\n')
    {
      for (int i = 0; i < spaces; i++)
      {
        *ptr++ = ' ';
      }
    }
  }

  *ptr = 0;
  return res;
}

/**
 * Clears the shell terminal.
 */
void clear_screen(void)
{
#ifdef _WIN32
  system("cls");    // Windows command to clear screen
#else
  system("clear");  // UNIX/Linux command to clear screen
#endif
}

/**
 * Displays CPU information on the shell terminal.
 */
void show_info(void)
{
  // Obtain current (local) datetime
  time_t t = time(NULL);
  struct tm tm = *localtime(&t);

  // Obtain system usage information
  struct rusage usage;
  getrusage(RUSAGE_SELF, &usage);

  print_line
  (
    "\n" \
    TEXT_MAGENTA "🐚 User CPU: %ld.%06ds | System CPU: %ld.%06ds | Memory (RSS): %ld KB " \
    COLOR_RESET "⇒ " \
    TEXT_YELLOW "%02d/%02d/%d %02d:%02d:%02d",
    usage.ru_utime.tv_sec, usage.ru_utime.tv_usec,
    usage.ru_stime.tv_sec, usage.ru_stime.tv_usec,
    usage.ru_maxrss,
    tm.tm_mday, tm.tm_mon + 1, tm.tm_year + 1900, tm.tm_hour, tm.tm_min, tm.tm_sec
  );
}

/**
 * Displays the prompt on the shell terminal.
 */
void show_prompt(void)
{
  // Obtain current working directory
  char cwd[PATH_MAX];
  if (getcwd(cwd, sizeof(cwd)) != NULL)
  {
    char *folder = strrchr(cwd, '/');
    if (folder != NULL)
    {
      memcpy(cwd, folder + 1, strlen(folder));
    }
  }

  // Obtain computer name
  char *host_name = malloc(_POSIX_HOST_NAME_MAX);
  gethostname(host_name, _POSIX_HOST_NAME_MAX);

  printf(PROMPT_INPUT, getenv("USER"), host_name, cwd);

  // Perform clean-up
  memset(&cwd[0], 0, sizeof(cwd));
  free(host_name);
}

/**
 * Re-writes the prompt line on the shell terminal.
 *
 * @details
 * The function performs a clear and carriage return on the current terminal line to clear it.
 * Then, it re-prints the prompt line (see `show_prompt()`).
 * Subsequently, user input to be printed is printed onto the terminal.
 *
 * @param input User input to print after the prompt is shown.
 */
void rewrite_prompt(char *input)
{
  printf("\33[2K\r");
  show_prompt();
  printf("%s", input);
  fflush(stdout);
}

/**
 * Prints the given string onto the shell terminal.
 *
 * @details
 * The following steps denote how the print works:
 *    1. The stdout buffer is flushed.
 *    2. The string is printed onto the terminal via vprintf.
 *    3. A newline is printed.
 *
 * @param fmt Format of the string to be printed.
 */
void print_line(char *fmt, ...)
{
  fflush(stdout);

  // Obtain arguments
  va_list argptr;
  va_start(argptr, fmt);

  // Obtain final format of string to be printed
  const size_t size = strlen(fmt) + 2;
  char *res = malloc(size);
  snprintf(res, size, "%s\n", fmt);

  // Output formatted string
  vprintf(res, argptr);
  free(res);
}

/**
 * Prints the given error string as an error onto the shell terminal.
 *
 * @details
 * The following steps denote how the print works:
 *    1. The stderr buffer is flushed.
 *    2. The string is formatted in red and printed onto the terminal via vfprintf.
 *    3. A newline is printed.
 *
 * @param fmt Format of the string to be printed.
 */
void print_error(char *fmt, ...)
{
  fflush(stderr);

  // Obtain arguments
  va_list argptr;
  va_start(argptr, fmt);

  // Obtain final format of string to be printed
  char *padded_fmt = indent_newline(fmt, strlen(ERROR_FMT));
  const size_t size = strlen(ERROR_FMT) + strlen(TEXT_RED) + strlen(COLOR_RESET) + strlen(padded_fmt) + 2;
  char *res = malloc(size);
  snprintf(res, size, TEXT_RED "%s%s\n" COLOR_RESET, ERROR_FMT, padded_fmt);

  vfprintf(stderr, res, argptr);

  // Perform clean-up
  free(padded_fmt);
  free(res);
}

/**
 * Prints the given warning string as a warning onto the shell terminal.
 *
 * @details
 * The following steps denote how the print works:
 *    1. The stderr buffer is flushed.
 *    2. The string is formatted in yellow and printed onto the terminal via vfprintf.
 *    3. A newline is printed.
 *
 * @param fmt Format of the string to be printed.
 */
void print_warning(char *fmt, ...)
{
  fflush(stderr);

  // Obtain arguments
  va_list argptr;
  va_start(argptr, fmt);

  // Obtain final format of string to be printed
  char *padded_fmt = indent_newline(fmt, strlen(WARNING_FMT));
  const size_t size = strlen(WARNING_FMT) + strlen(TEXT_YELLOW) + strlen(COLOR_RESET) + strlen(padded_fmt) + 2;
  char *res = malloc(size);
  snprintf(res, size, TEXT_YELLOW "%s%s\n" COLOR_RESET, WARNING_FMT, padded_fmt);

  vfprintf(stderr, res, argptr);

  // Perform clean-up
  free(padded_fmt);
  free(res);
}
