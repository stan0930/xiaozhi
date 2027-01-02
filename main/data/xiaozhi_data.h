#ifndef XIAOZHI_DATA_H
#define XIAOZHI_DATA_H
#include "stdbool.h"
#include "esp_vad.h"
#include "freertos/ringbuf.h"



//用一个结构体变量表示一个表情：21个
typedef struct{
    char * emotion;
    char * text;
}EMOJI_T;

//表示服务器状态
typedef enum{
    //服务器没说话
    SERVER_STATE_IDLE = 0,
    //服务器说话
    SERVER_STATE_SPEAKING = 1,
    //服务器监听
    SERVER_STATE_LISTENING = 2,
}SERVER_STATE_T;


//给后面websocket组件用的结构体成员，用于保存sr检测到的唤醒词
//定义一个结构体：将来全部组件共用数据，都挂在结构体身上
typedef struct{
    //存储服务器地址 + token
    char * server_url;
    char * server_token;
    //SR:用于标记是否检测到唤醒词
    //结构体成员用于保存sr是否检测到唤醒词
    bool is_wake_flag;
    //结构体成员用于保存sr检测到唤醒词的回调函数
    void (*sr_detect_wakeup_callBack)(void);
    //--------------------------------------
    //当前语音状态
    vad_state_t current_vad_state;
    //上次语音状态
    vad_state_t last_vad_state;
    //注册语音状态发生变化回调
    void (*vad_state_change_callBack)(void);

    //sr与encoder任务通讯的句柄
    RingbufHandle_t sr_to_encoder_ringbuf_handle;

    //encoder与ws任务通信句柄
    RingbufHandle_t encoder_to_ws_ringbuf_handle;

    //ws与decoder任务通信的句柄
    RingbufHandle_t ws_to_decoder_ringbuf_handle;

    // 事件标志组句柄
    EventGroupHandle_t xiaozhi_event_group_handle;

    // 将来处理文本消息内容
    void (*text_msg_callBack)(char *text, int len);
    // 将来处理音频消息内容
    void (*audio_msg_callBack)(char *audio, int len);

    //标记服务器状态
    SERVER_STATE_T server_state;

}XIAOZHI_DATA_T;//暴露给所有组件


extern EMOJI_T emoji_array[21];
extern XIAOZHI_DATA_T xiaozhi_data;

#endif