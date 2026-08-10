/*!
    \file iic_example.c
    \brief I2C示例程序
    \author yh.jia <cdend99@uni-trend.com.cn>
    \copyright (C) 2026 Uni-trend Technology (China) Co., Ltd.
    \note 2026-06-02: Initial version, test all I2C APIs
*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <getopt.h>
#include "hal/iic.h"
#include "utils/logger.h"

#define LOG_TAG "IIC_EXAMPLE"

static const char *iic_mode_str(emb_iic_mode_t mode)
{
    switch (mode) {
        case EMB_IIC_MODE_STANDARD:  return "Standard (100Kbps)";
        case EMB_IIC_MODE_FAST:      return "Fast (400Kbps)";
        case EMB_IIC_MODE_FAST_PLUS: return "Fast Plus (1Mbps)";
        default:                     return "Unknown";
    }
}

/*!
    \brief      打印帮助信息
    \param[in]  none
    \param[out] none
    \retval     none
*/
static void print_help(void)
{
    printf("Usage: iic_example [options]\n");
    printf("\nOptions:\n");
    printf("  -d, --device <path>       I2C device path (default: /dev/i2c-1)\n");
    printf("  -a, --addr <address>      Slave address (hex, default: 0x68)\n");
    printf("  -m, --mode <mode>         I2C mode: standard, fast, fast-plus (default: fast)\n");
    printf("  -r, --reg <addr>          Register address (hex)\n");
    printf("  -w, --write <data>        Data to write (hex string, space-separated)\n");
    printf("  -l, --length <len>        Read length (default: 1)\n");
    printf("  -s, --scan                Scan I2C bus for devices\n");
    printf("  -p, --probe               Probe specified slave address\n");
    printf("  -t, --test                Run read/write test cycle\n");
    printf("  -L, --log-level <level>   Log level: 0=DEBUG, 1=INFO, 2=WARN, 3=ERROR (default: 1)\n");
    printf("  -o, --log-disable         Disable log output\n");
    printf("  -h, --help                Show this help message\n");
    printf("\nExamples:\n");
    printf("  ./iic_example -d /dev/i2c-1 -a 0x68 -s\n");
    printf("  ./iic_example -d /dev/i2c-1 -a 0x68 -r 0x00 -l 4\n");
    printf("  ./iic_example -d /dev/i2c-1 -a 0x68 -r 0x00 -w 55 AA 12 34\n");
    printf("  ./iic_example -d /dev/i2c-1 -a 0x68 -t\n");
}

/*!
    \brief      测试I2C设备打开和关闭
    \param[in]  device_path: I2C设备路径
    \param[out] none
    \retval     none
*/
static void test_open_close(const char *device_path)
{
    printf("\n[Test] Open and close I2C device\n");
    
    emb_iic_handle_t *handle = emb_iic_open(device_path, NULL);
    if (!handle) {
        printf("  [FAIL] Failed to open I2C device %s\n", device_path);
        return;
    }
    
    printf("  [PASS] Opened %s successfully\n", device_path);
    
    int fd = emb_iic_get_fd(handle);
    printf("  File descriptor: %d\n", fd);
    
    emb_iic_close(handle);
    printf("  [PASS] Device closed\n");
}

/*!
    \brief      测试I2C配置操作
    \param[in]  handle: I2C句柄
    \param[in]  mode: I2C模式
    \param[in]  slave_addr: 从设备地址
    \param[out] none
    \retval     none
*/
static void test_config(emb_iic_handle_t *handle, emb_iic_mode_t mode, uint16_t slave_addr)
{
    printf("\n[Test] Configuration operations\n");
    
    if (emb_iic_set_mode(handle, mode) != 0) {
        printf("  [FAIL] Failed to set mode\n");
        return;
    }
    printf("  [PASS] Mode set to %s\n", iic_mode_str(mode));
    
    emb_iic_mode_t get_mode;
    if (emb_iic_get_mode(handle, &get_mode) == 0) {
        printf("  Current mode: %s\n", iic_mode_str(get_mode));
    }
    
    if (emb_iic_set_slave_addr(handle, slave_addr) != 0) {
        printf("  [FAIL] Failed to set slave address\n");
        return;
    }
    printf("  [PASS] Slave address set to 0x%02X\n", slave_addr);
    
    uint16_t get_addr;
    if (emb_iic_get_slave_addr(handle, &get_addr) == 0) {
        printf("  Current slave address: 0x%02X\n", get_addr);
    }
}

/*!
    \brief      测试I2C总线扫描
    \param[in]  device_path: I2C设备路径
    \param[out] none
    \retval     none
*/
static void test_scan(const char *device_path)
{
    printf("\n[Test] Scan I2C bus\n");
    
    emb_iic_handle_t *handle = emb_iic_open(device_path, NULL);
    if (!handle) {
        printf("  [FAIL] Failed to open device\n");
        return;
    }
    
    uint16_t addresses[128];
    int count = emb_iic_scan(handle, addresses, 128);
    
    if (count < 0) {
        printf("  [FAIL] Scan failed, error: %d\n", emb_iic_get_last_error(handle));
    } else if (count == 0) {
        printf("  No devices found\n");
    } else {
        printf("  Found %d device(s):\n", count);
        int i;
        for (i = 0; i < count; i++) {
            printf("    0x%02X\n", addresses[i]);
        }
    }
    
    emb_iic_close(handle);
}

/*!
    \brief      测试I2C设备探测
    \param[in]  device_path: I2C设备路径
    \param[in]  slave_addr: 要探测的从设备地址
    \param[out] none
    \retval     none
*/
static void test_probe(const char *device_path, uint16_t slave_addr)
{
    printf("\n[Test] Probe device at 0x%02X\n", slave_addr);
    
    emb_iic_handle_t *handle = emb_iic_open(device_path, NULL);
    if (!handle) {
        printf("  [FAIL] Failed to open device\n");
        return;
    }
    
    emb_iic_set_slave_addr(handle, slave_addr);
    bool exists = emb_iic_probe(handle, slave_addr);
    
    if (exists) {
        printf("  [PASS] Device found\n");
    } else {
        printf("  Device not found\n");
    }
    
    emb_iic_close(handle);
}

/*!
    \brief      测试I2C读取操作
    \param[in]  handle: I2C句柄
    \param[in]  reg_addr: 寄存器地址
    \param[in]  length: 读取长度
    \param[out] none
    \retval     none
*/
static void test_read(emb_iic_handle_t *handle, uint8_t reg_addr, size_t length)
{
    printf("\n[Test] Read %zu bytes from register 0x%02X\n", length, reg_addr);
    
    uint8_t buffer[256];
    int bytes_read = emb_iic_read(handle, &reg_addr, 1, buffer, length);
    
    if (bytes_read < 0) {
        printf("  [FAIL] Read failed, error: %d\n", emb_iic_get_last_error(handle));
        return;
    }
    
    printf("  [PASS] Read %d bytes:", bytes_read);
    int i;
    for (i = 0; i < bytes_read; i++) {
        printf(" 0x%02X", buffer[i]);
    }
    printf("\n");
}

/*!
    \brief      测试I2C写入操作
    \param[in]  handle: I2C句柄
    \param[in]  reg_addr: 寄存器地址
    \param[in]  data: 要写入的数据
    \param[in]  size: 数据长度
    \param[out] none
    \retval     none
*/
static void test_write(emb_iic_handle_t *handle, uint8_t reg_addr, const uint8_t *data, size_t size)
{
    printf("\n[Test] Write %zu bytes to register 0x%02X\n", size, reg_addr);
    
    int bytes_written = emb_iic_write(handle, &reg_addr, 1, data, size);
    
    if (bytes_written < 0) {
        printf("  [FAIL] Write failed, error: %d\n", emb_iic_get_last_error(handle));
        return;
    }
    
    printf("  [PASS] Wrote %d bytes:", bytes_written);
    size_t i;
    for (i = 0; i < size; i++) {
        printf(" 0x%02X", data[i]);
    }
    printf("\n");
}

/*!
    \brief      测试I2C写入后读取（复合操作）
    \param[in]  handle: I2C句柄
    \param[in]  reg_addr: 寄存器地址
    \param[in]  read_len: 读取长度
    \param[out] none
    \retval     none
*/
static void test_write_read(emb_iic_handle_t *handle, uint8_t reg_addr, size_t read_len)
{
    printf("\n[Test] Write-read combined (repeated start)\n");
    
    uint8_t buffer[256];
    int bytes_read = emb_iic_write_read(handle, &reg_addr, 1, buffer, read_len);
    
    if (bytes_read < 0) {
        printf("  [FAIL] Write-read failed, error: %d\n", emb_iic_get_last_error(handle));
        return;
    }
    
    printf("  [PASS] Read %d bytes:", bytes_read);
    int i;
    for (i = 0; i < bytes_read; i++) {
        printf(" 0x%02X", buffer[i]);
    }
    printf("\n");
}

/*!
    \brief      测试读写循环
    \param[in]  handle: I2C句柄
    \param[in]  slave_addr: 从设备地址
    \param[out] none
    \retval     none
*/
static void test_read_write_cycle(emb_iic_handle_t *handle, uint16_t slave_addr)
{
    printf("\n[Test] Read-write cycle test\n");
    
    emb_iic_set_slave_addr(handle, slave_addr);
    
    uint8_t write_data[] = {0x55, 0xAA, 0x12, 0x34};
    uint8_t test_reg = 0x00;
    
    printf("  Writing: 0x%02X 0x%02X 0x%02X 0x%02X\n",
           write_data[0], write_data[1], write_data[2], write_data[3]);
    
    emb_iic_write(handle, &test_reg, 1, write_data, sizeof(write_data));
    
    usleep(10000);
    
    uint8_t read_buffer[256];
    emb_iic_write_read(handle, &test_reg, 1, read_buffer, sizeof(write_data));
    
    printf("  Read: 0x%02X 0x%02X 0x%02X 0x%02X\n",
           read_buffer[0], read_buffer[1], read_buffer[2], read_buffer[3]);
    
    if (memcmp(write_data, read_buffer, sizeof(write_data)) == 0) {
        printf("  [PASS] Data matches!\n");
    } else {
        printf("  [FAIL] Data mismatch\n");
    }
}

/*!
    \brief      测试空指针错误处理
    \param[in]  none
    \param[out] none
    \retval     none
*/
static void test_null_handling(void)
{
    printf("\n[Test] NULL handle error handling\n");
    
    if (emb_iic_open(NULL, NULL) == NULL) {
        printf("  [PASS] emb_iic_open(NULL) returns NULL\n");
    } else {
        printf("  [FAIL] emb_iic_open(NULL) should return NULL\n");
    }
    
    emb_iic_close(NULL);
    printf("  [PASS] emb_iic_close(NULL) does not crash\n");
    
    uint16_t addr;
    if (emb_iic_set_slave_addr(NULL, 0x68) != 0) {
        printf("  [PASS] set_slave_addr(NULL) returns error\n");
    } else {
        printf("  [FAIL] set_slave_addr(NULL) should return error\n");
    }
    
    if (emb_iic_get_slave_addr(NULL, &addr) != 0) {
        printf("  [PASS] get_slave_addr(NULL) returns error\n");
    } else {
        printf("  [FAIL] get_slave_addr(NULL) should return error\n");
    }
    
    emb_iic_mode_t mode;
    if (emb_iic_set_mode(NULL, EMB_IIC_MODE_FAST) != 0) {
        printf("  [PASS] set_mode(NULL) returns error\n");
    } else {
        printf("  [FAIL] set_mode(NULL) should return error\n");
    }
    
    if (emb_iic_get_mode(NULL, &mode) != 0) {
        printf("  [PASS] get_mode(NULL) returns error\n");
    } else {
        printf("  [FAIL] get_mode(NULL) should return error\n");
    }
    
    uint8_t buf[10];
    if (emb_iic_read(NULL, buf, 0, buf, 10) < 0) {
        printf("  [PASS] read(NULL) returns error\n");
    } else {
        printf("  [FAIL] read(NULL) should return error\n");
    }
    
    if (emb_iic_write(NULL, buf, 0, buf, 10) < 0) {
        printf("  [PASS] write(NULL) returns error\n");
    } else {
        printf("  [FAIL] write(NULL) should return error\n");
    }
    
    if (emb_iic_write_read(NULL, buf, 0, buf, 10) < 0) {
        printf("  [PASS] write_read(NULL) returns error\n");
    } else {
        printf("  [FAIL] write_read(NULL) should return error\n");
    }
    
    if (emb_iic_scan(NULL, NULL, 0) < 0) {
        printf("  [PASS] scan(NULL) returns error\n");
    } else {
        printf("  [FAIL] scan(NULL) should return error\n");
    }
    
    if (emb_iic_probe(NULL, 0x68) == false) {
        printf("  [PASS] probe(NULL) returns false\n");
    } else {
        printf("  [FAIL] probe(NULL) should return false\n");
    }
    
    if (emb_iic_get_fd(NULL) < 0) {
        printf("  [PASS] get_fd(NULL) returns -1\n");
    } else {
        printf("  [FAIL] get_fd(NULL) should return -1\n");
    }
}

/*!
    \brief      测试错误码获取
    \param[in]  handle: I2C句柄
    \param[out] none
    \retval     none
*/
static void test_error_handling(emb_iic_handle_t *handle)
{
    printf("\n[Test] Error handling test\n");
    
    int error = emb_iic_get_last_error(handle);
    printf("  Current error code: %d\n", error);
    
    emb_iic_close(NULL);
    error = emb_iic_get_last_error(NULL);
    printf("  Error after NULL close: %d\n", error);
}

int main(int argc, char *argv[])
{
    const char *device_path = "/dev/i2c-1";
    uint16_t slave_addr = 0x68;
    emb_iic_mode_t mode = EMB_IIC_MODE_FAST;
    uint8_t reg_addr = 0x00;
    uint8_t write_data[256];
    size_t write_len = 0;
    size_t read_len = 1;
    int do_scan = 0;
    int do_probe = 0;
    int do_test = 0;
    int do_read = 0;
    int do_write = 0;
    emb_log_level_t log_level = LOG_LEVEL_INFO;
    int log_enable = 1;
    
    struct option long_options[] = {
        {"device", required_argument, 0, 'd'},
        {"addr", required_argument, 0, 'a'},
        {"mode", required_argument, 0, 'm'},
        {"reg", required_argument, 0, 'r'},
        {"write", required_argument, 0, 'w'},
        {"length", required_argument, 0, 'l'},
        {"scan", no_argument, 0, 's'},
        {"probe", no_argument, 0, 'p'},
        {"test", no_argument, 0, 't'},
        {"log-level", required_argument, 0, 'L'},
        {"log-disable", no_argument, 0, 'o'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    int option_index = 0;
    int opt;
    
    while ((opt = getopt_long(argc, argv, "d:a:m:r:w:l:sptL:oh", 
                             long_options, &option_index)) != -1) {
        switch (opt) {
            case 'd':
                device_path = optarg;
                break;
            case 'a':
                slave_addr = (uint16_t)strtol(optarg, NULL, 16);
                break;
            case 'm':
                if (strcmp(optarg, "standard") == 0) {
                    mode = EMB_IIC_MODE_STANDARD;
                } else if (strcmp(optarg, "fast") == 0) {
                    mode = EMB_IIC_MODE_FAST;
                } else if (strcmp(optarg, "fast-plus") == 0) {
                    mode = EMB_IIC_MODE_FAST_PLUS;
                }
                break;
            case 'r':
                reg_addr = (uint8_t)strtol(optarg, NULL, 16);
                do_read = 1;
                break;
            case 'w': {
                char *token = strtok(optarg, " \t");
                write_len = 0;
                while (token != NULL && write_len < 256) {
                    write_data[write_len++] = (uint8_t)strtol(token, NULL, 16);
                    token = strtok(NULL, " \t");
                }
                do_write = 1;
                break;
            }
            case 'l':
                read_len = atoi(optarg);
                break;
            case 's':
                do_scan = 1;
                break;
            case 'p':
                do_probe = 1;
                break;
            case 't':
                do_test = 1;
                break;
            case 'L':
                log_level = (emb_log_level_t)atoi(optarg);
                break;
            case 'o':
                log_enable = 0;
                break;
            case 'h':
            default:
                print_help();
                return 0;
        }
    }
    
    emb_logger_config_t log_config = {
        .level = log_enable ? log_level : LOG_LEVEL_ERROR,
        .target = LOG_TARGET_STDOUT,
        .thread_safe = true
    };
    
    emb_logger_init(NULL);
    
    printf("===========================================\n");
    printf("       I2C API Test Program\n");
    printf("===========================================\n");
    printf("Device: %s\n", device_path);
    printf("Slave Address: 0x%02X\n", slave_addr);
    printf("Mode: %s\n", iic_mode_str(mode));
    printf("===========================================\n");
    
    test_null_handling();
    
    test_open_close(device_path);
    
    if (do_scan) {
        test_scan(device_path);
    }
    
    if (do_probe) {
        test_probe(device_path, slave_addr);
    }
    
    emb_iic_config_t config = EMB_IIC_CONFIG_DEFAULT;
    config.slave_addr = slave_addr;
    config.mode = mode;
    
    emb_iic_handle_t *handle = emb_iic_open(device_path, &config);
    if (!handle) {
        printf("\n[ERROR] Failed to open I2C device %s\n", device_path);
        emb_logger_destroy();
        return 1;
    }
    
    printf("\n[INFO] I2C device opened successfully\n");
    
    test_config(handle, mode, slave_addr);
    
    test_error_handling(handle);
    
    if (do_read && !do_write) {
        test_read(handle, reg_addr, read_len);
    }
    
    if (do_write) {
        test_write(handle, reg_addr, write_data, write_len);
    }
    
    if (do_read && do_write) {
        test_write_read(handle, reg_addr, read_len);
    }
    
    if (do_test) {
        test_read_write_cycle(handle, slave_addr);
    }
    
    emb_iic_close(handle);
    
    printf("\n===========================================\n");
    printf("       I2C Test Completed\n");
    printf("===========================================\n");
    
    emb_logger_destroy();
    return 0;
}