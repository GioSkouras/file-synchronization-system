#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sync_task_queue.h"

#include <limits.h>

#define PATH_MAX 4096

// Initialize the queue
void init_queue(SyncQueue *queue) {
    queue->front = NULL;
    queue->rear = NULL;
}

// Add a task to the queue
int enqueue_sync_task(SyncQueue *queue, const char *src, const char *tgt) {
    SyncTask *new_task = (SyncTask *)malloc(sizeof(SyncTask));
    if (!new_task) {
        perror("Failed to allocate memory for sync task");
        return -1;
    }
    strncpy(new_task->source_dir, src, PATH_MAX);
    strncpy(new_task->target_dir, tgt, PATH_MAX);
    new_task->next = NULL;

    if (queue->rear == NULL) {
        queue->front = queue->rear = new_task;
    } else {
        queue->rear->next = new_task;
        queue->rear = new_task;
    }

    return 0;
}

// Remove and return a task from the queue
SyncTask* dequeue_sync_task(SyncQueue *queue) {
    if (queue->front == NULL) {
        return NULL;
    }

    SyncTask *task = queue->front;
    queue->front = queue->front->next;

    if (queue->front == NULL) {
        queue->rear = NULL;
    }

    return task;
}

// Check if the queue is empty
int is_queue_empty(SyncQueue *queue) {
    return queue->front == NULL;
}

// Free all tasks in the queue
void free_queue(SyncQueue *queue) {
    SyncTask *current = queue->front;
    while (current != NULL) {
        SyncTask *temp = current;
        current = current->next;
        free(temp);
    }
    queue->front = queue->rear = NULL;
}
