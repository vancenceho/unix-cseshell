#ifndef OUTPUT_H
#define OUTPUT_H

#define TEXT_BLACK "\x1b[30m"
#define TEXT_RED "\x1b[31m"
#define TEXT_GREEN "\x1b[32m"
#define TEXT_YELLOW "\x1b[33m"
#define TEXT_BLUE "\x1b[34m"
#define TEXT_MAGENTA "\x1b[35m"
#define TEXT_CYAN "\x1b[36m"
#define TEXT_WHITE "\x1b[37m"

#define BG_BLACK "\x1b[40m"
#define BG_RED "\x1b[41m"
#define BG_GREEN "\x1b[42m"
#define BG_YELLOW "\x1b[43m"
#define BG_BLUE "\x1b[44m"
#define BG_MAGENTA "\x1b[45m"
#define BG_CYAN "\x1b[46m"
#define BG_WHITE "\x1b[47m"

#define COLOR_RESET "\x1b[0m"

#define SHELL_NAME "CSEShell"
#define SUGGEST_HELP "Run 'help' for more information."
#define PROMPT_INPUT \
  TEXT_BLUE "   %s@%s " \
  COLOR_RESET "⇒ " \
  TEXT_GREEN "%s " \
  COLOR_RESET "$ "

void clear_screen(void);            // Clears the shell terminal.
void show_info(void);               // Displays CPU information on the shell terminal.
void show_prompt(void);             // Displays the prompt on the shell terminal.
void rewrite_prompt(char *input);   // Re-writes the prompt line on the shell terminal.

void print_line(char *fmt, ...);    // Prints a string onto the shell terminal.
void print_error(char *fmt, ...);   // Prints an error onto the shell terminal.
void print_warning(char *fmt, ...); // Prints a warning onto the shell terminal.

#endif
