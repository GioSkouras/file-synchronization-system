// just adding whatever libraries come to mind
#define _POSIX_C_SOURCE 200809L // for sigigaction to work
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <errno.h>
#include <fcntl.h> 
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "sync_info_mem_store.h"
#include "fss_manager.h"

#define WORKER_PATH "./fss_worker"
// for the pipe and shared memory
#define PIPE_IN "fss_in"
#define PIPE_OUT "fss_out"
#define BUFFER_SIZE 1024

int worker_limit = 5; // Global variable and default value for worker limit




char *current_timestamp() {
    time_t now = time(NULL);
    static char buffer[BUFFER_SIZE];
    strftime(buffer, sizeof(buffer), "[%Y-%m-%d %H:%M:%S]", localtime(&now));
    return buffer;
}


void log_message(const char *logfile, const char *message) {
    FILE *fp = fopen(logfile, "a"); // Open file and in append mode if needed to paste message
    if (fp == NULL) {
        perror("Error opening log file");
        return;
    }
    printf("%s: %s\n", current_timestamp(), message); // Write the message to the terminal
    fprintf(fp, "%s: %s\n", current_timestamp(), message); // Write the message to the file
    fclose(fp);
}

int parse_arguments(int argc, char *argv[] , char **log_file, char **config_file) {
    if (argc < 7) { // Check if there are enough arguments
        fprintf(stderr, "Usage: %s -l <log_file> -c <config_file> -n <worker_limit>\n", argv[0]);

    }
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-l") == 0 && i + 1 < argc) {
            *log_file = argv[++i];
        } else if (strcmp(argv[i], "-c") == 0 && i + 1 < argc) {
            *config_file = argv[++i];
        } else if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            worker_limit = atoi(argv[++i]);
            if (worker_limit <= 0) {
                fprintf(stderr, "Error: Worker limit must be a positive integer.\n");
        
            }
        }
    }
    return worker_limit; 
}

void sigchld_handler(int signo) {
    (void)signo; // Avoid unused parameter warning (finally removed it)
    int saved_errno = errno;  // Save errno because waitpid may change it
    pid_t pid;
    int status;

    // Loop to handle all terminated child processes
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        // Logging outside handler is safer, so just minimal action here
        write(STDOUT_FILENO, "SIGCHLD caught\n", 15);
    }

    errno = saved_errno;  // Restore errno
}

void setup_sigchld_handler() {
    struct sigaction sa;
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;  // Optional: ignore stopped children

    if (sigaction(SIGCHLD, &sa, NULL) == -1) {
        perror("sigaction");
    }
}




void read_config(const char *config_file , const char *log_file) {
    FILE *file = fopen(config_file, "r");
    char message[BUFFER_SIZE];
    if (file == NULL) {
        snprintf(message, sizeof(message), "Error opening config file: %s", config_file);
        log_message(log_file, "Error opening config file");

    }
    char line[BUFFER_SIZE * 2]; // Buffer to read each line
    char src[BUFFER_SIZE];
    char tgt[BUFFER_SIZE];
    
    while (fgets(line, sizeof(line), file) != NULL) {
        if (sscanf(line, "%s %s", src, tgt) == 2) {
            if (add_sync_info(src, tgt) == 0) {
                snprintf(message, sizeof(message), "Added sync info: %s -> %s", src, tgt); 
                log_message(log_file, message);


            } else {
                snprintf(message, sizeof(message), "Failed to add sync info: %s -> %s", src, tgt);
                log_message(log_file, message);
                
            }
        }
    }

}




int main(int argc, char *argv[]) {
    char *log_file = NULL, *config_file = NULL;
    printf("Startup: %s\n", current_timestamp());
    parse_arguments(argc, argv, &log_file, &config_file);
    log_message(log_file, "Arguments parsed");

    // create pipes
    mkfifo(PIPE_IN, 0666);
    mkfifo(PIPE_OUT, 0666);
    log_message(log_file, "Named pipes ready");

    setup_sigchld_handler();
    log_message(log_file, "SIGCHLD handler set");

    init_store();
    read_config(config_file, log_file);
    log_message(log_file, "Config loaded");


    //pint all the sync info
    SyncInfo *current = get_all_sync_infos();
    while (current != NULL) {
        printf("Source: %s, Target: %s\n", current->source_dir, current->target_dir);
        current = current->next;
    }
    log_message(log_file, "All sync info printed");

    

    

    // ----- TEST: execl one worker -----
    SyncInfo *first = get_all_sync_infos();
    if (first) {
        pid_t pid = fork();
        if (pid == 0) {
            // child: execl worker
            execl(WORKER_PATH, "fss_worker", first->source_dir, first->target_dir,
                "ALL", "FULL", (char*)NULL);
            perror("execl");
            exit(EXIT_FAILURE);
        } else if (pid > 0) {
            char msg[BUFFER_SIZE];
            snprintf(msg, sizeof(msg), "Spawned worker PID %d", pid);
            log_message(log_file, msg);
            int status;
            waitpid(pid, &status, 0);
            snprintf(msg, sizeof(msg), "Worker PID %d exited status %d", pid, WEXITSTATUS(status));
            log_message(log_file, msg);
        } else {
            perror("fork");
        }
    }

return 0;
}