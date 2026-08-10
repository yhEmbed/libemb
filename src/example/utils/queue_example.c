/*!
    \file queue_example.c
    \brief 队列示例程序
    \author yh.jia <cdend99@uni-trend.com.cn>
    \copyright (C) 2026 Uni-trend Technology (China) Co., Ltd.
    \note 2026-06-02: Initial version
*/

#include "utils/queue.h"
#include "utils/logger.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <getopt.h>

#define LOG_TAG "QUEUE_EXAMPLE"

typedef struct {
    int id;
    int data;
} test_data_t;

static emb_queue_t *test_queue = NULL;
static volatile int g_producer_done = 0;
static volatile int g_force_exit = 0;

typedef struct {
    emb_queue_t *queue;
    int thread_id;
    int item_count;
    int delay_ms;
} thread_arg_t;

void print_help(void)
{
    printf("Usage: queue_example [options]\n");
    printf("\nOptions:\n");
    printf("  -m, --mode <mode>           Test mode: push, pop, priority, thread, all (default: all)\n");
    printf("  -s, --size <size>           Queue max size (default: 10)\n");
    printf("  -t, --thread-safe <0|1>     Enable thread safety (default: 1)\n");
    printf("  -p, --priority <0|1>        Enable priority mode (default: 0)\n");
    printf("  -c, --count <count>         Number of test data (default: 5)\n");
    printf("  -P, --producers <count>     Number of producer threads (default: 2)\n");
    printf("  -C, --consumers <count>     Number of consumer threads (default: 2)\n");
    printf("  -L, --log-level <level>     Log level: 0=DEBUG, 1=INFO, 2=WARN, 3=ERROR (default: 1)\n");
    printf("  -o, --log-disable           Disable log output\n");
    printf("  -h, --help                  Show this help message\n");
    printf("\nTest Modes:\n");
    printf("  push     - Test queue push operation\n");
    printf("  pop      - Test queue pop operation with timeout\n");
    printf("  cycle    - Test push-pop cycle\n");
    printf("  priority - Test priority queue\n");
    printf("  thread   - Test thread safety (producer-consumer)\n");
    printf("  state    - Test queue empty/full states\n");
    printf("  peek     - Test queue peek operation\n");
    printf("  clear    - Test queue clear operation\n");
    printf("  wait     - Test queue wait_for_data operation\n");
    printf("  stress   - Stress test with concurrent operations\n");
    printf("  boundary - Test boundary conditions and error handling\n");
    printf("  all      - Run all tests (default)\n");
    printf("\nExamples:\n");
    printf("  ./queue_example -m push -c 10           # Push 10 items to queue\n");
    printf("  ./queue_example -m pop -c 5             # Pop 5 items from queue\n");
    printf("  ./queue_example -m priority -c 10       # Test priority queue\n");
    printf("  ./queue_example -m thread -P 2 -C 2    # Test thread safety\n");
    printf("  ./queue_example -m all                  # Run all tests\n");
}

void test_queue_push(void)
{
    emb_queue_config_t config = EMB_QUEUE_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "Testing queue push with 5 items...");
    
    config.max_size = 10;
    config.thread_safe = false;
    config.priority_mode = false;
    
    test_queue = emb_queue_create(&config);
    if (!test_queue) {
        LOG_ERROR(LOG_TAG, "Failed to create queue");
        return;
    }
    
    int i;
    for (i = 0; i < 5; i++) {
        test_data_t *data = (test_data_t *)malloc(sizeof(test_data_t));
        data->id = i;
        data->data = i * 100;
        
        emb_queue_result_t result = emb_queue_push(test_queue, data, sizeof(test_data_t));
        if (result == EMB_QUEUE_OK) {
            LOG_DEBUG(LOG_TAG, "Pushed item %d (id=%d, data=%d)", i, data->id, data->data);
        } else {
            LOG_ERROR(LOG_TAG, "Failed to push item %d", i);
            free(data);
        }
    }
    
    LOG_INFO(LOG_TAG, "Push test completed. Queue size: %zu", emb_queue_size(test_queue));
    
    emb_queue_destroy(test_queue);
    test_queue = NULL;
}

void test_queue_pop(void)
{
    emb_queue_result_t result;
    emb_queue_config_t config = EMB_QUEUE_CONFIG_DEFAULT;
    int timeout_ms = 100;
    
    LOG_INFO(LOG_TAG, "Testing queue pop with 5 items (timeout=%dms)...", timeout_ms);
    
    config.max_size = 10;
    config.thread_safe = false;
    config.priority_mode = false;
    
    test_queue = emb_queue_create(&config);
    if (!test_queue) {
        LOG_ERROR(LOG_TAG, "Failed to create queue");
        return;
    }
    
    int i;
    for (i = 0; i < 5; i++) {
        test_data_t *data = (test_data_t *)malloc(sizeof(test_data_t));
        data->id = i;
        data->data = i * 100;
        emb_queue_push(test_queue, data, sizeof(test_data_t));
    }
    
    int pop_count = 0;
    for (i = 0; i < 8; i++) {
        void *data;
        size_t size;
        
        result = emb_queue_pop(test_queue, &data, &size, timeout_ms);
        
        if (result == EMB_QUEUE_OK) {
            test_data_t *item = (test_data_t *)data;
            LOG_DEBUG(LOG_TAG, "Popped item %d (id=%d, data=%d, size=%zu)", 
                     pop_count, item->id, item->data, size);
            free(data);
            pop_count++;
        } else if (result == EMB_QUEUE_TIMEOUT) {
            LOG_WARN(LOG_TAG, "Pop timeout at iteration %d", i);
        } else if (result == EMB_QUEUE_EMPTY) {
            LOG_DEBUG(LOG_TAG, "Pop empty at iteration %d", i);
        } else {
            LOG_ERROR(LOG_TAG, "Pop error at iteration %d: %d", i, result);
        }
    }
    
    LOG_INFO(LOG_TAG, "Pop test completed. Queue size: %zu", emb_queue_size(test_queue));
    
    emb_queue_destroy(test_queue);
    test_queue = NULL;
}

void test_queue_push_pop(void)
{
    emb_queue_config_t config = EMB_QUEUE_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "Testing queue push-pop cycle...");
    
    config.max_size = 100;
    config.thread_safe = false;
    config.priority_mode = false;
    
    test_queue = emb_queue_create(&config);
    if (!test_queue) {
        LOG_ERROR(LOG_TAG, "Failed to create queue");
        return;
    }
    
    test_data_t push_data[10];
    int i;
    for (i = 0; i < 10; i++) {
        push_data[i].id = i;
        push_data[i].data = i * 10;
    }
    
    LOG_DEBUG(LOG_TAG, "Pushing 10 items...");
    for (i = 0; i < 10; i++) {
        if (emb_queue_push(test_queue, &push_data[i], sizeof(test_data_t)) == EMB_QUEUE_OK) {
            LOG_DEBUG(LOG_TAG, "Pushed item %d, current size: %zu", i, emb_queue_size(test_queue));
        }
    }
    
    LOG_DEBUG(LOG_TAG, "Popping all items...");
    while (!emb_queue_is_empty(test_queue)) {
        void *data;
        size_t size;
        
        if (emb_queue_pop(test_queue, &data, &size, 0) == EMB_QUEUE_OK) {
            test_data_t *item = (test_data_t *)data;
            LOG_DEBUG(LOG_TAG, "Popped item (id=%d, data=%d, size=%zu)", 
                     item->id, item->data, size);
        }
    }
    
    LOG_INFO(LOG_TAG, "Push-pop cycle test completed. Queue size: %zu", emb_queue_size(test_queue));
    
    emb_queue_destroy(test_queue);
    test_queue = NULL;
}

void test_queue_priority(void)
{
    emb_queue_config_t config = EMB_QUEUE_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "Testing priority queue with 5 items...");
    
    config.max_size = 10;
    config.thread_safe = false;
    config.priority_mode = true;
    
    test_queue = emb_queue_create(&config);
    if (!test_queue) {
        LOG_ERROR(LOG_TAG, "Failed to create queue");
        return;
    }
    
    struct {
        int data;
        uint32_t priority;
    } priority_items[] = {
        {1, 10},
        {2, 30},
        {3, 5},
        {4, 50},
        {5, 20}
    };
    
    int i;
    for (i = 0; i < 5; i++) {
        test_data_t *data = (test_data_t *)malloc(sizeof(test_data_t));
        data->id = i;
        data->data = priority_items[i].data;
        
        if (emb_queue_push_priority(test_queue, data, sizeof(test_data_t), 
                                   priority_items[i].priority) == EMB_QUEUE_OK) {
            LOG_DEBUG(LOG_TAG, "Pushed item %d with priority %u", 
                     data->data, priority_items[i].priority);
        } else {
            LOG_ERROR(LOG_TAG, "Failed to push priority item %d", i);
            free(data);
        }
    }
    
    LOG_INFO(LOG_TAG, "All items pushed. Starting to pop (should be high priority first)...");
    
    while (!emb_queue_is_empty(test_queue)) {
        void *data;
        size_t size;
        
        if (emb_queue_pop(test_queue, &data, &size, 100) == EMB_QUEUE_OK) {
            test_data_t *item = (test_data_t *)data;
            LOG_INFO(LOG_TAG, "Popped item (id=%d, data=%d, size=%zu)", 
                    item->id, item->data, size);
            free(data);
        }
    }
    
    LOG_INFO(LOG_TAG, "Priority queue test completed");
    
    emb_queue_destroy(test_queue);
    test_queue = NULL;
}

void *producer_thread(void *arg)
{
    thread_arg_t *targ = (thread_arg_t *)arg;
    
    LOG_INFO(LOG_TAG, "Producer thread %d starting...", targ->thread_id);
    
    int i;
    for (i = 0; i < targ->item_count; i++) {
        test_data_t *data = (test_data_t *)malloc(sizeof(test_data_t));
        data->id = targ->thread_id * 1000 + i;
        data->data = i;
        
        emb_queue_result_t result;
        int retry_count = 0;
        
        while (retry_count < 100) {
            result = emb_queue_push(targ->queue, data, sizeof(test_data_t));
            
            if (result == EMB_QUEUE_OK) {
                LOG_DEBUG(LOG_TAG, "Producer %d pushed item %d (id=%d)", 
                         targ->thread_id, i, data->id);
                break;
            } else if (result == EMB_QUEUE_FULL) {
                LOG_DEBUG(LOG_TAG, "Producer %d queue full, waiting...", targ->thread_id);
                usleep(1000 * targ->delay_ms);
                retry_count++;
            } else {
                LOG_ERROR(LOG_TAG, "Producer %d push failed: %d", targ->thread_id, result);
                break;
            }
        }
        
        if (retry_count >= 100) {
            LOG_WARN(LOG_TAG, "Producer %d gave up after 100 retries", targ->thread_id);
            free(data);
        }
        
        usleep(1000 * targ->delay_ms);
    }
    
    LOG_INFO(LOG_TAG, "Producer thread %d completed", targ->thread_id);
    
    return NULL;
}

void *consumer_thread(void *arg)
{
    thread_arg_t *targ = (thread_arg_t *)arg;
    int count = 0;
    int consecutive_timeouts = 0;
    int max_empty_checks = 0;
    
    LOG_INFO(LOG_TAG, "Consumer thread %d starting, target: %d items...",
             targ->thread_id, targ->item_count);

    while (count < targ->item_count) {
        void *data;
        size_t size;

        emb_queue_result_t result = emb_queue_pop(targ->queue, &data, &size, 500);

        if (result == EMB_QUEUE_OK) {
            test_data_t *item = (test_data_t *)data;
            LOG_DEBUG(LOG_TAG, "Consumer %d popped item %d (id=%d, data=%d)",
                     targ->thread_id, count, item->id, item->data);
            free(data);
            count++;
            consecutive_timeouts = 0;
            max_empty_checks = 0;
        } else if (result == EMB_QUEUE_TIMEOUT) {
            consecutive_timeouts++;
            if (consecutive_timeouts >= 8) {
                if (emb_queue_is_empty(targ->queue)) {
                    max_empty_checks++;
                    if (max_empty_checks >= 2) {
                        LOG_INFO(LOG_TAG, "Consumer %d detected queue empty after %d timeouts, exiting...",
                                targ->thread_id, consecutive_timeouts);
                        break;
                    }
                }
            }
        } else if (result == EMB_QUEUE_EMPTY) {
            LOG_DEBUG(LOG_TAG, "Consumer %d found queue empty, retry...", targ->thread_id);
            usleep(50000);
            max_empty_checks++;
            if (max_empty_checks >= 4) {
                LOG_INFO(LOG_TAG, "Consumer %d too many empty responses, exiting...", targ->thread_id);
                break;
            }
        } else {
            LOG_ERROR(LOG_TAG, "Consumer %d got error result: %d", targ->thread_id, result);
            break;
        }
    }

    LOG_INFO(LOG_TAG, "Consumer thread %d completed, consumed %d items", targ->thread_id, count);

    return NULL;
}

void test_queue_thread_safe(int producer_count, int consumer_count, int items_per_thread)
{
    pthread_t *producers;
    pthread_t *consumers;
    thread_arg_t *prod_args;
    thread_arg_t *cons_args;
    int i;
    int total_items = producer_count * items_per_thread;
    emb_queue_config_t config = EMB_QUEUE_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "Testing thread-safe queue...");
    LOG_INFO(LOG_TAG, "Producers: %d, Consumers: %d, Items per thread: %d", 
             producer_count, consumer_count, items_per_thread);
    
    config.max_size = total_items * 2;
    config.thread_safe = true;
    config.priority_mode = false;
    
    test_queue = emb_queue_create(&config);
    if (!test_queue) {
        LOG_ERROR(LOG_TAG, "Failed to create queue");
        return;
    }
    
    producers = (pthread_t *)malloc(sizeof(pthread_t) * producer_count);
    consumers = (pthread_t *)malloc(sizeof(pthread_t) * consumer_count);
    prod_args = (thread_arg_t *)malloc(sizeof(thread_arg_t) * producer_count);
    cons_args = (thread_arg_t *)malloc(sizeof(thread_arg_t) * consumer_count);
    
    if (!producers || !consumers || !prod_args || !cons_args) {
        LOG_ERROR(LOG_TAG, "Failed to allocate thread resources");
        goto cleanup;
    }
    
    for (i = 0; i < producer_count; i++) {
        prod_args[i].queue = test_queue;
        prod_args[i].thread_id = i;
        prod_args[i].item_count = items_per_thread;
        prod_args[i].delay_ms = 10;
        pthread_create(&producers[i], NULL, producer_thread, &prod_args[i]);
    }
    
    for (i = 0; i < consumer_count; i++) {
        cons_args[i].queue = test_queue;
        cons_args[i].thread_id = i;
        cons_args[i].item_count = items_per_thread;
        cons_args[i].delay_ms = 0;
        pthread_create(&consumers[i], NULL, consumer_thread, &cons_args[i]);
    }
    
    for (i = 0; i < producer_count; i++) {
        pthread_join(producers[i], NULL);
    }
    
    LOG_INFO(LOG_TAG, "All producers finished, waiting for consumers...");
    
    for (i = 0; i < consumer_count; i++) {
        pthread_join(consumers[i], NULL);
    }
    
    LOG_INFO(LOG_TAG, "Thread-safe queue test completed. Final queue size: %zu", 
             emb_queue_size(test_queue));

cleanup:
    if (producers) free(producers);
    if (consumers) free(consumers);
    if (prod_args) free(prod_args);
    if (cons_args) free(cons_args);

    emb_queue_destroy(test_queue);
    test_queue = NULL;
}

void test_queue_full_empty(void)
{
    emb_queue_config_t config = EMB_QUEUE_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "Testing queue full/empty states...");
    
    config.max_size = 5;
    config.thread_safe = false;
    config.priority_mode = false;
    
    test_queue = emb_queue_create(&config);
    if (!test_queue) {
        LOG_ERROR(LOG_TAG, "Failed to create queue");
        return;
    }
    
    LOG_INFO(LOG_TAG, "Initial state: is_empty=%d, is_full=%d", 
             emb_queue_is_empty(test_queue), emb_queue_is_full(test_queue));
    
    int i;
    for (i = 0; i < 7; i++) {
        int *data = (int *)malloc(sizeof(int));
        *data = i;
        
        if (emb_queue_push(test_queue, data, sizeof(int)) == EMB_QUEUE_OK) {
            LOG_DEBUG(LOG_TAG, "Pushed item %d, size=%zu, full=%d", 
                     i, emb_queue_size(test_queue), emb_queue_is_full(test_queue));
        } else {
            LOG_WARN(LOG_TAG, "Failed to push item %d", i);
            free(data);
        }
    }
    
    LOG_INFO(LOG_TAG, "After pushing: is_empty=%d, is_full=%d, size=%zu", 
             emb_queue_is_empty(test_queue), emb_queue_is_full(test_queue), emb_queue_size(test_queue));
    
    while (!emb_queue_is_empty(test_queue)) {
        void *data;
        if (emb_queue_pop(test_queue, &data, NULL, 0) == EMB_QUEUE_OK) {
            LOG_DEBUG(LOG_TAG, "Popped item, remaining=%zu", emb_queue_size(test_queue));
            free(data);
        }
    }
    
    LOG_INFO(LOG_TAG, "After popping: is_empty=%d, is_full=%d", 
             emb_queue_is_empty(test_queue), emb_queue_is_full(test_queue));
    
    emb_queue_destroy(test_queue);
    test_queue = NULL;
}

void test_queue_peek(void)
{
    emb_queue_config_t config = EMB_QUEUE_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "Testing queue peek operation (non-destructive read)...");
    
    config.max_size = 10;
    config.thread_safe = false;
    config.priority_mode = false;
    
    test_queue = emb_queue_create(&config);
    if (!test_queue) {
        LOG_ERROR(LOG_TAG, "Failed to create queue");
        return;
    }
    
    int i;
    for (i = 0; i < 3; i++) {
        test_data_t *data = (test_data_t *)malloc(sizeof(test_data_t));
        data->id = i;
        data->data = i * 100;
        emb_queue_push(test_queue, data, sizeof(test_data_t));
    }
    
    LOG_INFO(LOG_TAG, "Queue size after push: %zu", emb_queue_size(test_queue));
    
    void *peek_data;
    size_t peek_size;
    
    for (i = 0; i < 3; i++) {
        if (emb_queue_peek(test_queue, &peek_data, &peek_size) == EMB_QUEUE_OK) {
            test_data_t *item = (test_data_t *)peek_data;
            LOG_INFO(LOG_TAG, "Peeked item %d: id=%d, data=%d, size=%zu", 
                    i, item->id, item->data, peek_size);
            LOG_INFO(LOG_TAG, "Queue size after peek %d: %zu (should be unchanged)", 
                    i, emb_queue_size(test_queue));
        } else {
            LOG_ERROR(LOG_TAG, "Peek failed at iteration %d", i);
        }
    }
    
    LOG_INFO(LOG_TAG, "Final queue size: %zu (should be 3)", emb_queue_size(test_queue));
    
    emb_queue_destroy(test_queue);
    test_queue = NULL;
}

void test_queue_clear(void)
{
    emb_queue_config_t config = EMB_QUEUE_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "Testing queue clear operation...");
    
    config.max_size = 10;
    config.thread_safe = false;
    config.priority_mode = false;
    
    test_queue = emb_queue_create(&config);
    if (!test_queue) {
        LOG_ERROR(LOG_TAG, "Failed to create queue");
        return;
    }
    
    int i;
    for (i = 0; i < 5; i++) {
        int *data = (int *)malloc(sizeof(int));
        *data = i * 10;
        emb_queue_push(test_queue, data, sizeof(int));
    }
    
    LOG_INFO(LOG_TAG, "Before clear: size=%zu, empty=%d", 
             emb_queue_size(test_queue), emb_queue_is_empty(test_queue));
    
    emb_queue_clear(test_queue);
    
    LOG_INFO(LOG_TAG, "After clear: size=%zu, empty=%d", 
             emb_queue_size(test_queue), emb_queue_is_empty(test_queue));
    
    emb_queue_destroy(test_queue);
    test_queue = NULL;
}

void test_queue_wait_for_data(void)
{
    emb_queue_config_t config = EMB_QUEUE_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "Testing queue wait_for_data operation...");
    
    config.max_size = 10;
    config.thread_safe = true;
    config.priority_mode = false;
    
    test_queue = emb_queue_create(&config);
    if (!test_queue) {
        LOG_ERROR(LOG_TAG, "Failed to create queue");
        return;
    }
    
    pthread_t producer_tid;
    thread_arg_t prod_arg;
    
    prod_arg.queue = test_queue;
    prod_arg.thread_id = 0;
    prod_arg.item_count = 3;
    prod_arg.delay_ms = 100;
    
    LOG_INFO(LOG_TAG, "Starting producer thread to push data after 500ms delay...");
    
    pthread_create(&producer_tid, NULL, producer_thread, &prod_arg);
    
    LOG_INFO(LOG_TAG, "Waiting for data (timeout=2000ms)...");
    
    bool has_data = emb_queue_wait_for_data(test_queue, 2000);
    
    if (has_data) {
        LOG_INFO(LOG_TAG, "Data arrived! Queue size: %zu", emb_queue_size(test_queue));
    } else {
        LOG_ERROR(LOG_TAG, "Wait timeout - no data received");
    }
    
    pthread_join(producer_tid, NULL);
    
    LOG_INFO(LOG_TAG, "Queue size after wait test: %zu", emb_queue_size(test_queue));
    
    emb_queue_destroy(test_queue);
    test_queue = NULL;
}

void test_queue_boundary_conditions(void)
{
    emb_queue_config_t config = EMB_QUEUE_CONFIG_DEFAULT;
    int pass_count = 0;
    int total_tests = 0;
    
    LOG_INFO(LOG_TAG, "Testing boundary conditions and error handling...");
    
    total_tests++;
    LOG_INFO(LOG_TAG, "Test %d: NULL queue handle operations", total_tests);
    
    void *data;
    size_t size;
    
    if (emb_queue_push(NULL, &data, sizeof(void *)) == EMB_QUEUE_ERROR) {
        LOG_INFO(LOG_TAG, "  PASS: push with NULL queue returns ERROR");
        pass_count++;
    } else {
        LOG_ERROR(LOG_TAG, "  FAIL: push with NULL queue should return ERROR");
    }
    
    total_tests++;
    if (emb_queue_pop(NULL, &data, &size, 0) == EMB_QUEUE_ERROR) {
        LOG_INFO(LOG_TAG, "  PASS: pop with NULL queue returns ERROR");
        pass_count++;
    } else {
        LOG_ERROR(LOG_TAG, "  FAIL: pop with NULL queue should return ERROR");
    }
    
    total_tests++;
    if (emb_queue_peek(NULL, &data, &size) == EMB_QUEUE_ERROR) {
        LOG_INFO(LOG_TAG, "  PASS: peek with NULL queue returns ERROR");
        pass_count++;
    } else {
        LOG_ERROR(LOG_TAG, "  FAIL: peek with NULL queue should return ERROR");
    }
    
    total_tests++;
    if (emb_queue_size(NULL) == 0) {
        LOG_INFO(LOG_TAG, "  PASS: size of NULL queue returns 0");
        pass_count++;
    } else {
        LOG_ERROR(LOG_TAG, "  FAIL: size of NULL queue should return 0");
    }
    
    total_tests++;
    if (emb_queue_is_empty(NULL) == true) {
        LOG_INFO(LOG_TAG, "  PASS: is_empty on NULL queue returns true");
        pass_count++;
    } else {
        LOG_ERROR(LOG_TAG, "  FAIL: is_empty on NULL queue should return true");
    }
    
    total_tests++;
    if (emb_queue_is_full(NULL) == false) {
        LOG_INFO(LOG_TAG, "  PASS: is_full on NULL queue returns false");
        pass_count++;
    } else {
        LOG_ERROR(LOG_TAG, "  FAIL: is_full on NULL queue should return false");
    }
    
    emb_queue_clear(NULL);
    LOG_INFO(LOG_TAG, "  PASS: clear on NULL queue does not crash");
    pass_count++;
    
    emb_queue_destroy(NULL);
    LOG_INFO(LOG_TAG, "  PASS: destroy on NULL queue does not crash");
    pass_count++;
    
    total_tests++;
    config.max_size = 3;
    config.thread_safe = false;
    test_queue = emb_queue_create(&config);
    
    LOG_INFO(LOG_TAG, "Test %d: Queue full behavior", total_tests);
    
    int i;
    for (i = 0; i < 3; i++) {
        int *push_data = (int *)malloc(sizeof(int));
        *push_data = i;
        emb_queue_push(test_queue, push_data, sizeof(int));
    }
    
    LOG_INFO(LOG_TAG, "  Queue is full: is_full=%d, size=%zu", 
             emb_queue_is_full(test_queue), emb_queue_size(test_queue));
    
    total_tests++;
    int *extra_data = (int *)malloc(sizeof(int));
    *extra_data = 999;
    if (emb_queue_push(test_queue, extra_data, sizeof(int)) == EMB_QUEUE_FULL) {
        LOG_INFO(LOG_TAG, "  PASS: push when full returns FULL");
        pass_count++;
        free(extra_data);
    } else {
        LOG_ERROR(LOG_TAG, "  FAIL: push when full should return FULL");
        free(extra_data);
    }
    
    LOG_INFO(LOG_TAG, "Test %d: Queue empty behavior", total_tests);
    
    while (!emb_queue_is_empty(test_queue)) {
        void *pop_data;
        emb_queue_pop(test_queue, &pop_data, NULL, 0);
        free(pop_data);
    }
    
    LOG_INFO(LOG_TAG, "  Queue is empty: is_empty=%d, size=%zu", 
             emb_queue_is_empty(test_queue), emb_queue_size(test_queue));
    
    total_tests++;
    void *empty_data;
    if (emb_queue_pop(test_queue, &empty_data, &size, 0) == EMB_QUEUE_EMPTY) {
        LOG_INFO(LOG_TAG, "  PASS: pop when empty returns EMPTY");
        pass_count++;
    } else {
        LOG_ERROR(LOG_TAG, "  FAIL: pop when empty should return EMPTY");
    }
    
    total_tests++;
    if (emb_queue_peek(test_queue, &empty_data, &size) == EMB_QUEUE_EMPTY) {
        LOG_INFO(LOG_TAG, "  PASS: peek when empty returns EMPTY");
        pass_count++;
    } else {
        LOG_ERROR(LOG_TAG, "  FAIL: peek when empty should return EMPTY");
    }
    
    LOG_INFO(LOG_TAG, "Test %d: Double destroy", total_tests);
    emb_queue_destroy(test_queue);
    LOG_INFO(LOG_TAG, "  First destroy completed");
    emb_queue_destroy(test_queue);
    LOG_INFO(LOG_TAG, "  PASS: Second destroy does not crash");
    pass_count++;
    test_queue = NULL;
    
    LOG_INFO(LOG_TAG, "============================================");
    LOG_INFO(LOG_TAG, "Boundary tests completed: %d/%d passed", pass_count, total_tests);
    LOG_INFO(LOG_TAG, "============================================");
}

void test_queue_stress(void)
{
    LOG_INFO(LOG_TAG, "Starting stress test with concurrent operations...");
    
    emb_queue_config_t config = EMB_QUEUE_CONFIG_DEFAULT;
    config.max_size = 1000;
    config.thread_safe = true;
    config.priority_mode = false;
    
    test_queue = emb_queue_create(&config);
    if (!test_queue) {
        LOG_ERROR(LOG_TAG, "Failed to create queue for stress test");
        return;
    }
    
    int producer_count = 5;
    int consumer_count = 5;
    int items_per_thread = 100;
    
    pthread_t *producers = (pthread_t *)malloc(sizeof(pthread_t) * producer_count);
    pthread_t *consumers = (pthread_t *)malloc(sizeof(pthread_t) * consumer_count);
    thread_arg_t *prod_args = (thread_arg_t *)malloc(sizeof(thread_arg_t) * producer_count);
    thread_arg_t *cons_args = (thread_arg_t *)malloc(sizeof(thread_arg_t) * consumer_count);
    
    if (!producers || !consumers || !prod_args || !cons_args) {
        LOG_ERROR(LOG_TAG, "Failed to allocate memory for stress test");
        goto stress_cleanup;
    }
    
    int i;
    for (i = 0; i < producer_count; i++) {
        prod_args[i].queue = test_queue;
        prod_args[i].thread_id = i;
        prod_args[i].item_count = items_per_thread;
        prod_args[i].delay_ms = 1;
        pthread_create(&producers[i], NULL, producer_thread, &prod_args[i]);
    }
    
    for (i = 0; i < consumer_count; i++) {
        cons_args[i].queue = test_queue;
        cons_args[i].thread_id = i;
        cons_args[i].item_count = items_per_thread;
        cons_args[i].delay_ms = 0;
        pthread_create(&consumers[i], NULL, consumer_thread, &cons_args[i]);
    }
    
    for (i = 0; i < producer_count; i++) {
        pthread_join(producers[i], NULL);
    }
    
    for (i = 0; i < consumer_count; i++) {
        pthread_join(consumers[i], NULL);
    }
    
    LOG_INFO(LOG_TAG, "Stress test completed. Final queue size: %zu", emb_queue_size(test_queue));
    
stress_cleanup:
    if (producers) free(producers);
    if (consumers) free(consumers);
    if (prod_args) free(prod_args);
    if (cons_args) free(cons_args);
    
    if (test_queue) {
        emb_queue_destroy(test_queue);
        test_queue = NULL;
    }
}

int main(int argc, char *argv[])
{
    int opt;
    int queue_size = 10;
    int thread_safe = 1;
    int priority_mode = 0;
    int producer_threads = 2;
    int consumer_threads = 2;
    int items_per_thread = 10;
    emb_log_level_t log_level = LOG_LEVEL_INFO;
    int log_enable = 1;
    char *test_mode = "all";
    
    struct option long_options[] = {
        {"mode", required_argument, 0, 'm'},
        {"size", required_argument, 0, 's'},
        {"thread-safe", required_argument, 0, 't'},
        {"priority", required_argument, 0, 'p'},
        {"count", required_argument, 0, 'c'},
        {"producers", required_argument, 0, 'P'},
        {"consumers", required_argument, 0, 'C'},
        {"log-level", required_argument, 0, 'L'},
        {"log-disable", no_argument, 0, 'o'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    int option_index = 0;
    
    while ((opt = getopt_long(argc, argv, "m:s:t:p:c:P:C:L:oh", 
                             long_options, &option_index)) != -1) {
        switch (opt) {
            case 'm':
                test_mode = optarg;
                break;
            case 's':
                queue_size = atoi(optarg);
                break;
            case 't':
                thread_safe = atoi(optarg);
                break;
            case 'p':
                priority_mode = atoi(optarg);
                break;
            case 'c':
                items_per_thread = atoi(optarg);
                break;
            case 'P':
                producer_threads = atoi(optarg);
                break;
            case 'C':
                consumer_threads = atoi(optarg);
                break;
            case 'L':
                log_level = (emb_log_level_t)atoi(optarg);
                break;
            case 'o':
                log_enable = 0;
                break;
            case 'h':
                print_help();
                return 0;
            default:
                print_help();
                return 1;
        }
    }
     
    emb_logger_init(NULL);
    
    LOG_INFO(LOG_TAG, "Queue Example Starting...");
    LOG_INFO(LOG_TAG, "Configuration: mode=%s, size=%d, thread_safe=%d, priority=%d", 
             test_mode, queue_size, thread_safe, priority_mode);
    
    if (strcmp(test_mode, "push") == 0) {
        LOG_INFO(LOG_TAG, "Running Push Test...");
        test_queue_push();
    } else if (strcmp(test_mode, "pop") == 0) {
        LOG_INFO(LOG_TAG, "Running Pop Test...");
        test_queue_pop();
    } else if (strcmp(test_mode, "cycle") == 0) {
        LOG_INFO(LOG_TAG, "Running Push-Pop Cycle Test...");
        test_queue_push_pop();
    } else if (strcmp(test_mode, "priority") == 0) {
        LOG_INFO(LOG_TAG, "Running Priority Test...");
        test_queue_priority();
    } else if (strcmp(test_mode, "thread") == 0) {
        LOG_INFO(LOG_TAG, "Running Thread Safety Test...");
        test_queue_thread_safe(producer_threads, consumer_threads, items_per_thread);
    } else if (strcmp(test_mode, "state") == 0) {
        LOG_INFO(LOG_TAG, "Running State Test...");
        test_queue_full_empty();
    } else if (strcmp(test_mode, "peek") == 0) {
        LOG_INFO(LOG_TAG, "Running Peek Test...");
        test_queue_peek();
    } else if (strcmp(test_mode, "clear") == 0) {
        LOG_INFO(LOG_TAG, "Running Clear Test...");
        test_queue_clear();
    } else if (strcmp(test_mode, "wait") == 0) {
        LOG_INFO(LOG_TAG, "Running Wait For Data Test...");
        test_queue_wait_for_data();
    } else if (strcmp(test_mode, "stress") == 0) {
        LOG_INFO(LOG_TAG, "Running Stress Test...");
        test_queue_stress();
    } else if (strcmp(test_mode, "boundary") == 0) {
        LOG_INFO(LOG_TAG, "Running Boundary Condition Tests...");
        test_queue_boundary_conditions();
    } else if (strcmp(test_mode, "all") == 0) {
        LOG_INFO(LOG_TAG, "Running all tests...");
        LOG_INFO(LOG_TAG, "1. Push Test");
        test_queue_push();
        LOG_INFO(LOG_TAG, "2. Pop Test");
        test_queue_pop();
        LOG_INFO(LOG_TAG, "3. Cycle Test");
        test_queue_push_pop();
        LOG_INFO(LOG_TAG, "4. Priority Test");
        test_queue_priority();
        LOG_INFO(LOG_TAG, "5. Thread Test");
        test_queue_thread_safe(producer_threads, consumer_threads, items_per_thread);
        LOG_INFO(LOG_TAG, "6. State Test");
        test_queue_full_empty();
        LOG_INFO(LOG_TAG, "7. Peek Test");
        test_queue_peek();
        LOG_INFO(LOG_TAG, "8. Clear Test");
        test_queue_clear();
        LOG_INFO(LOG_TAG, "9. Wait For Data Test");
        test_queue_wait_for_data();
        LOG_INFO(LOG_TAG, "10. Boundary Tests");
        test_queue_boundary_conditions();
        LOG_INFO(LOG_TAG, "11. Stress Test");
        test_queue_stress();
    } else {
        LOG_ERROR(LOG_TAG, "Invalid test mode: %s", test_mode);
        print_help();
        emb_logger_destroy();
        return 1;
    }
    
    LOG_INFO(LOG_TAG, "Queue Example Completed");
    
    emb_logger_destroy();
    
    return 0;
}