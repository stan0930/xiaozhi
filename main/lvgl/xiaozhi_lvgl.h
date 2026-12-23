#ifndef XIAOZHI_LVGL_H
#define XIAOZHI_LVGL_H
#define EXAMPLE_LCD_DRAW_BUFF_HEIGHT 5

#include "xiaozhi_lcd.h"
#include "esp_lvgl_port.h"
#include "xiaozhi_data.h"
#include "font_emoji.h"

//1.初始化lvgl
void xiaozhi_lvgl_init(void);
//2.lvgl语法学习
void xiaozhi_lvgl_test(void);
//3.lgvl展示屏幕中二维码
void xiaozhi_lvgl_show_qrcode(char *qrdata);
//4.删除二维码
void xiaozhi_lvgl_del_qrcode(void);

//屏幕的布局
void xiaozhi_lvgl_layout(void);

//在 xiaozhi_lvgl_layout() 创建标签后更新内容
void xiaozhi_lvgl_update_title(const char *text);
//更新表情包
void xiaozhi_lvgl_update_face(const char *text);
//更新对话内容
void xiaozhi_lvgl_update_dialogue(const char *text);

#endif
