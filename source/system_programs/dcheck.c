#include "system_program.h"

/**
 * Function to check the number of dspawn daemons running
 *
 * @details
 *  Step 1: Execute command and redirect the output to a temporary file for read and analysis
 *  Step 2: Open the temporary file for reading & analysis
 *  Step 3: Count the number of lines in the file (dspawn processes)
 *  Step 4: Close and clear up the file
 *  Step 5: Print the number of dspawn processes running
 *
 * @return void
 */
void check_dspawn_daemons(){
    // Step 1: Execute command and redirect the output to a temporary file for read and analysis
    // 1. ps -efj
    //      -e: Select all processes
    //      -f: Full-format listing
    //      -j: Print session ID
    // 2. grep dspawn
    //      - output of ps -efj is piped to grep to search for 'dspawn' in the next command
    // 3. grep -Ev 'tty|pts'
    //      -Ev: Invert the match, i.e., select non-matching lines
    //      - 'tty|pts': Exclude lines containing 'tty' or 'pts'
    // 4. Redirect the output to a temporary file to check the number of dspawn processes.
    system("ps -efj | grep dspawn  | grep -Ev 'tty|pts' > temp_dspawn_check.txt");

    // Step 2: Open the temporary file for reading & analysis
    FILE *fp = fopen("temp_dspawn_check.txt", "r");
    if (fp == NULL){
        print_error("Error opening file for reading");
        return;
    }

    // Step 3: Count the number of lines in the file (dspawn processes)
    int count = 0;
    char buffer[1024];
    while (fgets(buffer, sizeof(buffer), fp) != NULL){
        count++;
    }

    // Step 4: Close and clear up the file
    fclose(fp);
    remove("temp_dspawn_check.txt");

    // Step 5: Print the number of dspawn processes running
    if (count > 0){
        print_line("Live daemons: %d", count);
    }
    else{
        print_line("No daemon is alive right now.");
    }
}

/**
 * Execute the dcheck system program.
 *
 * @returns The exit status of the program.
 */
int execute(){
    check_dspawn_daemons();
    return EXIT_SUCCESS;
}

int main(int argc, char const *argv[]) {
    return execute();
}