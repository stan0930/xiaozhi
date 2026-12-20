#include <stdio.h>
#include "xiaozhi_button.h"
static char *TAG = "main";

//注册ADC按键事件回调
void adc_button_callback(void *button_handle, void *usr_data);

void app_main(void)
{   
    //按键初始化
    xiaozhi_button_init();

    //按键2注册事件
    //注册单机事件
    xiaozhi_button2_register(BUTTON_SINGLE_CLICK,NULL,adc_button_callback,(void *)1);
    xiaozhi_button2_register(BUTTON_DOUBLE_CLICK,NULL,adc_button_callback,(void *)2);
    button_event_args_t botton_args = {
        .long_press = {
            .press_time = 3000
        }
    };

    xiaozhi_button2_register(BUTTON_LONG_PRESS_UP,NULL,adc_button_callback,(void *)3);


}

void adc_button_callback(void *button_handle, void *usr_data){
    uint8_t data = (uint8_t)usr_data;
    ESP_LOGI(TAG,"num:%u",data);

}