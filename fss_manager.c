// just adding whatever libraries come to mind
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <errno.h>

// for the pipe and shared memory
#define PIPE_IN "fss_in"
#define PIPE_OUT "fss_out"
#define BUFFER_SIZE 1024

char *current_timestamp() {
    time_t now = time(NULL);
    static char buffer[20];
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
        if (strcmp(argv[i], "-l") == 0 ) {
            *log_file = argv[++i];
        } else if (strcmp(argv[i], "-c") == 0 ) {
            *config_file = argv[++i];
        } else if (strcmp(argv[i], "-n") == 0 ) {
            int worker_limit = atoi(argv[++i]);
            return worker_limit;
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
    return 0;
}