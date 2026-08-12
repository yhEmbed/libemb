#include "hal/iic.h"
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
#include <linux/i2c.h>
#include <linux/i2c-dev.h>

#define IIC_LOG_TAG "I2C"

typedef struct emb_iic_handle_s {
    int fd;                     /* 文件描述符 */
    char device_path[256];      /* 设备路径 */
    emb_iic_config_t config;    /* 当前配置 */
    int last_error;             /* 最后错误码 */
    bool is_open;              /* 是否打开 */
} emb_iic_handle_t;

static int _iic_set_mode(int fd, emb_iic_mode_t mode);
static int _iic_set_slave_addr(int fd, uint16_t addr, bool ten_bit);
static int _iic_wait_for_ready(int fd, int timeout_ms);

emb_iic_handle_t *emb_iic_open(const char *device_path, const emb_iic_config_t *config)
{
    emb_iic_handle_t *handle;
    int fd;
    
    if (!device_path) {
        LOG_ERROR(IIC_LOG_TAG, "Device path is NULL");
        return NULL;
    }
    
    handle = (emb_iic_handle_t *)malloc(sizeof(emb_iic_handle_t));
    if (!handle) {
        LOG_ERROR(IIC_LOG_TAG, "Failed to allocate I2C handle");
        return NULL;
    }
    
    memset(handle, 0, sizeof(emb_iic_handle_t));
    
    strncpy(handle->device_path, device_path, sizeof(handle->device_path) - 1);
    handle->device_path[sizeof(handle->device_path) - 1] = '\0';
    
    fd = open(device_path, O_RDWR);
    if (fd < 0) {
        LOG_ERROR(IIC_LOG_TAG, "Failed to open %s: %s", 
                  device_path, strerror(errno));
        free(handle);
        return NULL;
    }
    
    if (config) {
        memcpy(&handle->config, config, sizeof(emb_iic_config_t));
    } else {
        memcpy(&handle->config, &(emb_iic_config_t)EMB_IIC_CONFIG_DEFAULT, 
               sizeof(emb_iic_config_t));
    }
    
    if (_iic_set_mode(fd, handle->config.mode) != 0) {
        LOG_ERROR(IIC_LOG_TAG, "Failed to set I2C mode");
        close(fd);
        free(handle);
        return NULL;
    }
    
    if (handle->config.slave_addr != 0) {
        if (_iic_set_slave_addr(fd, handle->config.slave_addr, 
                               handle->config.ten_bit_addr) != 0) {
            LOG_ERROR(IIC_LOG_TAG, "Failed to set slave address");
            close(fd);
            free(handle);
            return NULL;
        }
    }
    
    handle->fd = fd;
    handle->is_open = true;
    
    LOG_INFO(IIC_LOG_TAG, "I2C opened: %s (fd=%d)", device_path, fd);
    
    return handle;
}

void emb_iic_close(emb_iic_handle_t *handle)
{
    if (!handle) {
        return;
    }
    
    if (handle->is_open && handle->fd >= 0) {
        LOG_DEBUG(IIC_LOG_TAG, "Closing I2C: %s (fd=%d)", 
                  handle->device_path, handle->fd);
        close(handle->fd);
        handle->fd = -1;
        handle->is_open = false;
    }
    
    free(handle);
}

int emb_iic_set_slave_addr(emb_iic_handle_t *handle, uint16_t slave_addr)
{
    if (!handle || !handle->is_open) {
        LOG_ERROR(IIC_LOG_TAG, "Invalid handle or I2C not open");
        return -1;
    }
    
    if (_iic_set_slave_addr(handle->fd, slave_addr, handle->config.ten_bit_addr) != 0) {
        handle->last_error = errno;
        return -1;
    }
    
    handle->config.slave_addr = slave_addr;
    return 0;
}

int emb_iic_get_slave_addr(emb_iic_handle_t *handle, uint16_t *slave_addr)
{
    if (!handle || !handle->is_open || !slave_addr) {
        LOG_ERROR(IIC_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    *slave_addr = handle->config.slave_addr;
    return 0;
}

int emb_iic_set_mode(emb_iic_handle_t *handle, emb_iic_mode_t mode)
{
    if (!handle || !handle->is_open) {
        LOG_ERROR(IIC_LOG_TAG, "Invalid handle or I2C not open");
        return -1;
    }
    
    if (_iic_set_mode(handle->fd, mode) != 0) {
        handle->last_error = errno;
        return -1;
    }
    
    handle->config.mode = mode;
    return 0;
}

int emb_iic_get_mode(emb_iic_handle_t *handle, emb_iic_mode_t *mode)
{
    if (!handle || !handle->is_open || !mode) {
        LOG_ERROR(IIC_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    *mode = handle->config.mode;
    return 0;
}

int emb_iic_write(emb_iic_handle_t *handle, const uint8_t *reg_addr, size_t reg_addr_len,
                  const uint8_t *data, size_t size)
{
    struct i2c_msg msg;
    struct i2c_rdwr_ioctl_data rdwr;
    uint8_t buf[256];
    size_t total_len;
    int ret;

    if (!handle || !handle->is_open || !data || size == 0) {
        LOG_ERROR(IIC_LOG_TAG, "Invalid parameters");
        return -1;
    }

    /* "reg_addr + data" 形式的写入必须合并为单条 i2c_msg；
     * 若拆成两条用 I2C_RDWR 发送，内核会在两条消息之间插入 repeated start，
     * 大多数从设备会对第二次的 slave 地址返回 NACK，导致 EIO */
    // 写入流程：
    // START → slave_addr+W → reg_addr → Sr → slave_addr+W → data → STOP
    // 修改为
    // START → slave_addr+W → reg_addr → data → STOP

    if (reg_addr && reg_addr_len > 0) {
        if (reg_addr_len > sizeof(buf)) {
            LOG_ERROR(IIC_LOG_TAG, "Register address too long");
            return -1;
        }
        if (reg_addr_len > sizeof(buf) - size) {
            LOG_ERROR(IIC_LOG_TAG, "Data too long");
            return -1;
        }
        memcpy(buf, reg_addr, reg_addr_len);
        memcpy(buf + reg_addr_len, data, size);
        total_len = reg_addr_len + size;
    } else {
        if (size > sizeof(buf)) {
            LOG_ERROR(IIC_LOG_TAG, "Data too long");
            return -1;
        }
        memcpy(buf, data, size);
        total_len = size;
    }

    msg.addr = handle->config.slave_addr;
    msg.flags = 0;
    msg.len = total_len;
    msg.buf = buf;

    rdwr.msgs = &msg;
    rdwr.nmsgs = 1;

    ret = ioctl(handle->fd, I2C_RDWR, &rdwr);
    if (ret < 0) {
        LOG_ERROR(IIC_LOG_TAG, "I2C write error: %s", strerror(errno));
        handle->last_error = errno;
        return -1;
    }

    LOG_DEBUG(IIC_LOG_TAG, "Wrote %zu bytes to I2C device 0x%02X", size, handle->config.slave_addr);

    return size;
}

int emb_iic_read(emb_iic_handle_t *handle, const uint8_t *reg_addr, size_t reg_addr_len,
                 uint8_t *buffer, size_t size)
{
    struct i2c_msg msg[2];
    struct i2c_rdwr_ioctl_data rdwr;
    int msg_count = 0;
    uint8_t addr_buf[4];
    int ret;
    
    if (!handle || !handle->is_open || !buffer || size == 0) {
        LOG_ERROR(IIC_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    if (reg_addr && reg_addr_len > 0) {
        if (reg_addr_len > sizeof(addr_buf)) {
            LOG_ERROR(IIC_LOG_TAG, "Register address too long");
            return -1;
        }
        memcpy(addr_buf, reg_addr, reg_addr_len);
        
        msg[0].addr = handle->config.slave_addr;
        msg[0].flags = 0;
        msg[0].len = reg_addr_len;
        msg[0].buf = addr_buf;
        msg_count++;
    }
    
    msg[msg_count].addr = handle->config.slave_addr;
    msg[msg_count].flags = I2C_M_RD;
    msg[msg_count].len = size;
    msg[msg_count].buf = buffer;
    msg_count++;
    
    rdwr.msgs = msg;
    rdwr.nmsgs = msg_count;
    
    ret = ioctl(handle->fd, I2C_RDWR, &rdwr);
    if (ret < 0) {
        LOG_ERROR(IIC_LOG_TAG, "I2C read error: %s", strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    LOG_DEBUG(IIC_LOG_TAG, "Read %zu bytes from I2C device 0x%02X", size, handle->config.slave_addr);
    
    return size;
}

int emb_iic_write_read(emb_iic_handle_t *handle, const uint8_t *reg_addr, size_t reg_addr_len,
                      uint8_t *buffer, size_t size)
{
    return emb_iic_read(handle, reg_addr, reg_addr_len, buffer, size);
}

int emb_iic_scan(emb_iic_handle_t *handle, uint16_t *addresses, size_t max_count)
{
    int count = 0;
    uint16_t addr;
    
    if (!handle || !handle->is_open || !addresses || max_count == 0) {
        LOG_ERROR(IIC_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    LOG_INFO(IIC_LOG_TAG, "Scanning I2C bus...");
    
    for (addr = 0x03; addr <= 0x77 && count < max_count; addr++) {
        if (emb_iic_probe(handle, addr)) {
            addresses[count++] = addr;
            LOG_INFO(IIC_LOG_TAG, "Found device at address 0x%02X", addr);
        }
    }
    
    LOG_INFO(IIC_LOG_TAG, "Scan complete, found %d devices", count);
    
    return count;
}

bool emb_iic_probe(emb_iic_handle_t *handle, uint16_t slave_addr)
{
    struct i2c_msg msg;
    struct i2c_rdwr_ioctl_data rdwr;
    uint8_t dummy;
    int ret;
    
    if (!handle || !handle->is_open) {
        return false;
    }
    
    msg.addr = slave_addr;
    msg.flags = I2C_M_RD;
    msg.len = 1;
    msg.buf = &dummy;
    
    rdwr.msgs = &msg;
    rdwr.nmsgs = 1;
    
    ret = ioctl(handle->fd, I2C_RDWR, &rdwr);
    
    return (ret >= 0);
}

int emb_iic_get_fd(emb_iic_handle_t *handle)
{
    if (!handle || !handle->is_open) {
        return -1;
    }
    
    return handle->fd;
}

int emb_iic_get_last_error(emb_iic_handle_t *handle)
{
    if (!handle) {
        return EINVAL;
    }
    
    return handle->last_error;
}

static int _iic_set_mode(int fd, emb_iic_mode_t mode)
{
    unsigned long funcs;

    if (mode != EMB_IIC_MODE_STANDARD) {
        LOG_ERROR(IIC_LOG_TAG, "Unsupported I2C mode: %d", mode);
        return -1;
    }

    if (ioctl(fd, I2C_FUNCS, &funcs) < 0) {
        LOG_ERROR(IIC_LOG_TAG, "Failed to get I2C funcs: %s", strerror(errno));
        return -1;
    }

    if ((funcs & I2C_FUNC_I2C) == 0) {
        LOG_ERROR(IIC_LOG_TAG, "I2C not supported on this adapter");
        return -1;
    }

    return 0;
}

static int _iic_set_slave_addr(int fd, uint16_t addr, bool ten_bit)
{
    if (ten_bit) {
        /* 设置10位地址模式 */
        if (ioctl(fd, I2C_TENBIT, 1) < 0) {
            LOG_ERROR(IIC_LOG_TAG, "Failed to enable 10-bit addressing: %s", strerror(errno));
            return -1;
        }
    }
    
    if (ioctl(fd, I2C_SLAVE, addr) < 0) {
        LOG_ERROR(IIC_LOG_TAG, "Failed to set slave address 0x%02X: %s", 
                  addr, strerror(errno));
        return -1;
    }
    
    return 0;
}