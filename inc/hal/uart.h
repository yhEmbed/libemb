/*!
    \file uart.h
    \brief UART硬件接口头文件
    \author yh.jia <cdend99@uni-trend.com.cn>
    \copyright (C) 2026 Uni-trend Technology (China) Co., Ltd.
    \note 2026-01-05：初始版本，实现UART硬件接口的配置和操作功能
         2026-xx-xx：新增xxx功能
*/

 #ifndef __LIBEMB_UART_H__
 #define __LIBEMB_UART_H__
 
 #ifdef __cplusplus
 extern "C" {
 #endif
 
 #include <stdint.h>
 #include <stdbool.h>
 #include <stddef.h>
 
 /*!
    \enum emb_uart_baud_t
    \brief 串口波特率定义
 */
 typedef enum {
     EMB_UART_BAUD_9600 = 9600,
     EMB_UART_BAUD_19200 = 19200,
     EMB_UART_BAUD_38400 = 38400,
     EMB_UART_BAUD_57600 = 57600,
     EMB_UART_BAUD_115200 = 115200,
     EMB_UART_BAUD_230400 = 230400,
     EMB_UART_BAUD_460800 = 460800,
     EMB_UART_BAUD_921600 = 921600
 } emb_uart_baud_t;
 
 /*!
    \enum emb_uart_data_bits_t
    \brief 数据位定义
 */
 typedef enum {
     EMB_UART_DATA_5 = 5,
     EMB_UART_DATA_6 = 6,
     EMB_UART_DATA_7 = 7,
     EMB_UART_DATA_8 = 8
 } emb_uart_data_bits_t;
 
 /*!
    \enum emb_uart_stop_bits_t
    \brief 停止位定义
 */
 typedef enum {
     EMB_UART_STOP_1 = 1,
     EMB_UART_STOP_2 = 2
 } emb_uart_stop_bits_t;
 
 /*!
    \enum emb_uart_parity_t
    \brief 校验位定义
 */
 typedef enum {
     EMB_UART_PARITY_NONE = 0,
     EMB_UART_PARITY_ODD,
     EMB_UART_PARITY_EVEN
 } emb_uart_parity_t;
 
 /*!
    \enum emb_uart_flow_t
    \brief 流控制定义
 */
 typedef enum {
     EMB_UART_FLOW_NONE = 0,
     EMB_UART_FLOW_HARDWARE,
     EMB_UART_FLOW_SOFTWARE
 } emb_uart_flow_t;
 
 /*!
    \struct emb_uart_config_t
    \brief 串口配置结构体
 */
 typedef struct {
     emb_uart_baud_t baud_rate;          /*!< 波特率 */
     emb_uart_data_bits_t data_bits;     /*!< 数据位 */
     emb_uart_stop_bits_t stop_bits;     /*!< 停止位 */
     emb_uart_parity_t parity;           /*!< 校验位 */
     emb_uart_flow_t flow_control;       /*!< 流控制 */
     bool use_canonical;                 /*!< 是否使用规范模式 */
     int vmin;                           /*!< 最小读取字符数 */
     int vtime;                          /*!< 超时时间（0.1秒为单位） */
 } emb_uart_config_t;
 
  /* 默认配置 */
 #define EMB_UART_CONFIG_DEFAULT { \
     .baud_rate = EMB_UART_BAUD_115200, \
     .data_bits = EMB_UART_DATA_8, \
     .stop_bits = EMB_UART_STOP_1, \
     .parity = EMB_UART_PARITY_NONE, \
     .flow_control = EMB_UART_FLOW_NONE, \
     .use_canonical = false, \
     .vmin = 0, \
     .vtime = 0 \
 }

 /* 串口句柄（不透明类型） */
 typedef struct emb_uart_handle_s emb_uart_handle_t;
 
 /*!
    \brief 打开串口设备
    \param[in]  device_path: 设备路径（如 "/dev/ttyS0"）
    \param[in]  config: 配置参数（NULL使用默认配置）
    \param[out] none
    \retval     串口句柄，失败返回NULL
 */
emb_uart_handle_t *emb_uart_open(const char *device_path, const emb_uart_config_t *config);
 
 /*!
    \brief 关闭串口设备
    \param[in]  handle: 串口句柄
    \param[out] none
    \retval     none
 */
 void emb_uart_close(emb_uart_handle_t *handle);
 
 /* ========== 数据读写 ========== */
 
 /*!
    \brief 读取串口数据（阻塞模式），循环读取分段数据超时时间10ms
    \param[in]  handle: 串口句柄
    \param[in]  buffer: 数据缓冲区
    \param[in]  size: 缓冲区大小
    \param[in]  timeout_ms: 超时时间（毫秒，>0表示超时等待，=0表示无限等待，=-1表示立即返回）
    \param[out] none
    \retval     成功读取的字节数，失败返回-1
 */
 int emb_uart_read(emb_uart_handle_t *handle, uint8_t *buffer, size_t size, int timeout_ms);
 
 /*!
    \brief 非阻塞读取串口数据
    \param[in]  handle: 串口句柄
    \param[in]  buffer: 数据缓冲区
    \param[in]  size: 缓冲区大小
    \param[out] none
    \retval     成功读取的字节数，0表示无数据，-1表示错误
 */
 int emb_uart_read_nonblock(emb_uart_handle_t *handle, uint8_t *buffer, size_t size);

 /*!
    \brief 写入串口数据
    \param[in]  handle: 串口句柄
    \param[in]  data: 数据缓冲区
    \param[in]  size: 数据大小
    \param[in]  timeout_ms: 超时时间（毫秒，0表示无限等待）
    \param[out] none
    \retval     成功写入的字节数，失败返回-1
 */
 int emb_uart_write(emb_uart_handle_t *handle, const uint8_t *data, size_t size, int timeout_ms);
 
 /*!
    \brief 读取一行数据（直到遇到换行符或缓冲区满）
    \param[in]  handle: 串口句柄
    \param[in]  buffer: 数据缓冲区
    \param[in]  size: 缓冲区大小
    \param[in]  timeout_ms: 超时时间（毫秒）
    \param[out] none
    \retval     成功读取的字节数，失败返回-1
 */
 int emb_uart_read_line(emb_uart_handle_t *handle, char *buffer, size_t size, int timeout_ms);
 
 /*!
    \brief 写入字符串
    \param[in]  handle: 串口句柄
    \param[in]  str: 字符串
    \param[in]  timeout_ms: 超时时间（毫秒）
    \param[out] none
    \retval     成功写入的字节数，失败返回-1
 */
 int emb_uart_write_string(emb_uart_handle_t *handle, const char *str, int timeout_ms);
 
 /* ========== 设备控制 ========== */
 
 /*!
    \brief 刷新输入缓冲区
    \param[in]  handle: 串口句柄
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
 int emb_uart_flush_input(emb_uart_handle_t *handle);
 
 /*!
    \brief 刷新输出缓冲区
    \param[in]  handle: 串口句柄
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
 int emb_uart_flush_output(emb_uart_handle_t *handle);
 
 /*!
    \brief 等待所有输出数据发送完成
    \param[in]  handle: 串口句柄
    \param[in]  timeout_ms: 超时时间（毫秒）
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
 int emb_uart_drain(emb_uart_handle_t *handle, int timeout_ms);
 
 /*!
    \brief 设置串口参数
    \param[in]  handle: 串口句柄
    \param[in]  config: 新的配置参数
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
 int emb_uart_set_config(emb_uart_handle_t *handle, const emb_uart_config_t *config);
 
 /*!
    \brief 获取串口参数
    \param[in]  handle: 串口句柄
    \param[out] config: 返回的配置参数
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
 int emb_uart_get_config(emb_uart_handle_t *handle, emb_uart_config_t *config);
 
 /* ========== 状态查询 ========== */
 
 /*!
    \brief 获取可读取的字节数
    \param[in]  handle: 串口句柄
    \param[out] none
    \retval     可读取的字节数，失败返回-1
 */
 int emb_uart_get_bytes_available(emb_uart_handle_t *handle);
 
 /*!
    \brief 检查串口是否打开
    \param[in]  handle: 串口句柄
    \param[out] none
    \retval     打开返回true，否则返回false
 */
 bool emb_uart_is_open(emb_uart_handle_t *handle);
 
 /*!
    \brief 获取文件描述符（用于select/poll等多路复用）
    \param[in]  handle: 串口句柄
    \param[out] none
    \retval     文件描述符，无效返回-1
 */
 int emb_uart_get_fd(emb_uart_handle_t *handle);
 
 /* ========== 错误处理 ========== */
 
 /*!
    \brief 获取最后错误码
    \param[in]  handle: 串口句柄
    \param[out] none
    \retval     错误码
 */
 int emb_uart_get_last_error(emb_uart_handle_t *handle);
 
 /*!
    \brief 获取错误信息
    \param[in]  err_code: 错误码
    \param[out] none
    \retval     错误描述字符串
 */
 const char *emb_uart_strerror(int err_code);
 
 /*!
    \brief 清空错误状态
    \param[in]  handle: 串口句柄
    \param[out] none
    \retval     none
 */
 void emb_uart_clear_error(emb_uart_handle_t *handle);
 
 /* ========== 高级功能 ========== */
 
 /*!
    \brief 设置DTR信号线
    \param[in]  handle: 串口句柄
    \param[in]  state: true表示高电平，false表示低电平
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
 int emb_uart_set_dtr(emb_uart_handle_t *handle, bool state);
 
 /*!
    \brief 设置RTS信号线
    \param[in]  handle: 串口句柄
    \param[in]  state: true表示高电平，false表示低电平
    \param[out] none
    \retval     成功返回0，失败返回-1
 */
 int emb_uart_set_rts(emb_uart_handle_t *handle, bool state);
 
 /*!
    \brief 获取CTS信号线状态
    \param[in]  handle: 串口句柄
    \param[out] none
    \retval     true表示高电平，false表示低电平
 */
 bool emb_uart_get_cts(emb_uart_handle_t *handle);
 
 /*!
    \brief 获取DSR信号线状态
    \param[in]  handle: 串口句柄
    \param[out] none
    \retval     true表示高电平，false表示低电平
 */
 bool emb_uart_get_dsr(emb_uart_handle_t *handle);
 
 #ifdef __cplusplus
 }
 #endif
 
 #endif /* __LIBEMB_UART_H__ */