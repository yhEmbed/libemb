/*!
    \file logger.h
    \brief 日志工具头文件
    \author yh.jia <cdend99@uni-trend.com.cn>
    \copyright (C) 2026 Uni-trend Technology (China) Co., Ltd.
    \note 2026-01-05：初始版本，实现基本的日志记录功能
          2026-xx-xx：新增xxx功能
*/

 #ifndef __LIBEMB_LOGGER_H__
 #define __LIBEMB_LOGGER_H__
 
 #ifdef __cplusplus
 extern "C" {
 #endif
 
 #include <stdio.h>
 #include <stdbool.h>
 
 /*!
    \enum emb_log_level_t
    \brief 日志级别
 */
 typedef enum {
     LOG_LEVEL_DEBUG = 0,   /*!< 调试信息 */
     LOG_LEVEL_INFO,        /*!< 一般信息 */
     LOG_LEVEL_WARN,        /*!< 警告信息 */
     LOG_LEVEL_ERROR,       /*!< 错误信息 */
     LOG_LEVEL_NONE         /*!< 关闭所有日志 */
 } emb_log_level_t;
 
 /*!
    \enum emb_log_target_t
    \brief 日志输出目标
 */
 typedef enum {
     LOG_TARGET_STDOUT = 0,  /*!< 标准输出 */
     LOG_TARGET_STDERR,      /*!< 标准错误 */
     LOG_TARGET_FILE,        /*!< 文件 */
     LOG_TARGET_SYSLOG,      /*!< 系统日志（可选） */
     LOG_TARGET_NONE         /*!< 无输出 */
 } emb_log_target_t;
 
 /*!
    \struct emb_logger_config_t
    \brief 日志配置结构
 */
 typedef struct {
     emb_log_level_t level;          /*!< 日志级别 */
     emb_log_target_t target;        /*!< 输出目标 */
     char *filename;                 /*!< 日志文件名（文件输出时有效） */
     size_t max_file_size;           /*!< 最大文件大小（字节） */
     int max_rotate_files;           /*!< 最大滚动文件数 */
     bool enable_color;              /*!< 启用颜色输出 */
     bool show_timestamp;            /*!< 显示时间戳 */
     bool show_level;                /*!< 显示日志级别 */
     bool show_file_line;            /*!< 显示文件和行号 */
     bool thread_safe;               /*!< 线程安全模式 */
 } emb_logger_config_t;
 
 /*!
    \brief 初始化日志系统
    \param[in]  config: 配置参数（NULL使用默认配置）
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
 int emb_logger_init(const emb_logger_config_t *config);
 
 /*!
    \brief 销毁日志系统
    \param[in]  none
    \param[out] none
    \retval     none
 */
 void emb_logger_destroy(void); 
 
 /*!
    \brief 获取日志系统初始化状态
    \param[in]  none
    \param[out] none
    \retval     初始化返回true，未初始化返回false
 */
 int emb_logger_get_init_status(void);
 
 /*!
    \brief 设置日志级别
    \param[in]  level: 日志级别
    \param[out] none
    \retval     none
 */
 void emb_logger_set_level(emb_log_level_t level);
 
 /*!
    \brief 获取当前日志级别
    \param[in]  none
    \param[out] none
    \retval     当前日志级别
 */
 emb_log_level_t emb_logger_get_level(void);
 
 /*!
    \brief 设置输出目标
    \param[in]  target: 输出目标
    \param[in]  filename: 文件名（文件输出时有效）
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
 int emb_logger_set_target(emb_log_target_t target, const char *filename);
 

 /*!
    \brief 手动触发日志轮转
    \param[in]  none
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
 int emb_logger_rotate(void);
 
 /*!
    \brief 获取当前日志文件大小
    \param[in]  none
    \param[out] none
    \retval     文件大小（字节）
 */
 size_t emb_logger_get_file_size(void);
 
 /*!
    \brief 设置最大文件大小
    \param[in]  size: 最大文件大小（字节）
    \param[out] none
    \retval     none
 */
 void emb_logger_set_max_file_size(size_t size);    

 /* 内部日志宏（用户不应直接调用） */
 #define LOG_INTERNAL(level, tag, fmt, ...) \
     do { \
         if (level >= emb_logger_get_level()) { \
             _logger_write(level, tag, __FILE__, __func__, __LINE__, fmt, ##__VA_ARGS__); \
         } \
     } while(0)
 
 /* 用户使用的日志宏 */
 #define LOG_DEBUG(tag, fmt, ...)    LOG_INTERNAL(LOG_LEVEL_DEBUG, tag, fmt, ##__VA_ARGS__)
 #define LOG_INFO(tag, fmt, ...)     LOG_INTERNAL(LOG_LEVEL_INFO, tag, fmt, ##__VA_ARGS__)
 #define LOG_WARN(tag, fmt, ...)     LOG_INTERNAL(LOG_LEVEL_WARN, tag, fmt, ##__VA_ARGS__)
 #define LOG_ERROR(tag, fmt, ...)    LOG_INTERNAL(LOG_LEVEL_ERROR, tag, fmt, ##__VA_ARGS__)
 
 /* 不带标签的简化版本 */
 #define LOG_D(fmt, ...)             LOG_DEBUG("", fmt, ##__VA_ARGS__)
 #define LOG_I(fmt, ...)             LOG_INFO("", fmt, ##__VA_ARGS__)
 #define LOG_W(fmt, ...)             LOG_WARN("", fmt, ##__VA_ARGS__)
 #define LOG_E(fmt, ...)             LOG_ERROR("", fmt, ##__VA_ARGS__)
 
 /* 内部函数声明（供宏使用） */
 void _logger_write(emb_log_level_t level, const char *tag, const char *file,
                    const char *func, int line, const char *fmt, ...)
                    __attribute__((format(printf, 6, 7)));
 
 #ifdef __cplusplus
 }
 #endif
 
 #endif /* __LIBEMB_LOGGER_H__ */