#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>

#define MAX_LINE 1024

const char *fifo_in = "fss_in";
const char *fifo_out = "fss_out";

FILE *log_file = NULL;
int fd_write = -1;
int fd_read = -1;

// Logging utility
void log_msg(const char *msg) {
    if (log_file) {
        fprintf(log_file, "[LOG] %s\n", msg);
        fflush(log_file);
    }
}

// Send command to manager
void send_command(const char *cmd) {
    write(fd_write, cmd, strlen(cmd));
    write(fd_write, "\n", 1); // send newline as delimiter
    log_msg(cmd);
}

// Read manager response
void read_response() {
    char buf[MAX_LINE];
    ssize_t n = read(fd_read, buf, MAX_LINE - 1);
    if (n > 0) {
        buf[n] = '\0';
        printf("[RESPONSE]: %s", buf);  // stdout
    } else {
        printf("No response from manager or pipe closed.\n");
    }
}

void cleanup() {
    if (fd_write != -1) close(fd_write);
    if (fd_read != -1) close(fd_read);
    if (log_file) fclose(log_file);
}

int main(int argc, char *argv[]) {
    if (argc != 3 || strcmp(argv[1], "-l") != 0) {
        fprintf(stderr, "Usage: %s -l <log_file>\n", argv[0]);
    }

    // Open log file
    log_file = fopen(argv[2], "a");
    if (!log_file) {
        perror("fopen log file");
    }

    // Open FIFOs
    fd_write = open(fifo_in, O_WRONLY);
    if (fd_write < 0) {
        perror("open fss_in");
        cleanup();
    }

    fd_read = open(fifo_out, O_RDONLY);
    if (fd_read < 0) {
        perror("open fss_out");
        cleanup();
    }

    log_msg("Console started.");

    // Input loop
    char line[MAX_LINE];
    while (1) {
        printf("fss> ");
        if (!fgets(line, MAX_LINE, stdin)) break;

        // remove trailing newline
        line[strcspn(line, "\n")] = 0;

        if (strcmp(line, "exit") == 0 || strcmp(line, "quit") == 0)
            break;

        // send and receive
        send_command(line);
        read_response();
    }

    log_msg("Console terminated.");
    cleanup();
    return 0;
}
