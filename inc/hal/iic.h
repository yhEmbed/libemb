/*!
    \file iic.h
    \brief I2C硬件接口头文件
    \author yh.jia <cdend99@uni-trend.com.cn>
    \copyright (C) 2026 Uni-trend Technology (China) Co., Ltd.
    \note 2026-06-02：初始版本，实现I2C硬件接口的配置和操作功能
*/

#ifndef __LIBEMB_IIC_H__
#define __LIBEMB_IIC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/*!
    \enum emb_iic_mode_t
    \brief I2C操作模式
 */
typedef enum {
    EMB_IIC_MODE_STANDARD,     /*!< 标准模式（100Kbps） */
    EMB_IIC_MODE_FAST,         /*!< 快速模式（400Kbps） */
    EMB_IIC_MODE_FAST_PLUS     /*!< 快速模式+（1Mbps） */
} emb_iic_mode_t;

/*!
    \struct emb_iic_config_t
    \brief I2C配置结构体
 */
typedef struct {
    emb_iic_mode_t mode;       /*!< 操作模式 */
    uint16_t slave_addr;       /*!< 从设备地址（7位或10位） */
    bool ten_bit_addr;         /*!< 是否使用10位地址 */
    uint32_t timeout_ms;      /*!< 操作超时时间（毫秒） */
} emb_iic_config_t;

/* 默认配置 */
#define EMB_IIC_CONFIG_DEFAULT { \
    .mode = EMB_IIC_MODE_FAST, \
    .slave_addr = 0x00, \
    .ten_bit_addr = false, \
    .timeout_ms = 1000 \
}

/* I2C句柄（不透明类型） */
typedef struct emb_iic_handle_s emb_iic_handle_t;

/*!
    \brief 打开I2C设备
    \param[in]  device_path: I2C设备路径（如"/dev/i2c-1"）
    \param[in]  config: 配置参数（NULL使用默认配置）
    \retval     I2C句柄，失败返回NULL
 */
emb_iic_handle_t *emb_iic_open(const char *device_path, const emb_iic_config_t *config);

/*!
    \brief 关闭I2C设备
    \param[in]  handle: I2C句柄
    \retval     none
 */
void emb_iic_close(emb_iic_handle_t *handle);

/*!
    \brief 设置从设备地址
    \param[in]  handle: I2C句柄
    \param[in]  slave_addr: 从设备地址
    \retval     成功返回0，失败返回-1
 */
int emb_iic_set_slave_addr(emb_iic_handle_t *handle, uint16_t slave_addr);

/*!
    \brief 获取从设备地址
    \param[in]  handle: I2C句柄
    \param[out] slave_addr: 返回的从设备地址
    \retval     成功返回0，失败返回-1
 */
int emb_iic_get_slave_addr(emb_iic_handle_t *handle, uint16_t *slave_addr);

/*!
    \brief 设置I2C模式
    \param[in]  handle: I2C句柄
    \param[in]  mode: 操作模式
    \retval     成功返回0，失败返回-1
 */
int emb_iic_set_mode(emb_iic_handle_t *handle, emb_iic_mode_t mode);

/*!
    \brief 获取I2C模式
    \param[in]  handle: I2C句柄
    \param[out] mode: 返回的操作模式
    \retval     成功返回0，失败返回-1
 */
int emb_iic_get_mode(emb_iic_handle_t *handle, emb_iic_mode_t *mode);

/*!
    \brief 写入数据到I2C设备
    \param[in]  handle: I2C句柄
    \param[in]  reg_addr: 寄存器地址（如果设备无寄存器则为NULL）
    \param[in]  reg_addr_len: 寄存器地址长度（字节数，0表示无寄存器地址）
    \param[in]  data: 要写入的数据
    \param[in]  size: 数据长度
    \retval     成功返回写入的字节数，失败返回-1
 */
int emb_iic_write(emb_iic_handle_t *handle, const uint8_t *reg_addr, size_t reg_addr_len,
                  const uint8_t *data, size_t size);

/*!
    \brief 从I2C设备读取数据
    \param[in]  handle: I2C句柄
    \param[in]  reg_addr: 寄存器地址（如果设备无寄存器则为NULL）
    \param[in]  reg_addr_len: 寄存器地址长度（字节数，0表示无寄存器地址）
    \param[out] buffer: 接收数据的缓冲区
    \param[in]  size: 要读取的字节数
    \retval     成功返回读取的字节数，失败返回-1
 */
int emb_iic_read(emb_iic_handle_t *handle, const uint8_t *reg_addr, size_t reg_addr_len,
                 uint8_t *buffer, size_t size);

/*!
    \brief 写入并读取数据（repeated start）
    \param[in]  handle: I2C句柄
    \param[in]  reg_addr: 寄存器地址
    \param[in]  reg_addr_len: 寄存器地址长度
    \param[out] buffer: 接收数据的缓冲区
    \param[in]  size: 要读取的字节数
    \retval     成功返回读取的字节数，失败返回-1
 */
int emb_iic_write_read(emb_iic_handle_t *handle, const uint8_t *reg_addr, size_t reg_addr_len,
                      uint8_t *buffer, size_t size);

/*!
    \brief 扫描I2C总线上的设备
    \param[in]  handle: I2C句柄
    \param[out] addresses: 存储发现地址的数组（需要足够大的空间）
    \param[in]  max_count: 数组最大容量
    \retval     发现的设备数量，失败返回-1
 */
int emb_iic_scan(emb_iic_handle_t *handle, uint16_t *addresses, size_t max_count);

/*!
    \brief 检测指定地址的设备是否存在
    \param[in]  handle: I2C句柄
    \param[in]  slave_addr: 要检测的从设备地址
    \retval     设备存在返回true，不存在返回false
 */
bool emb_iic_probe(emb_iic_handle_t *handle, uint16_t slave_addr);

/*!
    \brief 获取文件描述符（用于多路复用）
    \param[in]  handle: I2C句柄
    \retval     文件描述符，无效返回-1
 */
int emb_iic_get_fd(emb_iic_handle_t *handle);

/*!
    \brief 获取最后错误码
    \param[in]  handle: I2C句柄
    \retval     错误码
 */
int emb_iic_get_last_error(emb_iic_handle_t *handle);

#ifdef __cplusplus
}
#endif

#endif