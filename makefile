
CC      := gcc
CFLAGS  := -Wall -Wextra -std=c99
LDFLAGS :=

# Binaries
MANAGER := fss_manager
WORKER  := fss_worker
CONSOLE := fss_console

# Sources
MANAGER_SRCS := fss_manager.c sync_info_mem_store.c sync_task_queue.c
WORKER_SRCS  := fss_worker.c
CONSOLE_SRCS  := fss_console.c

# Objects
MANAGER_OBJS := $(MANAGER_SRCS:.c=.o)
WORKER_OBJS  := $(WORKER_SRCS:.c=.o)
CONSOLE_OBJS  := $(CONSOLE_SRCS:.c=.o)

.PHONY: all clean run

all: $(MANAGER) $(WORKER) $(CONSOLE)

# Link manager
$(MANAGER): $(MANAGER_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

# Link worker
$(WORKER): $(WORKER_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

# Link console
$(CONSOLE): $(CONSOLE_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

# Generic rule to compile .c -> .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f \
		$(MANAGER) $(WORKER) $(CONSOLE) \
		$(MANAGER_OBJS) $(WORKER_OBJS) \
		$(CONSOLE_OBJS) \
		fss_in fss_out \
		manager.log \
		console_log.log \
		
		

# Quick run of manager with example args
# change if needed
run: $(MANAGER)
	./$(MANAGER) -l manager.log -c config.txt -n 2
