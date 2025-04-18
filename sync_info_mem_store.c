#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include "sync_info_mem_store.h"


static SyncInfo *head = NULL; // Head of the linked list


// Initialize the store
void init_store() {
    head = NULL; // Initialize the head of the linked list to NULL
}

// Add a new sync info
int add_sync_info(const char *src, const char *tgt) {
    SyncInfo *new_info = (SyncInfo *)malloc(sizeof(SyncInfo)); // Allocate memory for new sync info
    if (new_info == NULL) {
        perror("Failed to allocate memory for new sync info");
        return -1; // Return -1 on failure
    }
    strncpy(new_info->source_dir, src, PATH_MAX); 
    strncpy(new_info->target_dir, tgt, PATH_MAX); 
    new_info->active = 1; 
    new_info->last_sync_time = time(NULL); 
    new_info->error_count = 0; 
    new_info->next = head; 
    head = new_info; 
    return 0; 
}

// Find sync info by source directory   
SyncInfo* find_sync_info(const char *src) {
    SyncInfo *current = head; // Start from the head of the list
    while (current != NULL) {
        if (strcmp(current->source_dir, src) == 0) { 
            return current; 
        }
        current = current->next;
    }
    return NULL; // Return NULL if not found
}

// get all sync infos
SyncInfo* get_all_sync_infos() {
    return head; // Return the head of the list
}

// Free the store
void free_store() {
    SyncInfo *current = head; 
    while (current != NULL) {
        SyncInfo *temp = current;
        current = current->next; 
        free(temp);
    }
    head = NULL; // Set head to NULL after freeing all nodes
}