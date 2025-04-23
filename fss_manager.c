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
    #include <sys/inotify.h>
    #include <sys/select.h>
    #include <limits.h>
    #include "sync_info_mem_store.h"
    #include "fss_manager.h"
    #include "sync_task_queue.h"

    #define WORKER_PATH "./fss_worker"
    // for the pipe and shared memory
    #define PIPE_IN "fss_in"
    #define PIPE_OUT "fss_out"
    #define BUFFER_SIZE 1024
    #define WATCH_FLAGS   (IN_CREATE | IN_MODIFY | IN_DELETE)

    static WorkerInfo *workers_head = NULL; // Head of the linked list for workers
    int worker_limit = 5; // Global variable and default value for worker limit
    int active_workers = 0; // Number of active workers
    SyncQueue queue = {0}; // Initialize the queue
    int inotify_fd = -1;
    int fd_cmd = -1, fd_resp = -1;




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

    // Send response back to console and log
    void send_response(const char *logfile, const char *msg) {
        char outbuf[BUFFER_SIZE];
        snprintf(outbuf, sizeof(outbuf), "%s %s\n", current_timestamp(), msg); 
        if (fd_resp >= 0) {
            ssize_t w = write(fd_resp, outbuf, strlen(outbuf));
            if (w < 0 && errno == EPIPE) {
                close(fd_resp);
                fd_resp = -1;
            }
        }

        FILE *fp = fopen(logfile, "a");
        if (fp) {
            fputs(outbuf, fp);
            fclose(fp);
        }
    }

    // Check if a sync is currently in progress for a source
    int is_sync_in_progress(const char *src) {
        for (WorkerInfo *w = workers_head; w; w = w->next) { // iterate through the list
            if (strcmp(w->src, src) == 0) 
            return 1;
        }
        return 0;
    }

    int parse_arguments(int argc, char *argv[] , char **log_file, char **config_file) {
        if (argc < 7) { // Check if there are enough arguments
            fprintf(stderr, "Usage: %s -l <manager.log> -c <config_file> -n <worker_limit>\n", argv[0]);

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



    int read_exec_report(int fd, ExecReport *out) {
        char line[BUFFER_SIZE];
        FILE *stream = fdopen(fd, "r");
        if (!stream) return -1;
        // initialize
        out->err_count = 0;
        // read until EXEC_REPORT_START
        while (fgets(line, sizeof(line), stream)) {
            if (strncmp(line, "EXEC_REPORT_START", 17)==0) break;
        }
        if (feof(stream)) return -1;
        while (fgets(line, sizeof(line), stream)) {
            if (strncmp(line, "STATUS:", 7)==0) {
                sscanf(line+7, "%15s", out->status);
            } else if (strncmp(line, "DETAILS:", 8)==0) {
                strncpy(out->details, line+8, sizeof(out->details)-1);
                // strip newline
                char *nl = strchr(out->details,'\n'); if(nl) *nl='\0';
            } else if (strncmp(line, "ERRORS:", 7)==0) {
                // read error lines
                while (fgets(line, sizeof(line), stream) && strncmp(line, "EXEC_REPORT_END",16)!=0) {
                    if (line[0]=='-' && out->err_count<32) {
                        char *msg = strdup(line+1);
                        // strip newline
                        char *nl = strchr(msg,'\n'); if(nl) *nl='\0';
                        out->errors[out->err_count++] = msg;
                    }
                }
                break;
            } else if (strncmp(line, "EXEC_REPORT_END",16)==0) {
                break;
            }
        }
        return 0;
    }




    void sigchld_handler(int signo) {
        (void)signo;
        int status;
        pid_t pid;
        while ((pid = waitpid(-1,&status,WNOHANG)) > 0) {
            WorkerInfo *w = remove_worker_info(pid);
            if (!w){
                log_message("manager.log","Worker not found in list");
                continue;
            } 
            ExecReport rpt;
            if (read_exec_report(w->pipe_fd, &rpt)==0) {
                char msg[BUFFER_SIZE];
                snprintf(msg,sizeof(msg),"Report: SRC=%s TGT=%s STATUS=%s DETAILS=%s ERR_COUNT=%d", w->src,w->tgt,rpt.status,rpt.details,rpt.err_count);
                log_message("manager.log", msg);
                SyncInfo *si = find_sync_info(w->src);
                if (si) {
                    si->last_sync_time = time(NULL);
                    si->error_count = rpt.err_count;
                }
                // free errors
                for (int i=0;i<rpt.err_count;i++) free(rpt.errors[i]);
            } else {
                log_message("manager.log","Failed to parse exec_report");
            }
            close(w->pipe_fd);
            free(w);
            // spawn next if queued
            if (!is_queue_empty(&queue)) {
                SyncTask *t = dequeue_sync_task(&queue);
                spawn_worker(t->source_dir, t->target_dir, "ALL","FULL","manager.log");
                free(t);
            }
        }
    }

    void setup_sigchld_handler() {
        struct sigaction sa = {0};
        sa.sa_handler = sigchld_handler;
        sigemptyset(&sa.sa_mask);
        sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;  // Optional: ignore stopped children

        if (sigaction(SIGCHLD, &sa, NULL) == -1) {
            perror("sigaction");
        }
    }


    // add a running worker to list
    void add_worker_info(pid_t pid, int pipe_fd, const char *src, const char *tgt) {
        WorkerInfo *w = malloc(sizeof(*w));
        w->pid = pid; w->pipe_fd = pipe_fd;
        strncpy(w->src, src, PATH_MAX);
        strncpy(w->tgt, tgt, PATH_MAX);
        w->next = workers_head;
        workers_head = w;
        active_workers++;
    }

    // remove and return worker info by pid
    WorkerInfo* remove_worker_info(pid_t pid) {
        WorkerInfo **p = &workers_head;
        while (*p) {
            if ((*p)->pid == pid) {
                WorkerInfo *w = *p;
                *p = w->next;
                active_workers--;
                return w;
            }
            p = &(*p)->next;
        }
        return NULL;
    }



    void spawn_worker(const char *src, const char *tgt, const char *file,const char *op, const char *log_file) {
        int pipefd[2];
        if (pipe(pipefd) < 0) { 
            perror("pipe"); 
            return; 
        }
        pid_t pid = fork();
        if (pid == 0) {
            close(pipefd[0]); dup2(pipefd[1], STDOUT_FILENO); close(pipefd[1]);
            execl(WORKER_PATH, "fss_worker", src, tgt, file, op, (char*)NULL);
            perror("execl");
        } else if (pid > 0) {
            close(pipefd[1]);
            add_worker_info(pid, pipefd[0], src, tgt);
            char msg[BUFFER_SIZE];
            snprintf(msg, sizeof(msg), "Spawned worker PID %d for %s->%s", pid, src, tgt);
            log_message(log_file, msg);
        } else {
            perror("fork");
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
        fclose(file);

    }










    int main(int argc, char *argv[]) {
        char *log_file = NULL, *config_file = NULL;
        printf("Startup: %s\n", current_timestamp());
        parse_arguments(argc, argv, &log_file, &config_file);
        log_message(log_file, "Arguments parsed");
        signal(SIGPIPE, SIG_IGN); // Ignore SIGPIPE to avoid termination on broken pipe
        // create pipes
        mkfifo(PIPE_IN, 0666);
        mkfifo(PIPE_OUT, 0666);
        log_message(log_file, "Named pipes ready");
        
        // open pipes
        fd_cmd = open(PIPE_IN, O_RDONLY);
        if (fd_cmd < 0) {
            perror("open PIPE_IN");
        }
        log_message(log_file, "PIPE_IN opened");
        fd_resp = open(PIPE_OUT, O_WRONLY);
        if (fd_resp < 0) {
            perror("open PIPE_OUT");
        }
        log_message(log_file, "PIPE_OUT opened");


        setup_sigchld_handler();
        log_message(log_file, "SIGCHLD handler set");

        init_queue(&queue); 
        init_store();
        read_config(config_file, log_file);
        log_message(log_file, "Config loaded");


        // Initialize inotify
        inotify_fd = inotify_init1(IN_NONBLOCK);
        if (inotify_fd < 0) {
            perror("inotify_init1");
        }
        

        // Add watch for source directories
        SyncInfo *Syinfo = get_all_sync_infos();
        while(Syinfo) {
            inotify_add_watch(inotify_fd, Syinfo->source_dir, WATCH_FLAGS);
            Syinfo = Syinfo->next;
        }

        log_message(log_file, "Inotify watches added");
        // 
        Syinfo = get_all_sync_infos();
        while(Syinfo) {
            spawn_worker(Syinfo->source_dir, Syinfo->target_dir, "ALL", "FULL", log_file);
            Syinfo = Syinfo->next;
        }
        log_message(log_file, "Workers spawned for all sync tasks");
        

        // Main loop to read commands from the console
        int running = 1;
        while (running) {
            fd_set rfds;
            FD_ZERO(&rfds);
            FD_SET(fd_cmd, &rfds);
            FD_SET(inotify_fd, &rfds);
            int maxfd = (fd_cmd > inotify_fd ? fd_cmd : inotify_fd) + 1;

            if (select(maxfd, &rfds, NULL, NULL, NULL) < 0) {
                if (errno == EINTR) continue;
                perror("select");
                break;
            }
            // console command
            if (FD_ISSET(fd_cmd, &rfds)) {
                char buf[BUFFER_SIZE];
                ssize_t n = read(fd_cmd, buf, sizeof(buf)-1);
                if (n > 0) {
                    buf[n] = '\0';
                    // process possibly multiple lines
                    char *line = strtok(buf, "\n");
                    while (line) {
                        if (strncmp(line, "add ", 4) == 0) {
                            char src[PATH_MAX], tgt[PATH_MAX];
                            if (sscanf(line+4, "%s %s", src, tgt) == 2) {
                                if (add_sync_info(src, tgt) == 0) {
                                    inotify_add_watch(inotify_fd, src, WATCH_FLAGS);
                                    spawn_worker(src, tgt, "ALL", "FULL", log_file);
                                    char msg[BUFFER_SIZE];
                                    snprintf(msg, sizeof(msg), "Added sync info: %s -> %s", src, tgt);
                                    send_response(log_file, msg);
                                    snprintf(msg, sizeof(msg), "Monitoring started for: %s", src);
                                    send_response(log_file, msg);
                                } else {
                                    char msg[BUFFER_SIZE];
                                    snprintf(msg, sizeof(msg) , "Already in queue: %s", src);
                                    send_response(log_file, msg);
                                }
                            }
                        } else if (strncmp(line, "cancel ", 7) == 0) {
                            char src[PATH_MAX];
                            sscanf(line+7, "%s", src);
                            SyncInfo *info = find_sync_info(src);
                            if (info && info->active) {
                                info->active = 0;
                                char msg[BUFFER_SIZE];
                                snprintf(msg, sizeof(msg), "Monitoring stopped for %s", src);
                                send_response(log_file, msg);
                            } else {
                                char msg[BUFFER_SIZE];
                                snprintf(msg, sizeof(msg), "Directory not monitored: %s", src);
                                send_response(log_file, msg);
                            }
                        } else if (strncmp(line, "status ", 7) == 0) {
                            char src[PATH_MAX];
                            sscanf(line+7, "%s", src);
                            SyncInfo *info = find_sync_info(src);
                            if (info && info->active) {
                                char msg[BUFFER_SIZE];
                                snprintf(msg, sizeof(msg), "Status requested for %s", src);
                                send_response(log_file, msg);
                                char buf2[BUFFER_SIZE];
                                snprintf(buf2,sizeof(buf2),"Directory: %s", src);
                                send_response(log_file, buf2);
                                snprintf(buf2,sizeof(buf2),"Target: %s", info->target_dir);
                                send_response(log_file, buf2);
                                char ts[64];
                                strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&info->last_sync_time));
                                snprintf(buf2, sizeof(buf2), "Last Sync: %s", ts);
                                send_response(log_file, buf2);
                                snprintf(buf2, sizeof(buf2), "Errors: %d", info->error_count);
                                send_response(log_file, buf2);
                                send_response(log_file, "Status: Active");
                            } else {
                                char msg[BUFFER_SIZE];
                                snprintf(msg, sizeof(msg), "Directory not monitored: %s", src);
                                send_response(log_file, msg);
                            }
                        } else if (strncmp(line, "sync ", 5) == 0) {
                            char src[PATH_MAX];
                            sscanf(line+5, "%s", src);
                            SyncInfo *info = find_sync_info(src);
                            if (info && info->active) {
                                if (is_sync_in_progress(src)) {
                                    char msg[BUFFER_SIZE];
                                    snprintf(msg, sizeof(msg), "Sync already in progress for %s", src);
                                    send_response(log_file, msg);
                                } else if (active_workers < worker_limit) {
                                    spawn_worker(src, info->target_dir, "ALL", "FULL", log_file);
                                    char msg[BUFFER_SIZE];
                                    snprintf(msg, sizeof(msg), "Syncing directory: %s -> %s", src, info->target_dir);
                                    send_response(log_file, msg);
                                } else {
                                    enqueue_sync_task(&queue, src, info->target_dir);
                                    char msg[BUFFER_SIZE];
                                    snprintf(msg, sizeof(msg), "Sync queued for %s", src);
                                    send_response(log_file, msg);
                                }
                            } else {
                                char msg[BUFFER_SIZE];
                                snprintf(msg, sizeof(msg), "Directory not monitored: %s", src);
                                send_response(log_file, msg);
                            }
                        } else if (strncmp(line, "shutdown", 8) == 0) {
                            send_response(log_file, "Shutting down manager...");
                            running = 0;
                        }
                        line = strtok(NULL, "\n");
                        send_response(log_file, "__FSS_END__");
                    }
                }
            }
            // inotify event
            if (FD_ISSET(inotify_fd, &rfds)) {
                char evbuf[BUFFER_SIZE];
                ssize_t len = read(inotify_fd, evbuf, sizeof(evbuf));
                ssize_t i = 0;
                while (i < len) {
                    struct inotify_event *ev = (struct inotify_event *)(evbuf + i);
                    if (ev->len) {
                        // i dont know if this is correct
                        // mapping from wd -> src exists
                        // spawn_worker(src, tgt, ev->name,
                        //   (ev->mask & IN_CREATE)?"ADDED":
                        //   (ev->mask & IN_MODIFY)?"MODIFIED":"DELETED",
                        //   log_file);
                    }
                    i += sizeof(struct inotify_event) + ev->len;
                }
            }
        }

        send_response(log_file, "Waiting for all active workers to finish.");
        while (active_workers > 0 || !is_queue_empty(&queue)) {
            pause();
        }
        send_response(log_file, "Processing remaining queued tasks.");
        // process queued tasks
        while (!is_queue_empty(&queue)) {
            SyncTask *t = dequeue_sync_task(&queue);
            spawn_worker(t->source_dir, t->target_dir, "ALL", "FULL", log_file);
            free(t);
        }
        send_response(log_file, "Manager shutdown complete.");

        // cleanup
        close(fd_cmd);
        close(fd_resp);
        close(inotify_fd);
        return 0;
        
    }