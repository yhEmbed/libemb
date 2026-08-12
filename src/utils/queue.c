#include "utils/queue.h"
#include "utils/logger.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/time.h>
#include <time.h>

#define QUEUE_LOG_TAG "QUEUE"

typedef struct emb_queue_s {
    emb_queue_config_t config;
    emb_queue_item_t *head;
    emb_queue_item_t *tail;
    size_t size;
    uint32_t item_id_counter;
    pthread_mutex_t mutex;
    pthread_cond_t cond_not_empty;
    pthread_cond_t cond_not_full;
    bool destroyed;
} emb_queue_impl_t;

static emb_queue_item_t *_create_item(void *data, size_t size, uint32_t priority);
static void _destroy_item(emb_queue_item_t *item, void (*free_func)(void *));
static emb_queue_item_t *_find_insert_pos(emb_queue_impl_t *queue, uint32_t priority);
static void emb_queue_clear_internal(emb_queue_impl_t *queue, bool locked);

emb_queue_t *emb_queue_create(const emb_queue_config_t *config)
{
    emb_queue_impl_t *queue;
    
    queue = (emb_queue_impl_t *)malloc(sizeof(emb_queue_impl_t));
    if (!queue) {
        LOG_ERROR(QUEUE_LOG_TAG, "Failed to allocate queue");
        return NULL;
    }
    
    memset(queue, 0, sizeof(emb_queue_impl_t));
    
    if (config) {
        memcpy(&queue->config, config, sizeof(emb_queue_config_t));
    } else {
        memcpy(&queue->config, &(emb_queue_config_t)EMB_QUEUE_CONFIG_DEFAULT, 
               sizeof(emb_queue_config_t));
    }
    
    if (queue->config.thread_safe) {
        if (pthread_mutex_init(&queue->mutex, NULL) != 0) {
            LOG_ERROR(QUEUE_LOG_TAG, "Failed to init mutex");
            free(queue);
            return NULL;
        }
        
        if (pthread_cond_init(&queue->cond_not_empty, NULL) != 0) {
            LOG_ERROR(QUEUE_LOG_TAG, "Failed to init cond_not_empty");
            pthread_mutex_destroy(&queue->mutex);
            free(queue);
            return NULL;
        }
        
        if (pthread_cond_init(&queue->cond_not_full, NULL) != 0) {
            LOG_ERROR(QUEUE_LOG_TAG, "Failed to init cond_not_full");
            pthread_cond_destroy(&queue->cond_not_empty);
            pthread_mutex_destroy(&queue->mutex);
            free(queue);
            return NULL;
        }
    }
    
    queue->head = NULL;
    queue->tail = NULL;
    queue->size = 0;
    queue->item_id_counter = 0;
    queue->destroyed = false;
    
    LOG_INFO(QUEUE_LOG_TAG, "Queue created (max_size=%zu, thread_safe=%d, priority=%d)",
             queue->config.max_size, queue->config.thread_safe, queue->config.priority_mode);
    
    return (emb_queue_t *)queue;
}

void emb_queue_destroy(emb_queue_t *queue_handle)
{
    emb_queue_impl_t *queue = (emb_queue_impl_t *)queue_handle;
    
    if (!queue) {
        return;
    }
    
    if (queue->config.thread_safe) {
        pthread_mutex_lock(&queue->mutex);
    }
    
    if (queue->destroyed) {
        if (queue->config.thread_safe) {
            pthread_mutex_unlock(&queue->mutex);
        }
        return;
    }
    
    queue->destroyed = true;
    
    emb_queue_clear_internal(queue, true);
    
    if (queue->config.thread_safe) {
        pthread_mutex_unlock(&queue->mutex);
    }
    
    if (queue->config.thread_safe) {
        pthread_cond_destroy(&queue->cond_not_empty);
        pthread_cond_destroy(&queue->cond_not_full);
        pthread_mutex_destroy(&queue->mutex);
    }
    
    LOG_DEBUG(QUEUE_LOG_TAG, "Queue destroyed");
    
    free(queue);
}

emb_queue_result_t emb_queue_push(emb_queue_t *queue_handle, void *data, size_t size)
{
    return emb_queue_push_priority(queue_handle, data, size, 0);
}

emb_queue_result_t emb_queue_push_priority(emb_queue_t *queue_handle, void *data, 
                                          size_t size, uint32_t priority)
{
    emb_queue_impl_t *queue = (emb_queue_impl_t *)queue_handle;
    emb_queue_item_t *item;
    emb_queue_item_t *insert_pos;
    struct timespec ts;
    
    if (!queue || !data) {
        LOG_ERROR(QUEUE_LOG_TAG, "Invalid parameters");
        return EMB_QUEUE_ERROR;
    }
    
    if (queue->config.thread_safe) {
        pthread_mutex_lock(&queue->mutex);
    }
    
    if (queue->destroyed) {
        if (queue->config.thread_safe) {
            pthread_mutex_unlock(&queue->mutex);
        }
        return EMB_QUEUE_ERROR;
    }
    
    while (queue->config.max_size > 0 && queue->size >= queue->config.max_size) {
        if (queue->config.thread_safe) {
            clock_gettime(CLOCK_REALTIME, &ts);
            ts.tv_sec += 1;
            int wait_result = pthread_cond_timedwait(&queue->cond_not_full, 
                                                     &queue->mutex, &ts);
            if (wait_result == ETIMEDOUT) {
                pthread_mutex_unlock(&queue->mutex);
                return EMB_QUEUE_TIMEOUT;
            }
            if (queue->destroyed) {
                pthread_mutex_unlock(&queue->mutex);
                return EMB_QUEUE_ERROR;
            }
        } else {
            pthread_mutex_unlock(&queue->mutex);
            return EMB_QUEUE_FULL;
        }
    }
    
    item = _create_item(data, size, priority);
    if (!item) {
        if (queue->config.thread_safe) {
            pthread_mutex_unlock(&queue->mutex);
        }
        return EMB_QUEUE_ERROR;
    }
    
    item->id = queue->item_id_counter++;
    
    if (queue->config.priority_mode) {
        insert_pos = _find_insert_pos(queue, priority);
        if (insert_pos) {
            item->next = insert_pos->next;
            insert_pos->next = item;
            if (insert_pos == queue->tail) {
                queue->tail = item;
            }
        } else {
            /* insert_pos为NULL意味着新元素优先级高于所有已有元素（或队列为空），插入头部 */
            item->next = queue->head;
            queue->head = item;
            if (!queue->tail) {
                queue->tail = item;
            }
        }
    } else {
        if (queue->tail) {
            queue->tail->next = item;
        } else {
            queue->head = item;
        }
        queue->tail = item;
    }
    
    queue->size++;
    
    if (queue->config.thread_safe) {
        pthread_cond_signal(&queue->cond_not_empty);
        pthread_mutex_unlock(&queue->mutex);
    }
    
    LOG_DEBUG(QUEUE_LOG_TAG, "Item pushed (id=%u, size=%zu, priority=%u, queue_size=%zu)",
              item->id, size, priority, queue->size);
    
    return EMB_QUEUE_OK;
}

emb_queue_result_t emb_queue_pop(emb_queue_t *queue_handle, void **data, 
                                 size_t *size, int timeout_ms)
{
    emb_queue_impl_t *queue = (emb_queue_impl_t *)queue_handle;
    emb_queue_item_t *item;
    struct timespec ts;
    struct timeval now;
    
    if (!queue) {
        LOG_ERROR(QUEUE_LOG_TAG, "Invalid queue handle");
        return EMB_QUEUE_ERROR;
    }
    
    if (queue->config.thread_safe) {
        pthread_mutex_lock(&queue->mutex);
    }
    
    if (queue->destroyed) {
        if (queue->config.thread_safe) {
            pthread_mutex_unlock(&queue->mutex);
        }
        return EMB_QUEUE_ERROR;
    }
    
    while (queue->size == 0) {
        if (timeout_ms == 0) {
            if (queue->config.thread_safe) {
                pthread_mutex_unlock(&queue->mutex);
            }
            return EMB_QUEUE_EMPTY;
        }
        
        /* 非线程安全模式下无法等待，直接返回空 */
        if (!queue->config.thread_safe) {
            return EMB_QUEUE_EMPTY;
        }
        
        if (timeout_ms > 0) {
            gettimeofday(&now, NULL);
            ts.tv_sec = now.tv_sec + timeout_ms / 1000;
            ts.tv_nsec = (now.tv_usec * 1000) + ((timeout_ms % 1000) * 1000000);
            if (ts.tv_nsec >= 1000000000) {
                ts.tv_sec += 1;
                ts.tv_nsec -= 1000000000;
            }
            
            int wait_result = pthread_cond_timedwait(&queue->cond_not_empty, 
                                                     &queue->mutex, &ts);
            if (wait_result == ETIMEDOUT) {
                pthread_mutex_unlock(&queue->mutex);
                return EMB_QUEUE_TIMEOUT;
            }
        } else {
            pthread_cond_wait(&queue->cond_not_empty, &queue->mutex);
        }
        
        if (queue->destroyed) {
            pthread_mutex_unlock(&queue->mutex);
            return EMB_QUEUE_ERROR;
        }
    }
    
    item = queue->head;
    queue->head = item->next;
    if (queue->head == NULL) {
        queue->tail = NULL;
    }
    
    queue->size--;
    
    if (queue->config.thread_safe) {
        pthread_cond_signal(&queue->cond_not_full);
        pthread_mutex_unlock(&queue->mutex);
    }
    
    if (data) {
        *data = item->data;
    } else if (item->data && queue->config.free_func) {
        queue->config.free_func(item->data);
    }
    
    if (size) {
        *size = item->size;
    }
    
    LOG_DEBUG(QUEUE_LOG_TAG, "Item popped (id=%u, size=%zu, remaining=%zu)",
              item->id, item->size, queue->size);
    
    free(item);
    
    return EMB_QUEUE_OK;
}

emb_queue_result_t emb_queue_peek(emb_queue_t *queue_handle, void **data, size_t *size)
{
    emb_queue_impl_t *queue = (emb_queue_impl_t *)queue_handle;
    emb_queue_item_t *item;
    
    if (!queue) {
        LOG_ERROR(QUEUE_LOG_TAG, "Invalid queue handle");
        return EMB_QUEUE_ERROR;
    }
    
    if (queue->config.thread_safe) {
        pthread_mutex_lock(&queue->mutex);
    }
    
    if (queue->size == 0) {
        if (queue->config.thread_safe) {
            pthread_mutex_unlock(&queue->mutex);
        }
        return EMB_QUEUE_EMPTY;
    }
    
    item = queue->head;
    
    if (data) {
        *data = item->data;
    }
    
    if (size) {
        *size = item->size;
    }
    
    if (queue->config.thread_safe) {
        pthread_mutex_unlock(&queue->mutex);
    }
    
    return EMB_QUEUE_OK;
}

size_t emb_queue_size(emb_queue_t *queue_handle)
{
    emb_queue_impl_t *queue = (emb_queue_impl_t *)queue_handle;
    size_t size;
    
    if (!queue) {
        return 0;
    }
    
    if (queue->config.thread_safe) {
        pthread_mutex_lock(&queue->mutex);
    }
    
    size = queue->size;
    
    if (queue->config.thread_safe) {
        pthread_mutex_unlock(&queue->mutex);
    }
    
    return size;
}

bool emb_queue_is_empty(emb_queue_t *queue_handle)
{
    return emb_queue_size(queue_handle) == 0;
}

bool emb_queue_is_full(emb_queue_t *queue_handle)
{
    emb_queue_impl_t *queue = (emb_queue_impl_t *)queue_handle;
    bool full;
    
    if (!queue) {
        return true;
    }
    
    if (queue->config.max_size == 0) {
        return false;
    }
    
    if (queue->config.thread_safe) {
        pthread_mutex_lock(&queue->mutex);
    }
    
    full = queue->size >= queue->config.max_size;
    
    if (queue->config.thread_safe) {
        pthread_mutex_unlock(&queue->mutex);
    }
    
    return full;
}

void emb_queue_clear(emb_queue_t *queue_handle)
{
    emb_queue_impl_t *queue = (emb_queue_impl_t *)queue_handle;
    emb_queue_item_t *item;
    emb_queue_item_t *next;
    
    if (!queue) {
        return;
    }
    
    if (queue->config.thread_safe) {
        pthread_mutex_lock(&queue->mutex);
    }
    
    item = queue->head;
    while (item) {
        next = item->next;
        _destroy_item(item, queue->config.free_func);
        item = next;
    }
    
    queue->head = NULL;
    queue->tail = NULL;
    queue->size = 0;
    
    if (queue->config.thread_safe) {
        pthread_mutex_unlock(&queue->mutex);
    }
    
    LOG_DEBUG(QUEUE_LOG_TAG, "Queue cleared");
}

static void emb_queue_clear_internal(emb_queue_impl_t *queue, bool locked)
{
    emb_queue_item_t *item;
    emb_queue_item_t *next;
    
    if (!queue) {
        return;
    }
    
    if (!locked) {
        if (queue->config.thread_safe) {
            pthread_mutex_lock(&queue->mutex);
        }
    }
    
    item = queue->head;
    while (item) {
        next = item->next;
        _destroy_item(item, queue->config.free_func);
        item = next;
    }
    
    queue->head = NULL;
    queue->tail = NULL;
    queue->size = 0;
    
    if (!locked) {
        if (queue->config.thread_safe) {
            pthread_mutex_unlock(&queue->mutex);
        }
    }
    
    LOG_DEBUG(QUEUE_LOG_TAG, "Queue cleared (internal, locked=%d)", locked);
}

bool emb_queue_wait_for_data(emb_queue_t *queue_handle, int timeout_ms)
{
    emb_queue_impl_t *queue = (emb_queue_impl_t *)queue_handle;
    struct timespec ts;
    struct timeval now;
    int ret;
    
    if (!queue) {
        return false;
    }
    
    if (!queue->config.thread_safe) {
        return queue->size > 0;
    }
    
    pthread_mutex_lock(&queue->mutex);
    
    if (queue->size > 0) {
        pthread_mutex_unlock(&queue->mutex);
        return true;
    }
    
    if (timeout_ms < 0) {
        pthread_cond_wait(&queue->cond_not_empty, &queue->mutex);
        ret = !queue->destroyed && queue->size > 0;
    } else if (timeout_ms == 0) {
        ret = false;
    } else {
        gettimeofday(&now, NULL);
        ts.tv_sec = now.tv_sec + timeout_ms / 1000;
        ts.tv_nsec = (now.tv_usec * 1000) + ((timeout_ms % 1000) * 1000000);
        if (ts.tv_nsec >= 1000000000) {
            ts.tv_sec += 1;
            ts.tv_nsec -= 1000000000;
        }
        
        ret = (pthread_cond_timedwait(&queue->cond_not_empty, &queue->mutex, &ts) == 0);
        ret = ret && !queue->destroyed && queue->size > 0;
    }
    
    pthread_mutex_unlock(&queue->mutex);
    
    return ret;
}

static emb_queue_item_t *_create_item(void *data, size_t size, uint32_t priority)
{
    emb_queue_item_t *item;
    void *data_copy;
    
    item = (emb_queue_item_t *)malloc(sizeof(emb_queue_item_t));
    if (!item) {
        LOG_ERROR(QUEUE_LOG_TAG, "Failed to allocate queue item");
        return NULL;
    }
    
    data_copy = malloc(size);
    if (!data_copy) {
        LOG_ERROR(QUEUE_LOG_TAG, "Failed to allocate data copy");
        free(item);
        return NULL;
    }
    
    memcpy(data_copy, data, size);
    
    item->data = data_copy;
    item->size = size;
    item->priority = priority;
    item->next = NULL;
    
    return item;
}

static void _destroy_item(emb_queue_item_t *item, void (*free_func)(void *))
{
    if (!item) {
        return;
    }
    
    if (item->data) {
        if (free_func) {
            free_func(item->data);
        } else {
            free(item->data);
        }
    }
    
    free(item);
}

static emb_queue_item_t *_find_insert_pos(emb_queue_impl_t *queue, uint32_t priority)
{
    emb_queue_item_t *current;
    emb_queue_item_t *prev = NULL;
    
    current = queue->head;
    
    while (current && current->priority >= priority) {
        prev = current;
        current = current->next;
    }
    
    return prev;
}