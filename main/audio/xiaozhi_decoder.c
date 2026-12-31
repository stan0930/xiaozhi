#include "xiaozhi_decoder.h"
esp_audio_dec_handle_t decoder = NULL;

void decoder_task(void *params);

void xiaozhi_opus_decoder_init(void){
    //1.opus解码器相关参数配置
    esp_opus_dec_cfg_t opus_cfg = {
        .sample_rate = 16000,//音频采样率
        .channel = 1,
        .frame_duration = ESP_OPUS_DEC_FRAME_DURATION_60_MS,//解码音频长度数据帧60ms
        .self_delimited = false,//是否自定义数据帧边界
        .enable_plc = true, //丢包补偿
    };
    //2.开启opus解码器
    esp_opus_dec_open(&opus_cfg,sizeof(esp_opus_dec_cfg_t),&decoder);

    //3.开启解码任务
    xTaskCreatePinnedToCoreWithCaps(decoder_task,"decoder_task",32*1024,NULL,5,NULL,1,MALLOC_CAP_SPIRAM);

}

void decoder_task(void *params){
    esp_audio_dec_in_raw_t opus_frame = {
        .buffer = NULL, //指针，指向的就是需要解码的opus数据，目前没有，将来从缓冲区提取
        .len = 0,       //用于存储，需要解码的opus音频数据长度字节个数
                        //consumed已经解码完成的长度字节个数
    };
    //结构体变量，用于存储输出pcm数据
    esp_audio_dec_out_frame_t pcm_frame={
        .buffer = heap_caps_malloc(10 * 1024, MALLOC_CAP_SPIRAM),  //开辟空间用于存储解码出来PCM数据
        .len = 10*1024,       //用于存储，解码后的pcm数据长度字节个数
    };
    while(1){// 外层循环：不断接收新的Opus音频包
        //提取缓冲区中要解码的opus数据
        void *data = xRingbufferReceive(xiaozhi_data.ws_to_decoder_ringbuf_handle,&opus_frame.len,portMAX_DELAY);
        opus_frame.buffer = data;
        esp_audio_dec_info_t aud_info;//解码信息结构体，用于存储解码信息

        //解码不是一次性完成，
        while(opus_frame.len > 0){// 内层循环：处理完当前音频包
            //opus开始解码
            esp_opus_dec_decode(decoder,&opus_frame,&pcm_frame,&aud_info);
            //解完码的部分播放
            xiaozhi_audio_play(pcm_frame.buffer,pcm_frame.decoded_size);

            //上面的这个函数每执行一次，会解码opus部分数据，需要解码opus数据长度需要更新
            opus_frame.len -= opus_frame.consumed;//已经解码完成的长度字节个数，需要解码opus数据长度字节个数减去已经解码完成的长度字节个数，就是需要解码的opus数据长度字节个数
            opus_frame.buffer += opus_frame.consumed;//已经解码完成的长度字节个数，需要解码opus数据长度字节个数减去已经解码完成的长度字节个数，就是需要解码的opus数据长度字节个数
        }
        //环形缓冲区数据用完，释放
        vRingbufferReturnItem(xiaozhi_data.ws_to_decoder_ringbuf_handle,data);
    }
}