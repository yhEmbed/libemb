#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "errno.h"
#include "hal/uart.h"
#include "utils/logger.h"
#include "utils/timer.h"
#define UART_TEST_DEVICE "/dev/ttyS1"
void test_uart_basic(void)
{
    emb_uart_handle_t *uart;
    emb_uart_config_t config = EMB_UART_CONFIG_DEFAULT;
    
    LOG_INFO("UART", "Testing basic UART operations...");
    
    /* 打开串口 */
    uart = emb_uart_open(UART_TEST_DEVICE, &config);
    if (!uart) {
        LOG_ERROR("UART", "Failed to open UART device");
        return;
    }
    /* 获取当前配置 */
    emb_uart_config_t current_config;
    if (emb_uart_get_config(uart, &current_config) == 0) {
        LOG_INFO("UART", "Current baud rate: %d", current_config.baud_rate);
        LOG_INFO("UART", "Current parity: %d", current_config.parity);
    }
    /* 发送数据 */
    const char *test_data = "Hello, UART!\n";
    int written = emb_uart_write_string(uart, test_data, 1000);
    if (written > 0) {
        LOG_INFO("UART", "Written %d bytes", written);
    }
    
    /* 读取数据（如果有回环） */
    uint8_t buffer[1024];
    LOG_INFO("UART", "Reading with timeout (5000ms)...");
    int read_bytes = emb_uart_read(uart, buffer, sizeof(buffer) - 1, 5000);
    if (read_bytes > 0) {
        buffer[read_bytes] = '\0';
        LOG_INFO("UART", "Read %d bytes: %s", read_bytes, buffer);
    }
    
    /* 检查可用字节数 */
    int available = emb_uart_get_bytes_available(uart);
    LOG_INFO("UART", "Available bytes: %d", available);
    
    /* 关闭串口 */
    emb_uart_close(uart);
    LOG_INFO("UART", "UART test completed");
}

void test_uart_read_timeout(void)
{
    emb_uart_handle_t *uart;
    emb_uart_config_t config = EMB_UART_CONFIG_DEFAULT;
    uint8_t buffer[1024];
    
    LOG_INFO("UART", "Testing UART timeout...");
    
    uart = emb_uart_open(UART_TEST_DEVICE, &config);
    if (!uart) {
        return;
    }
    
    /* 设置超时读取（100ms） */
    LOG_INFO("UART", "Reading with 100ms timeout (should timeout)...");
    int read_bytes = emb_uart_read(uart, buffer, sizeof(buffer), 100);
    if (read_bytes < 0) {
        int err = emb_uart_get_last_error(uart);
        if (err == ETIMEDOUT) {
            LOG_INFO("UART", "Read timeout as expected");
        } else {
            LOG_ERROR("UART", "Read error: %s", emb_uart_strerror(err));
        }
    }else {
        buffer[read_bytes] = '\0';
        LOG_INFO("UART", "Read %d bytes: %s", read_bytes, buffer);
    }
    
    emb_uart_close(uart);
}

void test_uart_read_timeout_loop(void)
{
    emb_uart_handle_t *uart;
    emb_uart_config_t config = EMB_UART_CONFIG_DEFAULT;
    uint8_t buffer[1024];
    
    LOG_INFO("UART", "Testing UART timeout...");
    
    uart = emb_uart_open(UART_TEST_DEVICE, &config);
    if (!uart) {
        return;
    }
    
    /* 设置超时读取（100ms） */
    LOG_INFO("UART", "Reading with 100ms timeout (should timeout)...");
    uint32_t total_read_bytes = 0;
    while(1){
        int read_bytes = emb_uart_read(uart, buffer, sizeof(buffer), 100);
        
        if (read_bytes < 0) {
            int err = emb_uart_get_last_error(uart);
            if (err == ETIMEDOUT) {
                LOG_INFO("UART", "Read timeout as expected");
            } else {
                LOG_ERROR("UART", "Read error: %s", emb_uart_strerror(err));
            }
        }else {
            buffer[read_bytes] = '\0';
            total_read_bytes += read_bytes;
            LOG_INFO("UART", "Total: %d,Read %d bytes: %s", total_read_bytes, read_bytes, buffer);
        }
    }
    emb_uart_close(uart);
}

void test_uart_read_nonblock(void)
{
    emb_uart_handle_t *uart;
    emb_uart_config_t config = EMB_UART_CONFIG_DEFAULT;
    uint8_t buffer[1024];
    
    LOG_INFO("UART", "Testing UART non-blocking read...");
    
    uart = emb_uart_open(UART_TEST_DEVICE, &config);
    if (!uart) {
        return;
    }
    
    /* 非阻塞读取串口数据 */
    LOG_INFO("UART", "Reading with non-blocking...");
    int read_bytes = emb_uart_read_nonblock(uart, buffer, sizeof(buffer));
    if (read_bytes < 0) {
        int err = emb_uart_get_last_error(uart);
        if (err == ETIMEDOUT) {
            LOG_INFO("UART", "Read timeout as expected");
        } else {
            LOG_ERROR("UART", "Read error: %s", emb_uart_strerror(err));
        }
    }
    
    emb_uart_close(uart);
}

void test_uart_write_timeout_loop(void)
{
    emb_uart_handle_t *uart;
    emb_uart_config_t config = EMB_UART_CONFIG_DEFAULT;
    uint8_t buffer[1024]="AT+SSEND=300000000000,FEFEFEFE3638373135333030303830323232363831313034333333323334333541333136313631";
    
    LOG_INFO("UART", "Testing UART write timeout...");
    
    uart = emb_uart_open(UART_TEST_DEVICE, &config);
    if (!uart) {
        return;
    }

    LOG_INFO("UART", "Writing with 100ms timeout (should timeout)...");
    uint32_t total_write_bytes = 0;
    
    while(1){
        int write_bytes = emb_uart_write(uart, buffer, strlen(buffer), 100);
        
        if (write_bytes < 0) {
            int err = emb_uart_get_last_error(uart);
            if (err == ETIMEDOUT) {
                LOG_INFO("UART", "Read timeout as expected");
            } else {
                LOG_ERROR("UART", "Read error: %s", emb_uart_strerror(err));
            }
        }else {
            total_write_bytes += write_bytes;
            printf( "Total: %d,Write %d\n", total_write_bytes, write_bytes);
            if(total_write_bytes == 100*1000){
                break;
            }
        }
        // usleep(8*1000);
        // emb_delay_ms(8);
    }
    emb_uart_close(uart);
}

void test_uart_write_wait_drain_timeout_loop(void)
{
    emb_uart_handle_t *uart;
    emb_uart_config_t config = EMB_UART_CONFIG_DEFAULT;
    uint8_t buffer[1024]="AT+SSEND=300000000000,FEFEFEFE3638373135333030303830323232363831313034333333323334333541333136313631AT+SSEND=300000000000,FEFEFEFE3638373135333030303830323232363831313034333333323334333541333136313631AT+SSEND=300000000000,FEFEFEFE3638373135333030303830323232363831313034333333323334333541333136313631AT+SSEND=300000000000,FEFEFEFE3638373135333030303830323232363831313034333333323334333541333136313631AT+SSEND=300000000000,FEFEFEFE3638373135333030303830323232363831313034333333323334333541333136313631AT+SSEND=300000000000,FEFEFEFE3638373135333030303830323232363831313034333333323334333541333136313631AT+SSEND=300000000000,FEFEFEFE3638373135333030303830323232363831313034333333323334333541333136313631AT+SSEND=300000000000,FEFEFEFE3638373135333030303830323232363831313034333333323334333541333136313631AT+SSEND=300000000000,FEFEFEFE3638373135333030303830323232363831313034333333323334333541333136313631AT+SSEND=300000000000,FEFEFEFE3638373135333030303830323232363831313034333333323334333541333136313631";
    
    LOG_INFO("UART", "Testing UART write wait drain timeout...");
    
    uart = emb_uart_open(UART_TEST_DEVICE, &config);
    if (!uart) {
        return;
    }

    LOG_INFO("UART", "Writing with 100ms timeout (should timeout)...");
    uint32_t total_write_bytes = 0;
    
    while(1){
        int write_bytes = emb_uart_write(uart, buffer, strlen(buffer), 100);
        emb_uart_drain(uart, 100);
        if (write_bytes < 0) {
            int err = emb_uart_get_last_error(uart);
            if (err == ETIMEDOUT) {
                LOG_INFO("UART", "Read timeout as expected");
            } else {
                LOG_ERROR("UART", "Read error: %s", emb_uart_strerror(err));
            }
        }else {
            total_write_bytes += write_bytes;
            printf( "Total: %d,Write %d\n", total_write_bytes, write_bytes);
            if(total_write_bytes == 100*1000){
                break;
            }
        }
        // usleep(8*1000);
        // emb_delay_ms(8);
    }
    emb_uart_close(uart);
}

void test_uart_configuration(void)
{
    emb_uart_handle_t *uart;
    emb_uart_config_t config;
    
    LOG_INFO("UART", "Testing UART configuration...");
    
    /* 自定义配置 */
    config.baud_rate = EMB_UART_BAUD_57600;
    config.data_bits = EMB_UART_DATA_8;
    config.stop_bits = EMB_UART_STOP_1;
    config.parity = EMB_UART_PARITY_EVEN;
    config.flow_control = EMB_UART_FLOW_NONE;
    config.use_canonical = false;
    config.vmin = 1;
    config.vtime = 10;  /* 1秒超时 */
    
    uart = emb_uart_open(UART_TEST_DEVICE, &config);
    if (!uart) {
        return;
    }
    
    /* 获取当前配置 */
    emb_uart_config_t current_config;
    if (emb_uart_get_config(uart, &current_config) == 0) {
        LOG_INFO("UART", "Current baud rate: %d", current_config.baud_rate);
        LOG_INFO("UART", "Current parity: %d", current_config.parity);
    }
    
    /* 修改配置 */
    config.baud_rate = EMB_UART_BAUD_115200;
    config.parity = EMB_UART_PARITY_NONE;
    emb_uart_set_config(uart, &config);
    
    emb_uart_close(uart);
}

int main(void)
{
    /* 初始化日志系统 */
    emb_logger_init(NULL);
    /* 初始化时间系统 */
    emb_time_init();
    /* 测试UART功能 */
    // test_uart_basic();
    // test_uart_read_timeout();
    // test_uart_read_timeout_loop();
    // test_uart_write_timeout_loop();
    test_uart_write_wait_drain_timeout_loop();
    // test_uart_configuration();
    
    /* 清理 */
    emb_logger_destroy();
    
    return 0;
}