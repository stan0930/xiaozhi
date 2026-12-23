#include <stdint.h>

#include "xiaozhi_button.h"
#include "xiaozhi_wifi_sta.h"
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
    //初始化 LCD 和 LVGL
    xiaozhi_lvgl_init();

    //初始化wifi_sta
    xiaozhi_wifi_sta_init();

    //屏幕的布局
    xiaozhi_lvgl_layout();
}
