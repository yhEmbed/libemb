/*
 * libemb - Embedded Library
 * (C) 2025 yh.jia <cdend99@uni-trend.com.cn>
 * Linux UART Implementation
 */

 #include "hal/uart.h"
 #include "utils/logger.h"
 
 #include <stdio.h>
 #include <stdlib.h>
 #include <string.h>
 #include <fcntl.h>
 #include <unistd.h>
 #include <errno.h>
 #include <sys/ioctl.h>
 #include <sys/select.h>
 #include <sys/time.h>
 #include <termios.h>
 #include <poll.h>
 
 /* 日志标签 */
 #define UART_LOG_TAG "UART"
 
 /* 串口句柄内部结构 */
 typedef struct emb_uart_handle_s {
     int fd;                     /* 文件描述符 */
     char device_path[256];      /* 设备路径 */
     emb_uart_config_t config;   /* 当前配置 */
     int last_error;             /* 最后错误码 */
     bool is_open;               /* 是否打开 */
 } emb_uart_handle_t;
 
 /* 内部函数声明 */
 static int _set_baud_rate(int fd, emb_uart_baud_t baud_rate);
 static int _set_data_bits(int fd, emb_uart_data_bits_t data_bits);
 static int _set_stop_bits(int fd, emb_uart_stop_bits_t stop_bits);
 static int _set_parity(int fd, emb_uart_parity_t parity);
 static int _set_flow_control(int fd, emb_uart_flow_t flow_control);
 static int _apply_config(int fd, const emb_uart_config_t *config);
 static int _wait_for_data(int fd, int timeout_ms);
 
 /* ========== 公共API实现 ========== */
 
 emb_uart_handle_t *emb_uart_open(const char *device_path, const emb_uart_config_t *config)
 {
     emb_uart_handle_t *handle;
     int fd;
     
     if (!device_path) {
         LOG_ERROR(UART_LOG_TAG, "Device path is NULL");
         return NULL;
     }
     
     /* 分配句柄内存 */
     handle = (emb_uart_handle_t *)malloc(sizeof(emb_uart_handle_t));
     if (!handle) {
         LOG_ERROR(UART_LOG_TAG, "Failed to allocate UART handle");
         return NULL;
     }
     
     memset(handle, 0, sizeof(emb_uart_handle_t));
     
     /* 保存设备路径 */
     strncpy(handle->device_path, device_path, sizeof(handle->device_path) - 1);
     handle->device_path[sizeof(handle->device_path) - 1] = '\0';
     
     /* 打开串口设备 O_NONBLOCK-非阻塞模式，O_SYNC-同步（阻塞）模式 */
     fd = open(device_path, O_RDWR | O_NOCTTY | O_NONBLOCK);
     if (fd < 0) {
         LOG_ERROR(UART_LOG_TAG, "Failed to open %s: %s", 
                   device_path, strerror(errno));
         free(handle);
         return NULL;
     }
     
     /* 设置为阻塞模式 */
     int flags = fcntl(fd, F_GETFL, 0);
     if (flags < 0) {
         LOG_ERROR(UART_LOG_TAG, "Failed to get file flags: %s", strerror(errno));
         close(fd);
         free(handle);
         return NULL;
     }
     
     if (fcntl(fd, F_SETFL, flags & ~O_NONBLOCK) < 0) {
         LOG_ERROR(UART_LOG_TAG, "Failed to set blocking mode: %s", strerror(errno));
         close(fd);
         free(handle);
         return NULL;
     }
     
     /* 应用配置 */
     if (config) {
         memcpy(&handle->config, config, sizeof(emb_uart_config_t));
     } else {
         /* 使用默认配置 */
         memcpy(&handle->config, &(emb_uart_config_t)EMB_UART_CONFIG_DEFAULT, 
                sizeof(emb_uart_config_t));
     }
     
     if (_apply_config(fd, &handle->config) != 0) {
         LOG_ERROR(UART_LOG_TAG, "Failed to apply configuration to %s", device_path);
         close(fd);
         free(handle);
         return NULL;
     }
     
     handle->fd = fd;
     handle->is_open = true;
     
     LOG_INFO(UART_LOG_TAG, "UART opened: %s (fd=%d)", device_path, fd);
     
     return handle;
 }
 
 void emb_uart_close(emb_uart_handle_t *handle)
 {
     if (!handle) {
         return;
     }
     
     if (handle->is_open && handle->fd >= 0) {
         LOG_DEBUG(UART_LOG_TAG, "Closing UART: %s (fd=%d)", 
                   handle->device_path, handle->fd);
         
         /* 等待所有数据发送完成 */
         emb_uart_drain(handle, 100);
         
         close(handle->fd);
         handle->fd = -1;
         handle->is_open = false;
     }
     
     free(handle);
 }
 
 int emb_uart_read(emb_uart_handle_t *handle, uint8_t *buffer, size_t size, int timeout_ms)
 {
     ssize_t bytes_read = 0;
     ssize_t total_read = 0;
     
     if (!handle || !buffer || size == 0) {
         LOG_ERROR(UART_LOG_TAG, "Invalid parameters");
         return -1;
     }
     
     if (!handle->is_open) {
         LOG_ERROR(UART_LOG_TAG, "UART is not open");
         handle->last_error = EBADF;
         return -1;
     }

    /* 等待数据到达 */
    if (timeout_ms == 0) {
        /* 0表示无限等待 */
        if (_wait_for_data(handle->fd, -1) < 0) {
            handle->last_error = errno;
            return -1;
        }
    } else if (timeout_ms > 0) {
        /* 正数表示超时时间 */
        int ret = _wait_for_data(handle->fd, timeout_ms);
        if (ret < 0) {
            handle->last_error = (ret == -2) ? ETIMEDOUT : errno;
            return -1;
        }
    } else {
        /* 负数表示立即返回（向后兼容） */
        /* 或者你可以认为负数也是无限等待 */
        // 这里为了兼容，我们按立即返回来处理
        if (_wait_for_data(handle->fd, 0) <= 0) {
            return 0;  // 无数据
        }
    }
     
     /* 读取数据 */
     while (total_read < (ssize_t)size) {
         bytes_read = read(handle->fd, buffer + total_read, size - total_read);
         
         if (bytes_read < 0) {
             if (errno == EINTR) {
                 /* 被信号中断，继续读取 */
                 continue;
             } else if (errno == EAGAIN || errno == EWOULDBLOCK) {
                 /* 非阻塞模式，没有数据可读 */
                 break;
             } else {
                 /* 其他错误 */
                 LOG_ERROR(UART_LOG_TAG, "Read error: %s", strerror(errno));
                 handle->last_error = errno;
                 return -1;
             }
         } else if (bytes_read == 0) {
             /* 文件结束（设备断开？） */
             break;
         }
         
         total_read += bytes_read;
         /* 如果设置了超时且没有更多数据，提前返回，分段接收数据超时时间为10ms */
         if (timeout_ms >= 0 && _wait_for_data(handle->fd, 10) < 0) {
             break;
         }
     }
     
     if (total_read > 0) {
         LOG_DEBUG(UART_LOG_TAG, "Read %zd bytes from %s", total_read, handle->device_path);
     }
     
     return total_read;
 }
 
 int emb_uart_write(emb_uart_handle_t *handle, const uint8_t *data, size_t size, int timeout_ms)
 {
     ssize_t bytes_written = 0;
     ssize_t total_written = 0;
     struct timeval start_time, current_time;
     long elapsed_ms = 0;
     
     if (!handle || !data || size == 0) {
         LOG_ERROR(UART_LOG_TAG, "Invalid parameters");
         return -1;
     }
     
     if (!handle->is_open) {
         LOG_ERROR(UART_LOG_TAG, "UART is not open");
         handle->last_error = EBADF;
         return -1;
     }
     
     /* 记录开始时间（用于超时控制） */
     if (timeout_ms > 0) {
         gettimeofday(&start_time, NULL);
     }
     
     /* 写入数据 */
     while (total_written < (ssize_t)size) {
         bytes_written = write(handle->fd, data + total_written, size - total_written);
         if (bytes_written < 0) {
             if (errno == EINTR) {
                 /* 被信号中断，继续写入 */
                 continue;
             } else if (errno == EAGAIN || errno == EWOULDBLOCK) {
                 /* 非阻塞模式，需要等待可写 */
                 if (timeout_ms > 0) {
                     /* 检查是否超时 */
                     gettimeofday(&current_time, NULL);
                     elapsed_ms = (current_time.tv_sec - start_time.tv_sec) * 1000 +
                                  (current_time.tv_usec - start_time.tv_usec) / 1000;
                     
                     if (elapsed_ms >= timeout_ms) {
                         LOG_WARN(UART_LOG_TAG, "Write timeout after %ld ms", elapsed_ms);
                         handle->last_error = ETIMEDOUT;
                         break;
                     }
                     
                     /* 等待设备可写 */
                     struct pollfd pfd;
                     pfd.fd = handle->fd;
                     pfd.events = POLLOUT;
                     
                     int remaining_ms = timeout_ms - elapsed_ms;
                     int ret = poll(&pfd, 1, remaining_ms);
                     
                     if (ret == 0) {
                         /* 超时 */
                         LOG_WARN(UART_LOG_TAG, "Poll timeout");
                         handle->last_error = ETIMEDOUT;
                         break;
                     } else if (ret < 0) {
                         /* 错误 */
                         LOG_ERROR(UART_LOG_TAG, "Poll error: %s", strerror(errno));
                         handle->last_error = errno;
                         break;
                     }
                     
                     continue;
                 } else {
                     /* 无限等待，继续尝试 */
                     continue;
                 }
             } else {
                 /* 其他错误 */
                 LOG_ERROR(UART_LOG_TAG, "Write error: %s", strerror(errno));
                 handle->last_error = errno;
                 return -1;
             }
         }
         
         total_written += bytes_written;
         
         /* 检查超时 */
         if (timeout_ms > 0) {
             gettimeofday(&current_time, NULL);
             elapsed_ms = (current_time.tv_sec - start_time.tv_sec) * 1000 +
                          (current_time.tv_usec - start_time.tv_usec) / 1000;
             
             if (elapsed_ms >= timeout_ms) {
                 LOG_WARN(UART_LOG_TAG, "Write timeout after %ld ms", elapsed_ms);
                 handle->last_error = ETIMEDOUT;
                 break;
             }
         }
     }
     
     if (total_written > 0) {
         LOG_DEBUG(UART_LOG_TAG, "Wrote %zd bytes to %s", total_written, handle->device_path);
     }
     
     return total_written;
 }
 

int emb_uart_read_nonblock(emb_uart_handle_t *handle, uint8_t *buffer, size_t size)
{
    if (!handle || !buffer || size == 0) {
        return -1;
    }
    
    if (!handle->is_open) {
        handle->last_error = EBADF;
        return -1;
    }
    
    /* 检查是否有数据可读（非阻塞） */
    if (_wait_for_data(handle->fd, 0) <= 0) {
        return 0;  // 无数据
    }
    
    /* 读取数据 */
    ssize_t bytes_read = read(handle->fd, buffer, size);
    
    if (bytes_read < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return 0;  // 无数据（理论上不会发生，因为上面检查过了）
        }
        handle->last_error = errno;
        return -1;
    }
    
    return bytes_read;
}

 int emb_uart_read_line(emb_uart_handle_t *handle, char *buffer, size_t size, int timeout_ms)
 {
     size_t pos = 0;
     char ch;
     int ret;
     struct timeval start_time, current_time;
     long elapsed_ms = 0;
     
     if (!handle || !buffer || size < 2) {
         return -1;
     }
     
     if (timeout_ms > 0) {
         gettimeofday(&start_time, NULL);
     }
     
     while (pos < size - 1) {
         /* 读取一个字符 */
         ret = emb_uart_read(handle, (uint8_t *)&ch, 1, 0);
         
         if (ret == 1) {
             buffer[pos++] = ch;
             
             /* 检查是否遇到换行符 */
             if (ch == '\n' || ch == '\r') {
                 /* 如果是\r\n，继续读取\n */
                 if (ch == '\r') {
                     ret = emb_uart_read(handle, (uint8_t *)&ch, 1, 10);
                     if (ret == 1 && ch == '\n') {
                         if (pos < size - 1) {
                             buffer[pos++] = ch;
                         }
                     }
                 }
                 break;
             }
         } else if (ret == 0) {
             /* 没有数据，等待一段时间 */
             if (timeout_ms > 0) {
                 gettimeofday(&current_time, NULL);
                 elapsed_ms = (current_time.tv_sec - start_time.tv_sec) * 1000 +
                              (current_time.tv_usec - start_time.tv_usec) / 1000;
                 
                 if (elapsed_ms >= timeout_ms) {
                     /* 超时 */
                     handle->last_error = ETIMEDOUT;
                     break;
                 }
                 
                 usleep(10000);  /* 等待10ms */
             } else {
                 /* 无限等待 */
                 usleep(10000);
             }
         } else {
             /* 读取错误 */
             break;
         }
     }
     
     buffer[pos] = '\0';
     return pos;
 }
 
 int emb_uart_write_string(emb_uart_handle_t *handle, const char *str, int timeout_ms)
 {
     if (!handle || !str) {
         return -1;
     }
     
     return emb_uart_write(handle, (const uint8_t *)str, strlen(str), timeout_ms);
 }
 
 /* ========== 设备控制 ========== */
 
 int emb_uart_flush_input(emb_uart_handle_t *handle)
 {
     if (!handle || !handle->is_open) {
         return -1;
     }
     
     if (tcflush(handle->fd, TCIFLUSH) < 0) {
         LOG_ERROR(UART_LOG_TAG, "Failed to flush input: %s", strerror(errno));
         handle->last_error = errno;
         return -1;
     }
     
     LOG_DEBUG(UART_LOG_TAG, "Input buffer flushed");
     return 0;
 }
 
 int emb_uart_flush_output(emb_uart_handle_t *handle)
 {
     if (!handle || !handle->is_open) {
         return -1;
     }
     
     if (tcflush(handle->fd, TCOFLUSH) < 0) {
         LOG_ERROR(UART_LOG_TAG, "Failed to flush output: %s", strerror(errno));
         handle->last_error = errno;
         return -1;
     }
     
     LOG_DEBUG(UART_LOG_TAG, "Output buffer flushed");
     return 0;
 }
 
 int emb_uart_drain(emb_uart_handle_t *handle, int timeout_ms)
 {
     if (!handle || !handle->is_open) {
         return -1;
     }
     
     struct timeval start_time, current_time;
     long elapsed_ms = 0;
     
     if (timeout_ms > 0) {
         gettimeofday(&start_time, NULL);
     }
     
     while (1) {
         if (tcdrain(handle->fd) == 0) {
             return 0;
         }
         
         if (errno == EINTR) {
             /* 被信号中断，继续尝试 */
             continue;
         }
         
         if (errno == EAGAIN || errno == EWOULDBLOCK) {
             /* 需要等待 */
             if (timeout_ms > 0) {
                 gettimeofday(&current_time, NULL);
                 elapsed_ms = (current_time.tv_sec - start_time.tv_sec) * 1000 +
                              (current_time.tv_usec - start_time.tv_usec) / 1000;
                 
                 if (elapsed_ms >= timeout_ms) {
                     LOG_WARN(UART_LOG_TAG, "Drain timeout after %ld ms", elapsed_ms);
                     handle->last_error = ETIMEDOUT;
                     return -1;
                 }
                 
                 usleep(10000);  /* 等待10ms */
             } else {
                 /* 无限等待 */
                 usleep(10000);
             }
         } else {
             /* 其他错误 */
             LOG_ERROR(UART_LOG_TAG, "Drain error: %s", strerror(errno));
             handle->last_error = errno;
             return -1;
         }
     }
 }
 
 int emb_uart_set_config(emb_uart_handle_t *handle, const emb_uart_config_t *config)
 {
     if (!handle || !config || !handle->is_open) {
         return -1;
     }
     
     if (_apply_config(handle->fd, config) != 0) {
         LOG_ERROR(UART_LOG_TAG, "Failed to set configuration");
         return -1;
     }
     
     memcpy(&handle->config, config, sizeof(emb_uart_config_t));
     LOG_INFO(UART_LOG_TAG, "UART configuration updated");
     
     return 0;
 }
 
 int emb_uart_get_config(emb_uart_handle_t *handle, emb_uart_config_t *config)
 {
     if (!handle || !config || !handle->is_open) {
         return -1;
     }
     
     memcpy(config, &handle->config, sizeof(emb_uart_config_t));
     return 0;
 }
 
 /* ========== 状态查询 ========== */
 
 int emb_uart_get_bytes_available(emb_uart_handle_t *handle)
 {
     int bytes_available = 0;
     
     if (!handle || !handle->is_open) {
         return -1;
     }
     
     if (ioctl(handle->fd, FIONREAD, &bytes_available) < 0) {
         LOG_ERROR(UART_LOG_TAG, "Failed to get available bytes: %s", strerror(errno));
         handle->last_error = errno;
         return -1;
     }
     
     return bytes_available;
 }
 
 bool emb_uart_is_open(emb_uart_handle_t *handle)
 {
     return handle && handle->is_open;
 }
 
 int emb_uart_get_fd(emb_uart_handle_t *handle)
 {
     if (!handle || !handle->is_open) {
         return -1;
     }
     
     return handle->fd;
 }
 
 /* ========== 错误处理 ========== */
 
 int emb_uart_get_last_error(emb_uart_handle_t *handle)
 {
     return handle ? handle->last_error : -1;
 }
 
 const char *emb_uart_strerror(int err_code)
 {
     switch (err_code) {
         case 0: return "Success";
         case EBADF: return "Bad file descriptor";
         case EACCES: return "Permission denied";
         case ENOENT: return "No such device";
         case EINVAL: return "Invalid argument";
         case ENOMEM: return "Out of memory";
         case ETIMEDOUT: return "Operation timed out";
         case EAGAIN: return "Resource temporarily unavailable";
         case EIO: return "Input/output error";
         default: return strerror(err_code);
     }
 }
 
 void emb_uart_clear_error(emb_uart_handle_t *handle)
 {
     if (handle) {
         handle->last_error = 0;
     }
 }
 
 /* ========== 高级功能 ========== */
 
 int emb_uart_set_dtr(emb_uart_handle_t *handle, bool state)
 {
     int status;
     
     if (!handle || !handle->is_open) {
         return -1;
     }
     
     if (ioctl(handle->fd, TIOCMGET, &status) < 0) {
         LOG_ERROR(UART_LOG_TAG, "Failed to get modem status: %s", strerror(errno));
         return -1;
     }
     
     if (state) {
         status |= TIOCM_DTR;
     } else {
         status &= ~TIOCM_DTR;
     }
     
     if (ioctl(handle->fd, TIOCMSET, &status) < 0) {
         LOG_ERROR(UART_LOG_TAG, "Failed to set DTR: %s", strerror(errno));
         return -1;
     }
     
     return 0;
 }
 
 int emb_uart_set_rts(emb_uart_handle_t *handle, bool state)
 {
     int status;
     
     if (!handle || !handle->is_open) {
         return -1;
     }
     
     if (ioctl(handle->fd, TIOCMGET, &status) < 0) {
         LOG_ERROR(UART_LOG_TAG, "Failed to get modem status: %s", strerror(errno));
         return -1;
     }
     
     if (state) {
         status |= TIOCM_RTS;
     } else {
         status &= ~TIOCM_RTS;
     }
     
     if (ioctl(handle->fd, TIOCMSET, &status) < 0) {
         LOG_ERROR(UART_LOG_TAG, "Failed to set RTS: %s", strerror(errno));
         return -1;
     }
     
     return 0;
 }
 
 bool emb_uart_get_cts(emb_uart_handle_t *handle)
 {
     int status;
     
     if (!handle || !handle->is_open) {
         return false;
     }
     
     if (ioctl(handle->fd, TIOCMGET, &status) < 0) {
         LOG_ERROR(UART_LOG_TAG, "Failed to get modem status: %s", strerror(errno));
         return false;
     }
     
     return (status & TIOCM_CTS) != 0;
 }
 
 bool emb_uart_get_dsr(emb_uart_handle_t *handle)
 {
     int status;
     
     if (!handle || !handle->is_open) {
         return false;
     }
     
     if (ioctl(handle->fd, TIOCMGET, &status) < 0) {
         LOG_ERROR(UART_LOG_TAG, "Failed to get modem status: %s", strerror(errno));
         return false;
     }
     
     return (status & TIOCM_DSR) != 0;
 }
 
 static int _apply_config(int fd, const emb_uart_config_t *config)
{
    struct termios options;
    
    if (tcgetattr(fd, &options) < 0) {
        LOG_ERROR(UART_LOG_TAG, "Failed to get terminal attributes: %s", strerror(errno));
        return -1;
    }
    
    /* 完全清空并设置原始模式 */
    // 使用cfmakeraw（标准方法，更安全）
    cfmakeraw(&options);
    
    /* 设置波特率 */
    speed_t speed = B115200;  // 默认值
    
    switch (config->baud_rate) {
        case EMB_UART_BAUD_9600:    speed = B9600; break;
        case EMB_UART_BAUD_19200:   speed = B19200; break;
        case EMB_UART_BAUD_38400:   speed = B38400; break;
        case EMB_UART_BAUD_57600:   speed = B57600; break;
        case EMB_UART_BAUD_115200:  speed = B115200; break;
        case EMB_UART_BAUD_230400:  speed = B230400; break;
        case EMB_UART_BAUD_460800:  speed = B460800; break;
        case EMB_UART_BAUD_921600:  speed = B921600; break;
    }
    
    cfsetispeed(&options, speed);
    cfsetospeed(&options, speed);
    
    /* 设置数据位、停止位、校验位 */
    
    // 数据位
    options.c_cflag &= ~CSIZE;
    switch (config->data_bits) {
        case EMB_UART_DATA_5: options.c_cflag |= CS5; break;
        case EMB_UART_DATA_6: options.c_cflag |= CS6; break;
        case EMB_UART_DATA_7: options.c_cflag |= CS7; break;
        case EMB_UART_DATA_8: 
        default:              options.c_cflag |= CS8; break;
    }
    
    // 停止位
    if (config->stop_bits == EMB_UART_STOP_2) {
        options.c_cflag |= CSTOPB;
    } else {
        options.c_cflag &= ~CSTOPB;
    }
    
    // 校验位
    options.c_cflag &= ~PARENB;
    if (config->parity != EMB_UART_PARITY_NONE) {
        options.c_cflag |= PARENB;
        if (config->parity == EMB_UART_PARITY_ODD) {
            options.c_cflag |= PARODD;
        }
        // 偶数校验时，PARENB已设置，PARODD已清除
    }
    
    /* 设置流控制 */
    options.c_cflag &= ~CRTSCTS;
    options.c_iflag &= ~(IXON | IXOFF | IXANY);
    
    if (config->flow_control == EMB_UART_FLOW_HARDWARE) {
        options.c_cflag |= CRTSCTS;
    } else if (config->flow_control == EMB_UART_FLOW_SOFTWARE) {
        options.c_iflag |= (IXON | IXOFF | IXANY);
    }
    
    /* 设置必要的控制标志 */
    options.c_cflag |= (CLOCAL | CREAD);  // 必须设置！
    
    /* 设置本地模式标志 */
    // 原始模式下，这些都应该为0
    options.c_lflag = 0;
    
    // 输入输出标志也应该为0（原始模式）
    options.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP
                        | INLCR | IGNCR | ICRNL | IXON);
    options.c_oflag = 0;  // 无输出处理
    
    /* 设置超时/非规范模式 */
    if (config->use_canonical) {
        options.c_lflag |= ICANON;
    } else {
        options.c_lflag &= ~ICANON;
        options.c_cc[VMIN] = config->vmin;
        options.c_cc[VTIME] = config->vtime;
    }
    
    /* 应用设置 */
    
    // 先刷新缓冲区
    tcflush(fd, TCIOFLUSH);
    
    // 应用新设置
    if (tcsetattr(fd, TCSANOW, &options) < 0) {
        LOG_ERROR(UART_LOG_TAG, "Failed to set terminal attributes: %s", strerror(errno));
        return -1;
    }
    
    // 再次刷新，确保设置生效
    tcflush(fd, TCIOFLUSH);
    
    LOG_DEBUG(UART_LOG_TAG, "UART configured: %d baud, %d data bits, %s parity",
              config->baud_rate, config->data_bits,
              config->parity == EMB_UART_PARITY_NONE ? "no" : 
              config->parity == EMB_UART_PARITY_ODD ? "odd" : "even");
    
    return 0;
}
 
 static int _wait_for_data(int fd, int timeout_ms)
 {
     struct timeval tv;
     fd_set read_fds;
     int ret;
     
     FD_ZERO(&read_fds);
     FD_SET(fd, &read_fds);
     
     if (timeout_ms >= 0) {
         tv.tv_sec = timeout_ms / 1000;
         tv.tv_usec = (timeout_ms % 1000) * 1000;
         ret = select(fd + 1, &read_fds, NULL, NULL, &tv);
     } else {
         ret = select(fd + 1, &read_fds, NULL, NULL, NULL);
     }
     
     if (ret < 0) {
         if (errno == EINTR) {
             /* 被信号中断 */
             return -3;
         }
         return -1;
     } else if (ret == 0) {
         /* 超时 */
         return -2;
     }
     
     return 0;
 }