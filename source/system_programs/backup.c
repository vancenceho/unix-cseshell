#include "system_program.h"

// Function to create a zip file/folder
void create_zip(char *source, char *dest, int isDir){
    char zipCommand[256];
    print_line("Creating backup of '%s' at '%s.zip'", source, dest);
    // If source is a directory, zip the directory
    if (isDir == 1){
        sprintf(zipCommand, "zip -r %s %s", dest, source);
    }
    // If source is a file, zip the file
    else{
        sprintf(zipCommand, "zip %s %s", dest, source);
    }
    // Execute the zip command
    int result = system(zipCommand);    // returns 0 if successful

    if (result != 0){
        print_error("Could not create backup.");
    }
    else{
        print_line("Backup created successfully.");
    }
}

/**
 * Execute the backup system program.
 *
 * @details
 * The following steps denote how the system program works:
 *  1. Check if BACKUP_DIR environment variable is set.
 *  2. Check if destination directory exists.
 *  3. Check if BACKUP_DIR is a file or directory.
 *  4. Generate datetime string for backup.
 *  5. Generate the backup file name.
 *  6. Create the backup zip file.
 *
 * @returns The exit status of the program.
 */
int execute(){
    struct stat statbuf;
    char *backupDir = getenv("BACKUP_DIR");
    char *projectDir = "./archive/";

    // Check if BACKUP_DIR environment variable is set.
    if (backupDir == NULL){
        print_error("BACKUP_DIR environment variable not set.\n");
        return EXIT_FAILURE;
    }

    // Check if project directory exists.
    if (stat(projectDir, &statbuf) != 0){
        // If project directory does not exist, create it.
        if (mkdir(projectDir, 0777) == 0){
             // Print message if project directory is created.
            print_line("Creating ./archive/.");
        }
        else{
            // If project directory cannot be created, it already exists.
            print_line("Directory already exists.\n");
        }
        //return EXIT_FAILURE;

    }

    // Check if BACKUP_DIR is a file or directory.
    struct stat pathStat;
    stat(backupDir, &pathStat);
    int isDir = S_ISDIR(pathStat.st_mode); // returns 1 if directory, 0 if file

    // Generate datetime string for backup.
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char datetime[20];
    strftime(datetime, sizeof(datetime), "%Y%m%d%H%M%S", t);

    // Generate the backup file name.
    // Format: ./archive/backup-YYYYMMDDHHMMSS
    char backupFile[256];
    sprintf(backupFile, "%sbackup-%s", projectDir, datetime);

    // Create the backup zip file.
    create_zip(backupDir, backupFile, isDir);

    return EXIT_SUCCESS;
}

int main(int argc, char const *argv[]) {
    return execute();
}