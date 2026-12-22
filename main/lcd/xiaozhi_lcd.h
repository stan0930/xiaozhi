#ifndef XIAOZHI_LCD_H
#define XIAOZHI_LCD_H
#include <stdio.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_heap_caps.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "string.h"

//生成二进制数据图像的组件
#include "jpeg_decoder.h"

//将来主控和LCD通讯用spi2
#define LCD_HOST       SPI2_HOST
// 并行发送的行数 性能 确认240能整除就行 因为屏幕是320*240
//默认16行，传递15次是整个屏幕
#define PARALLEL_LINES CONFIG_EXAMPLE_LCD_FLUSH_PARALLEL_LINES
//翻转时间 30帧
#define ROTATE_FRAME   30

//主控与lcd通讯时钟频率 20mhz
#define EXAMPLE_LCD_PIXEL_CLOCK_HZ (20 * 1000 * 1000)
//打开背光灯的电平设置 0为高电平 1为低电平  我们是高电平
#define EXAMPLE_LCD_BK_LIGHT_ON_LEVEL  1
//关闭背光灯的电平 我们是低电平
#define EXAMPLE_LCD_BK_LIGHT_OFF_LEVEL !EXAMPLE_LCD_BK_LIGHT_ON_LEVEL
//指定mosi引脚 p48
#define EXAMPLE_PIN_NUM_DATA0          48
//指定spi的时钟引脚 p47
#define EXAMPLE_PIN_NUM_PCLK           47
//指定片选引脚 p21
#define EXAMPLE_PIN_NUM_CS             21
//D/C线的引脚 p45
#define EXAMPLE_PIN_NUM_DC             45
//指定复位引脚 p16
#define EXAMPLE_PIN_NUM_RST            16
//指定背光灯引脚 p40
#define EXAMPLE_PIN_NUM_BK_LIGHT       40

//指定lcd大小 320*240
#define EXAMPLE_LCD_H_RES              320
#define EXAMPLE_LCD_V_RES              240
//数据，命令都素hi8位数据，一个字节
#define EXAMPLE_LCD_CMD_BITS           8
#define EXAMPLE_LCD_PARAM_BITS         8

//获取图像的首地址和结束地址
extern const uint8_t image_jpg_start[] asm("_binary_image_jpg_start");
extern const uint8_t image_jpg_end[] asm("_binary_image_jpg_end");


//指针数组 用于存储计算好的行数据 2行数据
static uint16_t *s_lines[2];


//1.初始化LCD gpio spi lcd
void xiaozhi_LCD_init(void);

//2.获取整张图像的数据
void xiaozhi_LCD_Get_Image(void);

//3.渲染图像
void xiaozhi_LCD_Show_Image(void);

#endif
