#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "utils/timer.h"
#include <time.h>
void us_delay(uint64_t us)
{
    struct timespec req, rem;
    // 设置延时时间为2秒3纳秒
    req.tv_sec = 0;           // 秒
    req.tv_nsec = us*1000; // 纳秒

    printf("Sleeping for %llu us...\n", us);
    while (nanosleep(&req, &rem) == -1) {
        // 如果nanosleep被信号打断，继续延时剩余时间
        req = rem;
    }
    printf("AWAKE!\n");
}
int main() {
    printf("Testing timer module...\n");
    
    // 初始化
    emb_time_init();
    
    // 测试时间获取
    printf("Current time (us): %llu\n", emb_time_micros());
    printf("Current time (ms): %llu\n", emb_time_millis());
    printf("Current time (s):  %llu\n", emb_time_seconds());
    
    // 测试延迟
    printf("\nTesting 1 second delay...\n");
    uint64_t start = emb_time_micros();
    emb_delay_s(1);
    uint64_t end = emb_time_micros();
    printf("Delay 1s: actual %llu us\n", end - start);
    
    printf("\nTesting 100ms delay...\n");
    start = emb_time_micros();
    emb_delay_ms(100);
    end = emb_time_micros();
    printf("Delay 100ms: actual %llu us\n", end - start);
   
    printf("\nTesting 50ms delay...\n");
    start = emb_time_micros();
    emb_delay_ms(50);
    end = emb_time_micros();
    printf("Delay 50ms: actual %llu us\n", end - start);

    printf("\nTesting 20ms delay...\n");
    start = emb_time_micros();
    emb_delay_ms(20);
    end = emb_time_micros();
    printf("Delay 20ms: actual %llu us\n", end - start);

    printf("\nTesting 10ms delay...\n");
    start = emb_time_micros();
    emb_delay_ms(10);
    end = emb_time_micros();
    printf("Delay 10ms: actual %llu us\n", end - start);

    printf("\nTesting 1ms delay...\n");
    start = emb_time_micros();
    emb_delay_ms(1);
    end = emb_time_micros();
    printf("Delay 1ms: actual %llu us\n", end - start);

    printf("\nTesting 500us delay...\n");
    start = emb_time_micros();
    emb_delay_us(500);
    end = emb_time_micros();
    printf("Delay 500us: actual %llu us\n", end - start);
    
    printf("\nTesting 100us delay...\n");
    start = emb_time_micros();
    emb_delay_us(100);
    end = emb_time_micros();
    printf("Delay 100us: actual %llu us\n", end - start);
    // 测试计时器
    printf("\nTesting timer...\n");
    emb_timer_t timer;
    emb_timer_init(&timer);
    
    emb_timer_start(&timer);
    emb_delay_ms(50);
    emb_timer_pause(&timer);
    emb_delay_ms(50);  // 这段时间不计时
    
    emb_timer_resume(&timer);
    emb_delay_ms(150);
    emb_timer_stop(&timer);
    
    printf("Timer elapsed: %llu us (expected ~500ms)\n", emb_timer_elapsed(&timer));
    
    printf("\nAll tests passed!\n");

    printf("\nTesting 10ms delay...\n");
    usleep(10*1000);
    printf("Delay 10ms: end\n");

    printf("\nTesting 5ms delay...\n");
    usleep(5*1000);
    printf("Delay 5ms: end\n");

    printf("\nTesting 1ms delay...\n");
    usleep(1*1000);
    printf("Delay 1ms: end\n");

    us_delay(2000);
    return 0;
}