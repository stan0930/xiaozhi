#include <stdint.h>

#include "xiaozhi_button.h"
#include "xiaozhi_wifi_sta.h"
#include "xiaozhi_lcd.h"
#include "xiaozhi_lvgl.h"

static const char *TAG = "button_test";

static void button_test_cb(void *button_handle, void *usr_data)
{
    int button_number = (int)(intptr_t)usr_data;
    switch (button_number)
    {
    case 1:
        ESP_LOGE(TAG, "Button2 single clicked");
        xiaozhi_wifi_reset();
        break;
    case 2:
        ESP_LOGE(TAG, "Button3 single clicked");
        break;
    case 3:
        ESP_LOGE(TAG, "Button3 double clicked");
        break;
    default:
        break;
    }
}

void app_main(void)
{

    // // 初始化按键
    // xiaozhi_button_init();

    // button_event_args_t triple_click = {
    //     .multiple_clicks = {.clicks = 3},
    // };
    // button_event_args_t long_press = {
    //     .long_press = {.press_time = 3000},
    // };

    // xiaozhi_button2_register(BUTTON_SINGLE_CLICK, NULL, button_test_cb, (void *)(intptr_t)1);
    // xiaozhi_button3_register(BUTTON_SINGLE_CLICK, NULL, button_test_cb, (void *)(intptr_t)2);
    // xiaozhi_button3_register(BUTTON_DOUBLE_CLICK, NULL, button_test_cb, (void *)(intptr_t)3);

    // // 初始化wifi_sta
    // xiaozhi_wifi_sta_init();

    // 初始化lcd
    // xiaozhi_LCD_init();
    // xiaozhi_LCD_Get_Image();
    // xiaozhi_LCD_Show_Image();

    xiaozhi_lvgl_init();
    xiaozhi_lvgl_test();

}
