#include <stdio.h>
#include <unistd.h>
#include "utils/logger.h"

void test_logger(void)
{
    emb_logger_init(NULL);
    
    /* 测试不同级别的日志 */
    LOG_DEBUG("TEST", "This is a debug message");
    LOG_INFO("TEST", "This is an info message");
    LOG_WARN("TEST", "This is a warning message");
    LOG_ERROR("TEST", "This is an error message");
    
    /* 不带标签的简化版本 */
    LOG_D("Debug without tag");
    LOG_I("Info without tag");
    LOG_W("Warning without tag");
    LOG_E("Error without tag");
    
    /* 格式化输出 */
    int value = 42;
    const char *name = "logger";
    LOG_INFO("DEMO", "Formatted output: %s=%d", name, value);
    
    /* 更改日志级别 */
    emb_logger_set_level(LOG_LEVEL_WARN);
    LOG_DEBUG("TEST", "This debug message will not be shown");
    LOG_WARN("TEST", "This warning will be shown");
    
    /* 恢复到原始级别 */
    emb_logger_set_level(LOG_LEVEL_INFO);
    
    /* 配置为文件输出 */
    emb_logger_config_t config = {
        .level = LOG_LEVEL_DEBUG,
        .target = LOG_TARGET_FILE,
        .filename = "/tmp/libemb.log",
        .max_file_size = 1024*5,  /* 1KB，便于测试轮转 */
        .max_rotate_files = 3,
        .enable_color = true,
        .show_timestamp = true,
        .show_level = true,
        .show_file_line = true,
        .thread_safe = true
    };
    
    emb_logger_destroy();  /* 先销毁旧的 */
    emb_logger_init(&config);
    
    /* 生成大量日志测试轮转 */
    for (int i = 0; i < 100; i++) {
        LOG_INFO("ROTATE", "Log message %d for rotation test 333", i);
        usleep(10000);  /* 10ms delay */
    }
    
    /* 检查文件大小 */
    size_t size = emb_logger_get_file_size();
    printf("Current log file size: %zu bytes\n", size);
    
    /* 手动触发轮转 */
    emb_logger_rotate();
    
    /* 清理 */
    emb_logger_destroy();
}

int main(void)
{
    test_logger();
    return 0;
}