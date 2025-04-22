
CC      := gcc
CFLAGS  := -Wall -Wextra -std=c99
LDFLAGS :=

# Binaries
MANAGER := fss_manager
WORKER  := fss_worker

# Sources
MANAGER_SRCS := fss_manager.c sync_info_mem_store.c sync_task_queue.c
WORKER_SRCS  := fss_worker.c

# Objects
MANAGER_OBJS := $(MANAGER_SRCS:.c=.o)
WORKER_OBJS  := $(WORKER_SRCS:.c=.o)

.PHONY: all clean run

all: $(MANAGER) $(WORKER)

# Link manager
$(MANAGER): $(MANAGER_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

# Link worker
$(WORKER): $(WORKER_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

# Generic rule to compile .c -> .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f \
		$(MANAGER) $(WORKER) \
		$(MANAGER_OBJS) $(WORKER_OBJS) \
		fss_in fss_out \
		logfile.log \
		manager.log

# Quick run of manager with example args
run: $(MANAGER)
	./$(MANAGER) -l logfile.log -c config.txt -n 5
