#include <stdint.h>

#include "xiaozhi_button.h"

static const char *TAG = "button_test";

static void button_test_cb(void *button_handle, void *usr_data)
{
    int button_number = (int)(intptr_t)usr_data;
    button_event_t event = iot_button_get_event(button_handle);
    ESP_LOGI(TAG, "Button %d: %s", button_number, iot_button_get_event_str(event));
}

void app_main(void)
{
    xiaozhi_button_init();

    button_event_args_t triple_click = {
        .multiple_clicks = { .clicks = 3 },
    };
    button_event_args_t long_press = {
        .long_press = { .press_time = 3000 },
    };

    xiaozhi_button2_register(BUTTON_SINGLE_CLICK, NULL, button_test_cb, (void *)(intptr_t)2);
    xiaozhi_button2_register(BUTTON_DOUBLE_CLICK, NULL, button_test_cb, (void *)(intptr_t)2);
    xiaozhi_button2_register(BUTTON_MULTIPLE_CLICK, &triple_click, button_test_cb, (void *)(intptr_t)2);
    xiaozhi_button2_register(BUTTON_LONG_PRESS_UP, &long_press, button_test_cb, (void *)(intptr_t)2);

    xiaozhi_button3_register(BUTTON_SINGLE_CLICK, NULL, button_test_cb, (void *)(intptr_t)3);
    xiaozhi_button3_register(BUTTON_DOUBLE_CLICK, NULL, button_test_cb, (void *)(intptr_t)3);
    xiaozhi_button3_register(BUTTON_MULTIPLE_CLICK, &triple_click, button_test_cb, (void *)(intptr_t)3);
    xiaozhi_button3_register(BUTTON_LONG_PRESS_UP, &long_press, button_test_cb, (void *)(intptr_t)3);
}
