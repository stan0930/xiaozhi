#ifndef XIAOZHI_BUTTON_H
#define XIAOZHI_BUTTON_H
/*组件头文件*/
#include "button_adc.h"
#include "iot_button.h"
/*系统头文件*/
#include "esp_err.h"
#include "esp_log.h"

//1.ADC按键初始化
void xiaozhi_button_init(void);

//2.给ADC2按键注册事件
void xiaozhi_button2_register(button_event_t event_type,button_event_args_t *event_args,button_cb_t cb,void * usr_data);

//3.给 ADC 按键 3 注册事件
void xiaozhi_button3_register(button_event_t event_type, button_event_args_t *event_args,
                              button_cb_t cb, void *usr_data);

#endif
