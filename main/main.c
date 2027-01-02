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
#include "xiaozhi_websocket.h"
#include "freertos/ringbuf.h"
#include "xiaozhi_decoder.h"
#include "freertos/event_groups.h"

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
// 处理服务器返回的文本内容
void xiaozhi_process_text(char *text, int len);

// 处理服务器返回的音频内容
void xiaozhi_process_audio(char *audio, int len);

//用于任务间通讯环形缓冲区创建
static void xiaozhi_create_ringbuf(void);

//测试任务
void test(void *params);

void app_main(void)
{   
    //1.创建用于任务间通讯的ring buffer
    xiaozhi_create_ringbuf();
    // 创建事件标志组,用于任务间通信
    xiaozhi_data.xiaozhi_event_group_handle = xEventGroupCreate();
    //注册唤醒词的回调
    xiaozhi_data.sr_detect_wakeup_callBack = xiaozhi_wakeup_callBack;//以后哪个组件检测到唤醒词就注册回调！
    //注册语音状态发生变化的回调
    xiaozhi_data.vad_state_change_callBack = xiaozhi_sr_state_callBack;//以后哪个组件语音状态发生变化就注册回调！
    // 注册处理文本消息的回调
    xiaozhi_data.text_msg_callBack = xiaozhi_process_text;
    // 注册处理音频消息的回调
    xiaozhi_data.audio_msg_callBack = xiaozhi_process_audio;
    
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

    //标志小智服务器处于空闲状态
    xiaozhi_data.server_state = SERVER_STATE_IDLE;

    // 初始化ws客户端
    xiaozhi_websocket_client_init();

    // 初始化语音识别
    xiaozhi_sr_init();  

    // 初始化opus编码器
    xiaozhi_opus_encoder_init();
    //编码器初始化
    xiaozhi_opus_decoder_init();

    //创建一个测试任务test
    xTaskCreatePinnedToCoreWithCaps(test,"test",32*1024,NULL,5,NULL,1,MALLOC_CAP_SPIRAM);
}

void xiaozhi_wakeup_callBack(void)
{
    ESP_LOGW(TAG, "我是根组件，检测到唤醒词======================================");
    //当SR组件检测唤醒词，在ws客户端建立连接，并且实现首次对话！
    //唤醒词判断
    if(xiaozhi_data.server_state == SERVER_STATE_IDLE){
        //如果服务器是空闲状态，就发送一个连接指令给服务器
        xiaozhi_websocket_client_connect();
    }else if(xiaozhi_data.server_state == SERVER_STATE_LISTENING){
        //小智正在说话，但是有喊了一声唤醒词，终止！
        xiaozhi_websocket_client_send_stop();
        //重新唤醒
        xiaozhi_websocket_client_send_wakeup();
    }
    
}
 
//语音状态发生变化
void xiaozhi_sr_state_callBack(void)
{
    ESP_LOGW(TAG, "我是根组件，语音状态发生变化======================================");
    //sr提供的，语音状态vad发生变化，会触发
    //判断出：如果用户没有说话【静音】，突然开口说话 ，ws客户端发送一个开始监听的命令
    //判断出：如果用户说话，说了一会，不说话了，ws客户端需要发送一个结束监听的命令

    if(xiaozhi_data.current_vad_state == VAD_SPEECH){
        //走这个分之：SR检测声音，有可能用户，也有可能小智
        if(xiaozhi_data.server_state==SERVER_STATE_IDLE){
            //如果SR模块检测到用户说话，且服务器是空闲状态，就发送一个开始监听的命令给服务器
            xiaozhi_websocket_client_send_start_listen();

            //修改服务器状态为监听中
            xiaozhi_data.server_state = SERVER_STATE_LISTENING;

            ESP_LOGE(TAG, "服务器开始监听");
        }
    }

    //用户说话完毕，发送一个结束监听的命令给服务器
    if(xiaozhi_data.current_vad_state == VAD_SILENCE){
        //小智没有说话，用户也没有说话，就发送一个结束监听的命令给服务器
        if(xiaozhi_data.server_state != SERVER_STATE_SPEAKING){
            //取消监听指令，不让服务器监听用户音频数据
            xiaozhi_websocket_client_send_stop_listen();
            //修改服务器状态为空空闲状态
            xiaozhi_data.server_state = SERVER_STATE_IDLE;

            ESP_LOGE(TAG, "服务器结束监听");
        }
    }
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

//拿到环形缓冲区里编码完成的opus数据，发送给服务器
void test(void *params){
    while(1){
        //编码器与ws缓冲区内部已经压缩opus数据提取出来
        size_t len=0;
        void *data = xRingbufferReceive(xiaozhi_data.encoder_to_ws_ringbuf_handle,&len,portMAX_DELAY);
        if(data!=NULL){

            //如果服务器状态为listen->用户说话的，而且服务器处于监听状态，就发送音频数据给服务器
            xiaozhi_websocket_client_send_audio_data((char *)data,len);
            //释放缓冲区已经压缩的音频数据
            vRingbufferReturnItem(xiaozhi_data.encoder_to_ws_ringbuf_handle,data);
        }

    }
}


// 处理服务器返回的文本内容
void xiaozhi_process_text(char *text, int len)
{

    // 解析服务器返回的文本消息内容
    cJSON *root = cJSON_Parse(text);
    char *type = cJSON_GetObjectItem(root, "type")->valuestring;
    // 底下这行语句,确保服务器确实回复Hello消息!
    if (strcmp(type, "hello") == 0)
    {
        // 客户端确实接收到服务器返回Hello消息
        xEventGroupSetBits(xiaozhi_data.xiaozhi_event_group_handle, HELLO_BIT);
    }

    // 解析小智对话内容中表情
    if (strcmp(type, "llm") == 0)
    {

        char *emmotion = cJSON_GetObjectItem(root, "emotion")->valuestring;
        // LCD液晶显示屏更新表情
        xiaozhi_lvgl_update_face(emmotion);
    }

    // 解析小智对话内容
    if (strcmp(type, "tts") == 0)
    {

        char *state = cJSON_GetObjectItem(root, "state")->valuestring;
        // 处理LCD底部对话内容
        if (strcmp(state, "sentence_start") == 0)
        {
            // 提取小智对话内容
            char *text = cJSON_GetObjectItem(root, "text")->valuestring;
            // LCD液晶显示屏更新文本内容
            xiaozhi_lvgl_update_dialogue(text);
        }

        // 小智开始对话.开始说话
        if (strcmp(state, "start") == 0)
        {

            xiaozhi_lvgl_update_title("说话中.......");
            // 标记服务器状态为说话
            xiaozhi_data.server_state = SERVER_STATE_SPEAKING;
        }

        // 小智说话结束.它闭嘴了
        if (strcmp(state, "stop") == 0)
        {
            xiaozhi_lvgl_update_title("AI小智");
            // 标记服务器状态为空闲
            xiaozhi_data.server_state = SERVER_STATE_IDLE;
        }
    }

    // cJSON使用完毕,释放内存
    cJSON_Delete(root);
}

// 处理服务器返回的音频内容
void xiaozhi_process_audio(char *audio, int len)
{

    // 将小智语音音频数据放置ws_to_decoder缓冲区中让解码器进行解码,播放音频
    xRingbufferSend(xiaozhi_data.ws_to_decoder_ringbuf_handle, audio, len, 1000);
}