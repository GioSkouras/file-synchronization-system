
CC = gcc


CFLAGS = -Wall -Wextra -std=c99


TARGET = fss_manager

# Source files
SOURCES = fss_manager.c sync_info_mem_store.c
OBJECTS = $(SOURCES:.c=.o)

# Default target: all
all: $(TARGET)


$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS)


%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@


clean:
	rm -f $(TARGET) $(OBJECTS) fss_in fss_out logfile.log 

run: $(TARGET)
	./$(TARGET) -l logfile.log -c config.txt -n 5