#include "utils/fifo.h"
#include "utils/logger.h"

#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/select.h>

/* 日志标签 */
#define FIFO_LOG_TAG "FIFO"

/* 命名管道句柄内部结构 */
typedef struct emb_fifo_handle_s {
    int fd;                     /* 文件描述符 */
    char path[256];             /* 管道路径 */
    bool blocking;              /* 是否阻塞模式 */
    int last_error;             /* 最后错误码 */
    bool is_open;               /* 是否打开 */
} emb_fifo_handle_t;

/* 等待数据可读，返回：1=可读，0=超时，-1=错误 */
static int _wait_for_data(int fd, int timeout_ms)
{
    fd_set fds;
    struct timeval tv;
    struct timeval *tvp = NULL;

    FD_ZERO(&fds);
    FD_SET(fd, &fds);

    if (timeout_ms > 0) {
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;
        tvp = &tv;
    } else if (timeout_ms == 0) {
        /* 无限等待 */
        tvp = NULL;
    } else {
        /* 立即返回 */
        tv.tv_sec = 0;
        tv.tv_usec = 0;
        tvp = &tv;
    }

    return select(fd + 1, &fds, NULL, NULL, tvp);
}

/* ========== 公共API实现 ========== */

int emb_fifo_create(const char *path, mode_t permissions)
{
    struct stat st;

    if (!path) {
        LOG_ERROR(FIFO_LOG_TAG, "Path is NULL");
        return -1;
    }

    /* 已存在则返回1 */
    if (stat(path, &st) == 0) {
        if (S_ISFIFO(st.st_mode)) {
            LOG_INFO(FIFO_LOG_TAG, "FIFO already exists: %s", path);
            return 1;
        }
        LOG_ERROR(FIFO_LOG_TAG, "Path exists but is not a FIFO: %s", path);
        return -1;
    }

    if (mkfifo(path, permissions) < 0) {
        LOG_ERROR(FIFO_LOG_TAG, "Failed to create FIFO %s: %s", path, strerror(errno));
        return -1;
    }

    LOG_INFO(FIFO_LOG_TAG, "FIFO created: %s (permissions: 0%o)", path, (unsigned int)permissions);
    return 0;
}

int emb_fifo_remove(const char *path)
{
    if (!path) {
        LOG_ERROR(FIFO_LOG_TAG, "Path is NULL");
        return -1;
    }

    if (unlink(path) < 0) {
        if (errno == ENOENT) {
            LOG_WARN(FIFO_LOG_TAG, "FIFO does not exist: %s", path);
            return 0;
        }
        LOG_ERROR(FIFO_LOG_TAG, "Failed to remove FIFO %s: %s", path, strerror(errno));
        return -1;
    }

    LOG_INFO(FIFO_LOG_TAG, "FIFO removed: %s", path);
    return 0;
}

emb_fifo_handle_t *emb_fifo_open(const char *path, emb_fifo_open_mode_t mode,
                                 const emb_fifo_config_t *config)
{
    emb_fifo_config_t cfg = EMB_FIFO_CONFIG_DEFAULT;
    emb_fifo_handle_t *handle;
    int flags;
    int fd;

    if (!path) {
        LOG_ERROR(FIFO_LOG_TAG, "Path is NULL");
        return NULL;
    }
    if (config) {
        cfg = *config;
    }

    /* 确保FIFO存在（不存在则自动创建） */
    if (emb_fifo_create(path, cfg.permissions) < 0) {
        return NULL;
    }

    switch (mode) {
        case EMB_FIFO_MODE_READ:       flags = O_RDONLY; break;
        case EMB_FIFO_MODE_WRITE:      flags = O_WRONLY; break;
        case EMB_FIFO_MODE_READ_WRITE: flags = O_RDWR;   break;
        default:
            LOG_ERROR(FIFO_LOG_TAG, "Invalid open mode: %d", mode);
            return NULL;
    }
    if (!cfg.blocking) {
        flags |= O_NONBLOCK;
    }

    /* 阻塞模式下：只读open等写端打开，只写open等读端打开 */
    fd = open(path, flags);
    if (fd < 0) {
        LOG_ERROR(FIFO_LOG_TAG, "Failed to open FIFO %s: %s", path, strerror(errno));
        return NULL;
    }

    handle = (emb_fifo_handle_t *)calloc(1, sizeof(emb_fifo_handle_t));
    if (!handle) {
        LOG_ERROR(FIFO_LOG_TAG, "Failed to allocate FIFO handle");
        close(fd);
        return NULL;
    }
    strncpy(handle->path, path, sizeof(handle->path) - 1);
    handle->path[sizeof(handle->path) - 1] = '\0';
    handle->fd = fd;
    handle->blocking = cfg.blocking;
    handle->is_open = true;

    LOG_INFO(FIFO_LOG_TAG, "FIFO opened: %s (mode: %d, blocking: %d)",
             path, mode, cfg.blocking ? 1 : 0);
    return handle;
}

void emb_fifo_close(emb_fifo_handle_t *handle)
{
    if (!handle) {
        return;
    }

    if (handle->is_open) {
        close(handle->fd);
        handle->is_open = false;
        LOG_INFO(FIFO_LOG_TAG, "FIFO closed: %s", handle->path);
    }

    free(handle);
}

/* ========== 数据读写 ========== */

int emb_fifo_write(emb_fifo_handle_t *handle, const uint8_t *data, size_t size)
{
    ssize_t written;

    if (!handle || !handle->is_open || (!data && size > 0)) {
        LOG_ERROR(FIFO_LOG_TAG, "Invalid handle or parameters");
        return -1;
    }
    if (size == 0) {
        return 0;
    }

    written = write(handle->fd, data, size);
    if (written < 0) {
        /* 对端无读端时write会收到SIGPIPE或EPIPE */
        handle->last_error = errno;
        LOG_ERROR(FIFO_LOG_TAG, "Failed to write to FIFO %s: %s",
                  handle->path, strerror(errno));
        return -1;
    }

    return (int)written;
}

int emb_fifo_write_string(emb_fifo_handle_t *handle, const char *str)
{
    if (!str) {
        LOG_ERROR(FIFO_LOG_TAG, "String is NULL");
        return -1;
    }

    return emb_fifo_write(handle, (const uint8_t *)str, strlen(str));
}

int emb_fifo_read(emb_fifo_handle_t *handle, uint8_t *buffer, size_t size, int timeout_ms)
{
    ssize_t n;

    if (!handle || !handle->is_open || !buffer || size == 0) {
        LOG_ERROR(FIFO_LOG_TAG, "Invalid handle or parameters");
        return -1;
    }

    /* 阻塞模式：先等待数据可读（0=无限，>0=超时，<0=立即） */
    if (handle->blocking) {
        int r = _wait_for_data(handle->fd, timeout_ms);
        if (r < 0) {
            handle->last_error = errno;
            return -1;
        }
        if (r == 0) {
            handle->last_error = ETIMEDOUT;
            return 0;
        }
    }

    do {
        n = read(handle->fd, buffer, size);
    } while (n < 0 && errno == EINTR);
    if (n < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return 0;   /* 非阻塞模式无数据 */
        }
        handle->last_error = errno;
        return -1;
    }

    return (int)n;
}

int emb_fifo_read_nonblock(emb_fifo_handle_t *handle, uint8_t *buffer, size_t size)
{
    /* 复用emb_fifo_read，timeout_ms=-1表示立即返回，保证不阻塞 */
    return emb_fifo_read(handle, buffer, size, -1);
}

int emb_fifo_read_line(emb_fifo_handle_t *handle, char *buffer, size_t size, int timeout_ms)
{
    size_t total = 0;

    if (!handle || !handle->is_open || !buffer || size == 0) {
        LOG_ERROR(FIFO_LOG_TAG, "Invalid handle or parameters");
        return -1;
    }

    while (total < size - 1) {
        char ch;
        int n = emb_fifo_read(handle, (uint8_t *)&ch, 1, timeout_ms);
        if (n < 0) {
            return -1;
        }
        if (n == 0) {
            break;  /* 超时或对端关闭 */
        }
        buffer[total++] = ch;
        if (ch == '\n') {
            break;
        }
    }

    buffer[total] = '\0';
    return (int)total;
}

int emb_fifo_flush(emb_fifo_handle_t *handle)
{
    uint8_t tmp[64];

    if (!handle || !handle->is_open) {
        LOG_ERROR(FIFO_LOG_TAG, "Invalid handle or FIFO not open");
        return -1;
    }

    /* 临时切到非阻塞，丢弃所有已有数据后恢复 */
    int saved = fcntl(handle->fd, F_GETFL);
    fcntl(handle->fd, F_SETFL, saved | O_NONBLOCK);
    while (read(handle->fd, tmp, sizeof(tmp)) > 0) {
        /* 丢弃数据 */
    }
    fcntl(handle->fd, F_SETFL, saved);
    return 0;
}

/* ========== 状态查询 ========== */

bool emb_fifo_is_open(emb_fifo_handle_t *handle)
{
    return (handle && handle->is_open);
}

int emb_fifo_get_fd(emb_fifo_handle_t *handle)
{
    if (!handle || !handle->is_open) {
        return -1;
    }
    return handle->fd;
}

/* ========== 错误处理 ========== */

int emb_fifo_get_last_error(emb_fifo_handle_t *handle)
{
    if (!handle) {
        return EINVAL;
    }
    return handle->last_error;
}

const char *emb_fifo_strerror(int err_code)
{
    switch (err_code) {
        case 0:
            return "No error";
        case EINVAL:
            return "Invalid argument";
        case ENOMEM:
            return "Out of memory";
        case ENOENT:
            return "No such file or directory";
        case EEXIST:
            return "File exists";
        case EACCES:
            return "Permission denied";
        case EAGAIN:
            return "Resource temporarily unavailable";
        case ETIMEDOUT:
            return "Operation timed out";
        case EPIPE:
            return "Broken pipe";
        case EBADF:
            return "Bad file descriptor";
        case ENODEV:
            return "No such device";
        default:
            return "Unknown error";
    }
}

void emb_fifo_clear_error(emb_fifo_handle_t *handle)
{
    if (handle) {
        handle->last_error = 0;
    }
}
