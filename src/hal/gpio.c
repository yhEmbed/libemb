#include "hal/gpio.h"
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
#include <poll.h>
#include <limits.h>

/* 尝试包含gpiod头文件 */
#ifdef HAVE_LIBGPIOD
#include <gpiod.h>
#endif

/* 日志标签 */
#define GPIO_LOG_TAG "GPIO"

/* GPIO句柄内部结构 */
typedef struct emb_gpio_handle_s {
    emb_gpio_mode_t mode;           /* 操作模式 */
    emb_gpio_config_t config;       /* 当前配置 */
    int last_error;                 /* 最后错误码 */
    bool is_open;                   /* 是否打开 */
    uint32_t gpio_num;              /* GPIO编号 */
    
    /* 传统模式相关 */
    int fd_legacy;                  /* 传统模式下的文件描述符 */
    char value_path[256];           /* 值文件路径 */
    char direction_path[256];       /* 方向文件路径 */
    char edge_path[256];            /* 边沿文件路径 */
    
    /* gpiod模式相关 */
#ifdef HAVE_LIBGPIOD
    struct gpiod_chip *chip;        /* gpiod芯片 */
    struct gpiod_line *line;        /* gpiod线 */
    struct gpiod_line_event event;  /* gpiod事件 */
#endif
} emb_gpio_handle_t;

/* 内部函数声明 */
static int _gpio_legacy_open(emb_gpio_handle_t *handle);
static int _gpio_legacy_close(emb_gpio_handle_t *handle);
static int _gpio_legacy_set_direction(emb_gpio_handle_t *handle, emb_gpio_direction_t direction);
static int _gpio_legacy_get_direction(emb_gpio_handle_t *handle, emb_gpio_direction_t *direction);
static int _gpio_legacy_set_value(emb_gpio_handle_t *handle, emb_gpio_value_t value);
static int _gpio_legacy_get_value(emb_gpio_handle_t *handle, emb_gpio_value_t *value);
static int _gpio_legacy_set_edge(emb_gpio_handle_t *handle, emb_gpio_edge_t edge);
static int _gpio_legacy_get_edge(emb_gpio_handle_t *handle, emb_gpio_edge_t *edge);
static int _gpio_legacy_wait_for_interrupt(emb_gpio_handle_t *handle, int timeout_ms);
static int _gpio_legacy_set_pull(emb_gpio_handle_t *handle, emb_gpio_pull_t pull);
static int _gpio_legacy_get_fd(emb_gpio_handle_t *handle);

#ifdef HAVE_LIBGPIOD
static int _gpio_gpiod_open(emb_gpio_handle_t *handle);
static int _gpio_gpiod_close(emb_gpio_handle_t *handle);
static int _gpio_gpiod_set_direction(emb_gpio_handle_t *handle, emb_gpio_direction_t direction);
static int _gpio_gpiod_get_direction(emb_gpio_handle_t *handle, emb_gpio_direction_t *direction);
static int _gpio_gpiod_set_value(emb_gpio_handle_t *handle, emb_gpio_value_t value);
static int _gpio_gpiod_get_value(emb_gpio_handle_t *handle, emb_gpio_value_t *value);
static int _gpio_gpiod_set_edge(emb_gpio_handle_t *handle, emb_gpio_edge_t edge);
static int _gpio_gpiod_get_edge(emb_gpio_handle_t *handle, emb_gpio_edge_t *edge);
static int _gpio_gpiod_wait_for_interrupt(emb_gpio_handle_t *handle, int timeout_ms);
static int _gpio_gpiod_set_pull(emb_gpio_handle_t *handle, emb_gpio_pull_t pull);
static int _gpio_gpiod_get_fd(emb_gpio_handle_t *handle);
#endif

static const char *const _gpio_edge_str[] = {
    "none",
    "rising",
    "falling",
    "both"
};

static const char *const _gpio_direction_str[] = {
    "in",
    "out",
    "out",
    "out"
};

static const char *const _gpio_pull_str[] = {
    "none",
    "pullup",
    "pulldown"
};

/* ========== 公共API实现 ========== */

emb_gpio_handle_t *emb_gpio_open(uint32_t gpio_num, const emb_gpio_config_t *config)
{
    emb_gpio_handle_t *handle;
    int ret = 0;
    
    if (gpio_num >= UINT_MAX) {
        LOG_ERROR(GPIO_LOG_TAG, "Invalid GPIO number");
        return NULL;
    }
    
    /* 分配句柄内存 */
    handle = (emb_gpio_handle_t *)malloc(sizeof(emb_gpio_handle_t));
    if (!handle) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to allocate GPIO handle");
        return NULL;
    }
    
    memset(handle, 0, sizeof(emb_gpio_handle_t));
    
    /* 应用配置 */
    if (config) {
        memcpy(&handle->config, config, sizeof(emb_gpio_config_t));
    } else {
        /* 使用默认配置 */
        memcpy(&handle->config, &(emb_gpio_config_t)EMB_GPIO_CONFIG_DEFAULT, 
               sizeof(emb_gpio_config_t));
    }
    
    handle->gpio_num = gpio_num;
    handle->is_open = false;
    handle->fd_legacy = -1;
#ifdef HAVE_LIBGPIOD
    handle->chip = NULL;
    handle->line = NULL;
#endif
    
    /* 根据模式打开GPIO */
    switch (handle->config.mode) {
        case EMB_GPIO_MODE_LEGACY:
            ret = _gpio_legacy_open(handle);
            break;
        
        case EMB_GPIO_MODE_GPIOD:
#ifdef HAVE_LIBGPIOD
            ret = _gpio_gpiod_open(handle);
#else
            LOG_ERROR(GPIO_LOG_TAG, "gpiod mode not supported, libgpiod not available");
            ret = -1;
#endif
            break;
        
        default:
            LOG_ERROR(GPIO_LOG_TAG, "Invalid GPIO mode");
            ret = -1;
            break;
    }
    
    if (ret != 0) {
        free(handle);
        return NULL;
    }
    
    handle->is_open = true;
    LOG_INFO(GPIO_LOG_TAG, "GPIO opened: %u, mode: %s", 
             gpio_num, handle->config.mode == EMB_GPIO_MODE_LEGACY ? "legacy" : "gpiod");
    
    return handle;
}

void emb_gpio_close(emb_gpio_handle_t *handle)
{
    if (!handle) {
        return;
    }
    
    if (handle->is_open) {
        LOG_DEBUG(GPIO_LOG_TAG, "Closing GPIO: %u, mode: %s", 
                  handle->gpio_num, handle->config.mode == EMB_GPIO_MODE_LEGACY ? "legacy" : "gpiod");
        
        /* 根据模式关闭GPIO */
        switch (handle->config.mode) {
            case EMB_GPIO_MODE_LEGACY:
                _gpio_legacy_close(handle);
                break;
            
            case EMB_GPIO_MODE_GPIOD:
#ifdef HAVE_LIBGPIOD
                _gpio_gpiod_close(handle);
#endif
                break;
            
            default:
                break;
        }
        
        handle->is_open = false;
    }
    
    free(handle);
}

int emb_gpio_set_direction(emb_gpio_handle_t *handle, emb_gpio_direction_t direction)
{
    if (!handle || !handle->is_open) {
        LOG_ERROR(GPIO_LOG_TAG, "Invalid handle or GPIO not open");
        return -1;
    }
    
    int ret = 0;
    
    switch (handle->config.mode) {
        case EMB_GPIO_MODE_LEGACY:
            ret = _gpio_legacy_set_direction(handle, direction);
            break;
        
        case EMB_GPIO_MODE_GPIOD:
#ifdef HAVE_LIBGPIOD
            ret = _gpio_gpiod_set_direction(handle, direction);
#else
            ret = -1;
#endif
            break;
        
        default:
            ret = -1;
            break;
    }
    
    if (ret == 0) {
        handle->config.direction = direction;
    }
    
    return ret;
}

int emb_gpio_get_direction(emb_gpio_handle_t *handle, emb_gpio_direction_t *direction)
{
    if (!handle || !handle->is_open || !direction) {
        LOG_ERROR(GPIO_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    int ret = 0;
    
    switch (handle->config.mode) {
        case EMB_GPIO_MODE_LEGACY:
            ret = _gpio_legacy_get_direction(handle, direction);
            break;
        
        case EMB_GPIO_MODE_GPIOD:
#ifdef HAVE_LIBGPIOD
            ret = _gpio_gpiod_get_direction(handle, direction);
#else
            ret = -1;
#endif
            break;
        
        default:
            ret = -1;
            break;
    }
    
    return ret;
}

int emb_gpio_set_value(emb_gpio_handle_t *handle, emb_gpio_value_t value)
{
    if (!handle || !handle->is_open) {
        LOG_ERROR(GPIO_LOG_TAG, "Invalid handle or GPIO not open");
        return -1;
    }
    
    int ret = 0;
    
    switch (handle->config.mode) {
        case EMB_GPIO_MODE_LEGACY:
            ret = _gpio_legacy_set_value(handle, value);
            break;
        
        case EMB_GPIO_MODE_GPIOD:
#ifdef HAVE_LIBGPIOD
            ret = _gpio_gpiod_set_value(handle, value);
#else
            ret = -1;
#endif
            break;
        
        default:
            ret = -1;
            break;
    }
    
    return ret;
}

int emb_gpio_get_value(emb_gpio_handle_t *handle, emb_gpio_value_t *value)
{
    if (!handle || !handle->is_open || !value) {
        LOG_ERROR(GPIO_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    int ret = 0;
    
    switch (handle->config.mode) {
        case EMB_GPIO_MODE_LEGACY:
            ret = _gpio_legacy_get_value(handle, value);
            break;
        
        case EMB_GPIO_MODE_GPIOD:
#ifdef HAVE_LIBGPIOD
            ret = _gpio_gpiod_get_value(handle, value);
#else
            ret = -1;
#endif
            break;
        
        default:
            ret = -1;
            break;
    }
    
    return ret;
}

int emb_gpio_toggle(emb_gpio_handle_t *handle)
{
    if (!handle || !handle->is_open) {
        LOG_ERROR(GPIO_LOG_TAG, "Invalid handle or GPIO not open");
        return -1;
    }
    
    emb_gpio_value_t value;
    int ret = emb_gpio_get_value(handle, &value);
    if (ret != 0) {
        return ret;
    }
    
    return emb_gpio_set_value(handle, (value == EMB_GPIO_VALUE_LOW) ? EMB_GPIO_VALUE_HIGH : EMB_GPIO_VALUE_LOW);
}

int emb_gpio_set_edge(emb_gpio_handle_t *handle, emb_gpio_edge_t edge)
{
    if (!handle || !handle->is_open) {
        LOG_ERROR(GPIO_LOG_TAG, "Invalid handle or GPIO not open");
        return -1;
    }
    
    int ret = 0;
    
    switch (handle->config.mode) {
        case EMB_GPIO_MODE_LEGACY:
            ret = _gpio_legacy_set_edge(handle, edge);
            break;
        
        case EMB_GPIO_MODE_GPIOD:
#ifdef HAVE_LIBGPIOD
            ret = _gpio_gpiod_set_edge(handle, edge);
#else
            ret = -1;
#endif
            break;
        
        default:
            ret = -1;
            break;
    }
    
    if (ret == 0) {
        handle->config.edge = edge;
    }
    
    return ret;
}

int emb_gpio_get_edge(emb_gpio_handle_t *handle, emb_gpio_edge_t *edge)
{
    if (!handle || !handle->is_open || !edge) {
        LOG_ERROR(GPIO_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    int ret = 0;
    
    switch (handle->config.mode) {
        case EMB_GPIO_MODE_LEGACY:
            ret = _gpio_legacy_get_edge(handle, edge);
            break;
        
        case EMB_GPIO_MODE_GPIOD:
#ifdef HAVE_LIBGPIOD
            ret = _gpio_gpiod_get_edge(handle, edge);
#else
            ret = -1;
#endif
            break;
        
        default:
            ret = -1;
            break;
    }
    
    return ret;
}

int emb_gpio_wait_for_interrupt(emb_gpio_handle_t *handle, int timeout_ms)
{
    if (!handle || !handle->is_open) {
        LOG_ERROR(GPIO_LOG_TAG, "Invalid handle or GPIO not open");
        return -2;
    }
    
    if (handle->config.edge == EMB_GPIO_EDGE_NONE) {
        LOG_ERROR(GPIO_LOG_TAG, "Interrupt not configured");
        return -2;
    }
    
    int ret = 0;
    
    switch (handle->config.mode) {
        case EMB_GPIO_MODE_LEGACY:
            ret = _gpio_legacy_wait_for_interrupt(handle, timeout_ms);
            break;
        
        case EMB_GPIO_MODE_GPIOD:
#ifdef HAVE_LIBGPIOD
            ret = _gpio_gpiod_wait_for_interrupt(handle, timeout_ms);
#else
            ret = -2;
#endif
            break;
        
        default:
            ret = -2;
            break;
    }
    
    return ret;
}

int emb_gpio_set_pull(emb_gpio_handle_t *handle, emb_gpio_pull_t pull)
{
    if (!handle || !handle->is_open) {
        LOG_ERROR(GPIO_LOG_TAG, "Invalid handle or GPIO not open");
        return -1;
    }
    
    int ret = 0;
    
    switch (handle->config.mode) {
        case EMB_GPIO_MODE_LEGACY:
            ret = _gpio_legacy_set_pull(handle, pull);
            break;
        
        case EMB_GPIO_MODE_GPIOD:
#ifdef HAVE_LIBGPIOD
            ret = _gpio_gpiod_set_pull(handle, pull);
#else
            ret = -1;
#endif
            break;
        
        default:
            ret = -1;
            break;
    }
    
    if (ret == 0) {
        handle->config.pull = pull;
    }
    
    return ret;
}

int emb_gpio_get_pull(emb_gpio_handle_t *handle, emb_gpio_pull_t *pull)
{
    if (!handle || !handle->is_open || !pull) {
        LOG_ERROR(GPIO_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    /* 注意：大多数系统不支持读取上下拉状态 */
    *pull = handle->config.pull;
    return 0;
}

int emb_gpio_get_fd(emb_gpio_handle_t *handle)
{
    if (!handle || !handle->is_open) {
        LOG_ERROR(GPIO_LOG_TAG, "Invalid handle or GPIO not open");
        return -1;
    }
    
    int fd = -1;
    
    switch (handle->config.mode) {
        case EMB_GPIO_MODE_LEGACY:
            fd = _gpio_legacy_get_fd(handle);
            break;
        
        case EMB_GPIO_MODE_GPIOD:
#ifdef HAVE_LIBGPIOD
            fd = _gpio_gpiod_get_fd(handle);
#endif
            break;
        
        default:
            break;
    }
    
    return fd;
}

int emb_gpio_set_mode(emb_gpio_handle_t *handle, emb_gpio_mode_t mode)
{
    if (!handle || !handle->is_open) {
        LOG_ERROR(GPIO_LOG_TAG, "Invalid handle or GPIO not open");
        return -1;
    }
    
    if (handle->config.mode == mode) {
        return 0; /* 模式相同，无需切换 */
    }
    
    /* 先关闭当前模式 */
    switch (handle->config.mode) {
        case EMB_GPIO_MODE_LEGACY:
            _gpio_legacy_close(handle);
            break;
        
        case EMB_GPIO_MODE_GPIOD:
#ifdef HAVE_LIBGPIOD
            _gpio_gpiod_close(handle);
#endif
            break;
        
        default:
            break;
    }
    
    /* 切换到新模式 */
    handle->config.mode = mode;
    int ret = 0;
    
    switch (handle->config.mode) {
        case EMB_GPIO_MODE_LEGACY:
            ret = _gpio_legacy_open(handle);
            break;
        
        case EMB_GPIO_MODE_GPIOD:
#ifdef HAVE_LIBGPIOD
            ret = _gpio_gpiod_open(handle);
#else
            LOG_ERROR(GPIO_LOG_TAG, "gpiod mode not supported, libgpiod not available");
            ret = -1;
#endif
            break;
        
        default:
            ret = -1;
            break;
    }
    
    if (ret != 0) {
        handle->is_open = false;
    }
    
    return ret;
}

int emb_gpio_get_mode(emb_gpio_handle_t *handle, emb_gpio_mode_t *mode)
{
    if (!handle || !handle->is_open || !mode) {
        LOG_ERROR(GPIO_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    *mode = handle->config.mode;
    return 0;
}

int emb_gpio_get_last_error(emb_gpio_handle_t *handle)
{
    if (!handle) {
        return EINVAL;
    }
    
    return handle->last_error;
}

const char *emb_gpio_strerror(int err_code)
{
    return strerror(err_code);
}

void emb_gpio_clear_error(emb_gpio_handle_t *handle)
{
    if (handle) {
        handle->last_error = 0;
    }
}

/* ========== 传统模式内部函数实现 ========== */

static int _gpio_legacy_open(emb_gpio_handle_t *handle)
{
    int fd;
    char export_path[256];
    char unexport_path[256];
    
    /* 构建路径 */
    snprintf(export_path, sizeof(export_path), "/sys/class/gpio/export");
    snprintf(unexport_path, sizeof(unexport_path), "/sys/class/gpio/unexport");
    snprintf(handle->value_path, sizeof(handle->value_path), "/sys/class/gpio/gpio%u/value", handle->gpio_num);
    snprintf(handle->direction_path, sizeof(handle->direction_path), "/sys/class/gpio/gpio%u/direction", handle->gpio_num);
    snprintf(handle->edge_path, sizeof(handle->edge_path), "/sys/class/gpio/gpio%u/edge", handle->gpio_num);
    
    /* 检查GPIO是否已经导出 */
    if (access(handle->value_path, F_OK) != 0) {
        /* 导出GPIO */
        fd = open(export_path, O_WRONLY);
        if (fd < 0) {
            if (errno == EBUSY) {
                LOG_WARN(GPIO_LOG_TAG, "GPIO %u already exported", handle->gpio_num);
            } else {
                LOG_ERROR(GPIO_LOG_TAG, "Failed to open export file: %s", strerror(errno));
                handle->last_error = errno;
                return -1;
            }
        } else {
            char buf[16];
            snprintf(buf, sizeof(buf), "%u", handle->gpio_num);
            if (write(fd, buf, strlen(buf)) < 0) {
                LOG_ERROR(GPIO_LOG_TAG, "Failed to export GPIO %u: %s", handle->gpio_num, strerror(errno));
                handle->last_error = errno;
                close(fd);
                return -1;
            }
            close(fd);
        }
    }
    
    /* 设置方向 */
    if (_gpio_legacy_set_direction(handle, handle->config.direction) < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to set direction for GPIO %u", handle->gpio_num);
        /* 尝试取消导出 */
        fd = open(unexport_path, O_WRONLY);
        if (fd >= 0) {
            char buf[16];
            snprintf(buf, sizeof(buf), "%u", handle->gpio_num);
            write(fd, buf, strlen(buf));
            close(fd);
        }
        return -1;
    }
    
    /* 设置边沿 */
    if (_gpio_legacy_set_edge(handle, handle->config.edge) < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to set edge for GPIO %u", handle->gpio_num);
        /* 尝试取消导出 */
        fd = open(unexport_path, O_WRONLY);
        if (fd >= 0) {
            char buf[16];
            snprintf(buf, sizeof(buf), "%u", handle->gpio_num);
            write(fd, buf, strlen(buf));
            close(fd);
        }
        return -1;
    }
    
    /* 打开值文件 */
    handle->fd_legacy = open(handle->value_path, O_RDWR);
    if (handle->fd_legacy < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to open value file for GPIO %u: %s", handle->gpio_num, strerror(errno));
        handle->last_error = errno;
        /* 尝试取消导出 */
        fd = open(unexport_path, O_WRONLY);
        if (fd >= 0) {
            char buf[16];
            snprintf(buf, sizeof(buf), "%u", handle->gpio_num);
            write(fd, buf, strlen(buf));
            close(fd);
        }
        return -1;
    }
    
    return 0;
}

static int _gpio_legacy_close(emb_gpio_handle_t *handle)
{
    int fd;
    char unexport_path[256];
    
    if (handle->fd_legacy >= 0) {
        close(handle->fd_legacy);
        handle->fd_legacy = -1;
    }
    
    /* 取消导出GPIO */
    snprintf(unexport_path, sizeof(unexport_path), "/sys/class/gpio/unexport");
    fd = open(unexport_path, O_WRONLY);
    if (fd >= 0) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%u", handle->gpio_num);
        if (write(fd, buf, strlen(buf)) < 0) {
            LOG_WARN(GPIO_LOG_TAG, "Failed to unexport GPIO %u: %s", handle->gpio_num, strerror(errno));
        }
        close(fd);
    }
    
    return 0;
}

static int _gpio_legacy_set_direction(emb_gpio_handle_t *handle, emb_gpio_direction_t direction)
{
    int fd;
    
    fd = open(handle->direction_path, O_WRONLY);
    if (fd < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to open direction file for GPIO %u: %s", handle->gpio_num, strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    const char *dir_str = _gpio_direction_str[direction];
    if (write(fd, dir_str, strlen(dir_str)) < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to set direction for GPIO %u: %s", handle->gpio_num, strerror(errno));
        handle->last_error = errno;
        close(fd);
        return -1;
    }
    
    /* 如果是输出方向且需要设置初始值 */
    if (direction == EMB_GPIO_DIR_OUTPUT_HIGH || direction == EMB_GPIO_DIR_OUTPUT_LOW) {
        emb_gpio_value_t value = (direction == EMB_GPIO_DIR_OUTPUT_HIGH) ? EMB_GPIO_VALUE_HIGH : EMB_GPIO_VALUE_LOW;
        if (_gpio_legacy_set_value(handle, value) < 0) {
            LOG_WARN(GPIO_LOG_TAG, "Failed to set initial value for GPIO %u", handle->gpio_num);
        }
    }
    
    close(fd);
    return 0;
}

static int _gpio_legacy_get_direction(emb_gpio_handle_t *handle, emb_gpio_direction_t *direction)
{
    int fd;
    char buf[32];
    
    fd = open(handle->direction_path, O_RDONLY);
    if (fd < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to open direction file for GPIO %u: %s", handle->gpio_num, strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    ssize_t bytes_read = read(fd, buf, sizeof(buf) - 1);
    if (bytes_read < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to read direction for GPIO %u: %s", handle->gpio_num, strerror(errno));
        handle->last_error = errno;
        close(fd);
        return -1;
    }
    
    buf[bytes_read] = '\0';
    
    if (strncmp(buf, "in", 2) == 0) {
        *direction = EMB_GPIO_DIR_INPUT;
    } else if (strncmp(buf, "out", 3) == 0) {
        *direction = EMB_GPIO_DIR_OUTPUT;
    } else {
        LOG_ERROR(GPIO_LOG_TAG, "Unknown direction for GPIO %u: %s", handle->gpio_num, buf);
        handle->last_error = EINVAL;
        close(fd);
        return -1;
    }
    
    close(fd);
    return 0;
}

static int _gpio_legacy_set_value(emb_gpio_handle_t *handle, emb_gpio_value_t value)
{
    char val_str[2] = { '0', '\0' };
    
    if (value == EMB_GPIO_VALUE_HIGH) {
        val_str[0] = '1';
    }
    
    if (write(handle->fd_legacy, val_str, 1) < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to set value for GPIO %u: %s", handle->gpio_num, strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    return 0;
}

static int _gpio_legacy_get_value(emb_gpio_handle_t *handle, emb_gpio_value_t *value)
{
    char buf[2];
    
    /* 移动文件指针到开头 */
    if (lseek(handle->fd_legacy, 0, SEEK_SET) < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to seek value file for GPIO %u: %s", handle->gpio_num, strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    ssize_t bytes_read = read(handle->fd_legacy, buf, 1);
    if (bytes_read < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to read value for GPIO %u: %s", handle->gpio_num, strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    if (buf[0] == '1') {
        *value = EMB_GPIO_VALUE_HIGH;
    } else {
        *value = EMB_GPIO_VALUE_LOW;
    }
    
    return 0;
}

static int _gpio_legacy_set_edge(emb_gpio_handle_t *handle, emb_gpio_edge_t edge)
{
    int fd;
    
    fd = open(handle->edge_path, O_WRONLY);
    if (fd < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to open edge file for GPIO %u: %s", handle->gpio_num, strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    const char *edge_str = _gpio_edge_str[edge];
    if (write(fd, edge_str, strlen(edge_str)) < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to set edge for GPIO %u: %s", handle->gpio_num, strerror(errno));
        handle->last_error = errno;
        close(fd);
        return -1;
    }
    
    close(fd);
    return 0;
}

static int _gpio_legacy_get_edge(emb_gpio_handle_t *handle, emb_gpio_edge_t *edge)
{
    int fd;
    char buf[32];
    
    fd = open(handle->edge_path, O_RDONLY);
    if (fd < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to open edge file for GPIO %u: %s", handle->gpio_num, strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    ssize_t bytes_read = read(fd, buf, sizeof(buf) - 1);
    if (bytes_read < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to read edge for GPIO %u: %s", handle->gpio_num, strerror(errno));
        handle->last_error = errno;
        close(fd);
        return -1;
    }
    
    buf[bytes_read] = '\0';
    
    /* 去除换行符 */
    char *newline = strchr(buf, '\n');
    if (newline) {
        *newline = '\0';
    }
    
    for (int i = 0; i < sizeof(_gpio_edge_str) / sizeof(_gpio_edge_str[0]); i++) {
        if (strcmp(buf, _gpio_edge_str[i]) == 0) {
            *edge = (emb_gpio_edge_t)i;
            close(fd);
            return 0;
        }
    }
    
    LOG_ERROR(GPIO_LOG_TAG, "Unknown edge for GPIO %u: %s", handle->gpio_num, buf);
    handle->last_error = EINVAL;
    close(fd);
    return -1;
}



#if 0
static int _gpio_legacy_wait_for_interrupt(emb_gpio_handle_t *handle, int timeout_ms)
{
    struct pollfd fds[1];
    int ret;
    char buf[16];
    emb_gpio_value_t level1, level2;
    
    /* 配置poll参数 */
    fds[0].fd = handle->fd_legacy;
    fds[0].events = POLLPRI; /* 高优先级事件，用于中断 */
    fds[0].revents = 0;
    
    /* 计算超时时间（毫秒） */
    int poll_timeout = timeout_ms > 0 ? timeout_ms : -1; /* -1 表示无限等待 */
    
    /* 清除可能存在的未决数据 */
    int flags = fcntl(handle->fd_legacy, F_GETFL, 0);
    if (flags != -1) {
        /* 设置为非阻塞模式 */
        fcntl(handle->fd_legacy, F_SETFL, flags | O_NONBLOCK);
        
        /* 读取并丢弃所有可用数据 */
        while (read(handle->fd_legacy, buf, sizeof(buf)) > 0) {
            /* 循环读取直到没有更多数据 */
        }
        
        /* 恢复为阻塞模式 */
        fcntl(handle->fd_legacy, F_SETFL, flags);
    }
    
    /* 等待中断 */
    ret = poll(fds, 1, poll_timeout);
    
    if (ret < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to wait for interrupt on GPIO %u: %s", handle->gpio_num, strerror(errno));
        handle->last_error = errno;
        return -2;
    } else if (ret == 0) {
        /* 超时 */
        return -1;
    }
    
    /* 检查是否有POLLPRI事件发生 */
    if (!(fds[0].revents & POLLPRI)) {
        LOG_ERROR(GPIO_LOG_TAG, "Unexpected event on GPIO %u: 0x%x", handle->gpio_num, fds[0].revents);
        handle->last_error = EIO;
        return -2;
    }
    
    /* 读取值以清除中断 */
    if (read(handle->fd_legacy, buf, sizeof(buf)) < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to clear interrupt on GPIO %u: %s", handle->gpio_num, strerror(errno));
        handle->last_error = errno;
        return -2;
    }

    return 0;
}
#else

/* 消抖时间（毫秒） */
#define GPIO_DEBOUNCE_TIME_MS 20

static int _gpio_legacy_wait_for_interrupt(emb_gpio_handle_t *handle, int timeout_ms)
{
    struct pollfd fds[1];
    int ret;
    char buf[16];
    emb_gpio_value_t level1, level2;
    
    /* 配置poll参数 */
    fds[0].fd = handle->fd_legacy;
    fds[0].events = POLLPRI; /* 高优先级事件，用于中断 */
    fds[0].revents = 0;
    
    /* 计算超时时间（毫秒） */
    int poll_timeout = timeout_ms > 0 ? timeout_ms : -1; /* -1 表示无限等待 */
    
    while (1) {
        /* 清除可能存在的未决数据 */
        int flags = fcntl(handle->fd_legacy, F_GETFL, 0);
        if (flags != -1) {
            /* 设置为非阻塞模式 */
            fcntl(handle->fd_legacy, F_SETFL, flags | O_NONBLOCK);
            
            /* 读取并丢弃所有可用数据 */
            while (read(handle->fd_legacy, buf, sizeof(buf)) > 0) {
                /* 循环读取直到没有更多数据 */
            }
            
            /* 恢复为阻塞模式 */
            fcntl(handle->fd_legacy, F_SETFL, flags);
        }
        
        /* 等待中断 */
        ret = poll(fds, 1, poll_timeout);
        
        if (ret < 0) {
            LOG_ERROR(GPIO_LOG_TAG, "Failed to wait for interrupt on GPIO %u: %s", handle->gpio_num, strerror(errno));
            handle->last_error = errno;
            return -2;
        } else if (ret == 0) {
            /* 超时 */
            return -1;
        }
        
        /* 检查是否有POLLPRI事件发生 */
        if (!(fds[0].revents & POLLPRI)) {
            LOG_ERROR(GPIO_LOG_TAG, "Unexpected event on GPIO %u: 0x%x", handle->gpio_num, fds[0].revents);
            handle->last_error = EIO;
            return -2;
        }
        
        /* 读取值以清除中断 */
        if (read(handle->fd_legacy, buf, sizeof(buf)) < 0) {
            LOG_ERROR(GPIO_LOG_TAG, "Failed to clear interrupt on GPIO %u: %s", handle->gpio_num, strerror(errno));
            handle->last_error = errno;
            return -2;
        }
        
        /* 读取第一次电平 */
        ret = _gpio_legacy_get_value(handle, &level1);
        if (ret != 0) {
            /* 读取失败，继续等待下一次中断 */
            continue;
        }
        
        /* 等待消抖时间 */
        usleep(GPIO_DEBOUNCE_TIME_MS * 1000);
        
        /* 读取第二次电平 */
        ret = _gpio_legacy_get_value(handle, &level2);
        if (ret != 0) {
            /* 读取失败，继续等待下一次中断 */
            continue;
        }
        
        /* 检查两次电平是否一致 */
        if (level1 == level2) {
            /* 电平稳定，消抖成功 */
            return 0;
        }
        
        /* 电平不一致，继续等待下一次中断 */
        LOG_DEBUG(GPIO_LOG_TAG, "Debouncing GPIO %u, level1: %u, level2: %u", handle->gpio_num, level1, level2);
        
        /* 更新剩余超时时间 */
        if (timeout_ms > 0) {
            poll_timeout -= GPIO_DEBOUNCE_TIME_MS;
            if (poll_timeout <= 0) {
                /* 超时 */
                return -1;
            }
        }
    }
}
#endif
static int _gpio_legacy_set_pull(emb_gpio_handle_t *handle, emb_gpio_pull_t pull)
{
    /* 注意：传统的/sys/class/gpio接口不直接支持上下拉配置
     * 这通常需要通过设备树或特定的系统接口来配置
     * 这里我们只是记录配置，但不实际执行
     */
    LOG_WARN(GPIO_LOG_TAG, "Pull configuration not supported in legacy mode for GPIO %u", handle->gpio_num);
    return 0;
}

static int _gpio_legacy_get_fd(emb_gpio_handle_t *handle)
{
    return handle->fd_legacy;
}

/* ========== gpiod模式内部函数实现 ========== */

#ifdef HAVE_LIBGPIOD

static int _gpio_gpiod_open(emb_gpio_handle_t *handle)
{
    const char *chip_name = handle->config.chip_name;
    int ret;
    unsigned int flags = 0;
    
    if (!chip_name) {
        /* 默认使用gpiochip0 */
        chip_name = "gpiochip0";
    }
    
    /* 打开芯片 */
    handle->chip = gpiod_chip_open_by_name(chip_name);
    if (!handle->chip) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to open chip %s: %s", chip_name, strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    /* 获取线 */
    handle->line = gpiod_chip_get_line(handle->chip, handle->config.line_offset);
    if (!handle->line) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to get line %u from chip %s: %s", 
                 handle->config.line_offset, chip_name, strerror(errno));
        handle->last_error = errno;
        gpiod_chip_close(handle->chip);
        handle->chip = NULL;
        return -1;
    }
    
    /* 设置上下拉标志 */
    switch (handle->config.pull) {
        case EMB_GPIO_PULL_UP:
            flags |= GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP;
            break;
            
        case EMB_GPIO_PULL_DOWN:
            flags |= GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_DOWN;
            break;
            
        case EMB_GPIO_PULL_NONE:
        default:
            flags |= GPIOD_LINE_REQUEST_FLAG_BIAS_DISABLE;
            break;
    }
    
    /* 同时设置方向和中断边沿 */
    if (handle->config.edge != EMB_GPIO_EDGE_NONE) {
        /* 中断模式，必须是输入方向 */
        if (handle->config.direction != EMB_GPIO_DIR_INPUT) {
            LOG_WARN(GPIO_LOG_TAG, "Interrupt mode requires input direction, automatically setting to input");
        }
        
        /* 根据中断边沿类型请求GPIO线 */
        switch (handle->config.edge) {
            case EMB_GPIO_EDGE_RISING:
                ret = gpiod_line_request_rising_edge_events_flags(handle->line, "libemb", flags);
                break;
                
            case EMB_GPIO_EDGE_FALLING:
                ret = gpiod_line_request_falling_edge_events_flags(handle->line, "libemb", flags);
                break;
                
            case EMB_GPIO_EDGE_BOTH:
                ret = gpiod_line_request_both_edges_events_flags(handle->line, "libemb", flags);
                break;
                
            default:
                LOG_ERROR(GPIO_LOG_TAG, "Invalid edge");
                handle->last_error = EINVAL;
                ret = -1;
                break;
        }
    } else {
        /* 非中断模式，根据方向请求GPIO线 */
        switch (handle->config.direction) {
            case EMB_GPIO_DIR_INPUT:
                ret = gpiod_line_request_input_flags(handle->line, "libemb", flags);
                break;
                
            case EMB_GPIO_DIR_OUTPUT:
                ret = gpiod_line_request_output_flags(handle->line, "libemb", 0, flags);
                break;
                
            case EMB_GPIO_DIR_OUTPUT_HIGH:
                ret = gpiod_line_request_output_flags(handle->line, "libemb", 1, flags);
                break;
                
            case EMB_GPIO_DIR_OUTPUT_LOW:
                ret = gpiod_line_request_output_flags(handle->line, "libemb", 0, flags);
                break;
                
            default:
                LOG_ERROR(GPIO_LOG_TAG, "Invalid direction");
                handle->last_error = EINVAL;
                ret = -1;
                break;
        }
    }
    
    if (ret < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to request GPIO line %u on chip %s: %s", 
                 handle->config.line_offset, chip_name, strerror(errno));
        handle->last_error = errno;
        gpiod_line_release(handle->line);
        gpiod_chip_close(handle->chip);
        handle->line = NULL;
        handle->chip = NULL;
        return -1;
    }
    
    return 0;
}

static int _gpio_gpiod_close(emb_gpio_handle_t *handle)
{
    if (handle->line) {
        gpiod_line_release(handle->line);
        handle->line = NULL;
    }
    
    if (handle->chip) {
        gpiod_chip_close(handle->chip);
        handle->chip = NULL;
    }
    
    return 0;
}

static int _gpio_gpiod_set_direction(emb_gpio_handle_t *handle, emb_gpio_direction_t direction)
{
    /* 注意：在gpiod模式下，如果已经设置了中断边沿，不能直接修改方向
     * 因为中断请求已经占用了GPIO线，需要先释放再重新请求
     */
    
    if (handle->config.edge != EMB_GPIO_EDGE_NONE) {
        LOG_WARN(GPIO_LOG_TAG, "Cannot change direction when interrupt edge is set in gpiod mode for line %u", 
                handle->config.line_offset);
        return -1;
    }
    
    int ret;
    int flags = 0;
    emb_gpio_pull_t pull = handle->config.pull;
    
    /* 根据pull类型设置标志位 */
    switch (pull) {
        case EMB_GPIO_PULL_UP:
            flags |= GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP;
            break;
            
        case EMB_GPIO_PULL_DOWN:
            flags |= GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_DOWN;
            break;
            
        case EMB_GPIO_PULL_NONE:
        default:
            flags |= GPIOD_LINE_REQUEST_FLAG_BIAS_DISABLE;
            break;
    }
    
    /* 释放当前的GPIO线请求 */
    gpiod_line_release(handle->line);
    
    /* 重新请求GPIO线 */
    switch (direction) {
        case EMB_GPIO_DIR_INPUT:
            ret = gpiod_line_request_input_flags(handle->line, "libemb", flags);
            break;
            
        case EMB_GPIO_DIR_OUTPUT:
            ret = gpiod_line_request_output_flags(handle->line, "libemb", 0, flags);
            break;
            
        case EMB_GPIO_DIR_OUTPUT_HIGH:
            ret = gpiod_line_request_output_flags(handle->line, "libemb", 1, flags);
            break;
            
        case EMB_GPIO_DIR_OUTPUT_LOW:
            ret = gpiod_line_request_output_flags(handle->line, "libemb", 0, flags);
            break;
            
        default:
            LOG_ERROR(GPIO_LOG_TAG, "Invalid direction");
            handle->last_error = EINVAL;
            return -1;
    }
    
    if (ret < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to set direction for line %u: %s", 
                 handle->config.line_offset, strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    return 0;
}

static int _gpio_gpiod_get_direction(emb_gpio_handle_t *handle, emb_gpio_direction_t *direction)
{
    int dir = gpiod_line_direction(handle->line);
    
    switch (dir) {
        case GPIOD_LINE_DIRECTION_INPUT:
            *direction = EMB_GPIO_DIR_INPUT;
            break;
            
        case GPIOD_LINE_DIRECTION_OUTPUT:
            *direction = EMB_GPIO_DIR_OUTPUT;
            break;
            
        default:
            LOG_ERROR(GPIO_LOG_TAG, "Unknown direction for line %u", handle->config.line_offset);
            handle->last_error = EINVAL;
            return -1;
    }
    
    return 0;
}

static int _gpio_gpiod_set_value(emb_gpio_handle_t *handle, emb_gpio_value_t value)
{
    int ret = gpiod_line_set_value(handle->line, value);
    
    if (ret < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to set value for line %u: %s", 
                 handle->config.line_offset, strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    return 0;
}

static int _gpio_gpiod_get_value(emb_gpio_handle_t *handle, emb_gpio_value_t *value)
{
    int val = gpiod_line_get_value(handle->line);
    
    if (val < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to get value for line %u: %s", 
                 handle->config.line_offset, strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    *value = (emb_gpio_value_t)val;
    return 0;
}

static int _gpio_gpiod_set_edge(emb_gpio_handle_t *handle, emb_gpio_edge_t edge)
{
    /* 注意：在gpiod模式下，设置中断边沿需要重新请求GPIO线
     * 因为中断请求会改变GPIO线的工作模式
     */
    
    int ret;
    unsigned int flags = 0;
    emb_gpio_pull_t pull = handle->config.pull;
    
    /* 根据pull类型设置标志位 */
    switch (pull) {
        case EMB_GPIO_PULL_UP:
            flags |= GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP;
            break;
            
        case EMB_GPIO_PULL_DOWN:
            flags |= GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_DOWN;
            break;
            
        case EMB_GPIO_PULL_NONE:
        default:
            flags |= GPIOD_LINE_REQUEST_FLAG_BIAS_DISABLE;
            break;
    }
    
    /* 释放当前的GPIO线请求 */
    gpiod_line_release(handle->line);
    
    /* 重新请求GPIO线，同时设置中断边沿 */
    if (edge != EMB_GPIO_EDGE_NONE) {
        switch (edge) {
            case EMB_GPIO_EDGE_RISING:
                ret = gpiod_line_request_rising_edge_events_flags(handle->line, "libemb", flags);
                break;
                
            case EMB_GPIO_EDGE_FALLING:
                ret = gpiod_line_request_falling_edge_events_flags(handle->line, "libemb", flags);
                break;
                
            case EMB_GPIO_EDGE_BOTH:
                ret = gpiod_line_request_both_edges_events_flags(handle->line, "libemb", flags);
                break;
                
            default:
                LOG_ERROR(GPIO_LOG_TAG, "Invalid edge");
                handle->last_error = EINVAL;
                return -1;
        }
    } else {
        /* 恢复为普通输入模式 */
        ret = gpiod_line_request_input_flags(handle->line, "libemb", flags);
    }
    
    if (ret < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to set edge for line %u: %s", 
                 handle->config.line_offset, strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    return 0;
}

static int _gpio_gpiod_get_edge(emb_gpio_handle_t *handle, emb_gpio_edge_t *edge)
{
    /* libgpiod没有直接获取边沿设置的API，这里返回配置的边沿 */
    *edge = handle->config.edge;
    return 0;
}

static int _gpio_gpiod_wait_for_interrupt(emb_gpio_handle_t *handle, int timeout_ms)
{
    int ret;
    struct timespec ts;
    
    if (timeout_ms > 0) {
        ts.tv_sec = timeout_ms / 1000;
        ts.tv_nsec = (timeout_ms % 1000) * 1000000;
        ret = gpiod_line_event_wait(handle->line, &ts);
    } else if (timeout_ms == 0) {
        /* 无限等待 */
        ret = gpiod_line_event_wait(handle->line, NULL);
    } else {
        /* 立即返回 */
        ts.tv_sec = 0;
        ts.tv_nsec = 0;
        ret = gpiod_line_event_wait(handle->line, &ts);
    }
    
    if (ret < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to wait for event on line %u: %s", 
                 handle->config.line_offset, strerror(errno));
        handle->last_error = errno;
        return -2;
    } else if (ret == 0) {
        /* 超时 */
        return -1;
    }
    
    /* 读取事件 */
    ret = gpiod_line_event_read(handle->line, &handle->event);
    if (ret < 0) {
        LOG_ERROR(GPIO_LOG_TAG, "Failed to read event on line %u: %s", 
                 handle->config.line_offset, strerror(errno));
        handle->last_error = errno;
        return -2;
    }
    
    return 0;
}

static int _gpio_gpiod_set_pull(emb_gpio_handle_t *handle, emb_gpio_pull_t pull)
{
    /* 上下拉配置已经在_gpio_gpiod_set_direction函数中处理
     * 这里不再重新请求GPIO线，避免"Device or resource busy"错误
     */
    LOG_DEBUG(GPIO_LOG_TAG, "Pull configuration already handled during direction setting for line %u", 
             handle->config.line_offset);
    
    return 0;
}

static int _gpio_gpiod_get_fd(emb_gpio_handle_t *handle)
{
    return gpiod_line_event_get_fd(handle->line);
}

#endif /* HAVE_LIBGPIOD */