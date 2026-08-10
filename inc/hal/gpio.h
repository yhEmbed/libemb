/*!
    \file gpio.h
    \brief GPIO硬件接口头文件
    \author yh.jia <cdend99@uni-trend.com.cn>
    \copyright (C) 2026 Uni-trend Technology (China) Co., Ltd.
    \note 2026-01-06：初始版本，实现GPIO硬件接口的配置和操作功能
*/

 #ifndef __LIBEMB_GPIO_H__
 #define __LIBEMB_GPIO_H__
 
 #ifdef __cplusplus
 extern "C" {
 #endif
 
 #include <stdint.h>
 #include <stdbool.h>
 #include <stddef.h>

/*!
    \enum emb_gpio_mode_t
    \brief GPIO操作模式
 */
typedef enum {
    EMB_GPIO_MODE_LEGACY,     /*!< 传统/sys/class/gpio方式 */
    EMB_GPIO_MODE_GPIOD       /*!< 使用libgpiod方式 */
} emb_gpio_mode_t;

/*!
    \enum emb_gpio_direction_t
    \brief GPIO方向定义
 */
typedef enum {
    EMB_GPIO_DIR_INPUT,       /*!< 输入方向 */
    EMB_GPIO_DIR_OUTPUT,      /*!< 输出方向 */
    EMB_GPIO_DIR_OUTPUT_HIGH, /*!< 输出方向，初始高电平 */
    EMB_GPIO_DIR_OUTPUT_LOW   /*!< 输出方向，初始低电平 */
} emb_gpio_direction_t;

/*!
    \enum emb_gpio_edge_t
    \brief GPIO中断触发边沿定义
 */
typedef enum {
    EMB_GPIO_EDGE_NONE,       /*!< 无中断 */
    EMB_GPIO_EDGE_RISING,     /*!< 上升沿触发 */
    EMB_GPIO_EDGE_FALLING,    /*!< 下降沿触发 */
    EMB_GPIO_EDGE_BOTH        /*!< 双边沿触发 */
} emb_gpio_edge_t;

/*!
    \enum emb_gpio_pull_t
    \brief GPIO上下拉定义
 */
typedef enum {
    EMB_GPIO_PULL_NONE,       /*!< 无上下拉 */
    EMB_GPIO_PULL_UP,         /*!< 上拉 */
    EMB_GPIO_PULL_DOWN        /*!< 下拉 */
} emb_gpio_pull_t;

/*!
    \enum emb_gpio_value_t
    \brief GPIO电平值定义
 */
typedef enum {
    EMB_GPIO_VALUE_LOW = 0,   /*!< 低电平 */
    EMB_GPIO_VALUE_HIGH = 1   /*!< 高电平 */
} emb_gpio_value_t;

/*!
    \struct emb_gpio_config_t
    \brief GPIO配置结构体
 */
typedef struct {
    emb_gpio_mode_t mode;          /*!< 操作模式 */
    emb_gpio_direction_t direction; /*!< 方向 */
    emb_gpio_edge_t edge;          /*!< 中断触发边沿 */
    emb_gpio_pull_t pull;          /*!< 上下拉 */
    const char *chip_name;         /*!< gpiod模式下的芯片名称（如"gpiochip0"） */
    uint32_t line_offset;          /*!< gpiod模式下的线偏移 */
} emb_gpio_config_t;

/* 默认配置 */
#define EMB_GPIO_CONFIG_DEFAULT { \
    .mode = EMB_GPIO_MODE_LEGACY, \
    .direction = EMB_GPIO_DIR_INPUT, \
    .edge = EMB_GPIO_EDGE_NONE, \
    .pull = EMB_GPIO_PULL_NONE, \
    .chip_name = NULL, \
    .line_offset = 0 \
}

/* GPIO句柄（不透明类型） */
typedef struct emb_gpio_handle_s emb_gpio_handle_t;

/* ========== 基本操作 ========== */

/*!
    \brief 打开GPIO设备
    \param[in]  gpio_num: GPIO编号（传统模式）或线偏移（gpiod模式需配合config）
    \param[in]  config: 配置参数（NULL使用默认配置）
    \param[out] none
    \retval     GPIO句柄，失败返回NULL
 */
emb_gpio_handle_t *emb_gpio_open(uint32_t gpio_num, const emb_gpio_config_t *config);

/*!
    \brief 关闭GPIO设备
    \param[in]  handle: GPIO句柄
    \param[out] none
    \retval     none
 */
void emb_gpio_close(emb_gpio_handle_t *handle);

/*!
    \brief 设置GPIO方向
    \param[in]  handle: GPIO句柄
    \param[in]  direction: 方向
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
int emb_gpio_set_direction(emb_gpio_handle_t *handle, emb_gpio_direction_t direction);

/*!
    \brief 获取GPIO方向
    \param[in]  handle: GPIO句柄
    \param[out] direction: 返回的方向
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
int emb_gpio_get_direction(emb_gpio_handle_t *handle, emb_gpio_direction_t *direction);

/*!
    \brief 设置GPIO电平
    \param[in]  handle: GPIO句柄
    \param[in]  value: 电平值
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
int emb_gpio_set_value(emb_gpio_handle_t *handle, emb_gpio_value_t value);

/*!
    \brief 获取GPIO电平
    \param[in]  handle: GPIO句柄
    \param[out] value: 返回的电平值
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
int emb_gpio_get_value(emb_gpio_handle_t *handle, emb_gpio_value_t *value);

/*!
    \brief 切换GPIO电平
    \param[in]  handle: GPIO句柄
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
int emb_gpio_toggle(emb_gpio_handle_t *handle);

/* ========== 中断操作 ========== */

/*!
    \brief 设置GPIO中断触发边沿
    \param[in]  handle: GPIO句柄
    \param[in]  edge: 触发边沿
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
int emb_gpio_set_edge(emb_gpio_handle_t *handle, emb_gpio_edge_t edge);

/*!
    \brief 获取GPIO中断触发边沿
    \param[in]  handle: GPIO句柄
    \param[out] edge: 返回的触发边沿
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
int emb_gpio_get_edge(emb_gpio_handle_t *handle, emb_gpio_edge_t *edge);

/*!
    \brief 等待GPIO中断
    \param[in]  handle: GPIO句柄
    \param[in]  timeout_ms: 超时时间（毫秒，0表示无限等待）
    \param[out] none
    \retval     成功返回0，超时返回-1，错误返回-2
 */
int emb_gpio_wait_for_interrupt(emb_gpio_handle_t *handle, int timeout_ms);

/* ========== 上下拉控制 ========== */

/*!
    \brief 设置GPIO上下拉
    \param[in]  handle: GPIO句柄
    \param[in]  pull: 上下拉
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
int emb_gpio_set_pull(emb_gpio_handle_t *handle, emb_gpio_pull_t pull);

/*!
    \brief 获取GPIO上下拉
    \param[in]  handle: GPIO句柄
    \param[out] pull: 返回的上下拉
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
int emb_gpio_get_pull(emb_gpio_handle_t *handle, emb_gpio_pull_t *pull);

/* ========== 高级功能 ========== */

/*!
    \brief 获取文件描述符（用于select/poll等多路复用）
    \param[in]  handle: GPIO句柄
    \param[out] none
    \retval     文件描述符，无效返回-1
 */
int emb_gpio_get_fd(emb_gpio_handle_t *handle);

/*!
    \brief 设置GPIO模式
    \param[in]  handle: GPIO句柄
    \param[in]  mode: 操作模式
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
int emb_gpio_set_mode(emb_gpio_handle_t *handle, emb_gpio_mode_t mode);

/*!
    \brief 获取GPIO模式
    \param[in]  handle: GPIO句柄
    \param[out] mode: 返回的操作模式
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
int emb_gpio_get_mode(emb_gpio_handle_t *handle, emb_gpio_mode_t *mode);

/* ========== 错误处理 ========== */

/*!
    \brief 获取最后错误码
    \param[in]  handle: GPIO句柄
    \param[out] none
    \retval     错误码
 */
int emb_gpio_get_last_error(emb_gpio_handle_t *handle);

/*!
    \brief 获取错误信息
    \param[in]  err_code: 错误码
    \param[out] none
    \retval     错误描述字符串
 */
const char *emb_gpio_strerror(int err_code);

/*!
    \brief 清空错误状态
    \param[in]  handle: GPIO句柄
    \param[out] none
    \retval     none
 */
void emb_gpio_clear_error(emb_gpio_handle_t *handle);

#ifdef __cplusplus
}
#endif

#endif /* __LIBEMB_GPIO_H__ */