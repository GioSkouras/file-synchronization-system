#ifndef SYNC_INFO_MEM_STORE_H
#define SYNC_INFO_MEM_STORE_H

#include <limits.h>
#include <time.h>
#define PATH_MAX 4096

// struct for storing synchronization information as a linked list
typedef struct SyncInfo {
    char source_dir[PATH_MAX];
    char target_dir[PATH_MAX];
    int active; // 1 if active, 0 if inactive
    time_t last_sync_time; 
    int error_count; // Number of errors encountered
    struct SyncInfo *next;    // Pointer to the next SyncInfo in the linked list
} SyncInfo;

// definition calls 
void init_store(); // Initialize the store
int  add_sync_info(const char *src, const char *tgt); // Add a new sync info
SyncInfo* find_sync_info(const char *src); // Find sync info by source directory
void free_store(); // Free the store
SyncInfo* get_all_sync_infos(); // Get all sync infos

#endif // SYNC_INFO_MEM_STORE_H