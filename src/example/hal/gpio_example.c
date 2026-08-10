#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <getopt.h>
#include "errno.h"
#include "hal/gpio.h"
#include "utils/logger.h"
#include "utils/timer.h"
#define SUNXI_V851S // ROCKCHIP_RV1106、 SUNXI_V851S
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
#define GPIO_KEY_TEST_NUM GPIO(RK_GPIO4, RK_PC0)
#define GPIO_TEST_CHIP "gpiochip1"  /* gpiod芯片名称 */
#define GPIO_TEST_LINE_OFFSET RK_PC7  /* gpiod线偏移 */
#elif defined SUNXI_V851S
/* pin group base number name space,
 * the max pin number : 26*32=832.
 */
#define SUNXI_BANK_SIZE 32
#define SUNXI_PA_BASE	0
#define SUNXI_PB_BASE	32
#define SUNXI_PC_BASE	64
#define SUNXI_PD_BASE	96
#define SUNXI_PE_BASE	128
#define SUNXI_PF_BASE	160
#define SUNXI_PG_BASE	192
#define SUNXI_PH_BASE	224
#define SUNXI_PI_BASE	256
#define SUNXI_PJ_BASE	288
#define SUNXI_PK_BASE	320
#define SUNXI_PL_BASE	352
#define SUNXI_PM_BASE	384
#define SUNXI_PN_BASE	416
#define SUNXI_PO_BASE	448
#define AXP_PIN_BASE	1024

#define SUNXI_PIN_NAME_MAX_LEN	8

/* sunxi gpio name space */
#define GPIOA(n)	(SUNXI_PA_BASE + (n))
#define GPIOB(n)	(SUNXI_PB_BASE + (n))
#define GPIOC(n)	(SUNXI_PC_BASE + (n))
#define GPIOD(n)	(SUNXI_PD_BASE + (n))
#define GPIOE(n)	(SUNXI_PE_BASE + (n))
#define GPIOF(n)	(SUNXI_PF_BASE + (n))
#define GPIOG(n)	(SUNXI_PG_BASE + (n))
#define GPIOH(n)	(SUNXI_PH_BASE + (n))
#define GPIOI(n)	(SUNXI_PI_BASE + (n))
#define GPIOJ(n)	(SUNXI_PJ_BASE + (n))
#define GPIOK(n)	(SUNXI_PK_BASE + (n))
#define GPIOL(n)	(SUNXI_PL_BASE + (n))
#define GPIOM(n)	(SUNXI_PM_BASE + (n))
#define GPION(n)	(SUNXI_PN_BASE + (n))
#define GPIOO(n)	(SUNXI_PO_BASE + (n))
#define GPIO_AXP(n)	(AXP_PIN_BASE  + (n))
#else
/* 测试配置 */
#define GPIO_TEST_NUM 18  /* GPIO编号，根据实际硬件调整 */
#define GPIO_TEST_CHIP "gpiochip0"  /* gpiod芯片名称 */
#define GPIO_TEST_LINE_OFFSET 18  /* gpiod线偏移 */
#endif
 #define LOG_TAG "GPIO_EXAMPLE"

 void gpio_legacy_output(uint32_t gpio_num, emb_gpio_value_t value)
{
    emb_gpio_handle_t *gpio;
    emb_gpio_config_t config = EMB_GPIO_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "Legacy GPIO single output operation for GPIO %d...", gpio_num);
    
    /* 配置为传统模式，输出方向 */
    config.mode = EMB_GPIO_MODE_LEGACY;
    config.direction = EMB_GPIO_DIR_OUTPUT;
    
    /* 打开GPIO */
    gpio = emb_gpio_open(gpio_num, &config);
    if (!gpio) {
        LOG_ERROR(LOG_TAG, "Failed to open GPIO %d in legacy mode", gpio_num);
        return;
    }

    /* 设置GPIO输出值 */
    LOG_INFO(LOG_TAG, "Setting GPIO %d to value %d...", gpio_num, value);
    emb_gpio_set_value(gpio, value);

    /* 关闭GPIO */
    emb_gpio_close(gpio);
    LOG_INFO(LOG_TAG, "Legacy GPIO single output operation completed for GPIO %d", gpio_num);
}

void test_gpio_legacy_output(uint32_t gpio_num)
{
    emb_gpio_handle_t *gpio;
    emb_gpio_config_t config = EMB_GPIO_CONFIG_DEFAULT;
    emb_gpio_value_t value;
    LOG_INFO(LOG_TAG, "Testing legacy GPIO output (multiple operations)...");
    
    /* 配置为传统模式，输出方向 */
    config.mode = EMB_GPIO_MODE_LEGACY;
    config.direction = EMB_GPIO_DIR_OUTPUT;
    
    /* 打开GPIO */
    gpio = emb_gpio_open(gpio_num, &config);
    if (!gpio) {
        LOG_ERROR(LOG_TAG, "Failed to open GPIO %d in legacy mode", gpio_num);
        return;
    }
    
    /* 测试GPIO输出（多次切换） */
    LOG_INFO(LOG_TAG, "Toggling GPIO %d for 10 times...", gpio_num);
    for (int i = 0; i < 100; i++) {
        emb_gpio_set_value(gpio, EMB_GPIO_VALUE_HIGH);
        LOG_INFO(LOG_TAG, "1GPIO %d set value: %d", gpio_num, EMB_GPIO_VALUE_HIGH);
        emb_gpio_get_value(gpio, &value);
        LOG_INFO(LOG_TAG, "1GPIO %d get value: %d", gpio_num, value);
        emb_delay_ms(500);
        
        emb_gpio_set_value(gpio, EMB_GPIO_VALUE_LOW);
        LOG_INFO(LOG_TAG, "2GPIO %d set value: %d", gpio_num, EMB_GPIO_VALUE_LOW);
        emb_gpio_get_value(gpio, &value);
        LOG_INFO(LOG_TAG, "2GPIO %d get value: %d", gpio_num, value);
        emb_delay_ms(500);
    }
    
    /* 测试toggle功能 */
    LOG_INFO(LOG_TAG, "Testing toggle function for 5 times...");
    for (int i = 0; i < 5; i++) {
        emb_gpio_toggle(gpio);
        emb_delay_ms(500);
    }
    
    /* 关闭GPIO */
    emb_gpio_close(gpio);
    LOG_INFO(LOG_TAG, "Legacy GPIO output test (multiple operations) completed");
}


void gpio_legacy_input(uint32_t gpio_num)
{
    emb_gpio_handle_t *gpio;
    emb_gpio_config_t config = EMB_GPIO_CONFIG_DEFAULT;
    emb_gpio_value_t value;
    
    LOG_INFO(LOG_TAG, "Legacy GPIO single input operation for GPIO %d...", gpio_num);
    
    /* 配置为传统模式，输入方向 */
    config.mode = EMB_GPIO_MODE_LEGACY;
    config.direction = EMB_GPIO_DIR_INPUT;
    config.edge = EMB_GPIO_EDGE_NONE;
    
    /* 打开GPIO */
    gpio = emb_gpio_open(gpio_num, &config);
    if (!gpio) {
        LOG_ERROR(LOG_TAG, "Failed to open GPIO %d in legacy mode", gpio_num);
        return;
    }
    if (emb_gpio_get_value(gpio, &value) == 0) {
        LOG_INFO(LOG_TAG, "GPIO %d value: %d", gpio_num, value);
    } else {
        LOG_ERROR(LOG_TAG, "Failed to read GPIO %d value", gpio_num);
    }
    
    /* 关闭GPIO */
    emb_gpio_close(gpio);
    LOG_INFO(LOG_TAG, "Legacy GPIO single input operation completed for GPIO %d", gpio_num);
}


void test_gpio_legacy_input(uint32_t gpio_num)
{
    emb_gpio_handle_t *gpio;
    emb_gpio_config_t config = EMB_GPIO_CONFIG_DEFAULT;
    emb_gpio_value_t value;
    
    LOG_INFO(LOG_TAG, "Testing legacy GPIO input (multiple reads)...");
    
    /* 配置为传统模式，输入方向 */
    config.mode = EMB_GPIO_MODE_LEGACY;
    config.direction = EMB_GPIO_DIR_INPUT;
    config.edge = EMB_GPIO_EDGE_NONE;
    
    /* 打开GPIO */
    gpio = emb_gpio_open(gpio_num, &config);
    if (!gpio) {
        LOG_ERROR(LOG_TAG, "Failed to open GPIO %d in legacy mode", gpio_num);
        return;
    }
    
    /* 读取GPIO值（多次） */
    LOG_INFO(LOG_TAG, "Reading GPIO %d value 5 times...", gpio_num);
    for (int i = 0; i < 5; i++) {
        if (emb_gpio_get_value(gpio, &value) == 0) {
            LOG_INFO(LOG_TAG, "GPIO %d value: %d", gpio_num, value);
        } else {
            LOG_ERROR(LOG_TAG, "Failed to read GPIO %d value", gpio_num);
        }
        emb_delay_ms(1000);
    }
    
    /* 关闭GPIO */
    emb_gpio_close(gpio);
    LOG_INFO(LOG_TAG, "Legacy GPIO input test (multiple reads) completed");
}


void gpio_legacy_interrupt(uint32_t gpio_num, emb_gpio_edge_t edge)
{
    emb_gpio_handle_t *gpio;
    emb_gpio_config_t config = EMB_GPIO_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "Legacy GPIO single interrupt operation...");
    
    /* 配置为传统模式，输入方向，指定触发边沿 */
    config.mode = EMB_GPIO_MODE_LEGACY;
    config.direction = EMB_GPIO_DIR_INPUT;
    config.edge = edge;
    
    /* 打开GPIO */
    gpio = emb_gpio_open(gpio_num, &config);
    if (!gpio) {
        LOG_ERROR(LOG_TAG, "Failed to open GPIO %d in legacy mode", gpio_num);
        return;
    }
    
    /* 获取当前触发边沿 */
    emb_gpio_edge_t current_edge;
    if (emb_gpio_get_edge(gpio, &current_edge) == 0) {
        LOG_INFO(LOG_TAG, "GPIO %d configured for edge interrupt: %d", gpio_num, current_edge);
    }
    
    /* 等待单次中断 */
    LOG_INFO(LOG_TAG, "Waiting for single interrupt on GPIO %d (edge: %d)...", gpio_num, edge);
    int ret = emb_gpio_wait_for_interrupt(gpio, 5000);
    
    if (ret == 0) {
        emb_gpio_value_t value;
        if (emb_gpio_get_value(gpio, &value) == 0) {
            LOG_INFO(LOG_TAG, "Interrupt detected on GPIO %d, current value: %d", gpio_num, value);
        } else {
            LOG_ERROR(LOG_TAG, "Failed to read GPIO %d value after interrupt", gpio_num);
        }
    } else if (ret == -1) {
        LOG_INFO(LOG_TAG, "Timeout waiting for interrupt on GPIO %d", gpio_num);
    } else {
        LOG_ERROR(LOG_TAG, "Error waiting for interrupt on GPIO %d", gpio_num);
    }
    
    /* 关闭GPIO */
    emb_gpio_close(gpio);
    LOG_INFO(LOG_TAG, "Legacy GPIO single interrupt operation completed");
}


void test_gpio_legacy_interrupt(uint32_t gpio_num, emb_gpio_edge_t edge)
{
    emb_gpio_handle_t *gpio;
    emb_gpio_config_t config = EMB_GPIO_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "Testing legacy GPIO interrupt (multiple events)...");
    
    /* 配置为传统模式，输入方向，指定触发边沿 */
    config.mode = EMB_GPIO_MODE_LEGACY;
    config.direction = EMB_GPIO_DIR_INPUT;
    config.edge = edge;
    
    /* 打开GPIO */
    gpio = emb_gpio_open(gpio_num, &config);
    if (!gpio) {
        LOG_ERROR(LOG_TAG, "Failed to open GPIO %d in legacy mode", gpio_num);
        return;
    }
    
    /* 获取当前触发边沿 */
    emb_gpio_edge_t current_edge;
    if (emb_gpio_get_edge(gpio, &current_edge) == 0) {
        LOG_INFO(LOG_TAG, "GPIO %d configured for edge interrupt: %d", gpio_num, current_edge);
    }
    
    /* 等待多次中断 */
    LOG_INFO(LOG_TAG, "Waiting for 5 interrupt events on GPIO %d (edge: %d)...", gpio_num, edge);
    for (int i = 0; i < 5; i++) {
        LOG_INFO(LOG_TAG, "Waiting for interrupt event %d/%d on GPIO %d...", i+1, 5, gpio_num);
        int ret = emb_gpio_wait_for_interrupt(gpio, 5000);
        
        if (ret == 0) {
            emb_gpio_value_t value;
            if (emb_gpio_get_value(gpio, &value) == 0) {
                LOG_INFO(LOG_TAG, "Interrupt %d/%d detected on GPIO %d, current value: %d", 
                         i+1, 5, gpio_num, value);
            } else {
                LOG_ERROR(LOG_TAG, "Failed to read GPIO %d value after interrupt %d/%d", 
                          gpio_num, i+1, 5);
            }
        } else if (ret == -1) {
            LOG_INFO(LOG_TAG, "Interrupt %d/%d timeout on GPIO %d", i+1, 5, gpio_num);
        } else {
            LOG_ERROR(LOG_TAG, "Error waiting for interrupt %d/%d on GPIO %d", i+1, 5, gpio_num);
        }
    }
    
    /* 关闭GPIO */
    emb_gpio_close(gpio);
    LOG_INFO(LOG_TAG, "Legacy GPIO interrupt test (multiple events) completed");
}

void gpio_gpiod_output(const char *chip_name, uint32_t line_offset, emb_gpio_value_t value)
{
    emb_gpio_handle_t *gpio;
    emb_gpio_config_t config = EMB_GPIO_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "GPIOD single output operation...");
    
    /* 配置为gpiod模式，输出方向 */
    config.mode = EMB_GPIO_MODE_GPIOD;
    config.direction = EMB_GPIO_DIR_OUTPUT;
    config.chip_name = chip_name;
    config.line_offset = line_offset;
    config.pull = EMB_GPIO_PULL_UP;
    /* 打开GPIO */
    gpio = emb_gpio_open(line_offset, &config);
    if (!gpio) {
        LOG_ERROR(LOG_TAG, "Failed to open GPIO line %d on chip %s", 
                 line_offset, chip_name);
        return;
    }
    
    /* 设置GPIO输出值 */
    LOG_INFO(LOG_TAG, "Setting GPIO line %d on chip %s to value %d...", line_offset, chip_name, value);
    emb_gpio_set_value(gpio, value);
    /* 关闭GPIO */
    emb_gpio_close(gpio);
    LOG_INFO(LOG_TAG, "GPIOD single output operation completed");
}

void test_gpio_gpiod_output(const char *chip_name, uint32_t line_offset)
{
    emb_gpio_handle_t *gpio;
    emb_gpio_config_t config = EMB_GPIO_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "Testing GPIOD output (multiple operations)...");
    
    /* 配置为gpiod模式，输出方向 */
    config.mode = EMB_GPIO_MODE_GPIOD;
    config.direction = EMB_GPIO_DIR_OUTPUT;
    config.chip_name = chip_name;
    config.line_offset = line_offset;
    config.pull = EMB_GPIO_PULL_UP;
    
    /* 打开GPIO */
    gpio = emb_gpio_open(line_offset, &config);
    if (!gpio) {
        LOG_ERROR(LOG_TAG, "Failed to open GPIO line %d on chip %s", 
                 line_offset, chip_name);
        return;
    }
    
    /* 测试GPIO输出（多次切换） */
    LOG_INFO(LOG_TAG, "Toggling GPIO line %d on chip %s for 10 times...", line_offset, chip_name);
    for (int i = 0; i < 10; i++) {
        emb_gpio_set_value(gpio, EMB_GPIO_VALUE_HIGH);
        emb_delay_ms(500);
        
        emb_gpio_set_value(gpio, EMB_GPIO_VALUE_LOW);
        emb_delay_ms(500);
    }
    
    /* 关闭GPIO */
    emb_gpio_close(gpio);
    LOG_INFO(LOG_TAG, "GPIOD output test (multiple operations) completed");
}

void gpio_gpiod_input(const char *chip_name, uint32_t line_offset)
{
    emb_gpio_handle_t *gpio;
    emb_gpio_config_t config = EMB_GPIO_CONFIG_DEFAULT;
    emb_gpio_value_t value;
    
    LOG_INFO(LOG_TAG, "GPIOD single input operation...");
    
    /* 配置为gpiod模式，输入方向 */
    config.mode = EMB_GPIO_MODE_GPIOD;
    config.direction = EMB_GPIO_DIR_INPUT;
    config.chip_name = chip_name;
    config.line_offset = line_offset;
    
    /* 打开GPIO */
    gpio = emb_gpio_open(line_offset, &config);
    if (!gpio) {
        LOG_ERROR(LOG_TAG, "Failed to open GPIO line %d on chip %s", 
                 line_offset, chip_name);
        return;
    }

    if (emb_gpio_get_value(gpio, &value) == 0) {
        LOG_INFO(LOG_TAG, "GPIO line %d on chip %s value: %d", line_offset, chip_name, value);
    } else {
        LOG_ERROR(LOG_TAG, "Failed to read GPIO line %d on chip %s value", line_offset, chip_name);
    }
    
    /* 关闭GPIO */
    emb_gpio_close(gpio);
    LOG_INFO(LOG_TAG, "GPIOD single input operation completed");
}

void test_gpio_gpiod_input(const char *chip_name, uint32_t line_offset)
{
    emb_gpio_handle_t *gpio;
    emb_gpio_config_t config = EMB_GPIO_CONFIG_DEFAULT;
    emb_gpio_value_t value;
    
    LOG_INFO(LOG_TAG, "Testing GPIOD input (multiple reads)...");
    
    /* 配置为gpiod模式，输入方向 */
    config.mode = EMB_GPIO_MODE_GPIOD;
    config.direction = EMB_GPIO_DIR_INPUT;
    config.chip_name = chip_name;
    config.line_offset = line_offset;
    
    /* 打开GPIO */
    gpio = emb_gpio_open(line_offset, &config);
    if (!gpio) {
        LOG_ERROR(LOG_TAG, "Failed to open GPIO line %d on chip %s", 
                 line_offset, chip_name);
        return;
    }
    
    /* 读取GPIO值（多次） */
    LOG_INFO(LOG_TAG, "Reading GPIO line %d on chip %s value 5 times...", line_offset, chip_name);
    for (int i = 0; i < 5; i++) {
        if (emb_gpio_get_value(gpio, &value) == 0) {
            LOG_INFO(LOG_TAG, "GPIO line %d on chip %s value: %d", line_offset, chip_name, value);
        } else {
            LOG_ERROR(LOG_TAG, "Failed to read GPIO line %d on chip %s value", line_offset, chip_name);
        }
        emb_delay_ms(1000);
    }
    
    /* 关闭GPIO */
    emb_gpio_close(gpio);
    LOG_INFO(LOG_TAG, "GPIOD input test (multiple reads) completed");
}

void gpio_gpiod_interrupt(const char *chip_name, uint32_t line_offset, emb_gpio_edge_t edge)
{
    emb_gpio_handle_t *gpio;
    emb_gpio_config_t config = EMB_GPIO_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "GPIOD single interrupt operation...");
    
    /* 配置为gpiod模式，输入方向，指定触发边沿 */
    config.mode = EMB_GPIO_MODE_GPIOD;
    config.direction = EMB_GPIO_DIR_INPUT;
    config.edge = edge;
    config.chip_name = chip_name;
    config.line_offset = line_offset;
    
    /* 打开GPIO */
    gpio = emb_gpio_open(line_offset, &config);
    if (!gpio) {
        LOG_ERROR(LOG_TAG, "Failed to open GPIO line %d on chip %s", 
                 line_offset, chip_name);
        return;
    }
    
    /* 获取当前触发边沿 */
    emb_gpio_edge_t current_edge;
    if (emb_gpio_get_edge(gpio, &current_edge) == 0) {
        LOG_INFO(LOG_TAG, "GPIO line %d on chip %s configured for edge interrupt: %d", line_offset, chip_name, current_edge);
    }
    
    /* 等待中断（单次） */
    LOG_INFO(LOG_TAG, "Waiting for single interrupt on GPIO line %d on chip %s (edge: %d)...", line_offset, chip_name, edge);
    int ret = emb_gpio_wait_for_interrupt(gpio, 5000);
    
    if (ret == 0) {
        emb_gpio_value_t value;
        if (emb_gpio_get_value(gpio, &value) == 0) {
            LOG_INFO(LOG_TAG, "Interrupt detected on GPIO line %d on chip %s, current value: %d", line_offset, chip_name, value);
        } else {
            LOG_ERROR(LOG_TAG, "Failed to read GPIO line %d on chip %s value after interrupt", line_offset, chip_name);
        }
    } else if (ret == -1) {
        LOG_INFO(LOG_TAG, "Timeout waiting for interrupt on GPIO line %d on chip %s", line_offset, chip_name);
    } else {
        LOG_ERROR(LOG_TAG, "Error waiting for interrupt on GPIO line %d on chip %s", line_offset, chip_name);
    }
    
    /* 关闭GPIO */
    emb_gpio_close(gpio);
    LOG_INFO(LOG_TAG, "GPIOD single interrupt operation completed");
}


void test_gpio_gpiod_interrupt(const char *chip_name, uint32_t line_offset, emb_gpio_edge_t edge)
{
    emb_gpio_handle_t *gpio;
    emb_gpio_config_t config = EMB_GPIO_CONFIG_DEFAULT;
    
    LOG_INFO(LOG_TAG, "Testing GPIOD interrupt (multiple detections)...");
    
    /* 配置为gpiod模式，输入方向，指定触发边沿 */
    config.mode = EMB_GPIO_MODE_GPIOD;
    config.direction = EMB_GPIO_DIR_INPUT;
    config.edge = edge;
    config.chip_name = chip_name;
    config.line_offset = line_offset;
    
    /* 打开GPIO */
    gpio = emb_gpio_open(line_offset, &config);
    if (!gpio) {
        LOG_ERROR(LOG_TAG, "Failed to open GPIO line %d on chip %s", 
                 line_offset, chip_name);
        return;
    }
    
    /* 获取当前触发边沿 */
    emb_gpio_edge_t current_edge;
    if (emb_gpio_get_edge(gpio, &current_edge) == 0) {
        LOG_INFO(LOG_TAG, "GPIO line %d on chip %s configured for edge interrupt: %d", line_offset, chip_name, current_edge);
    }
    
    for (int i = 0; i < 5; i++) {
        /* 等待中断（多次循环） */
        LOG_INFO(LOG_TAG, "Waiting for interrupt %d/5 on GPIO line %d on chip %s (edge: %d)...", i+1, line_offset, chip_name, edge);
        int ret = emb_gpio_wait_for_interrupt(gpio, 5000);
        
        if (ret == 0) {
            emb_gpio_value_t value;
            if (emb_gpio_get_value(gpio, &value) == 0) {
                LOG_INFO(LOG_TAG, "Interrupt detected on GPIO line %d on chip %s, current value: %d", line_offset, chip_name, value);
            } else {
                LOG_ERROR(LOG_TAG, "Failed to read GPIO line %d on chip %s value after interrupt", line_offset, chip_name);
            }
        } else if (ret == -1) {
            LOG_INFO(LOG_TAG, "Timeout waiting for interrupt on GPIO line %d on chip %s", line_offset, chip_name);
        } else {
            LOG_ERROR(LOG_TAG, "Error waiting for interrupt on GPIO line %d on chip %s", line_offset, chip_name);
        }
    }
    /* 关闭GPIO */
    emb_gpio_close(gpio);
    LOG_INFO(LOG_TAG, "GPIOD interrupt test (multiple detections) completed");
}

void test_gpio_mode_switch(uint32_t gpio_num, const char *chip_name, uint32_t line_offset)
{
    emb_gpio_handle_t *gpio;
    emb_gpio_config_t config = EMB_GPIO_CONFIG_DEFAULT;
    emb_gpio_value_t value;
    emb_gpio_mode_t current_mode;
    
    LOG_INFO(LOG_TAG, "Testing GPIO mode switching...");
    
    /* 首先以传统模式打开 */
    config.mode = EMB_GPIO_MODE_LEGACY;
    config.direction = EMB_GPIO_DIR_OUTPUT;
    
    gpio = emb_gpio_open(gpio_num, &config);
    if (!gpio) {
        LOG_ERROR(LOG_TAG, "Failed to open GPIO %d in legacy mode", gpio_num);
        return;
    }
    
    /* 获取当前模式 */
    if (emb_gpio_get_mode(gpio, &current_mode) == 0) {
        LOG_INFO(LOG_TAG, "Current mode: %d", current_mode);
    }
    
    /* 切换到gpiod模式 */
    config.mode = EMB_GPIO_MODE_GPIOD;
    config.chip_name = chip_name;
    config.line_offset = line_offset;
    
    if (emb_gpio_set_mode(gpio, EMB_GPIO_MODE_GPIOD) == 0) {
        LOG_INFO(LOG_TAG, "Switched to gpiod mode");
        
        /* 在gpiod模式下操作 */
        emb_gpio_set_value(gpio, EMB_GPIO_VALUE_HIGH);
        emb_delay_ms(1000);
        emb_gpio_set_value(gpio, EMB_GPIO_VALUE_LOW);
        emb_delay_ms(1000);
    } else {
        LOG_ERROR(LOG_TAG, "Failed to switch to gpiod mode");
    }
    
    /* 关闭GPIO */
    emb_gpio_close(gpio);
    LOG_INFO(LOG_TAG, "GPIO mode switching test completed");
}

/*!
    \brief      打印帮助信息
    \param[in]  none
    \param[out] none
    \retval     none
*/
static void print_help(void)
{
    printf("Usage: %s [options]\n", "gpio_example");
    printf("Options:\n");
    printf("  -m, --mode MODE          GPIO mode: legacy or gpiod\n");
    printf("  -g, --gpio GPIO_NUM      GPIO number (legacy mode)\n");
    printf("  -c, --chip CHIP_NAME     GPIO chip name (gpiod mode)\n");
    printf("  -l, --line LINE_OFFSET   GPIO line offset (gpiod mode)\n");
    printf("  -t, --test TEST_TYPE     Test type: output, input, interrupt\n");
    printf("  -e, --edge EDGE_TYPE     Interrupt edge: 0-none,1-rising,2-falling,3-both\n");
    printf("  -v, --verbose            Enable logger: 0-disable,1-enable (default: enable)\n");
    printf("  -L, --log-level LEVEL    Log level: 0-debug,1-info,2-warn,3-error,4-none\n");
    printf("  -s, --simple             Use simple functions (single operation) instead of test functions\n");
    printf("\n");
    printf("Examples:\n");
    printf("  # Legacy mode, GPIO 10, test output (toggle multiple times)\n");
    printf("  %s -m legacy -g 10 -t output\n\n", "gpio_example");
    printf("  # Legacy mode, GPIO 10, simple output (set to high, convenient for scripts)\n");
    printf("  %s -m legacy -g 10 -t output -s -o 1\n\n", "gpio_example");
    printf("  # gpiod mode, chip gpiochip1, line 18, test input (read multiple times)\n");
    printf("  %s -m gpiod -c gpiochip1 -l 18 -t input\n\n", "gpio_example");
    printf("  # gpiod mode, chip gpiochip1, line 18, simple input (read once)\n");
    printf("  %s -m gpiod -c gpiochip1 -l 18 -t input -s\n\n", "gpio_example");
    printf("  # Legacy mode, GPIO 10, falling edge interrupt test\n");
    printf("  %s -m legacy -g 10 -t interrupt -e 2\n\n", "gpio_example");
    printf("  # gpiod mode, chip gpiochip1, line 18, both edges interrupt test\n");
    printf("  %s -m gpiod -c gpiochip1 -l 18 -t interrupt -e 3\n\n", "gpio_example");
}

int main(int argc, char *argv[])
{
    char *mode = "legacy";           /*!< 默认模式：legacy */
    uint32_t gpio_num = 10;          /*!< 默认GPIO编号：10 */
    const char *chip_name = "gpiochip0"; /*!< 默认芯片名称：gpiochip0 */
    uint32_t line_offset = 10;       /*!< 默认线偏移量：10 */
    char *test_type = "output";      /*!< 默认测试类型：output */
    emb_gpio_edge_t edge = EMB_GPIO_EDGE_RISING; /*!< 默认中断边沿：上升沿 */
    bool verbose = true;             /*!< 默认启用日志 */
    emb_log_level_t log_level = LOG_LEVEL_INFO; /*!< 默认日志级别：info */
    bool simple_mode = false;        /*!< 是否使用简单模式（单次操作） */
    emb_gpio_value_t output_value = EMB_GPIO_VALUE_LOW; /*!< 输出值 */
    
    int opt;
    struct option long_options[] = {
        {"mode", required_argument, NULL, 'm'},
        {"gpio", required_argument, NULL, 'g'},
        {"chip", required_argument, NULL, 'c'},
        {"line", required_argument, NULL, 'l'},
        {"test", required_argument, NULL, 't'},
        {"edge", required_argument, NULL, 'e'},
        {"verbose", required_argument, NULL, 'v'},
        {"log-level", required_argument, NULL, 'L'},
        {"output", required_argument, NULL, 'o'},
        {"simple", no_argument, NULL, 's'},
        {"help", no_argument, NULL, 'h'},
        {NULL, 0, NULL, 0}
    };
    
    // 解析命令行参数
    while ((opt = getopt_long(argc, argv, "m:g:c:l:t:e:v:L:o:sh", long_options, NULL)) != -1) {
        switch (opt) {
            case 'm':
                mode = optarg;
                break;
            case 'g':
                gpio_num = atoi(optarg);
                break;
            case 'c':
                chip_name = optarg;
                break;
            case 'l':
                line_offset = atoi(optarg);
                break;
            case 't':
                test_type = optarg;
                break;
            case 'e':
                edge = (emb_gpio_edge_t)atoi(optarg);
                break;
            case 'v':
                verbose = atoi(optarg) ? true : false;
                break;
            case 'L':
                log_level = (emb_log_level_t)atoi(optarg);
                break;
            case 'o':
                output_value = (emb_gpio_value_t)atoi(optarg);
                break;
            case 's':
                simple_mode = true;
                break;
            case 'h':
            default:
                print_help();
                return 0;
        }
    }
    
    // 日志初始化
    if (verbose) {
        emb_logger_init(NULL);
        emb_logger_set_level(log_level);
        LOG_INFO(LOG_TAG, "Logger initialized with level: %d", log_level);
    } else {
        // 如果关闭日志，设置日志级别为NONE
        emb_logger_init(NULL);
        emb_logger_set_level(LOG_LEVEL_NONE);
        emb_logger_set_target(LOG_TARGET_NONE,NULL);
    }
    emb_time_init();
    // 参数验证
    if (strcmp(mode, "legacy") == 0) {
        if (strcmp(test_type, "output") == 0) {
            if (simple_mode) {
                // 简单模式：单次输出，方便脚本调用
                gpio_legacy_output(gpio_num, output_value);
            } else {
                // 测试模式：连续输出多次，测试目的
                test_gpio_legacy_output(gpio_num);
            }
        } else if (strcmp(test_type, "input") == 0) {
            if (simple_mode) {
                // 简单模式：单次输入
                gpio_legacy_input(gpio_num);
            } else {
                // 测试模式：多次输入测试
                test_gpio_legacy_input(gpio_num);
            }
        } else if (strcmp(test_type, "interrupt") == 0) {
            // 验证中断边沿参数
            if (edge < 0 || edge > EMB_GPIO_EDGE_BOTH) {
                LOG_ERROR(LOG_TAG, "Invalid edge value: %d, should be between 0 and 3", edge);
                print_help();
                emb_logger_destroy();
                return 1;
            }
            if (simple_mode) {
                // 简单模式：单次中断测试
                gpio_legacy_interrupt(gpio_num, edge);
            } else {
                // 测试模式：多次中断测试
                test_gpio_legacy_interrupt(gpio_num, edge);
            }
        } else {
            LOG_ERROR(LOG_TAG, "Invalid test type: %s", test_type);
            print_help();
        }
    } else if (strcmp(mode, "gpiod") == 0) {
        if (strcmp(test_type, "output") == 0) {
            if (simple_mode) {
                // 简单模式：单次输出，方便脚本调用
                gpio_gpiod_output(chip_name, line_offset, output_value);
            } else {
                // 测试模式：连续输出多次，测试目的
                test_gpio_gpiod_output(chip_name, line_offset);
            }
        } else if (strcmp(test_type, "input") == 0) {
            if (simple_mode) {
                // 简单模式：单次输入
                gpio_gpiod_input(chip_name, line_offset);
            } else {
                // 测试模式：多次输入测试
                test_gpio_gpiod_input(chip_name, line_offset);
            }
        } else if (strcmp(test_type, "interrupt") == 0) {
            // 验证中断边沿参数
            if (edge < 0 || edge > EMB_GPIO_EDGE_BOTH) {
                LOG_ERROR(LOG_TAG, "Invalid edge value: %d, should be between 0 and 3", edge);
                print_help();
                emb_logger_destroy();
                return 1;
            }
            if (simple_mode) {
                // 简单模式：单次中断测试
                gpio_gpiod_interrupt(chip_name, line_offset, edge);
            } else {
                // 测试模式：多次中断测试
                test_gpio_gpiod_interrupt(chip_name, line_offset, edge);
            }
        } else {
            LOG_ERROR(LOG_TAG, "Invalid test type: %s", test_type);
            print_help();
        }
    } else {
        LOG_ERROR(LOG_TAG, "Invalid mode: %s", mode);
        print_help();
    }
    
    emb_logger_destroy();
    return 0;
}