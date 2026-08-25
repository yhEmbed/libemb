/*!
    \file fifo.h
    \brief 命名管道（FIFO）工具头文件
    \author yh.jia <cdend99@uni-trend.com.cn>
    \copyright (C) 2026 Uni-trend Technology (China) Co., Ltd.
    \note 2026-08-10：初始版本，实现命名管道（FIFO）的创建、读写和操作功能
*/

#ifndef __LIBEMB_FIFO_H__
#define __LIBEMB_FIFO_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>

/*!
    \enum emb_fifo_open_mode_t
    \brief 命名管道打开模式
 */
typedef enum {
    EMB_FIFO_MODE_READ,        /*!< 只读模式 */
    EMB_FIFO_MODE_WRITE,       /*!< 只写模式 */
    EMB_FIFO_MODE_READ_WRITE   /*!< 读写模式 */
} emb_fifo_open_mode_t;

/*!
    \struct emb_fifo_config_t
    \brief 命名管道配置结构体
 */
typedef struct {
    mode_t permissions;        /*!< 创建时的权限（默认0666） */
    bool blocking;             /*!< 是否阻塞模式（默认true） */
} emb_fifo_config_t;

/* 默认配置 */
#define EMB_FIFO_CONFIG_DEFAULT { \
    .permissions = 0666, \
    .blocking = true \
}

/* 命名管道句柄（不透明类型） */
typedef struct emb_fifo_handle_s emb_fifo_handle_t;

/*!
    \brief 创建命名管道
    \param[in]  path: 管道路径（如"/tmp/emb_fifo"）
    \param[in]  permissions: 权限（如0666）
    \param[out] none
    \retval     成功返回0，已存在返回1，失败返回-1
 */
int emb_fifo_create(const char *path, mode_t permissions);

/*!
    \brief 删除命名管道
    \param[in]  path: 管道路径
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
int emb_fifo_remove(const char *path);

/*!
    \brief 打开命名管道（不存在时自动创建）
    \param[in]  path: 管道路径（如"/tmp/emb_fifo"）
    \param[in]  mode: 打开模式
    \param[in]  config: 配置参数（NULL使用默认配置）
    \param[out] none
    \retval     命名管道句柄，失败返回NULL
 */
emb_fifo_handle_t *emb_fifo_open(const char *path, emb_fifo_open_mode_t mode,
                                 const emb_fifo_config_t *config);

/*!
    \brief 关闭命名管道
    \param[in]  handle: 命名管道句柄
    \param[out] none
    \retval     none
 */
void emb_fifo_close(emb_fifo_handle_t *handle);

/*!
    \brief 写入数据到命名管道
    \param[in]  handle: 命名管道句柄
    \param[in]  data: 数据缓冲区
    \param[in]  size: 数据大小
    \param[out] none
    \retval     成功写入的字节数，失败返回-1
 */
int emb_fifo_write(emb_fifo_handle_t *handle, const uint8_t *data, size_t size);

/*!
    \brief 写入字符串到命名管道
    \param[in]  handle: 命名管道句柄
    \param[in]  str: 字符串
    \param[out] none
    \retval     成功写入的字节数，失败返回-1
 */
int emb_fifo_write_string(emb_fifo_handle_t *handle, const char *str);

/*!
    \brief 从命名管道读取数据（阻塞模式），循环读取分段数据超时时间10ms
    \param[in]  handle: 命名管道句柄
    \param[in]  buffer: 数据缓冲区
    \param[in]  size: 缓冲区大小
    \param[in]  timeout_ms: 超时时间（毫秒，>0表示超时等待，=0表示无限等待，=-1表示立即返回）
    \param[out] none
    \retval     成功读取的字节数，0表示无数据，失败返回-1
 */
int emb_fifo_read(emb_fifo_handle_t *handle, uint8_t *buffer, size_t size, int timeout_ms);

/*!
    \brief 非阻塞读取命名管道数据
    \param[in]  handle: 命名管道句柄
    \param[in]  buffer: 数据缓冲区
    \param[in]  size: 缓冲区大小
    \param[out] none
    \retval     成功读取的字节数，0表示无数据，-1表示错误
 */
int emb_fifo_read_nonblock(emb_fifo_handle_t *handle, uint8_t *buffer, size_t size);

/*!
    \brief 从命名管道读取一行数据（直到遇到换行符或缓冲区满）
    \param[in]  handle: 命名管道句柄
    \param[in]  buffer: 数据缓冲区
    \param[in]  size: 缓冲区大小
    \param[in]  timeout_ms: 超时时间（毫秒）
    \param[out] none
    \retval     成功读取的字节数，0表示无数据，失败返回-1
 */
int emb_fifo_read_line(emb_fifo_handle_t *handle, char *buffer, size_t size, int timeout_ms);

/*!
    \brief 清空命名管道中的数据
    \param[in]  handle: 命名管道句柄
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
int emb_fifo_flush(emb_fifo_handle_t *handle);

/*!
    \brief 检查命名管道是否打开
    \param[in]  handle: 命名管道句柄
    \param[out] none
    \retval     打开返回true，否则返回false
 */
bool emb_fifo_is_open(emb_fifo_handle_t *handle);

/*!
    \brief 获取文件描述符（用于select/poll等多路复用）
    \param[in]  handle: 命名管道句柄
    \param[out] none
    \retval     文件描述符，无效返回-1
 */
int emb_fifo_get_fd(emb_fifo_handle_t *handle);

/*!
    \brief 获取最后错误码
    \param[in]  handle: 命名管道句柄
    \param[out] none
    \retval     错误码
 */
int emb_fifo_get_last_error(emb_fifo_handle_t *handle);

/*!
    \brief 获取错误信息
    \param[in]  err_code: 错误码
    \param[out] none
    \retval     错误描述字符串
 */
const char *emb_fifo_strerror(int err_code);

/*!
    \brief 清空错误状态
    \param[in]  handle: 命名管道句柄
    \param[out] none
    \retval     none
 */
void emb_fifo_clear_error(emb_fifo_handle_t *handle);

#ifdef __cplusplus
}
#endif

#endif /* __LIBEMB_FIFO_H__ */
