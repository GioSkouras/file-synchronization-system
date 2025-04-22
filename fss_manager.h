#ifndef FSS_MANAGER_H
#define FSS_MANAGER_H

#define PIPE_IN "fss_in"
#define PIPE_OUT "fss_out"
#define BUFFER_SIZE 1024

extern int worker_limit;

typedef struct {
    char status[16];          // SUCCESS, ERROR, PARTIAL
    char details[128];        // e.g. "10 files copied..."
    char *errors[32];         // lines after "ERRORS:" prefix
    int  err_count;
} ExecReport;

typedef struct WorkerInfo {
    pid_t pid;           // PID of the worker process
    int   pipe_fd;      // Pipe file descriptor for communication
    char  src[PATH_MAX]; // Source directory
    char  tgt[PATH_MAX]; // Target directory
    struct WorkerInfo *next;
} WorkerInfo;


char *current_timestamp();
void log_message(const char *logfile, const char *message);
int parse_arguments(int argc, char *argv[], char **log_file, char **config_file);
void sigchld_handler(int signo);
void setup_sigchld_handler();
void read_config(const char *config_file, const char *log_file);
void spawn_worker(const char *src, const char *tgt, const char *file, const char *op, const char *log_file);
int read_exec_report(int fd, ExecReport *out);
void add_worker_info(pid_t pid, int pipe_fd, const char *src, const char *tgt);
WorkerInfo* remove_worker_info(pid_t pid);

#endif