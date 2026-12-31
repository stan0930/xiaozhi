#include "xiaozhi_lvgl.h"
#include <string.h>
#include "esp_log.h"
// 在xiaozhi_lcd.c中定义了io_handle和panel_handle，这里需要extern声明
// spi通讯的io句柄
extern esp_lcd_panel_io_handle_t io_handle;
// 4.对应型号的LCD屏幕驱动配置（ST7789）
extern esp_lcd_panel_handle_t panel_handle;

static lv_display_t *lvgl_disp = NULL;

// lvgl相关参数
// 屏幕->根组件
lv_obj_t *screen;
// 二维码组件
lv_obj_t *qrcode;
lv_obj_t *title;
lv_obj_t *dialog;
lv_obj_t *emoji;

// 中文字体
extern lv_font_t font_puhui_14_1;
extern lv_font_t font_puhui_16_4;
extern lv_font_t font_puhui_20_4;
extern lv_font_t font_puhui_30_4;

// 二维码颜色
#define QR_DARK (lv_color_hex(0x000000))
#define QR_LIGHT (lv_color_hex(0xffffff))

void xiaozhi_lvgl_init(void)
{
    // 1.初始化液晶显示屏
    xiaozhi_LCD_init();

    // 2.lvgl初始化并于液晶显示屏进行关联
    // 1.初始化lvgl，底层创建lvgl任务，没有指定任务内核，会自动选择一个空闲的内核
    // 前面蓝牙配网wifi任务指定内核0
    const lvgl_port_cfg_t lvgl_cfg = {
        .task_priority = 4,       // 任务优先级
        .task_stack = 4096 * 2,   // 任务栈大小
        .task_affinity = -1,      // 指定lvgl任务内核【-1表示不指定，谁空闲谁就运行】
        .task_max_sleep_ms = 500, // 任务阻塞时间最大值
        .timer_period_ms = 5      // lvgl大概每隔5ms执行一次任务
    };
    // 思考：lvgl为什么要任务
    // lvgl是一个事件驱动的图形库，它需要在后台线程中运行，以处理事件和更新显示。
    lvgl_port_init(&lvgl_cfg);

    // 2.lvgl与LCD液晶显示屏关联
    const lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = io_handle,
        .panel_handle = panel_handle,
        .buffer_size = EXAMPLE_LCD_H_RES * EXAMPLE_LCD_DRAW_BUFF_HEIGHT, // 缓冲区的大小,要的是像素数量不是字节
        .double_buffer = true,                                           // 是否使用双缓冲区，我们这里使用双缓冲区
        .hres = EXAMPLE_LCD_H_RES,                                       // 水平分辨率
        .vres = EXAMPLE_LCD_V_RES,                                       // 垂直分辨率
        .monochrome = false,                                             // 是否使用单色模式，我们这里不使用单色模式
#if LVGL_VERSION_MAJOR >= 9
        .color_format = LV_COLOR_FORMAT_RGB565, // 颜色格式，我们这里使用RGB565
#endif
        .rotation = {
            .swap_xy = true,   // 显示屏x,y坐标是否交换
            .mirror_x = false, // 是否镜像x轴
            .mirror_y = true,  // 是否镜像y轴
        },
        .flags = {
            .buff_dma = true,   // 是否使用DMA传输，我们这里使用DMA传输
            .swap_bytes = true, // 是否交换字节，我们这里交换字节
        }};

    // LVGL与屏幕进行关联
    lvgl_disp = lvgl_port_add_disp(&disp_cfg);

    // 获取LVGL互斥锁
    if (lvgl_port_lock(0))
    {
        // 获取当前活动屏幕
        screen = lv_screen_active();

        // 设置屏幕背景颜色
        lv_obj_set_style_bg_color(screen, lv_color_hex(0x003a57), 0);

        // 释放LVGL互斥锁
        lvgl_port_unlock();
    }

    // 初始化屏幕组件【根组件】，目前唯一的一个
    screen = lv_screen_active();
    // 设置屏幕的背景颜色
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x003a57), 0);
}
void xiaozhi_lvgl_test(void)
{
    // 进入临界区
    lvgl_port_lock(0);
    // 1.获取液晶显示屏的屏幕->根组件
    // lv_scr_act() lvgl 8.0版本写法
    // 获取屏幕的方法还有很多，目前屏幕根节点只能有一个
    lv_obj_t *screen = lv_screen_active(); // 获取当前活动的屏幕指针---作为根组件
    // 子组件
    // 设置显示屏的背景颜色，文字颜色
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x003a57), 0);
    lv_obj_set_style_text_color(screen, lv_color_hex(0xFFFFFFF), 0);
    // 屏幕上放置文本
    lv_obj_t *label = lv_label_create(screen);
    // 设置文本的位置
    lv_obj_set_align(label, LV_ALIGN_CENTER);
    // 设置文本的内容
    lv_label_set_text(label, "Hello, World!");

    // 屏幕上放置文本
    lv_obj_t *label2 = lv_label_create(screen);
    // 设置文本的位置
    lv_obj_set_align(label2, LV_ALIGN_CENTER);
    // 设置文本的内容
    lv_label_set_text(label2, "hehe!");

    lv_obj_t *btn = lv_button_create(lv_screen_active()); /*Add a button the current screen*/
    lv_obj_set_pos(btn, 10, 10);                          /*Set its position*/
    lv_obj_set_size(btn, 120, 50);                        /*Set its size*/

    // 退出临界区
    lvgl_port_unlock();
}

void xiaozhi_lvgl_show_qrcode(char *qrcode_data)
{
    // 进入临界区
    lvgl_port_lock(0);
    // 二维码组件:将二维码展示在屏幕上
    qrcode = lv_qrcode_create(screen);
    // 设置二维码尺寸大小
    lv_qrcode_set_size(qrcode, 150);
    // 设置二维码的颜色
    lv_qrcode_set_dark_color(qrcode, QR_DARK);
    lv_qrcode_set_light_color(qrcode, QR_LIGHT);
    // 二维码展示内容
    lv_qrcode_set_data(qrcode, qrcode_data);
    // 二维码的内容与边框之间留有缝隙
    lv_qrcode_set_quiet_zone(qrcode, true);
    // 二维码边框设置
    lv_obj_set_style_border_color(qrcode, QR_DARK, 0);
    lv_obj_set_style_border_width(qrcode, 4, 0);
    // 设置二维码的位置
    lv_obj_set_align(qrcode, LV_ALIGN_CENTER);
    // 退出临界区
    lvgl_port_unlock();
}

void xiaozhi_lvgl_del_qrcode(void)
{
    lvgl_port_lock(0);
    // 删除二维码组件
    lv_obj_del(qrcode);
    // 退出临界区
    lvgl_port_unlock();
}
// 屏幕的布局
void xiaozhi_lvgl_layout(void)
{
    // 进入临界区
    lvgl_port_lock(0);
    // 标题部分-显示文字内容，label
    title = lv_label_create(screen);
    // 标题内容
    lv_label_set_text(title, "");
    // 标题位置
    lv_obj_set_align(title, LV_ALIGN_TOP_MID);
    // 设置标题颜色
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), 0);
    // 设置标题字体
    // 1.组件 2.字体 lv_font_t 结构体变量地址 3.样式选择器 0:表示label平时就用这个字体
    lv_obj_set_style_text_font(title, &font_puhui_16_4, 0);

    //***********中间内容****************************************** */
    // 默认显示中性表情，之后由 xiaozhi_lvgl_update_face 切换
    emoji = lv_label_create(screen);
    lv_obj_set_style_text_font(emoji, font_emoji_64_init(), LV_PART_MAIN);
    lv_label_set_text(emoji, emoji_array[0].text);
    lv_obj_set_align(emoji, LV_ALIGN_CENTER);

    //***********底部内容****************************************** */
    // 说的话
    // 标题部分-显示文字内容，label
    dialog = lv_label_create(screen);
    // 标题内容
    lv_label_set_text(dialog, "");
    // 标题位置
    lv_obj_set_align(dialog, LV_ALIGN_BOTTOM_MID);
    // 设置标题颜色
    lv_obj_set_style_text_color(dialog, lv_color_hex(0xFFFFFF), 0);
    // 对话内容可以换行
    lv_label_set_long_mode(dialog, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_width(dialog, lv_pct(90));
    lv_obj_set_height(dialog, LV_SIZE_CONTENT); // 根据内容自适应高度
    // 设置对话字体
    lv_obj_set_style_text_font(dialog, &font_puhui_20_4, 0);
    // 退出临界区
    lvgl_port_unlock();
}

// 更新标题内容
void xiaozhi_lvgl_update_title(const char *text)
{
    if (text != NULL && lvgl_port_lock(0))
    {
        if (title != NULL)
        {
            lv_label_set_text(title, text);
        }
        lvgl_port_unlock();
    }
}
// 更新表情包
void xiaozhi_lvgl_update_face(const char *face_content)
{
    if (face_content == NULL || !lvgl_port_lock(0))
    {
        return;
    }
    if (emoji != NULL)
    {
        for (size_t i = 0; i < sizeof(emoji_array) / sizeof(emoji_array[0]); i++)
        {
            if (strcmp(face_content, emoji_array[i].emotion) == 0)
            {
                lv_label_set_text(emoji, emoji_array[i].text);
                ESP_LOGI("xiaozhi_lvgl", "Face: %s %s", face_content, lv_label_get_text(emoji));
                break;
            }
        }
    }
    lvgl_port_unlock();
}
// 更新对话内容
void xiaozhi_lvgl_update_dialogue(const char *text)
{
    if (lvgl_port_lock(0))
    {
        if (dialog != NULL && text != NULL)
        {
            lv_label_set_text(dialog, text);
        }
        lvgl_port_unlock();
    }
}
