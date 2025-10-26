#include <sys/sysctl.h>
#include <mach/mach.h>
#include <unistd.h>
#include "system_program.h"

/**
 * Function to print OS information
 *
 * @details
 *  Step 1: Get OS information using uname
 *  Step 2: If uname fails, print error message
 *  Step 3: Otherwise, print OS name, version, kernel version, and hostname
 *
 * @return void
 */
void print_os_info(void){
    // Get OS information using uname
    struct utsname unameData;
    if(uname(&unameData) != 0){
        // if uname fails, print error message
        print_error("uname - OS info");
        // exit(EXIT_FAILURE);
        return;
    }
    print_line(COLOR_BLUE "Simple OS Information" COLOR_RESET);
    print_line(COLOR_BLUE "---------------------" COLOR_RESET);
    print_line("OS: %s", unameData.sysname);            // OS name
    print_line("Version: %s", unameData.version);       // OS version
    print_line("Kernel: %s", unameData.release);        // Kernel version
    print_line("HostName: %s", unameData.nodename);     // Hostname
}

/**
 * Function to print uptime information
 *
 * @details
 * Step 1: Get uptime information using /proc/uptime or sysctl
 * Step 2: If /proc/uptime does not exist, use sysctl
 * Step 2.1: If sysctl fails, print error message
 * Step 3: Otherwise, calculate uptime in days, hours, and minutes
 *
 * @return void
 */
void print_uptime_info(void){
    // Get uptime information using /proc/uptime or sysctl
    FILE *uptimeFile = fopen("/proc/uptime", "r");
    // if /proc/uptime does not exist, use sysctl
    // (Linux does not have sysctl, so this will only work on MacOS)
    if(uptimeFile == NULL){
        struct timeval boottime;
        size_t sizeBootTime = sizeof(boottime);
        int mib[2] = {CTL_KERN, KERN_BOOTTIME};
        // Get boottime using sysctl
        if (sysctl(mib, 2, &boottime, &sizeBootTime, NULL, 0) != 0){
            // if sysctl fails, print error message
            print_error("sysctl- uptime info");
            // exit(EXIT_FAILURE);
            return;
        };

        time_t now;
        time(&now);
        time_t uptime = now - boottime.tv_sec;
        // days = uptime(s) / 86400 -> 1 day = 86400 seconds
        int days = uptime / 86400;
        // hours left = uptime (s) - days (s) / 3600 ->  1 hour = 3600 seconds
        int hours = (uptime - days * 86400) / 3600;
        // mintues left = uptime (s) - days (s) - hours (s) / 60 -> 1 minute = 60 seconds
        int minutes = (uptime - days * 86400 - hours * 3600) / 60;
        print_line("Uptime: "COLOR_BLUE"%d days, %d hours, %d minutes" COLOR_RESET, days, hours, minutes);      // Uptime

    }
    // if /proc/uptime exists, use it
    // (MacOS does not have /proc/uptime, so this will only work on Linux)
    else{
        double uptime;
        fscanf(uptimeFile, "%lf", &uptime);
        fclose(uptimeFile);
        // days = uptime(s) / 86400 -> 1 day = 86400 seconds
        int days = uptime / 86400;
        // hours left = uptime (s) - days (s) / 3600 ->  1 hour = 3600 seconds
        int hours = (uptime - days * 86400) / 3600;
        // mintues left = uptime (s) - days (s) - hours (s) / 60 -> 1 minute = 60 seconds
        int minutes = (uptime - days * 86400 - hours * 3600) / 60;
        print_line("Uptime: "COLOR_BLUE"%d days, %d hours, %d minutes" COLOR_RESET, days, hours, minutes);
    }
}

/**
 * Function to print user information
 *
 * @details
 * Step 1: Get user information using getlogin and getuid
 * Step 2: Print user name and user ID
 *
 * @return void
 */
void print_user_info(void){
    // Get user information using getlogin and getuid
    print_line(COLOR_BLUE "Simple User Information" COLOR_RESET);
    print_line(COLOR_BLUE "-----------------------" COLOR_RESET);
    print_line("User: %s", getlogin());   // User
    print_line("User ID: %d", getuid());  // User ID
}

/**
 * Function to print hardware information
 *
 * @details
 * Step 1: Get hardware information using uname and sysctl
 * Step 1.1: If uname fails, print error message
 * Step 2: If /proc/cpuinfo does not exist, use sysctl
 * Step 2.1: If sysctl fails, print error message
 * Step 3: If /proc/meminfo does not exist, use sysctl
 * Step 3.1: If sysctl fails, print error message
 * Step 4: Otherwise, print machine architecture, CPU type, number of CPUs, and total memory
 *
 * @return void
 */
void print_hardware_info(void){
    // Get hardware information using uname and sysctl
    struct utsname unameData;
    if(uname(&unameData) != 0){
        // if uname fails, print error message
        print_error("uname - hardware info");
        // exit(EXIT_FAILURE);
        return;
    }
    print_line(COLOR_BLUE "Simple Hardware Information" COLOR_RESET);
    print_line(COLOR_BLUE "---------------------------" COLOR_RESET);
    print_line("Machine Architecture: %s", unameData.machine);    // Machine Architecture

    // Get CPU using /proc/cpuinfo or sysctl
    FILE *cpuInfoFile = fopen("/proc/cpuinfo", "r");
    // if /proc/cpuinfo does not exist, use sysctl
    // (Linux does not have sysctl, so this will only work on MacOS)
    if (cpuInfoFile == NULL){
        char cpuType[256];
        int numberOfCPUs;
        size_t size = sizeof(cpuType);
        size_t size2 = sizeof(numberOfCPUs);
        // Get CPU type using sysctl
        if (sysctlbyname("machdep.cpu.brand_string", &cpuType, &size, NULL, 0) != 0){
            print_error("sysctlbyname - hardware info: CPU type");
            //exit(EXIT_FAILURE);
            return;
        }
        print_line("CPU: %s", cpuType);    // CPU Type
        // Get number of CPUs using sysctl
        if (sysctlbyname("hw.ncpu", &numberOfCPUs, &size2, NULL, 0) != 0){
            print_error("sysctlbyname - hardware info: # of CPUs");
            //exit(EXIT_FAILURE);
            return;
        }
        print_line("# of CPUs: %d", numberOfCPUs);  // Number of CPUs (cores)
    }
    // if /proc/cpuinfo exists, use it
    // (MacOS does not have /proc/cpuinfo, so this will only work on Linux)
    else{
        char line[256];
        while (fgets(line, sizeof(line), cpuInfoFile)) {
            if (strncmp(line, "model name", 10) == 0) {
                char model[256];
                sscanf(line, "model name : %s", model);
                print_line("CPU: %s", model);       // CPU Type
            }
            break;
        }
        fclose(cpuInfoFile);
    }

    // Get total memory using /proc/meminfo or sysctl
    FILE *memoryFile = fopen("/proc/meminfo", "r");
    // (Linux does not have sysctl, so this will only work on MacOS)
    if (memoryFile == NULL){
        int64_t totalMemory = 0;
        size_t size = sizeof(totalMemory);
        // Get total memory using sysctl
        if (sysctlbyname("hw.memsize", &totalMemory, &size, NULL, 0) != 0){
            print_error("sysctlbyname - hardware info: total memory");
            // exit(EXIT_FAILURE);
            return;
        }
        // print in KB
        print_line("MemTotal: %lld KB", totalMemory / 1024);        // MemTotal
    }
    // if /proc/meminfo exists, use it
    // (MacOS does not have /proc/meminfo, so this will only work on Linux)
    else{
        char line[256];
        while (fgets(line, sizeof(line), memoryFile)) {
            if (strncmp(line, "MemTotal:", 9) == 0) {
                unsigned long long totalMemory;
                sscanf(line, "MemTotal: %llu kB", &totalMemory);
                // print in KB
                print_line("Total Memory: %llu KB", totalMemory);       // MemTotal
            }
            break;
        }
        fclose(memoryFile);
    }
}

/**
 * Function to print number of CPUs
 *
 * @details
 *  Step 1: Get number of CPUs using sysctl
 *  Step 2: If sysctl fails, print error message
 *  Step 3: Otherwise, print number of CPUs
 *
 * @return void
 */
void print_number_of_cpus(void){
    int numberOfCPUs;
    size_t size = sizeof(numberOfCPUs);
    if (sysctlbyname("hw.ncpu", &numberOfCPUs, &size, NULL, 0) != 0){
        print_error("sysctlbyname - hardware info: # of CPUs");
        return;
    }
    print_line("# of CPUs: "COLOR_BLUE"%d" COLOR_RESET, numberOfCPUs);  // Number of CPUs (cores)

}

/**
 * Function to print CPU type
 *
 * @details
 *  Step 1: Get CPU type using sysctl
 *  Step 2: If sysctl fails, print error message
 *  Step 3: Otherwise, print CPU type
 *
 * @return void
 */
void print_cpuType(void){
    char cpuType[256];
    size_t size = sizeof(cpuType);
    if (sysctlbyname("machdep.cpu.brand_string", &cpuType, &size, NULL, 0) != 0){
        print_error("sysctlbyname - hardware info: CPU type");
        return;
    }
    print_line("CPU: "COLOR_BLUE"%s" COLOR_RESET, cpuType);    // CPU Type

}

/**
 * Function to print total memory
 *
 * @details
 *  Step 1: Get total memory using sysctl
 *  Step 2: If sysctl fails, print error message
 *  Step 3: Otherwise, print total memory
 *
 * @return void
 */
void print_memTotal(void){
    int64_t totalMemory = 0;
    size_t size = sizeof(totalMemory);
    if (sysctlbyname("hw.memsize", &totalMemory, &size, NULL, 0) != 0){
        perror("sysctlbyname - hardware info: total memory");
        return;
    }
    print_line("MemTotal: "COLOR_BLUE"%lld KB" COLOR_RESET, totalMemory / 1024);        // MemTotal

}

/**
 * Execute the sys system program.
 *
 * @details
 * The following steps denote how the system program works:
 *   1. If error occurs, print error message.
 *   2. If no option is provided, print all system information.
 *   3. If option is provided, print the corresponding system information.
 *
 * @param args Arguments passed to the system program
 */
int execute(char **args){
    //  Get OS information using uname
    struct utsname unameData;
    // If uname fails, print error message
    if(uname(&unameData) != 0){
        perror("uname - OS info");
        return EXIT_FAILURE;
    }
    // Otherwise, print OS name, version, kernel version, and hostname
    if (args[1] == NULL){
        print_line(COLOR_RED"                                     MMMMMMMMMMMMMM\t" COLOR_RESET COLOR_GREEN "Simple System Information" COLOR_RESET);
        print_line(COLOR_RED"      MMMMMMMMMM                    MMMMMMMMMMMMMMMM\t" COLOR_RESET COLOR_GREEN "-------------------------" COLOR_RESET);                    // OS Name
        print_line(COLOR_RED"      MMMMMMMMMM                    MMMMMMMMMMMMMMMM\t" COLOR_RESET "OS: "COLOR_BLUE"%s" COLOR_RESET, unameData.sysname);                    // OS Name
        print_line(COLOR_RED"   MMMMMMMMMMMMMMM                 MMMMMMMMMMMMMMMMMM\t" COLOR_RESET "Version: "COLOR_BLUE"%s" COLOR_RESET, unameData.version);              // OS Version
        print_line(COLOR_RED"  MMMMMMMMMMMMMMMMM                MMMMMMMMMMMMMMMMMM\t" COLOR_RESET "Kernel: "COLOR_BLUE"%s" COLOR_RESET, unameData.release);               // Kernel Version
        print_line(COLOR_RED"MMMMMMMMMMMMMMMMMMM               MMMMMMMMMMMMMMMMMM\t" COLOR_RESET "HostName: "COLOR_BLUE"%s" COLOR_RESET, unameData.nodename);             // Hostname
        printf(COLOR_RED    " MMMMMMMMMMMMMMMMMMM     MMMMMMM    MMMMMMMMMMMMMMMMM\t" COLOR_RESET);  print_uptime_info();                                                   // Uptime
        print_line(COLOR_RED" MMMMMMMMMMMMMMMMMMM  MMMMMMMMM----MMMMMMMMMMMMMMMM\t" COLOR_RESET "User: "COLOR_BLUE"%s" COLOR_RESET, getlogin());                          // User
        print_line(COLOR_RED"MMMMMMMMMMMMMMMMMMMMM----MMM---/=\\--MMMMMMMMMMMM\t\t" COLOR_RESET "User ID: "COLOR_BLUE"%u" COLOR_RESET, getuid());                         // User ID
        print_line(COLOR_RED"  MMMMMMMMMMMMMMMMMM--/-----M-------\\--MMM\t\t" COLOR_RESET "Machine Architecture: "COLOR_BLUE"%s" COLOR_RESET, unameData.machine);         // Machine Architecture
        printf(COLOR_RED    "     MMMMMMMMM  MMM--|------------------MMM\t\t" COLOR_RESET); print_number_of_cpus();                                                         // Number of CPUs
        printf(COLOR_RED    "               MMM-----/....\\-/....\\----MMMM\t\t" COLOR_RESET);         print_cpuType();                                                     // CPU Type
        printf(COLOR_RED    "              MMMM-----......-......----MMMM\t\t" COLOR_RESET);         print_memTotal();                                                      // Total Memory
        print_line(COLOR_RED"              MMMMM----...MM.-.MMM..---MMMMM" COLOR_RESET);
        print_line(COLOR_RED"              MMMMMM---\\.MMM.--\\M./---/-----" COLOR_RESET);
        print_line(COLOR_RED"              MM----M--/====-MMMMM------------" COLOR_RESET);
        print_line(COLOR_RED"               ------------MMMMMMMM-----------" COLOR_RESET);
        print_line(COLOR_RED"               ------_/----MMMMMMM-----/-\\----" COLOR_RESET);
        print_line(COLOR_RED"               ----/--\\---------------/-----" COLOR_RESET);
        print_line(COLOR_RED"                --------=-----------MM----" COLOR_RESET);
        print_line(COLOR_RED"                   ------MMMMMMMMMMMM---" COLOR_RESET);
        print_line(COLOR_RED"                    MMMMM--XXXXXXXX--" COLOR_RESET);
        print_line(COLOR_RED"            MMMMMMMMMMMMMMM--------MMM\n" COLOR_RESET);
    }
    else{
        if (strcmp(args[1], "-os") == 0){
            print_os_info();
        }
        else if (strcmp(args[1], "-user") == 0){
            print_user_info();
        }
        else if (strcmp(args[1], "-hardware") == 0){
            print_hardware_info();
        }
        else{
            print_error("Invalid option. Use -os, -user, -hardware to display OS, user, hardware information respectively.");
        }
    }
    return EXIT_SUCCESS;
}

int main(int argc, char **args){
    return execute(args);
}