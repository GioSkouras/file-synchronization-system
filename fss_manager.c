// just adding whatever libraries come to mind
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



// for the pipe and shared memory
#define PIPE_IN "fss_in"
#define PIPE_OUT "fss_out"
#define BUFFER_SIZE 1024

int worker_limit = 5; // Global variable and default value for worker limit

// fucntion calls fow now 
void read_config(const char *config_path, const char *log_file);
char *current_timestamp();
void log_message(const char *logfile, const char *message);
int parse_arguments(int argc, char *argv[], char **log_file, char **config_file);
void sigchild_handler(int signo);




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
        fprintf(stderr, "Usage: %s -l <manager_logfile> -c <config_file> -n <worker_limit>\n", argv[0]);
        exit(EXIT_FAILURE);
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
                exit(EXIT_FAILURE);
            }
        }
    }
    return worker_limit; 
}

// an early function to handle SIGCHLD signal
void sigchild_handler(int signo) {
    pid_t pid;
    int status;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        printf("Child process %d terminated with status %d\n", pid, status);
    }
}




void read_config(const char *config_file , const char *log_file) {
    FILE *file = fopen(config_file, "r");
    char message[BUFFER_SIZE];
    if (file == NULL) {
        snprintf(message, sizeof(message), "Error opening config file: %s", config_file);
        log_message(log_file, "Error opening config file");
        exit(EXIT_FAILURE);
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
    printf("Τρέχον Timestamp: %s\n", current_timestamp());
    log_message("logfile.log", "Hello World!"); 

    char *log_file = NULL;
    char *config_file = NULL;


    int limit = parse_arguments(argc, argv, &log_file, &config_file);


    log_message(log_file, "parse_arguments function called");

    // Create named pipes
    if (mkfifo(PIPE_IN, 0666) == -1) {
        if (errno != EEXIST) {
            perror("Error creating input pipe");
            exit(EXIT_FAILURE);
        }
    }
    if (mkfifo(PIPE_OUT, 0666) == -1) {
        if (errno != EEXIST) {
            perror("Error creating output pipe");
            exit(EXIT_FAILURE);
        }
    }
    log_message(log_file, "Named pipes created");

    
    // Set up signal handler for SIGCHLD
    
    if (signal(SIGCHLD, sigchild_handler) == SIG_ERR) {
        perror("Error setting up signal handler");
        exit(EXIT_FAILURE);
    }
    log_message(log_file, "Signal handler for SIGCHLD set up");

    init_store();
    read_config(config_file, log_file);
    //pint all the sync info
    SyncInfo *current = get_all_sync_infos();
    while (current != NULL) {
        printf("Source: %s, Target: %s\n", current->source_dir, current->target_dir);
        current = current->next;
    }
    log_message(log_file, "All sync info printed");

    // Free the store
    free_store();
    log_message(log_file, "Store freed");


    return 0;
}