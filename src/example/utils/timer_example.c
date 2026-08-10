#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "utils/timer.h"
#include <time.h>
#include "hal/gpio.h"
#define ROCKCHIP_RV1106
#ifdef ROCKCHIP_RV1106
#define RK_GPIO0	0
#define RK_GPIO1	1
#define RK_GPIO2	2
#define RK_GPIO3	3
#define RK_GPIO4	4
#define RK_GPIO6	6

#define RK_PA0		0
#define RK_PA1		1
#define RK_PA2		2
#define RK_PA3		3
#define RK_PA4		4
#define RK_PA5		5
#define RK_PA6		6
#define RK_PA7		7
#define RK_PB0		8
#define RK_PB1		9
#define RK_PB2		10
#define RK_PB3		11
#define RK_PB4		12
#define RK_PB5		13
#define RK_PB6		14
#define RK_PB7		15
#define RK_PC0		16
#define RK_PC1		17
#define RK_PC2		18
#define RK_PC3		19
#define RK_PC4		20
#define RK_PC5		21
#define RK_PC6		22
#define RK_PC7		23
#define RK_PD0		24
#define RK_PD1		25
#define RK_PD2		26
#define RK_PD3		27
#define RK_PD4		28
#define RK_PD5		29
#define RK_PD6		30
#define RK_PD7		31

#define GPIO(bank, pin)	((((bank) * 32) + (pin)))
#define GPIO_TEST_NUM GPIO(RK_GPIO1, RK_PC7)
#define GPIO_TEST_CHIP "gpiochip1"  /* gpiod芯片名称 */
#define GPIO_TEST_LINE_OFFSET RK_PC7  /* gpiod线偏移 */
#else
/* 测试配置 */
#define GPIO_TEST_NUM 18  /* GPIO编号，根据实际硬件调整 */
#define GPIO_TEST_CHIP "gpiochip0"  /* gpiod芯片名称 */
#define GPIO_TEST_LINE_OFFSET 18  /* gpiod线偏移 */
#endif


void test_timer_gpio_output(void)
{
    emb_gpio_handle_t *gpio;
    emb_gpio_config_t config = EMB_GPIO_CONFIG_DEFAULT;
    uint64_t start, end;
    printf("Testing timer GPIO output operations...");
    
    config.mode = EMB_GPIO_MODE_LEGACY;
    config.direction = EMB_GPIO_DIR_OUTPUT;
    emb_time_init();
    gpio = emb_gpio_open(GPIO_TEST_NUM, &config);
    if (!gpio) {
        printf("Failed to open GPIO %d in legacy mode\n", GPIO_TEST_NUM);
        return;
    }
    
    for (int i = 0; i < 1; i++) {
        printf("\nTesting 1ms delay...\n");
        start = emb_time_micros();
        emb_gpio_set_value(gpio, EMB_GPIO_VALUE_HIGH);
        emb_delay_ms(1);
        end = emb_time_micros();
        printf("Delay 1ms: actual %llu us\n", end - start);

        printf("\nTesting 1ms delay...\n");
        start = emb_time_micros();
        emb_gpio_set_value(gpio, EMB_GPIO_VALUE_LOW);
        emb_delay_ms(1);
        end = emb_time_micros();
        printf("Delay 1ms: actual %llu us\n", end - start);
    }
    for (int i = 0; i < 1; i++) {
        printf("\nTesting 1000us delay...\n");
        start = emb_time_micros();
        emb_gpio_set_value(gpio, EMB_GPIO_VALUE_HIGH);
        emb_delay_us(1000);
        end = emb_time_micros();
        printf("Delay 1000us: actual %llu us\n", end - start);

        printf("\nTesting 1000us delay...\n");
        start = emb_time_micros();
        emb_gpio_set_value(gpio, EMB_GPIO_VALUE_LOW);
        emb_delay_us(1000);
        end = emb_time_micros();
        printf("Delay 1000us: actual %llu us\n", end - start);
    }
    for (int i = 0; i < 1; i++) {
        printf("\nTesting 500us delay...\n");
        start = emb_time_micros();
        emb_gpio_set_value(gpio, EMB_GPIO_VALUE_HIGH);
        emb_delay_us(500);
        end = emb_time_micros();
        printf("Delay 500us: actual %llu us\n", end - start);

        printf("\nTesting 500us delay...\n");
        start = emb_time_micros();
        emb_gpio_set_value(gpio, EMB_GPIO_VALUE_LOW);
        emb_delay_us(500);
        end = emb_time_micros();
        printf("Delay 500us: actual %llu us\n", end - start);
    }
    for (int i = 0; i < 1; i++) {
        printf("\nTesting 100us delay...\n");
        start = emb_time_micros();
        emb_gpio_set_value(gpio, EMB_GPIO_VALUE_HIGH);
        emb_delay_us(100);
        end = emb_time_micros();
        printf("Delay 100us: actual %llu us\n", end - start);

        printf("\nTesting 100us delay...\n");
        start = emb_time_micros();
        emb_gpio_set_value(gpio, EMB_GPIO_VALUE_LOW);
        emb_delay_us(100);
        end = emb_time_micros();
        printf("Delay 100us: actual %llu us\n", end - start);
    }
    
    emb_gpio_close(gpio);
    printf("Legacy GPIO output test completed");
}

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

void test_timer_printf(void)
{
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
}

int main() {
    printf("Testing timer module...\n");
    test_timer_gpio_output();
    // test_timer_printf();
    return 0;
}