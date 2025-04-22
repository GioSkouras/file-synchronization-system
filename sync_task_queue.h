#ifndef SYNC_TASK_QUEUE_H
#define SYNC_TASK_QUEUE_H

#include <limits.h>

#define PATH_MAX 4096
// A struct representing a sync task
typedef struct SyncTask {
    char source_dir[PATH_MAX];
    char target_dir[PATH_MAX];
    struct SyncTask *next;
} SyncTask;

// Queue structure to manage SyncTasks
typedef struct {
    SyncTask *front;
    SyncTask *rear;
} SyncQueue;

// Function declarations
void init_queue(SyncQueue *queue);
int enqueue_sync_task(SyncQueue *queue, const char *src, const char *tgt);
SyncTask* dequeue_sync_task(SyncQueue *queue);
int is_queue_empty(SyncQueue *queue);
void free_queue(SyncQueue *queue);

#endif // SYNC_TASK_QUEUE_H
