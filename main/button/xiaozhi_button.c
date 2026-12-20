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

}

//注册ADC按键2事件回调
void xiaozhi_button2_register(button_event_t event_type,button_event_args_t *event_args,button_cb_t cb,void * usr_data){
    //ADC2按键注册事件
    iot_button_register_cb(btn2_handle,event_type,event_args,cb,usr_data);
}