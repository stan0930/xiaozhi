/*
麦克风
   ↓
I2S DMA缓冲区
   ↓
i2s_buff
   ↓
AFE声学前端处理
   ↓
RingBuffer（10KB）
   ↓ memcpy()
pcm_buffer（1920B）  ← 你问的这个
   ↓ Opus编码
opus_buffer（220B容量，预计120B有效数据）
   ↓
WebSocket发送（后续）
*/
#include <stdint.h>
#include "xiaozhi_button.h"
#include "xiaozhi_wifi_sta.h"
#include "xiaozhi_lvgl.h"
#include "xiaozhi_http.h"
#include "xiaozhi_audio.h"
#include "xiaozhi_sr.h"
#include "xiaozhi_data.h"
#include "xiaozhi_encoder.h"
#include "freertos/ringbuf.h"
#include "xiaozhi_decoder.h"

static const char *TAG = "main";

static void adc_button_callBack(void *button_handle, void *usr_data)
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

//根组件是否检测到唤醒词，注册回调
void xiaozhi_wakeup_callBack(void);
//根组件是否语音状态发生变化，注册回调
void xiaozhi_sr_state_callBack(void);
//用于任务间通讯的ring buffer
RingbufHandle_t ring_buffer = NULL;

//用于任务间通讯环形缓冲区创建
static void xiaozhi_create_ringbuf(void);

//测试任务
void test(void *params);



void app_main(void)
{   
    //1.创建用于任务间通讯的ring buffer
    xiaozhi_create_ringbuf();
    //注册唤醒词的回调
    xiaozhi_data.sr_detect_wakeup_callBack = xiaozhi_wakeup_callBack;//以后哪个组件检测到唤醒词就注册回调！
    //注册语音状态发生变化的回调
    xiaozhi_data.vad_state_change_callBack = xiaozhi_sr_state_callBack;//以后哪个组件语音状态发生变化就注册回调！
    // 按键初始化
    xiaozhi_button_init();

    // 按键2、3注册事件:单机事件
    xiaozhi_button2_register(BUTTON_SINGLE_CLICK, NULL, adc_button_callBack, (void *)1);
    xiaozhi_button3_register(BUTTON_SINGLE_CLICK, NULL, adc_button_callBack, (void *)2);
    xiaozhi_button3_register(BUTTON_DOUBLE_CLICK, NULL, adc_button_callBack, (void *)3);

    // 初始化lvgl
    xiaozhi_lvgl_init();
    // 显示布局
    xiaozhi_lvgl_layout();//搞了三个label

    // 初始化WIFI
    xiaozhi_wifi_sta_init();
    // 初始化HTTP
    xiaozhi_http_init();

    // //测试录制与播放
    // xiaozhi_audio_init();
    // uint8_t buf[1024];
    // while (1)
    // {
    //     //持续录制音频
    //     xiaozhi_audio_record(buf, sizeof(buf));
    //     //播放录制的音频数据
    //     xiaozhi_audio_play(buf, sizeof(buf));
    // }

    // 初始化语音识别
    xiaozhi_sr_init();  

    // 初始化opus编码器
    xiaozhi_opus_encoder_init();
    //编码器初始化
    xiaozhi_opus_decoder_init();

    //创建一个测试
    xTaskCreatePinnedToCoreWithCaps(test,"test",32*1024,NULL,5,NULL,1,MALLOC_CAP_SPIRAM);
}

void xiaozhi_wakeup_callBack(void)
{
    ESP_LOGW(TAG, "我是根组件，检测到唤醒词======================================");
}
 
//语音状态发生变化
void xiaozhi_sr_state_callBack(void)
{
    ESP_LOGW(TAG, "我是根组件，语音状态发生变化======================================");
}

//整个项目通讯需要的环形缓冲区创建的方法
static void xiaozhi_create_ringbuf(void){
    //sr与encoder任务通讯的环形缓冲区
    xiaozhi_data.sr_to_encoder_ringbuf_handle = xRingbufferCreateWithCaps(10*1024,RINGBUF_TYPE_BYTEBUF,MALLOC_CAP_SPIRAM);
    //将来编码器与ws任务通信的环形缓冲区
    xiaozhi_data.encoder_to_ws_ringbuf_handle = xRingbufferCreateWithCaps(10*1024,RINGBUF_TYPE_NOSPLIT,MALLOC_CAP_SPIRAM);
    //ws组件与解码器组件使用的环形缓冲区
    xiaozhi_data.ws_to_decoder_ringbuf_handle = xRingbufferCreateWithCaps(10*1024,RINGBUF_TYPE_NOSPLIT,MALLOC_CAP_SPIRAM);
    
}

void test(void *params){
    while(1){
        //编码器与ws缓冲区内部已经压缩opus数据提取出来
        size_t len=0;
        void *data = xRingbufferReceive(xiaozhi_data.encoder_to_ws_ringbuf_handle,&len,portMAX_DELAY);
        if(data!=NULL){
            xRingbufferSend(xiaozhi_data.ws_to_decoder_ringbuf_handle,data,len,portMAX_DELAY);
            //释放缓冲区已经压缩的音频数据
            vRingbufferReturnItem(xiaozhi_data.encoder_to_ws_ringbuf_handle,data);
        }

    }
}