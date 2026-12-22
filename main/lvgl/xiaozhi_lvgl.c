#include "xiaozhi_lvgl.h"
//在xiaozhi_lcd.c中定义了io_handle和panel_handle，这里需要extern声明
//spi通讯的io句柄
extern esp_lcd_panel_io_handle_t io_handle;
//4.对应型号的LCD屏幕驱动配置（ST7789）
extern esp_lcd_panel_handle_t panel_handle;

static lv_display_t *lvgl_disp = NULL;
void xiaozhi_lvgl_init(void){
    //1.初始化液晶显示屏
    xiaozhi_LCD_init();

    //2.lvgl初始化并于液晶显示屏进行关联
        //1.初始化lvgl，底层创建lvgl任务，没有指定任务内核，会自动选择一个空闲的内核
        //前面蓝牙配网wifi任务指定内核0
    const lvgl_port_cfg_t lvgl_cfg = {
        .task_priority = 4,         //任务优先级
        .task_stack = 4096 * 2,         //任务栈大小
        .task_affinity = -1,        //指定lvgl任务内核【-1表示不指定，谁空闲谁就运行】
        .task_max_sleep_ms = 500,   //任务阻塞时间最大值
        .timer_period_ms = 5        //lvgl大概每隔5ms执行一次任务
    };
    //思考：lvgl为什么要任务
    //lvgl是一个事件驱动的图形库，它需要在后台线程中运行，以处理事件和更新显示。
    lvgl_port_init(&lvgl_cfg);

    //2.lvgl与LCD液晶显示屏关联
    const lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = io_handle,
        .panel_handle = panel_handle,
        .buffer_size = EXAMPLE_LCD_H_RES * EXAMPLE_LCD_DRAW_BUFF_HEIGHT,//缓冲区的大小,要的是像素数量不是字节
        .double_buffer = true,//是否使用双缓冲区，我们这里使用双缓冲区
        .hres = EXAMPLE_LCD_H_RES,//水平分辨率
        .vres = EXAMPLE_LCD_V_RES,//垂直分辨率
        .monochrome = false,//是否使用单色模式，我们这里不使用单色模式
#if LVGL_VERSION_MAJOR >= 9
        .color_format = LV_COLOR_FORMAT_RGB565,//颜色格式，我们这里使用RGB565
#endif
        .rotation = {
            .swap_xy = true,//显示屏x,y坐标是否交换
            .mirror_x = false,//是否镜像x轴
            .mirror_y = true,//是否镜像y轴
        },
        .flags = {
            .buff_dma = true,//是否使用DMA传输，我们这里使用DMA传输
            .swap_bytes = true,//是否交换字节，我们这里交换字节
        }
    };

    //lvgl与屏幕进行关联
    lvgl_disp = lvgl_port_add_disp(&disp_cfg);

}


void xiaozhi_lvgl_test(void){
    //进入临界区
    lvgl_port_lock(0);
    //1.获取液晶显示屏的屏幕->根组件
    //lv_scr_act() lvgl 8.0版本写法
    //获取屏幕的方法还有很多，目前屏幕根节点只能有一个
    lv_obj_t *screen = lv_screen_active();//获取当前活动的屏幕指针---作为根组件
    //子组件
    //设置显示屏的背景颜色，文字颜色
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x003a57), 0);
    lv_obj_set_style_text_color(screen, lv_color_hex(0xFFFFFFF), 0);
    //屏幕上放置文本
    lv_obj_t *label = lv_label_create(screen);
    //设置文本的位置
    lv_obj_set_align(label, LV_ALIGN_CENTER);
    //设置文本的内容
    lv_label_set_text(label, "Hello, World!");

        //屏幕上放置文本
    lv_obj_t *label2 = lv_label_create(screen);
    //设置文本的位置
    lv_obj_set_align(label2, LV_ALIGN_CENTER);
    //设置文本的内容
    lv_label_set_text(label2, "hehe!");



    
    lv_obj_t * btn = lv_button_create(lv_screen_active());     /*Add a button the current screen*/
    lv_obj_set_pos(btn, 10, 10);                            /*Set its position*/
    lv_obj_set_size(btn, 120, 50);                          /*Set its size*/



    //退出临界区
    lvgl_port_unlock();
}
