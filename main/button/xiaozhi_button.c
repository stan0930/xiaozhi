#include "xiaozhi_button.h"

static char *TAG = "xiaozhi_button";
//ADC2按钮句柄
button_handle_t btn2_handle = NULL;

void btn2_cb(void *button_handle, void *usr_data);

void xiaozhi_button_init(void)
{
    //1.初始化adc按钮2
    button_config_t btn2_config = {0};
    //2.adc按键2的配置
    button_adc_config_t btn2_adc_config = {
        .unit_id = ADC_UNIT_1,//p8是主控的ADC1
        .adc_channel = 7,//将主控通过ADC1——通道7测量电压，哪一个按键按下
        .button_index = 2,//按键2索引
        .min =0,//单位是mv    0~0.4v之间认为它按下
        .max = 400,
    };
    //3.初始化ADC按键2
    esp_err_t ret = iot_button_new_adc_device(&btn2_config,&btn2_adc_config, &btn2_handle);
    if(ret != ESP_OK)
    {
        ESP_LOGI(TAG,"init adc2 button failed");
        return;
    }else{
        ESP_LOGE(TAG,"init adc2 button success");
        
    }
    //4.一个按键可以同时注册多个事件
    //第一个参数：ADC按键句柄 第二个参数：注册事件 第三个参数：长按次数设置或多次按设置时间
    //第四个参数：事件回调函数 第五个参数：回调函数注册参数
    iot_button_register_cb(btn2_handle,BUTTON_SINGLE_CLICK,NULL,btn2_cb,(void *)1);
    iot_button_register_cb(btn2_handle,BUTTON_DOUBLE_CLICK,NULL,btn2_cb,(void *)2);

    //设置长按的时间
    button_event_args_t long_params = {
            .long_press = {
                .press_time = 3000
            }
    };

    iot_button_register_cb(btn2_handle,BUTTON_LONG_PRESS_UP,&long_params,btn2_cb,(void *)3);
}


void btn2_cb(void *button_handle, void *usr_data){

        uint8_t data = usr_data;
        switch(data)
        {
            case 1:
                ESP_LOGE(TAG,"btn2_cb single click");
                break;
            case 2:
                ESP_LOGE(TAG,"btn2_cb double click");
                break;
            case 3:
                ESP_LOGE(TAG,"btn2_cb long press up");
                break;
        }
}