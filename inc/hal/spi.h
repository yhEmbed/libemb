/*!
    \file spi.h
    \brief SPI硬件接口头文件
    \author yh.jia <cdend99@uni-trend.com.cn>
    \copyright (C) 2026 Uni-trend Technology (China) Co., Ltd.
    \note 2026-06-02：初始版本，实现SPI硬件接口的配置和操作功能
*/

#ifndef __LIBEMB_SPI_H__
#define __LIBEMB_SPI_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/*!
    \enum emb_spi_mode_t
    \brief SPI模式（时钟极性和相位）
 */
typedef enum {
    EMB_SPI_MODE_0 = 0,  /*!< CPOL=0, CPHA=0: 空闲低电平，数据在上升沿采样 */
    EMB_SPI_MODE_1 = 1,  /*!< CPOL=0, CPHA=1: 空闲低电平，数据在下降沿采样 */
    EMB_SPI_MODE_2 = 2,  /*!< CPOL=1, CPHA=0: 空闲高电平，数据在下降沿采样 */
    EMB_SPI_MODE_3 = 3   /*!< CPOL=1, CPHA=1: 空闲高电平，数据在上升沿采样 */
} emb_spi_mode_t;

/*!
    \enum emb_spi_bit_order_t
    \brief SPI位顺序
 */
typedef enum {
    EMB_SPI_MSB_FIRST = 0,  /*!< 高位在前 */
    EMB_SPI_LSB_FIRST = 1   /*!< 低位在前 */
} emb_spi_bit_order_t;

/*!
    \struct emb_spi_config_t
    \brief SPI配置结构体
 */
typedef struct {
    emb_spi_mode_t mode;           /*!< SPI模式 */
    emb_spi_bit_order_t bit_order;  /*!< 位顺序 */
    uint32_t speed_hz;              /*!< 时钟频率（Hz） */
    uint8_t bits_per_word;          /*!< 每个字的位数（通常为8） */
    uint8_t cs_change;              /*!< 传输后是否改变CS（0=保持，1=释放） */
    uint16_t delay_us;             /*!< 传输延迟（微秒） */
} emb_spi_config_t;

/* 默认配置 */
#define EMB_SPI_CONFIG_DEFAULT { \
    .mode = EMB_SPI_MODE_0, \
    .bit_order = EMB_SPI_MSB_FIRST, \
    .speed_hz = 1000000, \
    .bits_per_word = 8, \
    .cs_change = 1, \
    .delay_us = 0 \
}

/* SPI句柄（不透明类型） */
typedef struct emb_spi_handle_s emb_spi_handle_t;

/*!
    \brief 打开SPI设备
    \param[in]  device_path: SPI设备路径（如"/dev/spidev0.0"）
    \param[in]  config: 配置参数（NULL使用默认配置）
    \retval     SPI句柄，失败返回NULL
 */
emb_spi_handle_t *emb_spi_open(const char *device_path, const emb_spi_config_t *config);

/*!
    \brief 关闭SPI设备
    \param[in]  handle: SPI句柄
    \retval     none
 */
void emb_spi_close(emb_spi_handle_t *handle);

/*!
    \brief 设置SPI模式
    \param[in]  handle: SPI句柄
    \param[in]  mode: SPI模式
    \retval     成功返回0，失败返回-1
 */
int emb_spi_set_mode(emb_spi_handle_t *handle, emb_spi_mode_t mode);

/*!
    \brief 获取SPI模式
    \param[in]  handle: SPI句柄
    \param[out] mode: 返回的SPI模式
    \retval     成功返回0，失败返回-1
 */
int emb_spi_get_mode(emb_spi_handle_t *handle, emb_spi_mode_t *mode);

/*!
    \brief 设置SPI时钟频率
    \param[in]  handle: SPI句柄
    \param[in]  speed_hz: 时钟频率（Hz）
    \retval     成功返回0，失败返回-1
 */
int emb_spi_set_speed(emb_spi_handle_t *handle, uint32_t speed_hz);

/*!
    \brief 获取SPI时钟频率
    \param[in]  handle: SPI句柄
    \param[out] speed_hz: 返回的时钟频率
    \retval     成功返回0，失败返回-1
 */
int emb_spi_get_speed(emb_spi_handle_t *handle, uint32_t *speed_hz);

/*!
    \brief 设置每字位数
    \param[in]  handle: SPI句柄
    \param[in]  bits: 每字位数
    \retval     成功返回0，失败返回-1
 */
int emb_spi_set_bits_per_word(emb_spi_handle_t *handle, uint8_t bits);

/*!
    \brief 获取每字位数
    \param[in]  handle: SPI句柄
    \param[out] bits: 返回的每字位数
    \retval     成功返回0，失败返回-1
 */
int emb_spi_get_bits_per_word(emb_spi_handle_t *handle, uint8_t *bits);

/*!
    \brief 完整配置SPI设备
    \param[in]  handle: SPI句柄
    \param[in]  config: 完整配置
    \retval     成功返回0，失败返回-1
 */
int emb_spi_configure(emb_spi_handle_t *handle, const emb_spi_config_t *config);

/*!
    \brief 读写数据（全双工）
    \param[in]  handle: SPI句柄
    \param[in]  tx_buf: 发送数据缓冲区（可以为NULL表示全0）
    \param[out] rx_buf: 接收数据缓冲区（可以为NULL表示忽略接收）
    \param[in]  len: 数据长度
    \retval     成功返回传输字节数，失败返回-1
 */
int emb_spi_transfer(emb_spi_handle_t *handle, const uint8_t *tx_buf, 
                     uint8_t *rx_buf, size_t len);

/*!
    \brief 仅发送数据
    \param[in]  handle: SPI句柄
    \param[in]  data: 发送数据
    \param[in]  len: 数据长度
    \retval     成功返回发送字节数，失败返回-1
 */
int emb_spi_write(emb_spi_handle_t *handle, const uint8_t *data, size_t len);

/*!
    \brief 仅接收数据（发送0xFF）
    \param[in]  handle: SPI句柄
    \param[out] buffer: 接收数据缓冲区
    \param[in]  len: 要接收的字节数
    \retval     成功返回接收字节数，失败返回-1
 */
int emb_spi_read(emb_spi_handle_t *handle, uint8_t *buffer, size_t len);

/*!
    \brief 写入并读取数据
    \param[in]  handle: SPI句柄
    \param[in]  tx_data: 发送数据
    \param[out] rx_data: 接收数据
    \param[in]  len: 数据长度
    \retval     成功返回传输字节数，失败返回-1
 */
int emb_spi_write_read(emb_spi_handle_t *handle, const uint8_t *tx_data,
                      uint8_t *rx_data, size_t len);

/*!
    \brief 设置CS改变标志
    \param[in]  handle: SPI句柄
    \param[in]  cs_change: 0=保持CS，1=释放CS
    \retval     成功返回0，失败返回-1
 */
int emb_spi_set_cs_change(emb_spi_handle_t *handle, uint8_t cs_change);

/*!
    \brief 获取文件描述符（用于多路复用）
    \param[in]  handle: SPI句柄
    \retval     文件描述符，无效返回-1
 */
int emb_spi_get_fd(emb_spi_handle_t *handle);

/*!
    \brief 获取最后错误码
    \param[in]  handle: SPI句柄
    \retval     错误码
 */
int emb_spi_get_last_error(emb_spi_handle_t *handle);

#ifdef __cplusplus
}
#endif

#endif