/*!
    \file timer.h
    \brief 时间工具头文件
    \author yh.jia <cdend99@uni-trend.com.cn>
    \copyright (C) 2026 Uni-trend Technology (China) Co., Ltd.
    \note 2026-01-05：初始版本，实现基本的时间获取功能
          2026-xx-xx：新增xxx功能
*/

#ifndef EMB_TIMER_H
#define EMB_TIMER_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*!
    \brief 初始化时间模块
    \param[in]  none
    \param[out] none
    \retval     0成功，-1失败
 */
int emb_time_init(void);

/*!
    \brief 获取当前时间戳（微秒）
    \param[in]  none
    \param[out] none
    \retval     微秒时间戳
 */
uint64_t emb_time_micros(void);

/*!
    \brief 获取当前时间戳（毫秒）
    \param[in]  none
    \param[out] none
    \retval     毫秒时间戳
 */
uint64_t emb_time_millis(void);

/*!
    \brief 获取当前时间戳（秒）
    \param[in]  none
    \param[out] none
    \retval     秒时间戳
 */
uint64_t emb_time_seconds(void);

/*!
    \brief 微妙级延迟
    \param[in]  us: 微秒数
    \param[out] none
    \retval     none
 */
void emb_delay_us(uint64_t us);

/*!
    \brief 毫秒级延迟
    \param[in]  ms: 毫秒数
    \param[out] none
    \retval     none
 */
void emb_delay_ms(uint64_t ms);

/*!
    \brief 秒级延迟
    \param[in]  s: 秒数
    \param[out] none
    \retval     none
 */
void emb_delay_s(uint64_t s);

/*!
    \brief 高精度微秒延迟（使用忙等待）
    \param[in]  us: 微秒数，推荐小于100us
    \param[out] none
    \retval     none
    \note 用于需要极高精度的短时间延迟
 */
void emb_delay_us_busy(uint64_t us);

/*!
    \struct emb_timer_t
    \brief 时间测量器结构体
 */
typedef struct {
    uint64_t start_time;  /*!< 开始时间（微秒） */
    uint64_t elapsed;     /*!< 经过的时间（微秒） */
    bool is_running;      /*!< 是否正在运行 */
} emb_timer_t;

/*!
    \brief 初始化计时器
    \param[in]  timer: 计时器指针
    \param[out] none
    \retval     none
 */
void emb_timer_init(emb_timer_t* timer);

/*!
    \brief 开始计时
    \param[in]  timer: 计时器指针
    \param[out] none
    \retval     none
 */
void emb_timer_start(emb_timer_t* timer);

/*!
    \brief 停止计时
    \param[in]  timer: 计时器指针
    \param[out] none
    \retval     经过的微秒数
 */
uint64_t emb_timer_stop(emb_timer_t* timer);

/*!
    \brief 暂停计时
    \param[in]  timer: 计时器指针
    \param[out] none
    \retval     none
 */
void emb_timer_pause(emb_timer_t* timer);

/*!
    \brief 恢复计时
    \param[in]  timer: 计时器指针
    \param[out] none
    \retval     none
 */
void emb_timer_resume(emb_timer_t* timer);

/*!
    \brief 获取经过的时间（不停止计时器）
    \param[in]  timer: 计时器指针
    \param[out] none
    \retval     经过的微秒数
 */
uint64_t emb_timer_elapsed(emb_timer_t* timer);

/*!
    \brief 重置计时器
    \param[in]  timer: 计时器指针
    \param[out] none
    \retval     none
 */
void emb_timer_reset(emb_timer_t* timer);

#ifdef __cplusplus
}
#endif

#endif /* EMB_TIMER_H */