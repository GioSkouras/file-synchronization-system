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
    int error_count; 
    struct SyncInfo *next;    // Pointer to the next SyncInfo 
} SyncInfo;

// definition calls 
void init_store(); 
int  add_sync_info(const char *src, const char *tgt); 
SyncInfo* find_sync_info(const char *src); 
void free_store(); 
SyncInfo* get_all_sync_infos(); 

#endif 