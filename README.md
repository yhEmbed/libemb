# libemb API 文档

**版本**: 1.0.3

> 本文档由C头文件自动生成

## 目录

- [utils/fifo](#utils/fifo)
  - [枚举类型](#utils/fifo-枚举类型)
  - [结构体](#utils/fifo-结构体)
  - [函数](#utils/fifo-函数)
- [utils/logger](#utils/logger)
  - [枚举类型](#utils/logger-枚举类型)
  - [结构体](#utils/logger-结构体)
  - [函数](#utils/logger-函数)
- [utils/timer](#utils/timer)
  - [结构体](#utils/timer-结构体)
  - [函数](#utils/timer-函数)
- [utils/queue](#utils/queue)
  - [枚举类型](#utils/queue-枚举类型)
  - [结构体](#utils/queue-结构体)
  - [函数](#utils/queue-函数)
- [hal/uart](#hal/uart)
  - [枚举类型](#hal/uart-枚举类型)
  - [结构体](#hal/uart-结构体)
  - [函数](#hal/uart-函数)
- [hal/spi](#hal/spi)
  - [枚举类型](#hal/spi-枚举类型)
  - [结构体](#hal/spi-结构体)
  - [函数](#hal/spi-函数)
- [hal/gpio](#hal/gpio)
  - [枚举类型](#hal/gpio-枚举类型)
  - [结构体](#hal/gpio-结构体)
  - [函数](#hal/gpio-函数)
- [hal/iic](#hal/iic)
  - [枚举类型](#hal/iic-枚举类型)
  - [结构体](#hal/iic-结构体)
  - [函数](#hal/iic-函数)

## utils/fifo

**文件**: `./inc/utils/fifo.h`

---

### utils/fifo 文件信息

| 类型     | 内容                                                         |
| -------- | ------------------------------------------------------------ |
| 文件名   | fifo.h                                          |
| 简介     | 命名管道（FIFO）工具头文件                                         |
| 作者     | yh.jia <cdend99@uni-trend.com.cn>                                        |
| 版权     | (C) 2026 Uni-trend Technology (China) Co., Ltd.                                     |
| 修订日志 | 2026-08-10：初始版本，实现命名管道（FIFO）的创建、读写和操作功能 |

### utils/fifo 枚举类型

#### emb_fifo_open_mode_t

**说明：**
命名管道打开模式

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_FIFO_MODE_READ | 0 | 只读模式 |
| EMB_FIFO_MODE_WRITE | 1 | 只写模式 |
| EMB_FIFO_MODE_READ_WRITE | 2 | 读写模式 |

### utils/fifo 结构体

#### emb_fifo_config_t

**说明：**
命名管道配置结构体

**成员：**

| 成员 | 类型 | 说明 |
|------|------|------|
| permissions | mode_t | 创建时的权限（默认0666） |
| blocking | bool | 是否阻塞模式（默认true） |

### utils/fifo 函数

#### emb_fifo_create

**说明**：
创建命名管道

**函数原型**:

```c
int emb_fifo_create(const char * path, mode_t permissions);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| path | const char * | 管道路径（如"/tmp/emb_fifo"） |
| permissions | mode_t | 权限（如0666） |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，已存在返回1，失败返回-1 |

#### emb_fifo_remove

**说明**：
删除命名管道

**函数原型**:

```c
int emb_fifo_remove(const char * path);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| path | const char * | 管道路径 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_fifo_open

**说明**：
打开命名管道（不存在时自动创建）

**函数原型**:

```c
emb_fifo_handle_t * emb_fifo_open( path,  mode,  config);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| path |  | 管道路径（如"/tmp/emb_fifo"） |
| mode |  | 打开模式 |
| config |  | 配置参数（NULL使用默认配置） |

**返回值**:

| 类型 | 说明 |
|------|------|
| emb_fifo_handle_t * | 命名管道句柄，失败返回NULL |

#### emb_fifo_close

**说明**：
关闭命名管道

**函数原型**:

```c
void emb_fifo_close(emb_fifo_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_fifo_handle_t * | 命名管道句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_fifo_write

**说明**：
写入数据到命名管道

**函数原型**:

```c
int emb_fifo_write(emb_fifo_handle_t * handle, const uint8_t * data, size_t size);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_fifo_handle_t * | 命名管道句柄 |
| data | const uint8_t * | 数据缓冲区 |
| size | size_t | 数据大小 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功写入的字节数，失败返回-1 |

#### emb_fifo_write_string

**说明**：
写入字符串到命名管道

**函数原型**:

```c
int emb_fifo_write_string(emb_fifo_handle_t * handle, const char * str);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_fifo_handle_t * | 命名管道句柄 |
| str | const char * | 字符串 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功写入的字节数，失败返回-1 |

#### emb_fifo_read

**说明**：
从命名管道读取数据（阻塞模式），循环读取分段数据超时时间10ms

**函数原型**:

```c
int emb_fifo_read(emb_fifo_handle_t * handle, uint8_t * buffer, size_t size, int timeout_ms);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_fifo_handle_t * | 命名管道句柄 |
| buffer | uint8_t * | 数据缓冲区 |
| size | size_t | 缓冲区大小 |
| timeout_ms | int | 超时时间（毫秒，>0表示超时等待，=0表示无限等待，=-1表示立即返回） |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功读取的字节数，0表示无数据，失败返回-1 |

#### emb_fifo_read_nonblock

**说明**：
非阻塞读取命名管道数据

**函数原型**:

```c
int emb_fifo_read_nonblock(emb_fifo_handle_t * handle, uint8_t * buffer, size_t size);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_fifo_handle_t * | 命名管道句柄 |
| buffer | uint8_t * | 数据缓冲区 |
| size | size_t | 缓冲区大小 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功读取的字节数，0表示无数据，-1表示错误 |

#### emb_fifo_read_line

**说明**：
从命名管道读取一行数据（直到遇到换行符或缓冲区满）

**函数原型**:

```c
int emb_fifo_read_line(emb_fifo_handle_t * handle, char * buffer, size_t size, int timeout_ms);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_fifo_handle_t * | 命名管道句柄 |
| buffer | char * | 数据缓冲区 |
| size | size_t | 缓冲区大小 |
| timeout_ms | int | 超时时间（毫秒） |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功读取的字节数，0表示无数据，失败返回-1 |

#### emb_fifo_flush

**说明**：
清空命名管道中的数据

**函数原型**:

```c
int emb_fifo_flush(emb_fifo_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_fifo_handle_t * | 命名管道句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_fifo_is_open

**说明**：
检查命名管道是否打开

**函数原型**:

```c
bool emb_fifo_is_open(emb_fifo_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_fifo_handle_t * | 命名管道句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| bool | 打开返回true，否则返回false |

#### emb_fifo_get_fd

**说明**：
获取文件描述符（用于select/poll等多路复用）

**函数原型**:

```c
int emb_fifo_get_fd(emb_fifo_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_fifo_handle_t * | 命名管道句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 文件描述符，无效返回-1 |

#### emb_fifo_get_last_error

**说明**：
获取最后错误码

**函数原型**:

```c
int emb_fifo_get_last_error(emb_fifo_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_fifo_handle_t * | 命名管道句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 错误码 |

#### emb_fifo_strerror

**说明**：
获取错误信息

**函数原型**:

```c
const char * emb_fifo_strerror(int err_code);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| err_code | int | 错误码 |

**返回值**:

| 类型 | 说明 |
|------|------|
| const char * | 错误描述字符串 |

#### emb_fifo_clear_error

**说明**：
清空错误状态

**函数原型**:

```c
void emb_fifo_clear_error(emb_fifo_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_fifo_handle_t * | 命名管道句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

---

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

#### emb_logger_get_init_status

**说明**：
获取日志系统初始化状态

**函数原型**:

```c
int emb_logger_get_init_status(void);
```

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 初始化返回true，未初始化返回false |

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

## utils/queue

**文件**: `./inc/utils/queue.h`

---

### utils/queue 文件信息

| 类型     | 内容                                                         |
| -------- | ------------------------------------------------------------ |
| 文件名   | queue.h                                          |
| 简介     | 操作队列头文件                                         |
| 作者     | yh.jia <cdend99@uni-trend.com.cn>                                        |
| 版权     | (C) 2026 Uni-trend Technology (China) Co., Ltd.                                     |
| 修订日志 | 2026-06-02：初始版本，实现线程安全的操作队列 |

### utils/queue 枚举类型

#### emb_queue_result_t

**说明：**
队列操作结果

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_QUEUE_OK | 0 | 成功 |
| EMB_QUEUE_FULL | 1 | 队列已满 |
| EMB_QUEUE_EMPTY | 2 | 队列为空 |
| EMB_QUEUE_TIMEOUT | 3 | 操作超时 |
| EMB_QUEUE_ERROR | 4 | 错误 |

### utils/queue 结构体

#### emb_queue_config_t

**说明：**
队列配置结构

**成员：**

| 成员 | 类型 | 说明 |
|------|------|------|
| max_size | size_t | 队列最大容量（0表示无限制） |
| thread_safe | bool | 是否线程安全 |
| priority_mode | bool | 是否启用优先级模式 |

### utils/queue 函数

#### emb_queue_create

**说明**：
创建队列

**函数原型**:

```c
emb_queue_t * emb_queue_create(const emb_queue_config_t * config);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| config | const emb_queue_config_t * | 配置参数（NULL使用默认配置） |

**返回值**:

| 类型 | 说明 |
|------|------|
| emb_queue_t * | 队列句柄，失败返回NULL |

#### emb_queue_destroy

**说明**：
销毁队列

**函数原型**:

```c
void emb_queue_destroy(emb_queue_t * queue);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| queue | emb_queue_t * | 队列句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_queue_push

**说明**：
入队（队尾添加）

**函数原型**:

```c
emb_queue_result_t emb_queue_push(emb_queue_t * queue, void * data, size_t size);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| queue | emb_queue_t * | 队列句柄 |
| data | void * | 数据指针 |
| size | size_t | 数据大小 |

**返回值**:

| 类型 | 说明 |
|------|------|
| emb_queue_result_t | 成功返回EMB_QUEUE_OK，失败返回错误码 |

#### emb_queue_push_priority

**说明**：
入队（带优先级）

**函数原型**:

```c
emb_queue_result_t emb_queue_push_priority( queue,  data,  size,  priority);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| queue |  | 队列句柄 |
| data |  | 数据指针 |
| size |  | 数据大小 |
| priority |  | 优先级 |

**返回值**:

| 类型 | 说明 |
|------|------|
| emb_queue_result_t | 成功返回EMB_QUEUE_OK，失败返回错误码 |

#### emb_queue_pop

**说明**：
出队（队首获取并移除）

**函数原型**:

```c
emb_queue_result_t emb_queue_pop( queue,  data,  size,  timeout_ms);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| queue |  | 队列句柄 |
| data |  | 接收数据的指针（传出参数，使用完后需手动释放） |
| size |  | 接收数据大小的指针（可选，传NULL） |
| timeout_ms |  | 超时时间（毫秒，-1表示无限等待，0表示立即返回） |

**返回值**:

| 类型 | 说明 |
|------|------|
| emb_queue_result_t | 成功返回EMB_QUEUE_OK，超时返回EMB_QUEUE_TIMEOUT |

#### emb_queue_peek

**说明**：
队首窥视（获取但不移除）

**函数原型**:

```c
emb_queue_result_t emb_queue_peek(emb_queue_t * queue, void ** data, size_t * size);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| queue | emb_queue_t * | 队列句柄 |
| data | void ** | 接收数据指针（传出参数） |
| size | size_t * | 接收数据大小的指针（可选，传NULL） |

**返回值**:

| 类型 | 说明 |
|------|------|
| emb_queue_result_t | 成功返回EMB_QUEUE_OK，队列空返回EMB_QUEUE_EMPTY |

#### emb_queue_size

**说明**：
获取队列当前元素数量

**函数原型**:

```c
size_t emb_queue_size(emb_queue_t * queue);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| queue | emb_queue_t * | 队列句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| size_t | 元素数量 |

#### emb_queue_is_empty

**说明**：
获取队列是否为空

**函数原型**:

```c
bool emb_queue_is_empty(emb_queue_t * queue);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| queue | emb_queue_t * | 队列句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| bool | 为空返回true，否则返回false |

#### emb_queue_is_full

**说明**：
获取队列是否已满

**函数原型**:

```c
bool emb_queue_is_full(emb_queue_t * queue);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| queue | emb_queue_t * | 队列句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| bool | 已满返回true，否则返回false |

#### emb_queue_clear

**说明**：
清空队列

**函数原型**:

```c
void emb_queue_clear(emb_queue_t * queue);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| queue | emb_queue_t * | 队列句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_queue_wait_for_data

**说明**：
等待队列非空（有数据到达）

**函数原型**:

```c
bool emb_queue_wait_for_data(emb_queue_t * queue, int timeout_ms);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| queue | emb_queue_t * | 队列句柄 |
| timeout_ms | int | 超时时间（毫秒，-1表示无限等待） |

**返回值**:

| 类型 | 说明 |
|------|------|
| bool | 成功返回true，超时或失败返回false |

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

## hal/spi

**文件**: `./inc/hal/spi.h`

---

### hal/spi 文件信息

| 类型     | 内容                                                         |
| -------- | ------------------------------------------------------------ |
| 文件名   | spi.h                                          |
| 简介     | SPI硬件接口头文件                                         |
| 作者     | yh.jia <cdend99@uni-trend.com.cn>                                        |
| 版权     | (C) 2026 Uni-trend Technology (China) Co., Ltd.                                     |
| 修订日志 | 2026-06-02：初始版本，实现SPI硬件接口的配置和操作功能 |

### hal/spi 枚举类型

#### emb_spi_mode_t

**说明：**
SPI模式（时钟极性和相位）

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_SPI_MODE_0 | 0 | CPOL=0, CPHA=0: 空闲低电平，数据在上升沿采样 |
| EMB_SPI_MODE_1 | 1 | CPOL=0, CPHA=1: 空闲低电平，数据在下降沿采样 |
| EMB_SPI_MODE_2 | 2 | CPOL=1, CPHA=0: 空闲高电平，数据在下降沿采样 |
| EMB_SPI_MODE_3 | 3 | CPOL=1, CPHA=1: 空闲高电平，数据在上升沿采样 |

#### emb_spi_bit_order_t

**说明：**
SPI位顺序

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_SPI_MSB_FIRST | 0 | 高位在前 |
| EMB_SPI_LSB_FIRST | 1 | 低位在前 |

### hal/spi 结构体

#### emb_spi_config_t

**说明：**
SPI配置结构体

**成员：**

| 成员 | 类型 | 说明 |
|------|------|------|
| mode | emb_spi_mode_t | SPI模式 |
| bit_order | emb_spi_bit_order_t | 位顺序 |
| speed_hz | uint32_t | 时钟频率（Hz） |
| bits_per_word | uint8_t | 每个字的位数（通常为8） |
| cs_change | uint8_t | 传输后是否改变CS（0=保持，1=释放） |
| delay_us | uint16_t | 传输延迟（微秒） |

### hal/spi 函数

#### emb_spi_open

**说明**：
打开SPI设备

**函数原型**:

```c
emb_spi_handle_t * emb_spi_open(const char * device_path, const emb_spi_config_t * config);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| device_path | const char * | SPI设备路径（如"/dev/spidev0.0"） |
| config | const emb_spi_config_t * | 配置参数（NULL使用默认配置） |

**返回值**:

| 类型 | 说明 |
|------|------|
| emb_spi_handle_t * | SPI句柄，失败返回NULL |

#### emb_spi_close

**说明**：
关闭SPI设备

**函数原型**:

```c
void emb_spi_close(emb_spi_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_spi_handle_t * | SPI句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_spi_set_mode

**说明**：
设置SPI模式

**函数原型**:

```c
int emb_spi_set_mode(emb_spi_handle_t * handle, emb_spi_mode_t mode);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_spi_handle_t * | SPI句柄 |
| mode | emb_spi_mode_t | SPI模式 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_spi_get_mode

**说明**：
获取SPI模式

**函数原型**:

```c
int emb_spi_get_mode(emb_spi_handle_t * handle, emb_spi_mode_t * mode);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_spi_handle_t * | SPI句柄 |
| mode | emb_spi_mode_t * | 返回的SPI模式 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_spi_set_speed

**说明**：
设置SPI时钟频率

**函数原型**:

```c
int emb_spi_set_speed(emb_spi_handle_t * handle, uint32_t speed_hz);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_spi_handle_t * | SPI句柄 |
| speed_hz | uint32_t | 时钟频率（Hz） |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_spi_get_speed

**说明**：
获取SPI时钟频率

**函数原型**:

```c
int emb_spi_get_speed(emb_spi_handle_t * handle, uint32_t * speed_hz);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_spi_handle_t * | SPI句柄 |
| speed_hz | uint32_t * | 返回的时钟频率 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_spi_set_bits_per_word

**说明**：
设置每字位数

**函数原型**:

```c
int emb_spi_set_bits_per_word(emb_spi_handle_t * handle, uint8_t bits);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_spi_handle_t * | SPI句柄 |
| bits | uint8_t | 每字位数 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_spi_get_bits_per_word

**说明**：
获取每字位数

**函数原型**:

```c
int emb_spi_get_bits_per_word(emb_spi_handle_t * handle, uint8_t * bits);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_spi_handle_t * | SPI句柄 |
| bits | uint8_t * | 返回的每字位数 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_spi_configure

**说明**：
完整配置SPI设备

**函数原型**:

```c
int emb_spi_configure(emb_spi_handle_t * handle, const emb_spi_config_t * config);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_spi_handle_t * | SPI句柄 |
| config | const emb_spi_config_t * | 完整配置 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_spi_transfer

**说明**：
读写数据（全双工）

**函数原型**:

```c
int emb_spi_transfer( handle,  tx_buf,  rx_buf,  len);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle |  | SPI句柄 |
| tx_buf |  | 发送数据缓冲区（可以为NULL表示全0） |
| rx_buf |  | 接收数据缓冲区（可以为NULL表示忽略接收） |
| len |  | 数据长度 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回传输字节数，失败返回-1 |

#### emb_spi_write

**说明**：
仅发送数据

**函数原型**:

```c
int emb_spi_write(emb_spi_handle_t * handle, const uint8_t * data, size_t len);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_spi_handle_t * | SPI句柄 |
| data | const uint8_t * | 发送数据 |
| len | size_t | 数据长度 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回发送字节数，失败返回-1 |

#### emb_spi_read

**说明**：
仅接收数据（发送0xFF）

**函数原型**:

```c
int emb_spi_read(emb_spi_handle_t * handle, uint8_t * buffer, size_t len);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_spi_handle_t * | SPI句柄 |
| buffer | uint8_t * | 接收数据缓冲区 |
| len | size_t | 要接收的字节数 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回接收字节数，失败返回-1 |

#### emb_spi_write_read

**说明**：
写入并读取数据

**函数原型**:

```c
int emb_spi_write_read( handle,  tx_data,  rx_data,  len);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle |  | SPI句柄 |
| tx_data |  | 发送数据 |
| rx_data |  | 接收数据 |
| len |  | 数据长度 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回传输字节数，失败返回-1 |

#### emb_spi_set_cs_change

**说明**：
设置CS改变标志

**函数原型**:

```c
int emb_spi_set_cs_change(emb_spi_handle_t * handle, uint8_t cs_change);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_spi_handle_t * | SPI句柄 |
| cs_change | uint8_t | 0=保持CS，1=释放CS |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_spi_get_fd

**说明**：
获取文件描述符（用于多路复用）

**函数原型**:

```c
int emb_spi_get_fd(emb_spi_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_spi_handle_t * | SPI句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 文件描述符，无效返回-1 |

#### emb_spi_get_last_error

**说明**：
获取最后错误码

**函数原型**:

```c
int emb_spi_get_last_error(emb_spi_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_spi_handle_t * | SPI句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 错误码 |

---

## hal/gpio

**文件**: `./inc/hal/gpio.h`

---

### hal/gpio 文件信息

| 类型     | 内容                                                         |
| -------- | ------------------------------------------------------------ |
| 文件名   | gpio.h                                          |
| 简介     | GPIO硬件接口头文件                                         |
| 作者     | yh.jia <cdend99@uni-trend.com.cn>                                        |
| 版权     | (C) 2026 Uni-trend Technology (China) Co., Ltd.                                     |
| 修订日志 | 2026-01-06：初始版本，实现GPIO硬件接口的配置和操作功能 |

### hal/gpio 枚举类型

#### emb_gpio_mode_t

**说明：**
GPIO操作模式

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_GPIO_MODE_LEGACY | 0 | 传统/sys/class/gpio方式 |
| EMB_GPIO_MODE_GPIOD | 1 | 使用libgpiod方式 |

#### emb_gpio_direction_t

**说明：**
GPIO方向定义

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_GPIO_DIR_INPUT | 0 | 输入方向 |
| EMB_GPIO_DIR_OUTPUT | 1 | 输出方向 |
| EMB_GPIO_DIR_OUTPUT_HIGH | 2 | 输出方向，初始高电平 |
| EMB_GPIO_DIR_OUTPUT_LOW | 3 | 输出方向，初始低电平 |

#### emb_gpio_edge_t

**说明：**
GPIO中断触发边沿定义

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_GPIO_EDGE_NONE | 0 | 无中断 |
| EMB_GPIO_EDGE_RISING | 1 | 上升沿触发 |
| EMB_GPIO_EDGE_FALLING | 2 | 下降沿触发 |
| EMB_GPIO_EDGE_BOTH | 3 | 双边沿触发 |

#### emb_gpio_pull_t

**说明：**
GPIO上下拉定义

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_GPIO_PULL_NONE | 0 | 无上下拉 |
| EMB_GPIO_PULL_UP | 1 | 上拉 |
| EMB_GPIO_PULL_DOWN | 2 | 下拉 |

#### emb_gpio_value_t

**说明：**
GPIO电平值定义

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_GPIO_VALUE_LOW | 0 | 低电平 |
| EMB_GPIO_VALUE_HIGH | 1 | 高电平 |

### hal/gpio 结构体

#### emb_gpio_config_t

**说明：**
GPIO配置结构体

**成员：**

| 成员 | 类型 | 说明 |
|------|------|------|
| mode | emb_gpio_mode_t | 操作模式 |
| direction | emb_gpio_direction_t | 方向 |
| edge | emb_gpio_edge_t | 中断触发边沿 |
| pull | emb_gpio_pull_t | 上下拉 |
| *chip_name | char | gpiod模式下的芯片名称（如"gpiochip0"） |
| line_offset | uint32_t | gpiod模式下的线偏移 |

### hal/gpio 函数

#### emb_gpio_open

**说明**：
打开GPIO设备

**函数原型**:

```c
emb_gpio_handle_t * emb_gpio_open(uint32_t gpio_num, const emb_gpio_config_t * config);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| gpio_num | uint32_t | GPIO编号（传统模式）或线偏移（gpiod模式需配合config） |
| config | const emb_gpio_config_t * | 配置参数（NULL使用默认配置） |

**返回值**:

| 类型 | 说明 |
|------|------|
| emb_gpio_handle_t * | GPIO句柄，失败返回NULL |

#### emb_gpio_close

**说明**：
关闭GPIO设备

**函数原型**:

```c
void emb_gpio_close(emb_gpio_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_gpio_set_direction

**说明**：
设置GPIO方向

**函数原型**:

```c
int emb_gpio_set_direction(emb_gpio_handle_t * handle, emb_gpio_direction_t direction);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |
| direction | emb_gpio_direction_t | 方向 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_gpio_get_direction

**说明**：
获取GPIO方向

**函数原型**:

```c
int emb_gpio_get_direction(emb_gpio_handle_t * handle, emb_gpio_direction_t * direction);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |
| direction | emb_gpio_direction_t * | 返回的方向 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_gpio_set_value

**说明**：
设置GPIO电平

**函数原型**:

```c
int emb_gpio_set_value(emb_gpio_handle_t * handle, emb_gpio_value_t value);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |
| value | emb_gpio_value_t | 电平值 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_gpio_get_value

**说明**：
获取GPIO电平

**函数原型**:

```c
int emb_gpio_get_value(emb_gpio_handle_t * handle, emb_gpio_value_t * value);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |
| value | emb_gpio_value_t * | 返回的电平值 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_gpio_toggle

**说明**：
切换GPIO电平

**函数原型**:

```c
int emb_gpio_toggle(emb_gpio_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_gpio_set_edge

**说明**：
设置GPIO中断触发边沿

**函数原型**:

```c
int emb_gpio_set_edge(emb_gpio_handle_t * handle, emb_gpio_edge_t edge);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |
| edge | emb_gpio_edge_t | 触发边沿 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_gpio_get_edge

**说明**：
获取GPIO中断触发边沿

**函数原型**:

```c
int emb_gpio_get_edge(emb_gpio_handle_t * handle, emb_gpio_edge_t * edge);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |
| edge | emb_gpio_edge_t * | 返回的触发边沿 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_gpio_wait_for_interrupt

**说明**：
等待GPIO中断

**函数原型**:

```c
int emb_gpio_wait_for_interrupt(emb_gpio_handle_t * handle, int timeout_ms);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |
| timeout_ms | int | 超时时间（毫秒，0表示无限等待） |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，超时返回-1，错误返回-2 |

#### emb_gpio_set_pull

**说明**：
设置GPIO上下拉

**函数原型**:

```c
int emb_gpio_set_pull(emb_gpio_handle_t * handle, emb_gpio_pull_t pull);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |
| pull | emb_gpio_pull_t | 上下拉 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_gpio_get_pull

**说明**：
获取GPIO上下拉

**函数原型**:

```c
int emb_gpio_get_pull(emb_gpio_handle_t * handle, emb_gpio_pull_t * pull);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |
| pull | emb_gpio_pull_t * | 返回的上下拉 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_gpio_get_fd

**说明**：
获取文件描述符（用于select/poll等多路复用）

**函数原型**:

```c
int emb_gpio_get_fd(emb_gpio_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 文件描述符，无效返回-1 |

#### emb_gpio_set_mode

**说明**：
设置GPIO模式

**函数原型**:

```c
int emb_gpio_set_mode(emb_gpio_handle_t * handle, emb_gpio_mode_t mode);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |
| mode | emb_gpio_mode_t | 操作模式 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_gpio_get_mode

**说明**：
获取GPIO模式

**函数原型**:

```c
int emb_gpio_get_mode(emb_gpio_handle_t * handle, emb_gpio_mode_t * mode);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |
| mode | emb_gpio_mode_t * | 返回的操作模式 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_gpio_get_last_error

**说明**：
获取最后错误码

**函数原型**:

```c
int emb_gpio_get_last_error(emb_gpio_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 错误码 |

#### emb_gpio_strerror

**说明**：
获取错误信息

**函数原型**:

```c
const char * emb_gpio_strerror(int err_code);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| err_code | int | 错误码 |

**返回值**:

| 类型 | 说明 |
|------|------|
| const char * | 错误描述字符串 |

#### emb_gpio_clear_error

**说明**：
清空错误状态

**函数原型**:

```c
void emb_gpio_clear_error(emb_gpio_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_gpio_handle_t * | GPIO句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

---

## hal/iic

**文件**: `./inc/hal/iic.h`

---

### hal/iic 文件信息

| 类型     | 内容                                                         |
| -------- | ------------------------------------------------------------ |
| 文件名   | iic.h                                          |
| 简介     | I2C硬件接口头文件                                         |
| 作者     | yh.jia <cdend99@uni-trend.com.cn>                                        |
| 版权     | (C) 2026 Uni-trend Technology (China) Co., Ltd.                                     |
| 修订日志 | 2026-06-02：初始版本，实现I2C硬件接口的配置和操作功能 |

### hal/iic 枚举类型

#### emb_iic_mode_t

**说明：**
I2C操作模式

**成员：**

| 枚举值 | 数值 | 说明 |
|--------|------|------|
| EMB_IIC_MODE_STANDARD | 0 | 标准模式（100Kbps） |
| EMB_IIC_MODE_FAST | 1 | 快速模式（400Kbps） |
| EMB_IIC_MODE_FAST_PLUS | 2 | 快速模式+（1Mbps） |

### hal/iic 结构体

#### emb_iic_config_t

**说明：**
I2C配置结构体

**成员：**

| 成员 | 类型 | 说明 |
|------|------|------|
| mode | emb_iic_mode_t | 操作模式 |
| slave_addr | uint16_t | 从设备地址（7位或10位） |
| ten_bit_addr | bool | 是否使用10位地址 |
| timeout_ms | uint32_t | 操作超时时间（毫秒） |

### hal/iic 函数

#### emb_iic_open

**说明**：
打开I2C设备

**函数原型**:

```c
emb_iic_handle_t * emb_iic_open(const char * device_path, const emb_iic_config_t * config);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| device_path | const char * | I2C设备路径（如"/dev/i2c-1"） |
| config | const emb_iic_config_t * | 配置参数（NULL使用默认配置） |

**返回值**:

| 类型 | 说明 |
|------|------|
| emb_iic_handle_t * | I2C句柄，失败返回NULL |

#### emb_iic_close

**说明**：
关闭I2C设备

**函数原型**:

```c
void emb_iic_close(emb_iic_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_iic_handle_t * | I2C句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| void | none |

#### emb_iic_set_slave_addr

**说明**：
设置从设备地址

**函数原型**:

```c
int emb_iic_set_slave_addr(emb_iic_handle_t * handle, uint16_t slave_addr);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_iic_handle_t * | I2C句柄 |
| slave_addr | uint16_t | 从设备地址 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_iic_get_slave_addr

**说明**：
获取从设备地址

**函数原型**:

```c
int emb_iic_get_slave_addr(emb_iic_handle_t * handle, uint16_t * slave_addr);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_iic_handle_t * | I2C句柄 |
| slave_addr | uint16_t * | 返回的从设备地址 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_iic_set_mode

**说明**：
设置I2C模式

**函数原型**:

```c
int emb_iic_set_mode(emb_iic_handle_t * handle, emb_iic_mode_t mode);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_iic_handle_t * | I2C句柄 |
| mode | emb_iic_mode_t | 操作模式 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_iic_get_mode

**说明**：
获取I2C模式

**函数原型**:

```c
int emb_iic_get_mode(emb_iic_handle_t * handle, emb_iic_mode_t * mode);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_iic_handle_t * | I2C句柄 |
| mode | emb_iic_mode_t * | 返回的操作模式 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回0，失败返回-1 |

#### emb_iic_write

**说明**：
写入数据到I2C设备

**函数原型**:

```c
int emb_iic_write( handle,  reg_addr,  reg_addr_len,  data,  size);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle |  | I2C句柄 |
| reg_addr |  | 寄存器地址（如果设备无寄存器则为NULL） |
| reg_addr_len |  | 寄存器地址长度（字节数，0表示无寄存器地址） |
| data |  | 要写入的数据 |
| size |  | 数据长度 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回写入的字节数，失败返回-1 |

#### emb_iic_read

**说明**：
从I2C设备读取数据

**函数原型**:

```c
int emb_iic_read( handle,  reg_addr,  reg_addr_len,  buffer,  size);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle |  | I2C句柄 |
| reg_addr |  | 寄存器地址（如果设备无寄存器则为NULL） |
| reg_addr_len |  | 寄存器地址长度（字节数，0表示无寄存器地址） |
| buffer |  | 接收数据的缓冲区 |
| size |  | 要读取的字节数 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回读取的字节数，失败返回-1 |

#### emb_iic_write_read

**说明**：
写入并读取数据（repeated start）

**函数原型**:

```c
int emb_iic_write_read( handle,  reg_addr,  reg_addr_len,  buffer,  size);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle |  | I2C句柄 |
| reg_addr |  | 寄存器地址 |
| reg_addr_len |  | 寄存器地址长度 |
| buffer |  | 接收数据的缓冲区 |
| size |  | 要读取的字节数 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 成功返回读取的字节数，失败返回-1 |

#### emb_iic_scan

**说明**：
扫描I2C总线上的设备

**函数原型**:

```c
int emb_iic_scan(emb_iic_handle_t * handle, uint16_t * addresses, size_t max_count);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_iic_handle_t * | I2C句柄 |
| addresses | uint16_t * | 存储发现地址的数组（需要足够大的空间） |
| max_count | size_t | 数组最大容量 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 发现的设备数量，失败返回-1 |

#### emb_iic_probe

**说明**：
检测指定地址的设备是否存在

**函数原型**:

```c
bool emb_iic_probe(emb_iic_handle_t * handle, uint16_t slave_addr);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_iic_handle_t * | I2C句柄 |
| slave_addr | uint16_t | 要检测的从设备地址 |

**返回值**:

| 类型 | 说明 |
|------|------|
| bool | 设备存在返回true，不存在返回false |

#### emb_iic_get_fd

**说明**：
获取文件描述符（用于多路复用）

**函数原型**:

```c
int emb_iic_get_fd(emb_iic_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_iic_handle_t * | I2C句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 文件描述符，无效返回-1 |

#### emb_iic_get_last_error

**说明**：
获取最后错误码

**函数原型**:

```c
int emb_iic_get_last_error(emb_iic_handle_t * handle);
```

**参数**:

| 参数名 | 类型 | 说明 |
|--------|------|------|
| handle | emb_iic_handle_t * | I2C句柄 |

**返回值**:

| 类型 | 说明 |
|------|------|
| int | 错误码 |

---

