#include "system_program.h"

static char output_file_path[PATH_MAX];

/**
 * Function for setting up the daemon process
 *
 * @details
 *  Step 1: Fork the parent process (process group leader) and child process (intermediate process)
 *  Step 2: Exit dspawn
 *  Step 3: Set new session ID for the child process
 *  Step 4: Ignore SIGCHLD and SIGHUP signals
 *  Step 5: Second fork -> the child of this process is the daemon process
 *  Step 6: Set new files permissions created by daemon to 0777
 *  Step 7: Change the working directory to root
 *  Step 8: Close all open file descriptors and attach file descriptors 0, 1, 2 to /dev/null
*/
static void setup_daemon(){
    // Step 1: Fork the parent process (process group leader) and child process (intermediate process)
    pid_t pid = fork();

    // Step 2: Exit dspawn
    // If fork fails, exit the program
    if (pid < 0) {
        // Fork failed
        exit(EXIT_FAILURE);
    }
    // If fork is sucessful, exit the parent process (dspawn)
    if (pid > 0) {
        // Parent exits: close parent with exit(1)
        exit(EXIT_SUCCESS);
    }

    // Exit from parent, continue in child

    // Step 3: Set new session ID for the child process
    // On child process, call setid() so child becomes session leader to lose the controlling TTY
    if (setsid() < 0) {
        exit(EXIT_FAILURE);
    }

    // Step 4:  Ignore SIGCHLD and SIGHUP signals
    signal(SIGCHLD, SIG_IGN);
    signal(SIGHUP, SIG_IGN);

    // Step 5: The child of this process is the daemon process
    // Fork again to ensure that the daemon is not a session leader
    pid = fork();

    if (pid < 0) {
        // Fork failed
        exit(EXIT_FAILURE);
    }
    if (pid > 0) {
        // Parent exits: close parent with exit(1)
        exit(EXIT_SUCCESS);
    }

    // Exit from parent, continue in child

    // Step 6: Set new files permissions created by daemon to 0777
    umask(0);

    // Step 7: Change the working directory to root
    chdir("/");

    // Step 8: Close all open file descriptors
    for (int x = sysconf(_SC_OPEN_MAX); x >= 0; x--) {
        close(x);
    }

    // Declare variables for file descriptors
    int fd0, fd1, fd2;

    // Attach file descriptors 0, 1, 2 to /dev/null
    fd0 = open("/dev/null", O_RDWR);
    fd1 = dup(0);
    fd2 = dup(0);
}

/**
 * Function to log daemon process to the output file and terminate it
 * @details
 *  Step 1: Write the PID of the daemon process to the output file
 *  Step 2: Write the current working directory to the output file
 *  Step 3: Write to the output file every 10 seconds
 *  Step 4: Terminate the daemon process after 10 counts
 * @returns supposedly never returns but modified to terminate after 10 counts
 */
static int daemon_work()
{
    int num = 0;
    FILE *fptr;
    char *cwd;
    char buffer[1024];

    // write PID of daemon in the beginning
    fptr = fopen(output_file_path, "a");
    if (fptr == NULL)
    {
        return EXIT_FAILURE;
    }

    fprintf(fptr, "Daemon process running with PID: %d, PPID: %d, opening logfile with FD %d\n", getpid(), getppid(), fileno(fptr));

    // then write cwd
    cwd = getcwd(buffer, sizeof(buffer));
    if (cwd == NULL)
    {
        print_error("getcwd() error");
        return 1;
    }

    fprintf(fptr, "Current working directory: %s\n", cwd);
    fclose(fptr);

    while (1)
    {

        // use appropriate location if you are using MacOS or Linux
        fptr = fopen(output_file_path, "a");

        if (fptr == NULL)
        {
            return EXIT_FAILURE;
        }

        fprintf(fptr, "PID %d Daemon writing line %d to the file.  \n", getpid(), num);
        num++;

        fclose(fptr);

        sleep(10);

        if (num == 10) // we just let this process terminate after 10 counts
            break;
    }

    return EXIT_SUCCESS;
}

/**
 * Execute the dspawn system program.
 *
 * @details
 *   Step 1: It calls the setup_daemon() function to setup the daemon process.
 *   Step 2: It calls the daemon_work() function to activate the daemon process.
 *
 * @returns The exit status of the program.
 */
int execute()
{
    setup_daemon();
    daemon_work();
    return EXIT_SUCCESS;
}

/**
 * @details
 *    Step 1: If there is no output file path, it will print an error message and exit.
 *    Step 2: Otherwise, it takes the working directory path and appends the output file name to it.
 *    Step 3: It calls the execute() function to execute the dspawn system program.
 */
int main(int argc, char const *argv[]) {

    // Setup path for the output file
    if (getcwd(output_file_path, sizeof(output_file_path)) == NULL)
    {
        print_error("getcwd() error, exiting now.");
        return 1;
    }
    strcat(output_file_path, "/dspawn.log");

    return execute();
}
