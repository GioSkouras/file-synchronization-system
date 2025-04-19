#ifndef FSS_MANAGER_H
#define FSS_MANAGER_H

#define PIPE_IN "fss_in"
#define PIPE_OUT "fss_out"
#define BUFFER_SIZE 1024

extern int worker_limit;

char *current_timestamp();
void log_message(const char *logfile, const char *message);
int parse_arguments(int argc, char *argv[], char **log_file, char **config_file);
void sigchld_handler(int signo);
void setup_sigchld_handler();
void read_config(const char *config_file, const char *log_file);

#endif