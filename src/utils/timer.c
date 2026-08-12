#include "utils/timer.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/select.h>
#include <pthread.h>
#include <string.h>
#include <sched.h>
#include <time.h>
#include "utils/logger.h"

#define LOG_TAG "TIMER"

// 线程安全的初始化标志
static pthread_once_t init_once = PTHREAD_ONCE_INIT;

// 互斥锁用于保护计时器操作
static pthread_mutex_t timer_mutex = PTHREAD_MUTEX_INITIALIZER;

// 基础时间（程序启动时的时间）
static uint64_t base_time_us = 0;

// 高精度时间获取函数指针
typedef uint64_t (*time_func_t)(void);
static time_func_t get_time_func = NULL;

/* 前置声明 */
static inline void ensure_initialized(void);

/**
 * @brief 使用clock_gettime获取高精度时间（微秒）
 */
static uint64_t get_time_highres(void) {
#ifdef CLOCK_MONOTONIC
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
        return (uint64_t)ts.tv_sec * 1000000ULL + (uint64_t)ts.tv_nsec / 1000ULL;
    }
#endif
    // 如果失败，回退到gettimeofday
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000000ULL + (uint64_t)tv.tv_usec;
}

/**
 * @brief 使用gettimeofday获取时间（微秒）- 兼容性版本
 */
static uint64_t get_time_compatible(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000000ULL + (uint64_t)tv.tv_usec;
}

/**
 * @brief 高精度忙等待循环
 */
static void highres_busy_wait(uint64_t us) {
    ensure_initialized();
    uint64_t start = get_time_func();
    uint64_t target = start + us;
    
    while (1) {
        uint64_t now = get_time_func();
        if (now >= target) {
            break;
        }
        
        // 根据剩余时间选择不同的等待策略
        uint64_t remaining = target - now;
        
        if (remaining > 1000) {  // >1ms，短暂休眠
            // 使用select实现微秒级休眠（比usleep更准确）
            struct timeval tv;
            tv.tv_sec = 0;
            tv.tv_usec = (remaining > 10000) ? 10000 : (suseconds_t)remaining;
            select(0, NULL, NULL, NULL, &tv);
        } else if (remaining > 100) {  // 100us-1ms，让出CPU
            sched_yield();
        }
        // <100us，继续忙等待
    }
}

/**
 * @brief 高精度延迟函数
 */
static void highres_delay_us(uint64_t us) {
    if (us == 0) return;
    
    // 极小延迟使用纯忙等待（<20us）
    if (us < 20) {
        uint64_t start = get_time_func();
        uint64_t target = start + us;
        while (get_time_func() < target) {
            // 空循环，编译器屏障防止优化
            __asm__ __volatile__("" ::: "memory");
        }
        return;
    }
    
    // 使用select进行高精度休眠
    uint64_t start = get_time_func();
    uint64_t target = start + us;
    uint64_t elapsed = 0;
    
    while (elapsed < us) {
        uint64_t remaining = target - get_time_func();
        if (remaining <= 0) break;
        
        struct timeval tv;
        if (remaining > 1000000) {  // >1秒
            tv.tv_sec = 1;
            tv.tv_usec = 0;
        } else {
            tv.tv_sec = 0;
            tv.tv_usec = (suseconds_t)(remaining > 10000 ? 10000 : remaining);
        }
        
        select(0, NULL, NULL, NULL, &tv);
        elapsed = get_time_func() - start;
    }
}

/**
 * @brief 内部初始化函数，只执行一次
 */
static void init_time_module(void) {
    // 选择最佳的时间获取函数
#ifdef CLOCK_MONOTONIC
    struct timespec ts;
    if (clock_getres(CLOCK_MONOTONIC, &ts) == 0) {
        get_time_func = get_time_highres;
        LOG_INFO(LOG_TAG, "Using CLOCK_MONOTONIC (high resolution)");
        LOG_INFO(LOG_TAG, "Clock resolution: %ld ns", ts.tv_nsec);
    } else {
        get_time_func = get_time_compatible;
        LOG_INFO(LOG_TAG, "Using gettimeofday");
    }
#else
    get_time_func = get_time_compatible;
    LOG_INFO(LOG_TAG, "Using gettimeofday");
#endif
    
    // 记录程序启动时间作为相对时间的基准
    base_time_us = get_time_func();
}

/**
 * @brief 确保模块已初始化
 */
static inline void ensure_initialized(void) {
    pthread_once(&init_once, init_time_module);
}

int emb_time_init(void) {
    ensure_initialized();
    return 0;
}

uint64_t emb_time_micros(void) {
    ensure_initialized();
    return get_time_func() - base_time_us;
}

uint64_t emb_time_millis(void) {
    return emb_time_micros() / 1000ULL;
}

uint64_t emb_time_seconds(void) {
    return emb_time_micros() / 1000000ULL;
}

void emb_delay_us(uint64_t us) {
    ensure_initialized();
    highres_delay_us(us);
}

void emb_delay_ms(uint64_t ms) {
    if (ms == 0) return;
    ensure_initialized();
    
    // 对于毫秒级延迟，使用混合策略
    if (ms < 10) {
        // 短延迟使用高精度方法
        emb_delay_us(ms * 1000ULL);
    } else {
        // 长延迟使用组合方法
        uint64_t us_total = ms * 1000ULL;
        uint64_t start = get_time_func();
        
        while (1) {
            uint64_t elapsed = get_time_func() - start;
            if (elapsed >= us_total) break;
            
            uint64_t remaining = us_total - elapsed;
            if (remaining > 1000000) {  // >1秒
                sleep(1);
            } else if (remaining > 10000) {  // >10ms
                usleep(10000);
            } else {
                // 最后使用高精度完成
                highres_busy_wait(remaining);
                break;
            }
        }
    }
}

void emb_delay_s(uint64_t s) {
    if (s == 0) return;
    ensure_initialized();
    
    uint64_t us_total = s * 1000000ULL;
    uint64_t start = get_time_func();
    
    while (1) {
        uint64_t elapsed = get_time_func() - start;
        if (elapsed >= us_total) break;
        
        uint64_t remaining = us_total - elapsed;
        if (remaining > 2000000) {  // >2秒
            sleep(1);
        } else {
            emb_delay_ms(remaining / 1000ULL);
            break;
        }
    }
}

void emb_delay_us_busy(uint64_t us) {
    ensure_initialized();
    highres_busy_wait(us);
}

// ==================== 计时器函数实现 ====================

void emb_timer_init(emb_timer_t* timer) {
    if (!timer) return;
    
    pthread_mutex_lock(&timer_mutex);
    timer->start_time = 0;
    timer->elapsed = 0;
    timer->is_running = false;
    pthread_mutex_unlock(&timer_mutex);
}

void emb_timer_start(emb_timer_t* timer) {
    if (!timer) return;
    
    pthread_mutex_lock(&timer_mutex);
    timer->start_time = emb_time_micros();
    timer->elapsed = 0;
    timer->is_running = true;
    pthread_mutex_unlock(&timer_mutex);
}

uint64_t emb_timer_stop(emb_timer_t* timer) {
    if (!timer || !timer->is_running) return 0;
    
    pthread_mutex_lock(&timer_mutex);
    uint64_t current = emb_time_micros();
    timer->elapsed = current - timer->start_time;
    timer->is_running = false;
    uint64_t elapsed = timer->elapsed;
    pthread_mutex_unlock(&timer_mutex);
    
    return elapsed;
}

void emb_timer_pause(emb_timer_t* timer) {
    if (!timer || !timer->is_running) return;
    
    pthread_mutex_lock(&timer_mutex);
    uint64_t current = emb_time_micros();
    timer->elapsed += (current - timer->start_time);
    timer->is_running = false;
    pthread_mutex_unlock(&timer_mutex);
}

void emb_timer_resume(emb_timer_t* timer) {
    if (!timer || timer->is_running) return;
    
    pthread_mutex_lock(&timer_mutex);
    timer->start_time = emb_time_micros();
    timer->is_running = true;
    pthread_mutex_unlock(&timer_mutex);
}

uint64_t emb_timer_elapsed(emb_timer_t* timer) {
    if (!timer) return 0;
    
    pthread_mutex_lock(&timer_mutex);
    uint64_t elapsed = timer->elapsed;
    
    if (timer->is_running) {
        uint64_t current = emb_time_micros();
        elapsed += (current - timer->start_time);
    }
    
    pthread_mutex_unlock(&timer_mutex);
    return elapsed;
}

void emb_timer_reset(emb_timer_t* timer) {
    if (!timer) return;
    
    pthread_mutex_lock(&timer_mutex);
    timer->start_time = 0;
    timer->elapsed = 0;
    timer->is_running = false;
    pthread_mutex_unlock(&timer_mutex);
}