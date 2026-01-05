# libemb API 文档

**版本**: 1.0.1

> 本文档由C头文件自动生成

## 目录

- [utils/logger](#utils/logger)
  - [枚举类型](#utils/logger-枚举类型)
  - [结构体](#utils/logger-结构体)
  - [函数](#utils/logger-函数)
- [utils/timer](#utils/timer)
  - [结构体](#utils/timer-结构体)
  - [函数](#utils/timer-函数)
- [hal/uart](#hal/uart)
  - [枚举类型](#hal/uart-枚举类型)
  - [结构体](#hal/uart-结构体)
  - [函数](#hal/uart-函数)

## utils/logger

**文件**: `./inc/utils/logger.h`

---

### utils/logger 文件信息

| 类型     | 内容                                                         |
| -------- | ------------------------------------------------------------ |
| 文件名   | logger.h                                          |
| 简介     | 日志工具头文件                                         |
| 作者     | yh.jia <cdend99@uni-trend.com.cn>                                        |
| 版权     | (C) 2026 Uni-trend Technology (China) Co., Ltd.                                     |
| 修订日志 | 2026-01-05：初始版本，实现基本的日志记录功能<br/>2026-xx-xx：新增xxx功能 |

### utils/logger 枚举类型

#### emb_log_level_t

**说明：**
日志级别

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| LOG_LEVEL_DEBUG | 0 | 调试信息 |
| LOG_LEVEL_INFO | 1 | 一般信息 |
| LOG_LEVEL_WARN | 2 | 警告信息 |
| LOG_LEVEL_ERROR | 3 | 错误信息 |
| LOG_LEVEL_NONE | 4 | 关闭所有日志 |

#### emb_log_target_t

**说明：**
日志输出目标

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| LOG_TARGET_STDOUT | 0 | 标准输出 |
| LOG_TARGET_STDERR | 1 | 标准错误 |
| LOG_TARGET_FILE | 2 | 文件 |
| LOG_TARGET_SYSLOG | 3 | 系统日志（可选） |
| LOG_TARGET_NONE | 4 | 无输出 |

### utils/logger 结构体

#### emb_logger_config_t

**说明：**
日志配置结构

**成员：**

| 成员 | 类型 | 说明 |
|------|------|------|
| level | emb_log_level_t | 日志级别 |
| target | emb_log_target_t | 输出目标 |
| *filename | char | 日志文件名（文件输出时有效） |
| max_file_size | size_t | 最大文件大小（字节） |
| max_rotate_files | int | 最大滚动文件数 |
| enable_color | bool | 启用颜色输出 |
| show_timestamp | bool | 显示时间戳 |
| show_level | bool | 显示日志级别 |
| show_file_line | bool | 显示文件和行号 |
| thread_safe | bool | 线程安全模式 |

### utils/logger 函数

#### emb_logger_init

**说明**：
初始化日志系统

**函数原型**:

```c
int emb_logger_init(const emb_logger_config_t * config);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| config | const emb_logger_config_t * | 配置参数（NULL使用默认配置） |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_logger_destroy

**说明**：
销毁日志系统

**函数原型**:

```c
void emb_logger_destroy(void);
```

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_logger_set_level

**说明**：
设置日志级别

**函数原型**:

```c
void emb_logger_set_level(emb_log_level_t level);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| level | emb_log_level_t | 日志级别 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_logger_get_level

**说明**：
获取当前日志级别

**函数原型**:

```c
emb_log_level_t emb_logger_get_level(void);
```

**返回值**:

| 类型 | 说明 |
|------|------|
| emb_log_level_t | 当前日志级别 |

#### emb_logger_set_target

**说明**：
设置输出目标

**函数原型**:

```c
int emb_logger_set_target(emb_log_target_t target, const char * filename);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| target | emb_log_target_t | 输出目标 |
| filename | const char * | 文件名（文件输出时有效） |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_logger_rotate

**说明**：
手动触发日志轮转

**函数原型**:

```c
int emb_logger_rotate(void);
```

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_logger_get_file_size

**说明**：
获取当前日志文件大小

**函数原型**:

```c
size_t emb_logger_get_file_size(void);
```

**返回值**:

| 类型 | 说明 |
|------|------|
| size_t | 文件大小（字节） |

#### emb_logger_set_max_file_size

**说明**：
设置最大文件大小

**函数原型**:

```c
void emb_logger_set_max_file_size(size_t size);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| size | size_t | 最大文件大小（字节） |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

---

## utils/timer

**文件**: `./inc/utils/timer.h`

---

### utils/timer 文件信息

| 类型     | 内容                                                         |
| -------- | ------------------------------------------------------------ |
| 文件名   | timer.h                                          |
| 简介     | 时间工具头文件                                         |
| 作者     | yh.jia <cdend99@uni-trend.com.cn>                                        |
| 版权     | (C) 2026 Uni-trend Technology (China) Co., Ltd.                                     |
| 修订日志 | 2026-01-05：初始版本，实现基本的时间获取功能<br/>2026-xx-xx：新增xxx功能 |

### utils/timer 结构体

#### emb_timer_t

**说明：**
时间测量器结构体

**成员：**

| 成员 | 类型 | 说明 |
|------|------|------|
| start_time | uint64_t | 开始时间（微秒） |
| elapsed | uint64_t | 经过的时间（微秒） |
| is_running | bool | 是否正在运行 |

### utils/timer 函数

#### emb_time_init

**说明**：
初始化时间模块

**函数原型**:

```c
int emb_time_init(void);
```

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 0成功，-1失败 |

#### emb_time_micros

**说明**：
获取当前时间戳（微秒）

**函数原型**:

```c
uint64_t emb_time_micros(void);
```

**返回值**:

| 类型 | 说明 |
|------|------|
| uint64_t | 微秒时间戳 |

#### emb_time_millis

**说明**：
获取当前时间戳（毫秒）

**函数原型**:

```c
uint64_t emb_time_millis(void);
```

**返回值**:

| 类型 | 说明 |
|------|------|
| uint64_t | 毫秒时间戳 |

#### emb_time_seconds

**说明**：
获取当前时间戳（秒）

**函数原型**:

```c
uint64_t emb_time_seconds(void);
```

**返回值**:

| 类型 | 说明 |
|------|------|
| uint64_t | 秒时间戳 |

#### emb_delay_us

**说明**：
微妙级延迟

**函数原型**:

```c
void emb_delay_us(uint64_t us);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| us | uint64_t | 微秒数 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_delay_ms

**说明**：
毫秒级延迟

**函数原型**:

```c
void emb_delay_ms(uint64_t ms);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| ms | uint64_t | 毫秒数 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_delay_s

**说明**：
秒级延迟

**函数原型**:

```c
void emb_delay_s(uint64_t s);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| s | uint64_t | 秒数 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_delay_us_busy

**说明**：
高精度微秒延迟（使用忙等待）

**函数原型**:

```c
void emb_delay_us_busy(uint64_t us);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| us | uint64_t | 微秒数，推荐小于100us |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_timer_init

**说明**：
初始化计时器

**函数原型**:

```c
void emb_timer_init(emb_timer_t* timer);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| timer | emb_timer_t* | 计时器指针 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_timer_start

**说明**：
开始计时

**函数原型**:

```c
void emb_timer_start(emb_timer_t* timer);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| timer | emb_timer_t* | 计时器指针 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_timer_stop

**说明**：
停止计时

**函数原型**:

```c
uint64_t emb_timer_stop(emb_timer_t* timer);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| timer | emb_timer_t* | 计时器指针 |

**返回值**:

| 类型 | 说明 |
|------|------|
| uint64_t | 经过的微秒数 |

#### emb_timer_pause

**说明**：
暂停计时

**函数原型**:

```c
void emb_timer_pause(emb_timer_t* timer);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| timer | emb_timer_t* | 计时器指针 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_timer_resume

**说明**：
恢复计时

**函数原型**:

```c
void emb_timer_resume(emb_timer_t* timer);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| timer | emb_timer_t* | 计时器指针 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_timer_elapsed

**说明**：
获取经过的时间（不停止计时器）

**函数原型**:

```c
uint64_t emb_timer_elapsed(emb_timer_t* timer);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| timer | emb_timer_t* | 计时器指针 |

**返回值**:

| 类型 | 说明 |
|------|------|
| uint64_t | 经过的微秒数 |

#### emb_timer_reset

**说明**：
重置计时器

**函数原型**:

```c
void emb_timer_reset(emb_timer_t* timer);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| timer | emb_timer_t* | 计时器指针 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

---

## hal/uart

**文件**: `./inc/hal/uart.h`

---

### hal/uart 文件信息

| 类型     | 内容                                                         |
| -------- | ------------------------------------------------------------ |
| 文件名   | uart.h                                          |
| 简介     | UART硬件接口头文件                                         |
| 作者     | yh.jia <cdend99@uni-trend.com.cn>                                        |
| 版权     | (C) 2026 Uni-trend Technology (China) Co., Ltd.                                     |
| 修订日志 | 2026-01-05：初始版本，实现UART硬件接口的配置和操作功能<br/>2026-xx-xx：新增xxx功能 |

### hal/uart 枚举类型

#### emb_uart_baud_t

**说明：**
串口波特率定义

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_UART_BAUD_9600 | 9600 |  |
| EMB_UART_BAUD_19200 | 19200 |  |
| EMB_UART_BAUD_38400 | 38400 |  |
| EMB_UART_BAUD_57600 | 57600 |  |
| EMB_UART_BAUD_115200 | 115200 |  |
| EMB_UART_BAUD_230400 | 230400 |  |
| EMB_UART_BAUD_460800 | 460800 |  |
| EMB_UART_BAUD_921600 | 921600 |  |

#### emb_uart_data_bits_t

**说明：**
数据位定义

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_UART_DATA_5 | 5 |  |
| EMB_UART_DATA_6 | 6 |  |
| EMB_UART_DATA_7 | 7 |  |
| EMB_UART_DATA_8 | 8 |  |

#### emb_uart_stop_bits_t

**说明：**
停止位定义

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_UART_STOP_1 | 1 |  |
| EMB_UART_STOP_2 | 2 |  |

#### emb_uart_parity_t

**说明：**
校验位定义

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_UART_PARITY_NONE | 0 |  |
| EMB_UART_PARITY_ODD | 1 |  |
| EMB_UART_PARITY_EVEN | 2 |  |

#### emb_uart_flow_t

**说明：**
流控制定义

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_UART_FLOW_NONE | 0 |  |
| EMB_UART_FLOW_HARDWARE | 1 |  |
| EMB_UART_FLOW_SOFTWARE | 2 |  |

### hal/uart 结构体

#### emb_uart_config_t

**说明：**
串口配置结构体

**成员：**

| 成员 | 类型 | 说明 |
|------|------|------|
| baud_rate | emb_uart_baud_t | 波特率 |
| data_bits | emb_uart_data_bits_t | 数据位 |
| stop_bits | emb_uart_stop_bits_t | 停止位 |
| parity | emb_uart_parity_t | 校验位 |
| flow_control | emb_uart_flow_t | 流控制 |
| use_canonical | bool | 是否使用规范模式 |
| vmin | int | 最小读取字符数 |
| vtime | int | 超时时间（0.1秒为单位） |

### hal/uart 函数

#### emb_uart_open

**说明**：
打开串口设备

**函数原型**:

```c
emb_uart_handle_t * emb_uart_open(const char * device_path, const emb_uart_config_t * config);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| device_path | const char * | 设备路径（如 "/dev/ttyS0"） |
| config | const emb_uart_config_t * | 配置参数（NULL使用默认配置） |

**返回值**:

| 类型 | 说明 |
|------|------|
| emb_uart_handle_t * | 串口句柄，失败返回NULL |

#### emb_uart_close

**说明**：
关闭串口设备

**函数原型**:

```c
void emb_uart_close(emb_uart_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_uart_read

**说明**：
读取串口数据（阻塞模式），循环读取分段数据超时时间10ms

**函数原型**:

```c
int emb_uart_read(emb_uart_handle_t * handle, uint8_t * buffer, size_t size, int timeout_ms);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |
| buffer | uint8_t * | 数据缓冲区 |
| size | size_t | 缓冲区大小 |
| timeout_ms | int | 超时时间（毫秒，>0表示超时等待，=0表示无限等待，=-1表示立即返回） |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功读取的字节数，失败返回-1 |

#### emb_uart_read_nonblock

**说明**：
非阻塞读取串口数据

**函数原型**:

```c
int emb_uart_read_nonblock(emb_uart_handle_t * handle, uint8_t * buffer, size_t size);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |
| buffer | uint8_t * | 数据缓冲区 |
| size | size_t | 缓冲区大小 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功读取的字节数，0表示无数据，-1表示错误 |

#### emb_uart_write

**说明**：
写入串口数据

**函数原型**:

```c
int emb_uart_write(emb_uart_handle_t * handle, const uint8_t * data, size_t size, int timeout_ms);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |
| data | const uint8_t * | 数据缓冲区 |
| size | size_t | 数据大小 |
| timeout_ms | int | 超时时间（毫秒，0表示无限等待） |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功写入的字节数，失败返回-1 |

#### emb_uart_read_line

**说明**：
读取一行数据（直到遇到换行符或缓冲区满）

**函数原型**:

```c
int emb_uart_read_line(emb_uart_handle_t * handle, char * buffer, size_t size, int timeout_ms);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |
| buffer | char * | 数据缓冲区 |
| size | size_t | 缓冲区大小 |
| timeout_ms | int | 超时时间（毫秒） |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功读取的字节数，失败返回-1 |

#### emb_uart_write_string

**说明**：
写入字符串

**函数原型**:

```c
int emb_uart_write_string(emb_uart_handle_t * handle, const char * str, int timeout_ms);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |
| str | const char * | 字符串 |
| timeout_ms | int | 超时时间（毫秒） |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功写入的字节数，失败返回-1 |

#### emb_uart_flush_input

**说明**：
刷新输入缓冲区

**函数原型**:

```c
int emb_uart_flush_input(emb_uart_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_uart_flush_output

**说明**：
刷新输出缓冲区

**函数原型**:

```c
int emb_uart_flush_output(emb_uart_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_uart_drain

**说明**：
等待所有输出数据发送完成

**函数原型**:

```c
int emb_uart_drain(emb_uart_handle_t * handle, int timeout_ms);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |
| timeout_ms | int | 超时时间（毫秒） |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_uart_set_config

**说明**：
设置串口参数

**函数原型**:

```c
int emb_uart_set_config(emb_uart_handle_t * handle, const emb_uart_config_t * config);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |
| config | const emb_uart_config_t * | 新的配置参数 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_uart_get_config

**说明**：
获取串口参数

**函数原型**:

```c
int emb_uart_get_config(emb_uart_handle_t * handle, emb_uart_config_t * config);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |
| config | emb_uart_config_t * | 返回的配置参数 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_uart_get_bytes_available

**说明**：
获取可读取的字节数

**函数原型**:

```c
int emb_uart_get_bytes_available(emb_uart_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 可读取的字节数，失败返回-1 |

#### emb_uart_is_open

**说明**：
检查串口是否打开

**函数原型**:

```c
bool emb_uart_is_open(emb_uart_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| bool | 打开返回true，否则返回false |

#### emb_uart_get_fd

**说明**：
获取文件描述符（用于select/poll等多路复用）

**函数原型**:

```c
int emb_uart_get_fd(emb_uart_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 文件描述符，无效返回-1 |

#### emb_uart_get_last_error

**说明**：
获取最后错误码

**函数原型**:

```c
int emb_uart_get_last_error(emb_uart_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 错误码 |

#### emb_uart_strerror

**说明**：
获取错误信息

**函数原型**:

```c
const char * emb_uart_strerror(int err_code);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| err_code | int | 错误码 |

**返回值**:

| 类型 | 说明 |
|------|------|
| const char * | 错误描述字符串 |

#### emb_uart_clear_error

**说明**：
清空错误状态

**函数原型**:

```c
void emb_uart_clear_error(emb_uart_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_uart_set_dtr

**说明**：
设置DTR信号线

**函数原型**:

```c
int emb_uart_set_dtr(emb_uart_handle_t * handle, bool state);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |
| state | bool | true表示高电平，false表示低电平 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_uart_set_rts

**说明**：
设置RTS信号线

**函数原型**:

```c
int emb_uart_set_rts(emb_uart_handle_t * handle, bool state);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |
| state | bool | true表示高电平，false表示低电平 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_uart_get_cts

**说明**：
获取CTS信号线状态

**函数原型**:

```c
bool emb_uart_get_cts(emb_uart_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| bool | true表示高电平，false表示低电平 |

#### emb_uart_get_dsr

**说明**：
获取DSR信号线状态

**函数原型**:

```c
bool emb_uart_get_dsr(emb_uart_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_uart_handle_t * | 串口句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| bool | true表示高电平，false表示低电平 |

---

