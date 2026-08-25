/*!
    \file fifo_example.c
    \brief 命名管道（FIFO）示例代码
    \author yh.jia <cdend99@uni-trend.com.cn>
    \copyright (C) 2026 Uni-trend Technology (China) Co., Ltd.
    \note 演示命名管道的创建、删除、阻塞/非阻塞读写、行读取和超时功能
          支持通过命令行参数选择单项测试
*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <sys/wait.h>
#include "errno.h"
#include "utils/fifo.h"
#include "utils/logger.h"
#include "utils/timer.h"

#define FIFO_TEST_PATH "/tmp/emb_test_fifo"
#define LOG_TAG "FIFO_EXAMPLE"

/*!
    \brief 打印程序使用帮助
    \param[in]  none
    \retval     none
 */
static void print_help(void)
{
    printf("Usage: fifo_example [option]\n");
    printf("\n");
    printf("Options:\n");
    printf("  -h, --help         Show this help message\n");
    printf("  -c, --create       Test FIFO create and remove\n");
    printf("  -w, --write <msg>  Write one message to FIFO then exit (default: \"Hello, FIFO!\")\n");
    printf("  -r, --read [n]     Read n messages from FIFO then exit (default: 1, newline separated)\n");
    printf("  -l, --line         Test FIFO line read\n");
    printf("  -t, --timeout      Test FIFO read timeout\n");
    printf("  -n, --nonblock     Test FIFO non-blocking read\n");
    printf("  -a, --all          Run all tests\n");
    printf("\n");
    printf("Examples:\n");
    printf("  fifo_example -r 3        # terminal 1: read 3 messages (run first)\n");
    printf("  fifo_example -w hello    # terminal 2: write a message\n");
    printf("  fifo_example -a          # run all tests\n");
}

/*!
    \brief 往FIFO写入一条消息后退出
    \param[in]  msg: 消息内容（自动追加换行）
    \retval     成功返回0，失败返回-1
 */
static int test_fifo_write_msg(const char *msg)
{
    emb_fifo_handle_t *fifo;
    emb_fifo_config_t config = EMB_FIFO_CONFIG_DEFAULT;
    char buf[512];
    int written;

    if (!msg) {
        msg = "Hello, FIFO!";
    }
    snprintf(buf, sizeof(buf), "%s\n", msg);

    LOG_INFO(LOG_TAG, "Writing one message to FIFO...");
    // /* 方式1（推荐）：读写模式打开，无需读端配合，永不阻塞，写入后立即退出 */
    // fifo = emb_fifo_open(FIFO_TEST_PATH, EMB_FIFO_MODE_READ_WRITE, &config);
    /* 方式2：阻塞只写模式打开，需要先有读端打开，否则open会一直等待读端 */
    fifo = emb_fifo_open(FIFO_TEST_PATH, EMB_FIFO_MODE_WRITE, &config);
    if (!fifo) {
        LOG_ERROR(LOG_TAG, "Failed to open FIFO for writing");
        return -1;
    }

    written = emb_fifo_write_string(fifo, buf);
    if (written > 0) {
        printf("Written %d bytes: %s", written, buf);
    } else {
        LOG_ERROR(LOG_TAG, "Write failed, errno=%d (%s)",
                  emb_fifo_get_last_error(fifo), emb_fifo_strerror(emb_fifo_get_last_error(fifo)));
        emb_fifo_close(fifo);
        return -1;
    }

    emb_fifo_close(fifo);
    return 0;
}

/*!
    \brief 从FIFO读取n条消息后退出
    \param[in]  n: 读取的消息条数（每条以换行分隔）
    \retval     成功返回0，失败返回-1
 */
static int test_fifo_read_messages(int n)
{
    emb_fifo_handle_t *fifo;
    emb_fifo_config_t config = EMB_FIFO_CONFIG_DEFAULT;
    char line[256];
    int count = 0;

    if (n < 1) {
        n = 1;
    }

    LOG_INFO(LOG_TAG, "Reading %d message(s) from FIFO, waiting for writer...", n);
    /* 阻塞只读模式打开：无写端时open会阻塞等待，直到有写端（O_WRONLY或O_RDWR）打开 */
    fifo = emb_fifo_open(FIFO_TEST_PATH, EMB_FIFO_MODE_READ, &config);
    if (!fifo) {
        LOG_ERROR(LOG_TAG, "Failed to open FIFO for reading");
        return -1;
    }

    /* 逐条读取（每条以换行分隔，每行超时5秒） */
    for (int i = 0; i < n; i++) {
        int len = emb_fifo_read_line(fifo, line, sizeof(line), 5000);
        if (len > 0) {
            printf("[%d/%d] %s", i + 1, n, line);
            count++;
            continue;
        }

        /* len==0：区分超时(ETIMEDOUT)与写端全部关闭(EOF, errno==0) */
        if (emb_fifo_get_last_error(fifo) == ETIMEDOUT) {
            LOG_WARN(LOG_TAG, "Message %d read timeout", i + 1);
            break;
        }
        /* EOF：所有写端已关闭。FIFO可复用，等待新的写端写入后继续（每条最多等10秒） */
        LOG_INFO(LOG_TAG, "All writers closed, waiting for new writer...");
        emb_fifo_clear_error(fifo);
        uint64_t t0 = emb_time_millis();
        int got = 0;
        while ((emb_time_millis() - t0) < 10000) {
            usleep(100 * 1000);  /* 避免EOF忙循环 */
            len = emb_fifo_read_line(fifo, line, sizeof(line), 100);
            if (len > 0) {
                printf("[%d/%d] %s", i + 1, n, line);
                count++;
                got = 1;
                break;
            }
            /* 新写端数据未到，继续等待 */
        }
        if (!got) {
            LOG_WARN(LOG_TAG, "Message %d read timeout (no writer)", i + 1);
            break;
        }
    }

    emb_fifo_close(fifo);
    return (count > 0) ? 0 : -1;
}

/* 子进程作为写端写入数据 */
static void child_write_data(const char *path, const char *data, int delay_ms)
{
    emb_fifo_handle_t *fifo;
    emb_fifo_config_t config = EMB_FIFO_CONFIG_DEFAULT;

    /* 子进程以写模式打开 */
    fifo = emb_fifo_open(path, EMB_FIFO_MODE_WRITE, &config);
    if (!fifo) {
        LOG_ERROR(LOG_TAG, "Child: failed to open FIFO for writing");
        _exit(1);
    }

    LOG_INFO(LOG_TAG, "Child: writing to FIFO...");
    emb_delay_ms(delay_ms);

    int written = emb_fifo_write_string(fifo, data);
    if (written > 0) {
        LOG_INFO(LOG_TAG, "Child: written %d bytes: %s", written, data);
    } else {
        LOG_ERROR(LOG_TAG, "Child: write failed, errno=%d (%s)",
                  emb_fifo_get_last_error(fifo), emb_fifo_strerror(emb_fifo_get_last_error(fifo)));
    }

    emb_fifo_close(fifo);
    _exit(0);
}

/* 子进程写入多行数据 */
static void child_write_lines(const char *path)
{
    emb_fifo_handle_t *fifo;
    emb_fifo_config_t config = EMB_FIFO_CONFIG_DEFAULT;

    fifo = emb_fifo_open(path, EMB_FIFO_MODE_WRITE, &config);
    if (!fifo) {
        LOG_ERROR(LOG_TAG, "Child: failed to open FIFO for writing");
        _exit(1);
    }

    emb_fifo_write_string(fifo, "line 1: hello fifo\n");
    emb_delay_ms(100);
    emb_fifo_write_string(fifo, "line 2: embedded linux\n");
    emb_delay_ms(100);
    emb_fifo_write_string(fifo, "line 3: goodbye\n");

    emb_fifo_close(fifo);
    _exit(0);
}

void test_fifo_create_remove(void)
{
    int ret;

    LOG_INFO(LOG_TAG, "Testing FIFO create and remove...");

    /* 删除可能残留的管道 */
    emb_fifo_remove(FIFO_TEST_PATH);

    /* 创建命名管道 */
    ret = emb_fifo_create(FIFO_TEST_PATH, 0666);
    if (ret < 0) {
        LOG_ERROR(LOG_TAG, "Failed to create FIFO");
        return;
    }
    LOG_INFO(LOG_TAG, "FIFO created successfully (ret=%d)", ret);

    /* 再次创建，应返回已存在 */
    ret = emb_fifo_create(FIFO_TEST_PATH, 0666);
    LOG_INFO(LOG_TAG, "Create again ret=%d (expected 1=exists)", ret);

    /* 删除命名管道 */
    ret = emb_fifo_remove(FIFO_TEST_PATH);
    if (ret == 0) {
        LOG_INFO(LOG_TAG, "FIFO removed successfully");
    }
}

void test_fifo_basic_write_read(void)
{
    pid_t pid;
    emb_fifo_handle_t *fifo;
    emb_fifo_config_t config = EMB_FIFO_CONFIG_DEFAULT;
    uint8_t buffer[1024];

    LOG_INFO(LOG_TAG, "Testing FIFO basic write/read...");
    emb_fifo_remove(FIFO_TEST_PATH);

    /* 子进程写数据 */
    pid = fork();
    if (pid < 0) {
        LOG_ERROR(LOG_TAG, "Failed to fork child process");
        return;
    }
    if (pid == 0) {
        child_write_data(FIFO_TEST_PATH, "Hello, FIFO!\n", 500);
    }

    /* 父进程以读模式打开（阻塞直到写端打开） */
    fifo = emb_fifo_open(FIFO_TEST_PATH, EMB_FIFO_MODE_READ, &config);
    if (!fifo) {
        LOG_ERROR(LOG_TAG, "Failed to open FIFO for reading");
        return;
    }

    /* 阻塞读取，无限等待 */
    int read_bytes = emb_fifo_read(fifo, buffer, sizeof(buffer), 0);
    if (read_bytes > 0) {
        buffer[read_bytes] = '\0';
        LOG_INFO(LOG_TAG, "Read %d bytes: %s", read_bytes, buffer);
    } else {
        LOG_ERROR(LOG_TAG, "Read failed or empty, errno=%d", emb_fifo_get_last_error(fifo));
    }

    emb_fifo_close(fifo);
    waitpid(pid, NULL, 0);
}

void test_fifo_read_line(void)
{
    pid_t pid;
    emb_fifo_handle_t *fifo;
    emb_fifo_config_t config = EMB_FIFO_CONFIG_DEFAULT;
    char line[256];

    LOG_INFO(LOG_TAG, "Testing FIFO read line...");
    emb_fifo_remove(FIFO_TEST_PATH);

    /* 子进程写入多行 */
    pid = fork();
    if (pid < 0) {
        LOG_ERROR(LOG_TAG, "Failed to fork child process");
        return;
    }
    if (pid == 0) {
        child_write_lines(FIFO_TEST_PATH);
    }

    fifo = emb_fifo_open(FIFO_TEST_PATH, EMB_FIFO_MODE_READ, &config);
    if (!fifo) {
        LOG_ERROR(LOG_TAG, "Failed to open FIFO for reading");
        return;
    }

    /* 逐行读取（每行超时2秒） */
    for (int i = 0; i < 3; i++) {
        int n = emb_fifo_read_line(fifo, line, sizeof(line), 2000);
        if (n > 0) {
            LOG_INFO(LOG_TAG, "Line %d (%d bytes): %s", i + 1, n, line);
        } else {
            LOG_WARN(LOG_TAG, "Line %d read timeout/empty (errno=%d)",
                     i + 1, emb_fifo_get_last_error(fifo));
        }
    }

    emb_fifo_close(fifo);
    waitpid(pid, NULL, 0);
}

void test_fifo_read_timeout(void)
{
    pid_t pid;
    emb_fifo_handle_t *fifo;
    emb_fifo_config_t config = EMB_FIFO_CONFIG_DEFAULT;
    uint8_t buffer[1024];

    LOG_INFO(LOG_TAG, "Testing FIFO read timeout...");
    emb_fifo_remove(FIFO_TEST_PATH);

    /* 子进程延迟2秒后写数据 */
    pid = fork();
    if (pid < 0) {
        LOG_ERROR(LOG_TAG, "Failed to fork child process");
        return;
    }
    if (pid == 0) {
        child_write_data(FIFO_TEST_PATH, "delayed data\n", 2000);
    }

    fifo = emb_fifo_open(FIFO_TEST_PATH, EMB_FIFO_MODE_READ, &config);
    if (!fifo) {
        LOG_ERROR(LOG_TAG, "Failed to open FIFO for reading");
        return;
    }

    /* 先以100ms超时读取，应超时返回 */
    LOG_INFO(LOG_TAG, "Reading with 100ms timeout (should timeout)...");
    int read_bytes = emb_fifo_read(fifo, buffer, sizeof(buffer), 100);
    if (read_bytes == 0 && emb_fifo_get_last_error(fifo) == ETIMEDOUT) {
        LOG_INFO(LOG_TAG, "Read timeout as expected");
    } else {
        LOG_INFO(LOG_TAG, "Unexpected result: read=%d, errno=%d",
                 read_bytes, emb_fifo_get_last_error(fifo));
    }

    /* 再以3秒超时读取，应等到子进程数据 */
    LOG_INFO(LOG_TAG, "Reading with 3000ms timeout (should get data)...");
    read_bytes = emb_fifo_read(fifo, buffer, sizeof(buffer), 3000);
    if (read_bytes > 0) {
        buffer[read_bytes] = '\0';
        LOG_INFO(LOG_TAG, "Read %d bytes: %s", read_bytes, buffer);
    } else {
        LOG_WARN(LOG_TAG, "Read failed, errno=%d", emb_fifo_get_last_error(fifo));
    }

    emb_fifo_close(fifo);
    waitpid(pid, NULL, 0);
}

void test_fifo_nonblock(void)
{
    emb_fifo_handle_t *fifo;
    emb_fifo_config_t config = EMB_FIFO_CONFIG_DEFAULT;
    uint8_t buffer[1024];

    LOG_INFO(LOG_TAG, "Testing FIFO non-blocking read...");
    emb_fifo_remove(FIFO_TEST_PATH);

    /* 非阻塞模式打开（读写模式避免open阻塞） */
    config.blocking = false;
    fifo = emb_fifo_open(FIFO_TEST_PATH, EMB_FIFO_MODE_READ_WRITE, &config);
    if (!fifo) {
        LOG_ERROR(LOG_TAG, "Failed to open FIFO in non-blocking mode");
        return;
    }

    /* 无数据时非阻塞读取，应返回0 */
    int read_bytes = emb_fifo_read_nonblock(fifo, buffer, sizeof(buffer));
    LOG_INFO(LOG_TAG, "Non-blocking read with no data: %d (expected 0)", read_bytes);

    /* 写入数据后读取 */
    emb_fifo_write_string(fifo, "nonblock data");
    read_bytes = emb_fifo_read_nonblock(fifo, buffer, sizeof(buffer));
    if (read_bytes > 0) {
        buffer[read_bytes] = '\0';
        LOG_INFO(LOG_TAG, "Non-blocking read %d bytes: %s", read_bytes, buffer);
    }

    emb_fifo_close(fifo);
}

int main(int argc, char *argv[])
{
    /* 忽略SIGPIPE，避免写端无读端时进程被杀 */
    signal(SIGPIPE, SIG_IGN);

    /* 初始化日志系统 */
    emb_logger_init(NULL);
    /* 初始化时间系统 */
    emb_time_init();

    /* 无参数时打印帮助 */
    if (argc < 2) {
        print_help();
        emb_logger_destroy();
        return 0;
    }

    const char *arg = argv[1];

    if (!strcmp(arg, "-h") || !strcmp(arg, "--help") || !strcmp(arg, "help")) {
        print_help();
    } else if (!strcmp(arg, "-c") || !strcmp(arg, "--create") || !strcmp(arg, "create")) {
        test_fifo_create_remove();
    } else if (!strcmp(arg, "-w") || !strcmp(arg, "--write") || !strcmp(arg, "write")) {
        test_fifo_write_msg((argc > 2) ? argv[2] : NULL);
    } else if (!strcmp(arg, "-r") || !strcmp(arg, "--read") || !strcmp(arg, "read")) {
        int n = (argc > 2) ? atoi(argv[2]) : 1;
        test_fifo_read_messages(n);
    } else if (!strcmp(arg, "-l") || !strcmp(arg, "--line") || !strcmp(arg, "line")) {
        test_fifo_read_line();
    } else if (!strcmp(arg, "-t") || !strcmp(arg, "--timeout") || !strcmp(arg, "timeout")) {
        test_fifo_read_timeout();
    } else if (!strcmp(arg, "-n") || !strcmp(arg, "--nonblock") || !strcmp(arg, "nonblock")) {
        test_fifo_nonblock();
    } else if (!strcmp(arg, "-a") || !strcmp(arg, "--all") || !strcmp(arg, "all")) {
        test_fifo_create_remove();
        test_fifo_basic_write_read();
        test_fifo_read_line();
        test_fifo_read_timeout();
        test_fifo_nonblock();
    } else {
        printf("Unknown option: %s\n", arg);
        print_help();
    }

    /* 注意：不要在此删除FIFO。FIFO是读写进程共享的管道，
       退出时删除会导致读/写端持有的inode与新创建的FIFO分裂，
       后续进程无法互相通信。删除请用 -c 选项单独测试。 */

    emb_logger_destroy();

    return 0;
}
