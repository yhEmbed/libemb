 #include "utils/logger.h"

 #include <stdio.h>
 #include <stdlib.h>
 #include <string.h>
 #include <stdarg.h>
 #include <time.h>
 #include <errno.h>
 #include <sys/stat.h>
 #include <unistd.h>
 #include <pthread.h>
 #include <stdatomic.h>
 
 /* ANSI 颜色代码（预编译字符串，减少运行时拼接） */
 #define COLOR_RESET     "\033[0m"
 #define COLOR_RED       "\033[31m"
 #define COLOR_GREEN     "\033[32m"
 #define COLOR_YELLOW    "\033[33m"
 #define COLOR_BLUE      "\033[34m"
 #define COLOR_MAGENTA   "\033[35m"
 #define COLOR_CYAN      "\033[36m"
 #define COLOR_WHITE     "\033[37m"
 #define COLOR_BOLD      "\033[1m"
 
 /* 预定义的格式字符串模板，减少运行时计算 */
 #define FMT_TIMESTAMP_ONLY      "%s "
 #define FMT_LEVEL_ONLY          "[%5s] "
 #define FMT_TAG_ONLY            "[%s] "
 #define FMT_FILELINE_ONLY       "%s():%s:%d: "
 #define FMT_TIMESTAMP_LEVEL     "%s [%5s] "
 #define FMT_LEVEL_TAG           "[%5s] [%s] "
 #define FMT_FULL_NOCOLOR        "%s [%5s] [%s] %s():%s:%d: "
 
 /* 缓存大小 */
 #define TIMESTAMP_CACHE_SIZE    32
 #define MAX_PATH_LEN            256
 #define LOG_BUFFER_SIZE         2048  /* 单条日志最大长度 */
 #define HEADER_BUFFER_SIZE      512
 
 /* 静态常量，避免每次调用都初始化 */
 static const char * const level_colors[] = {
     COLOR_CYAN,     /* DEBUG */
     COLOR_GREEN,    /* INFO */
     COLOR_YELLOW,   /* WARN */
     COLOR_RED,      /* ERROR */
     COLOR_RESET     /* NONE */
 };
 
 static const char * const level_strings[] = {
     "DEBUG",
     "INFO",
     "WARN",
     "ERROR",
     "NONE"
 };
 
 /* 线程局部存储，减少锁竞争 */
 static __thread char s_timestamp[TIMESTAMP_CACHE_SIZE];
 static __thread time_t s_last_timestamp = 0;
 
 /* 初始化保护 */
static pthread_mutex_t s_init_mutex = PTHREAD_MUTEX_INITIALIZER;
static volatile bool s_need_init = true;

/* 用于传递配置的临时副本 */
static emb_logger_config_t s_init_config;
static bool s_has_config = false;
 
 /* 全局日志状态 - 使用紧凑布局和原子操作 */
 typedef struct {
     atomic_int level;           /* 使用原子操作，避免锁 */
     emb_log_target_t target;
     FILE *log_file;
     pthread_mutex_t mutex;      /* 只保护文件操作 */
     bool initialized;
     size_t current_file_size;
     size_t max_file_size;
     int max_rotate_files;
     char filename[MAX_PATH_LEN];
     unsigned int enable_color : 1;
     unsigned int show_timestamp : 1;
     unsigned int show_level : 1;
     unsigned int show_tag : 1;
     unsigned int show_fileline : 1;
     unsigned int thread_safe : 1;
     unsigned int reserved : 2;  /* 对齐到字节边界 */
 } logger_state_t;
 
 static logger_state_t logger_state = {
     .level = LOG_LEVEL_INFO,
     .target = LOG_TARGET_STDOUT,
     .log_file = NULL,
     .initialized = false,
     .current_file_size = 0,
     .max_file_size = 10 * 1024 * 1024,
     .max_rotate_files = 5,
     .filename = {0},
     .enable_color = 1,
     .show_timestamp = 1,
     .show_level = 1,
     .show_tag = 1,
     .show_fileline = 1,
     .thread_safe = 1
 };
 
 /* 内联辅助函数 */
 static inline const char *_fast_basename(const char *path);
 static inline void _fast_timestamp(void);
 static inline void _write_header_fast(emb_log_level_t level, const char *tag,
                                      const char *file, const char *func, int line);
 static inline int _write_header_color(char *buffer, int remaining,
                                     emb_log_level_t level, const char *tag,
                                     const char *file, const char *func, int line);
 static inline int _write_header_nocolor(char *buffer, int remaining,
                                     emb_log_level_t level, const char *tag,
                                     const char *file, const char *func, int line);
static void _rotate_if_needed(void);
static void _do_rotate(void);
 static void _logger_do_init(void);
 /* 初始化日志系统 */
 int emb_logger_init(const emb_logger_config_t *config) 
 {
     if (config) {
         /* 保存配置副本供 _logger_do_init 使用 */
         memcpy(&s_init_config, config, sizeof(emb_logger_config_t));
         s_has_config = true;
     }
     
     /* 双检查模式：s_need_init 避免大多数加锁，s_init_mutex 保证初始化原子性 */
     if (s_need_init) {
         pthread_mutex_lock(&s_init_mutex);
         if (s_need_init) {
             if (!logger_state.initialized) {
                 /* 首次初始化 mutex */
                 pthread_mutex_init(&logger_state.mutex, NULL);
             }
             _logger_do_init();
             s_need_init = false;
         }
         pthread_mutex_unlock(&s_init_mutex);
     }
     
     return 0;
 }

 static void _logger_do_init(void) {
    
    if (s_has_config) {
        atomic_store(&logger_state.level, s_init_config.level);
        logger_state.target = s_init_config.target;
        logger_state.max_file_size = s_init_config.max_file_size;
        logger_state.max_rotate_files = s_init_config.max_rotate_files;
        logger_state.enable_color = s_init_config.enable_color ? 1 : 0;
        logger_state.show_timestamp = s_init_config.show_timestamp ? 1 : 0;
        logger_state.show_level = s_init_config.show_level ? 1 : 0;
        logger_state.show_tag = 1;
        logger_state.show_fileline = s_init_config.show_file_line ? 1 : 0;
        logger_state.thread_safe = s_init_config.thread_safe ? 1 : 0;
        
        if (s_init_config.filename) {
            strncpy(logger_state.filename, s_init_config.filename, sizeof(logger_state.filename) - 1);
            logger_state.filename[sizeof(logger_state.filename) - 1] = '\0';
        }
    }
    
    logger_state.initialized = true;
 }
 /* 销毁日志系统 */
 void emb_logger_destroy(void)
 {
     if (!logger_state.initialized) {
         return;
     }
     
     pthread_mutex_lock(&logger_state.mutex);
     
     if (logger_state.log_file && 
         logger_state.log_file != stdout && 
         logger_state.log_file != stderr) {
         fclose(logger_state.log_file);
         logger_state.log_file = NULL;
     }
     
     logger_state.initialized = false;
     s_need_init = true;  /* 允许重新初始化 */
     
     pthread_mutex_unlock(&logger_state.mutex);
 }
 
 int emb_logger_get_init_status(void)
 {
     return logger_state.initialized;
 }
 
 void emb_logger_set_level(emb_log_level_t level)
 {
     if (level >= LOG_LEVEL_DEBUG && level <= LOG_LEVEL_NONE) {
         atomic_store(&logger_state.level, level);
     }
 }
 /* 获取当前日志级别 */
 emb_log_level_t emb_logger_get_level(void)
 {
     return atomic_load(&logger_state.level);
 }
 
 /* ========== 核心优化：快速日志写入 ========== */
 void _logger_write(emb_log_level_t level, const char *tag, const char *file,
                   const char *func, int line, const char *fmt, ...)
{
    /* 快速级别检查（原子操作，无锁） */
    if (level < atomic_load(&logger_state.level)) {
        return;
    }
    
    /* 线程局部缓冲区，避免动态分配 */
    static __thread char log_buffer[LOG_BUFFER_SIZE];
    char *ptr = log_buffer;
    int remaining = sizeof(log_buffer);
    int written;
    
    /* 1. 写入日志头（优化版本） */
    if (logger_state.enable_color) {
        written = _write_header_color(ptr, remaining, level, tag, file, func, line);
    } else {
        written = _write_header_nocolor(ptr, remaining, level, tag, file, func, line);
    }
    
    if (written > 0) {
        ptr += written;
        remaining -= written;
    }
    
    /* 2. 格式化消息（直接写入缓冲区） */
    va_list args;
    va_start(args, fmt);
    written = vsnprintf(ptr, remaining, fmt, args);
    va_end(args);
    
    if (written > 0) {
        ptr += written;
        remaining -= written;
        
        /* 添加换行 */
        if (remaining > 1) {
            *ptr++ = '\n';
            *ptr = '\0';
            remaining--;
        }
    }
    
    /* 3. 写入目标（最小化锁持有时间） */
    FILE *output = NULL;
    
    /* 确定输出目标 */
    switch (logger_state.target) {
        case LOG_TARGET_STDOUT:
            output = stdout;
            break;
        case LOG_TARGET_STDERR:
            output = stderr;
            break;
        case LOG_TARGET_FILE:
            if (!logger_state.log_file) {
                pthread_mutex_lock(&logger_state.mutex);
                if (!logger_state.log_file && logger_state.filename[0]) {
                    logger_state.log_file = fopen(logger_state.filename, "a");
                    if (logger_state.log_file) {
                        setvbuf(logger_state.log_file, NULL, _IOLBF, 0);
                    }
                }
                pthread_mutex_unlock(&logger_state.mutex);
            }
            output = logger_state.log_file;
            break;
        default:
            return;
    }
    
    if (output) {
        /* 只有文件输出需要加锁 */
        if (logger_state.target == LOG_TARGET_FILE && logger_state.thread_safe) {
            pthread_mutex_lock(&logger_state.mutex);
            /* 在锁内检查并执行轮转，避免竞态 */
            if (logger_state.current_file_size > logger_state.max_file_size) {
                _do_rotate();
            }
            fputs(log_buffer, output);
            fflush(output);
            logger_state.current_file_size += (ptr - log_buffer);
            pthread_mutex_unlock(&logger_state.mutex);
        } else {
            fputs(log_buffer, output);
            /* stdout/stderr通常自带缓冲，避免不必要的fflush */
        }
    }
}
 
 static inline const char *_fast_basename(const char *path)
 {
     /* 内联函数，减少函数调用开销 */
     if (!path || !*path) return "unknown";
     
     const char *base = path;
     while (*path) {
         if (*path++ == '/') {
             base = path;
         }
     }
     return base;
 }
 
 static inline void _fast_timestamp(void)
 {
     /* 缓存时间戳，每秒只更新一次 */
     time_t now = time(NULL);
     if (now != s_last_timestamp) {
         struct tm tm_info;
         localtime_r(&now, &tm_info);
         strftime(s_timestamp, sizeof(s_timestamp), "%Y-%m-%d %H:%M:%S", &tm_info);
         s_last_timestamp = now;
     }
 }
 static inline int _write_header_color(char *buffer, int remaining,
                                     emb_log_level_t level, const char *tag,
                                     const char *file, const char *func, int line)
{
    char *ptr = buffer;
    int pos = 0;
    int total_written = 0;
    
    /* 时间戳 */
    if (logger_state.show_timestamp) {
        _fast_timestamp();
        pos = snprintf(ptr, remaining, COLOR_WHITE "%s " COLOR_RESET, s_timestamp);
        if (pos > 0 && pos < remaining) {
            ptr += pos;
            remaining -= pos;
            total_written += pos;
        }
    }
    
    /* 日志级别 */
    if (logger_state.show_level) {
        pos = snprintf(ptr, remaining, "%s[%5s]" COLOR_RESET " ",
                      level_colors[level], level_strings[level]);
        if (pos > 0 && pos < remaining) {
            ptr += pos;
            remaining -= pos;
            total_written += pos;
        }
    }
    
    /* 标签 */
    if (tag && *tag) {
        pos = snprintf(ptr, remaining, COLOR_MAGENTA "[%s] " COLOR_RESET, tag);
        if (pos > 0 && pos < remaining) {
            ptr += pos;
            remaining -= pos;
            total_written += pos;
        }
    }
    
    /* 文件和行号 */
    if (logger_state.show_fileline) {
        const char *base_file = _fast_basename(file);
        pos = snprintf(ptr, remaining,
                      COLOR_BLUE "%s()" COLOR_RESET ":" COLOR_WHITE "%s:%d" COLOR_RESET ": ",
                      func, base_file, line);
        if (pos > 0 && pos < remaining) {
            total_written += pos;
        }
    }
    
    return total_written;
}
 static inline int _write_header_nocolor(char *buffer, int remaining,
                                       emb_log_level_t level, const char *tag,
                                       const char *file, const char *func, int line)
{
    char *ptr = buffer;
    int pos = 0;
    int total_written = 0;
    
    /* 时间戳 */
    if (logger_state.show_timestamp) {
        _fast_timestamp();
        pos = snprintf(ptr, remaining, "%s ", s_timestamp);
        if (pos > 0 && pos < remaining) {
            ptr += pos;
            remaining -= pos;
            total_written += pos;
        }
    }
    
    /* 日志级别 */
    if (logger_state.show_level) {
        pos = snprintf(ptr, remaining, "[%5s] ", level_strings[level]);
        if (pos > 0 && pos < remaining) {
            ptr += pos;
            remaining -= pos;
            total_written += pos;
        }
    }
    
    /* 标签 */
    if (tag && *tag) {
        pos = snprintf(ptr, remaining, "[%s] ", tag);
        if (pos > 0 && pos < remaining) {
            ptr += pos;
            remaining -= pos;
            total_written += pos;
        }
    }
    
    /* 文件和行号 */
    if (logger_state.show_fileline) {
        const char *base_file = _fast_basename(file);
        pos = snprintf(ptr, remaining, "%s():%s:%d: ",
                      func, base_file, line);
        if (pos > 0 && pos < remaining) {
            total_written += pos;
        }
    }
    
    return total_written;
}
 
 int emb_logger_rotate(void)
 {
    _rotate_if_needed();
     return 0;
 }

 size_t emb_logger_get_file_size(void)
 {
     return logger_state.current_file_size;
 }

 void emb_logger_set_max_file_size(size_t size)
 {
     pthread_mutex_lock(&logger_state.mutex);
     logger_state.max_file_size = size;
     pthread_mutex_unlock(&logger_state.mutex);
     
     LOG_INFO("LOGGER", "Max log file size set to %zu bytes", size);
 }
 
 /* 内部轮转函数：调用者必须已持有 logger_state.mutex */
 static void _do_rotate(void)
 {
     if (!logger_state.filename[0] || !logger_state.log_file) {
         return;
     }
     
     fseek(logger_state.log_file, 0, SEEK_END);
     long size = ftell(logger_state.log_file);
     
     if (size > (long)logger_state.max_file_size) {
         fclose(logger_state.log_file);
         
         char old_name[MAX_PATH_LEN];
         char new_name[MAX_PATH_LEN];
         
         snprintf(old_name, sizeof(old_name), "%s.%d", 
                  logger_state.filename, logger_state.max_rotate_files);
         remove(old_name);
         
         for (int i = logger_state.max_rotate_files - 1; i > 0; i--) {
             snprintf(old_name, sizeof(old_name), "%s.%d", 
                      logger_state.filename, i);
             snprintf(new_name, sizeof(new_name), "%s.%d", 
                      logger_state.filename, i + 1);
             rename(old_name, new_name);
         }
         
        if (logger_state.max_rotate_files > 0) {
            snprintf(new_name, sizeof(new_name), "%s.1", logger_state.filename);
            rename(logger_state.filename, new_name);
        } else {
            snprintf(new_name, sizeof(new_name), "%s.bak", logger_state.filename);
            rename(logger_state.filename, new_name);
        }

         logger_state.log_file = fopen(logger_state.filename, "a");
         if (logger_state.log_file) {
             setvbuf(logger_state.log_file, NULL, _IOLBF, 0);
             logger_state.current_file_size = 0;
         }
     }
 }
 
 static void _rotate_if_needed(void)
 {
     if (!logger_state.filename[0] || !logger_state.log_file) {
         return;
     }
     
     pthread_mutex_lock(&logger_state.mutex);
     _do_rotate();
     pthread_mutex_unlock(&logger_state.mutex);
 }
         
 int emb_logger_set_target(emb_log_target_t target, const char *filename)
 {
     int ret = 0;
     
     pthread_mutex_lock(&logger_state.mutex);
     
     logger_state.target = target;
     
     if (target == LOG_TARGET_FILE) {
         if (filename) {
             strncpy(logger_state.filename, filename, sizeof(logger_state.filename) - 1);
             logger_state.filename[sizeof(logger_state.filename) - 1] = '\0';
         }
         
         /* 延迟打开：只在首次写入时打开 */
         if (logger_state.log_file && 
             logger_state.log_file != stdout && 
             logger_state.log_file != stderr) {
             fclose(logger_state.log_file);
         }
         logger_state.log_file = NULL;
     } else {
         /* 切换到stdout/stderr，立即关闭文件 */
         if (logger_state.log_file && 
             logger_state.log_file != stdout && 
             logger_state.log_file != stderr) {
             fclose(logger_state.log_file);
         }
         
         logger_state.log_file = (target == LOG_TARGET_STDOUT) ? stdout : stderr;
     }
     
     pthread_mutex_unlock(&logger_state.mutex);
     return ret;
 }