/*!
    \file queue.h
    \brief 操作队列头文件
    \author yh.jia <cdend99@uni-trend.com.cn>
    \copyright (C) 2026 Uni-trend Technology (China) Co., Ltd.
    \note 2026-06-02：初始版本，实现线程安全的操作队列
*/

#ifndef __LIBEMB_QUEUE_H__
#define __LIBEMB_QUEUE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <pthread.h>

/*!
    \enum emb_queue_result_t
    \brief 队列操作结果
 */
typedef enum {
    EMB_QUEUE_OK = 0,           /*!< 成功 */
    EMB_QUEUE_FULL,             /*!< 队列已满 */
    EMB_QUEUE_EMPTY,            /*!< 队列为空 */
    EMB_QUEUE_TIMEOUT,          /*!< 操作超时 */
    EMB_QUEUE_ERROR            /*!< 错误 */
} emb_queue_result_t;

/*!
    \struct emb_queue_item_t
    \brief 队列元素结构
 */
typedef struct emb_queue_item_s {
    void *data;                     /*!< 数据指针 */
    size_t size;                    /*!< 数据大小 */
    uint32_t id;                    /*!< 元素ID */
    uint32_t priority;              /*!< 优先级（数值越大优先级越高） */
    struct emb_queue_item_s *next;  /*!< 下一个元素 */
} emb_queue_item_t;

/*!
    \struct emb_queue_config_t
    \brief 队列配置结构
 */
typedef struct {
    size_t max_size;              /*!< 队列最大容量（0表示无限制） */
    bool thread_safe;             /*!< 是否线程安全 */
    bool priority_mode;           /*!< 是否启用优先级模式 */
    void (*free_func)(void *);     /*!< 数据释放函数（可选） */
} emb_queue_config_t;

/* 默认配置 */
#define EMB_QUEUE_CONFIG_DEFAULT { \
    .max_size = 0, \
    .thread_safe = true, \
    .priority_mode = false, \
    .free_func = NULL \
}

/* 队列句柄（不透明类型） */
typedef struct emb_queue_s emb_queue_t;

/*!
    \brief 创建队列
    \param[in]  config: 配置参数（NULL使用默认配置）
    \retval     队列句柄，失败返回NULL
 */
emb_queue_t *emb_queue_create(const emb_queue_config_t *config);

/*!
    \brief 销毁队列
    \param[in]  queue: 队列句柄
    \retval     none
 */
void emb_queue_destroy(emb_queue_t *queue);

/*!
    \brief 入队（队尾添加）
    \param[in]  queue: 队列句柄
    \param[in]  data: 数据指针
    \param[in]  size: 数据大小
    \retval     成功返回EMB_QUEUE_OK，失败返回错误码
 */
emb_queue_result_t emb_queue_push(emb_queue_t *queue, void *data, size_t size);

/*!
    \brief 入队（带优先级）
    \param[in]  queue: 队列句柄
    \param[in]  data: 数据指针
    \param[in]  size: 数据大小
    \param[in]  priority: 优先级
    \retval     成功返回EMB_QUEUE_OK，失败返回错误码
 */
emb_queue_result_t emb_queue_push_priority(emb_queue_t *queue, void *data, 
                                          size_t size, uint32_t priority);

/*!
    \brief 出队（队首获取并移除）
    \param[in]  queue: 队列句柄
    \param[out] data: 接收数据的指针（传出参数，使用完后需手动释放）
    \param[out] size: 接收数据大小的指针（可选，传NULL）
    \param[in]  timeout_ms: 超时时间（毫秒，-1表示无限等待，0表示立即返回）
    \retval     成功返回EMB_QUEUE_OK，超时返回EMB_QUEUE_TIMEOUT
 */
emb_queue_result_t emb_queue_pop(emb_queue_t *queue, void **data, 
                                 size_t *size, int timeout_ms);

/*!
    \brief 队首窥视（获取但不移除）
    \param[in]  queue: 队列句柄
    \param[out] data: 接收数据指针（传出参数）
    \param[out] size: 接收数据大小的指针（可选，传NULL）
    \retval     成功返回EMB_QUEUE_OK，队列空返回EMB_QUEUE_EMPTY
 */
emb_queue_result_t emb_queue_peek(emb_queue_t *queue, void **data, size_t *size);

/*!
    \brief 获取队列当前元素数量
    \param[in]  queue: 队列句柄
    \retval     元素数量
 */
size_t emb_queue_size(emb_queue_t *queue);

/*!
    \brief 获取队列是否为空
    \param[in]  queue: 队列句柄
    \retval     为空返回true，否则返回false
 */
bool emb_queue_is_empty(emb_queue_t *queue);

/*!
    \brief 获取队列是否已满
    \param[in]  queue: 队列句柄
    \retval     已满返回true，否则返回false
 */
bool emb_queue_is_full(emb_queue_t *queue);

/*!
    \brief 清空队列
    \param[in]  queue: 队列句柄
    \retval     none
 */
void emb_queue_clear(emb_queue_t *queue);

/*!
    \brief 等待队列非空（有数据到达）
    \param[in]  queue: 队列句柄
    \param[in]  timeout_ms: 超时时间（毫秒，-1表示无限等待）
    \retval     成功返回true，超时或失败返回false
 */
bool emb_queue_wait_for_data(emb_queue_t *queue, int timeout_ms);

#ifdef __cplusplus
}
#endif

#endif