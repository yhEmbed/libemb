/*!
    \file spi.c
    \brief SPI硬件接口实现文件
    \author yh.jia <cdend99@uni-trend.com.cn>
    \copyright (C) 2026 Uni-trend Technology (China) Co., Ltd.
    \note 2026-06-02: Initial version
*/

#include "hal/spi.h"
#include "utils/logger.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>

#define SPI_LOG_TAG "SPI"

typedef struct emb_spi_handle_s {
    int fd;                     /* 文件描述符 */
    char device_path[256];      /* 设备路径 */
    emb_spi_config_t config;    /* 当前配置 */
    int last_error;             /* 最后错误码 */
    bool is_open;              /* 是否打开 */
} emb_spi_handle_t;

static int _spi_apply_config(emb_spi_handle_t *handle);

emb_spi_handle_t *emb_spi_open(const char *device_path, const emb_spi_config_t *config)
{
    emb_spi_handle_t *handle;
    int fd;
    
    if (!device_path) {
        LOG_ERROR(SPI_LOG_TAG, "Device path is NULL");
        return NULL;
    }
    
    handle = (emb_spi_handle_t *)malloc(sizeof(emb_spi_handle_t));
    if (!handle) {
        LOG_ERROR(SPI_LOG_TAG, "Failed to allocate SPI handle");
        return NULL;
    }
    
    memset(handle, 0, sizeof(emb_spi_handle_t));
    
    strncpy(handle->device_path, device_path, sizeof(handle->device_path) - 1);
    handle->device_path[sizeof(handle->device_path) - 1] = '\0';
    
    fd = open(device_path, O_RDWR);
    if (fd < 0) {
        LOG_ERROR(SPI_LOG_TAG, "Failed to open %s: %s", 
                  device_path, strerror(errno));
        free(handle);
        return NULL;
    }
    
    if (config) {
        memcpy(&handle->config, config, sizeof(emb_spi_config_t));
    } else {
        memcpy(&handle->config, &(emb_spi_config_t)EMB_SPI_CONFIG_DEFAULT,
               sizeof(emb_spi_config_t));
    }

    handle->fd = fd;
    handle->is_open = true;
    handle->last_error = 0;

    if (_spi_apply_config(handle) != 0) {
        LOG_ERROR(SPI_LOG_TAG, "Failed to apply SPI configuration");
        close(fd);
        handle->is_open = false;
        handle->fd = -1;
        free(handle);
        return NULL;
    }

    LOG_DEBUG(SPI_LOG_TAG, "SPI device %s opened successfully", device_path);

    return handle;
}

void emb_spi_close(emb_spi_handle_t *handle)
{
    if (!handle) {
        return;
    }
    
    if (handle->is_open && handle->fd >= 0) {
        close(handle->fd);
        LOG_DEBUG(SPI_LOG_TAG, "SPI device %s closed", handle->device_path);
    }
    
    free(handle);
}

int emb_spi_set_mode(emb_spi_handle_t *handle, emb_spi_mode_t mode)
{
    if (!handle || !handle->is_open) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid handle or SPI not open");
        return -1;
    }
    
    if (mode < EMB_SPI_MODE_0 || mode > EMB_SPI_MODE_3) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid SPI mode: %d", mode);
        return -1;
    }
    
    uint8_t mode_val = mode;
    if (ioctl(handle->fd, SPI_IOC_WR_MODE, &mode_val) < 0) {
        LOG_ERROR(SPI_LOG_TAG, "Failed to set SPI mode: %s", strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    handle->config.mode = mode;
    LOG_DEBUG(SPI_LOG_TAG, "SPI mode set to %d", mode);
    
    return 0;
}

int emb_spi_get_mode(emb_spi_handle_t *handle, emb_spi_mode_t *mode)
{
    if (!handle || !handle->is_open || !mode) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    uint8_t mode_val;
    if (ioctl(handle->fd, SPI_IOC_RD_MODE, &mode_val) < 0) {
        LOG_ERROR(SPI_LOG_TAG, "Failed to get SPI mode: %s", strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    *mode = (emb_spi_mode_t)mode_val;
    return 0;
}

int emb_spi_set_speed(emb_spi_handle_t *handle, uint32_t speed_hz)
{
    if (!handle || !handle->is_open) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid handle or SPI not open");
        return -1;
    }
    
    if (speed_hz == 0) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid speed: 0");
        return -1;
    }
    
    if (ioctl(handle->fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed_hz) < 0) {
        LOG_ERROR(SPI_LOG_TAG, "Failed to set SPI speed: %s", strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    handle->config.speed_hz = speed_hz;
    LOG_DEBUG(SPI_LOG_TAG, "SPI speed set to %u Hz", speed_hz);
    
    return 0;
}

int emb_spi_get_speed(emb_spi_handle_t *handle, uint32_t *speed_hz)
{
    if (!handle || !handle->is_open || !speed_hz) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    if (ioctl(handle->fd, SPI_IOC_RD_MAX_SPEED_HZ, speed_hz) < 0) {
        LOG_ERROR(SPI_LOG_TAG, "Failed to get SPI speed: %s", strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    return 0;
}

int emb_spi_set_bits_per_word(emb_spi_handle_t *handle, uint8_t bits)
{
    if (!handle || !handle->is_open) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid handle or SPI not open");
        return -1;
    }
    
    if (bits < 1 || bits > 32) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid bits per word: %d", bits);
        return -1;
    }
    
    if (ioctl(handle->fd, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0) {
        LOG_ERROR(SPI_LOG_TAG, "Failed to set bits per word: %s", strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    handle->config.bits_per_word = bits;
    LOG_DEBUG(SPI_LOG_TAG, "SPI bits per word set to %d", bits);
    
    return 0;
}

int emb_spi_get_bits_per_word(emb_spi_handle_t *handle, uint8_t *bits)
{
    if (!handle || !handle->is_open || !bits) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    if (ioctl(handle->fd, SPI_IOC_RD_BITS_PER_WORD, bits) < 0) {
        LOG_ERROR(SPI_LOG_TAG, "Failed to get bits per word: %s", strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    return 0;
}

int emb_spi_set_cs_change(emb_spi_handle_t *handle, uint8_t cs_change)
{
    if (!handle || !handle->is_open) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid handle or SPI not open");
        return -1;
    }
    
    handle->config.cs_change = cs_change;
    LOG_DEBUG(SPI_LOG_TAG, "SPI cs_change set to %d", cs_change);
    
    return 0;
}

int emb_spi_configure(emb_spi_handle_t *handle, const emb_spi_config_t *config)
{
    if (!handle || !handle->is_open || !config) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    memcpy(&handle->config, config, sizeof(emb_spi_config_t));
    
    return _spi_apply_config(handle);
}

int emb_spi_transfer(emb_spi_handle_t *handle, const uint8_t *tx_buf, 
                     uint8_t *rx_buf, size_t len)
{
    
    struct spi_ioc_transfer tr;
    int ret;
    
    if (!handle || !handle->is_open || len == 0) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    memset(&tr, 0, sizeof(tr));
    
    tr.tx_buf = (unsigned long)tx_buf;
    tr.rx_buf = (unsigned long)rx_buf;
    tr.len = len;
    tr.delay_usecs = handle->config.delay_us;
    tr.speed_hz = handle->config.speed_hz;
    tr.bits_per_word = handle->config.bits_per_word;
    tr.cs_change = handle->config.cs_change;
    
    ret = ioctl(handle->fd, SPI_IOC_MESSAGE(1), &tr);
    if (ret < 0) {
        LOG_ERROR(SPI_LOG_TAG, "SPI transfer failed: %s", strerror(errno));
        handle->last_error = errno;
        return -1;
    }
    
    LOG_DEBUG(SPI_LOG_TAG, "SPI transfer completed, %d bytes", ret);
    
    return ret;
}

int emb_spi_write(emb_spi_handle_t *handle, const uint8_t *data, size_t len)
{
    if (!handle || !handle->is_open || !data || len == 0) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    return emb_spi_transfer(handle, data, NULL, len);
}

int emb_spi_read(emb_spi_handle_t *handle, uint8_t *buffer, size_t len)
{
    if (!handle || !handle->is_open || !buffer || len == 0) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    return emb_spi_transfer(handle, NULL, buffer, len);
}

int emb_spi_write_read(emb_spi_handle_t *handle, const uint8_t *tx_data,
                      uint8_t *rx_data, size_t len)
{
    if (!handle || !handle->is_open || !tx_data || !rx_data || len == 0) {
        LOG_ERROR(SPI_LOG_TAG, "Invalid parameters");
        return -1;
    }
    
    return emb_spi_transfer(handle, tx_data, rx_data, len);
}

int emb_spi_get_fd(emb_spi_handle_t *handle)
{
    if (!handle || !handle->is_open) {
        return -1;
    }
    
    return handle->fd;
}

int emb_spi_get_last_error(emb_spi_handle_t *handle)
{
    if (!handle) {
        return -1;
    }
    
    return handle->last_error;
}

static int _spi_apply_config(emb_spi_handle_t *handle)
{
    if (!handle || handle->fd < 0) {
        return -1;
    }
    
    if (emb_spi_set_mode(handle, handle->config.mode) != 0) {
        return -1;
    }
    
    if (emb_spi_set_speed(handle, handle->config.speed_hz) != 0) {
        return -1;
    }
    
    if (emb_spi_set_bits_per_word(handle, handle->config.bits_per_word) != 0) {
        return -1;
    }
    
    return 0;
}