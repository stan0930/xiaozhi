#include "xiaozhi_encoder.h"
#include "freertos/idf_additions.h"
#include <string.h>

static const char *TAG = "xiaozhi_encoder";
esp_audio_enc_handle_t opus_encoder = NULL;
// 用于存储原始PCM数据60ms]
uint8_t *pcm_buffer = NULL;
// 用于存储opus数据缓冲区
uint8_t *opus_buffer = NULL;
// 原始PCM数据缓冲区大小1920个字节 压缩后220个字节，后续会赋值esp_opus_enc_get_frame_size(opus_encoder, &pcm_size, &raw_size);
int pcm_size = 0, raw_size = 0;
void encoder_task(void *arg);

// 1.opus编码器初始化
void xiaozhi_opus_encoder_init(void)
{
    // 1.opus编码器相关配置参数
    // 算账:编码器一次需要多少个PCM字节数据: 16000  1000ms
    //                                    960    60    =====音频数据字节:960 * 2 = 1920个字节
    //                                    比特率: 1s ->16000位  1s->2000字节 ->60ms->120个字节
    esp_opus_enc_config_t opus_config = {
        .sample_rate = ESP_AUDIO_SAMPLE_RATE_16K,            // 编码器对应音频采样频率
        .channel = ESP_AUDIO_MONO,                           // 音频单声道
        .bits_per_sample = ESP_AUDIO_BIT16,                  // 音频采样点位深 16bit
        .bitrate = 16000,                                    // 编码器压缩bit率,会影响到输出opus音频数据字节个数 6000-256000
        .frame_duration = ESP_OPUS_ENC_FRAME_DURATION_60_MS, // 编码器每一次进行编码音频时间长度60ms
        .application_mode = ESP_OPUS_ENC_APPLICATION_VOIP,   // 语音识别应用场景
        .complexity = 3,                                     // 编码复杂程度【0-10】,数值越大编码复杂度越大,吃算力!
        .enable_fec = false,                                 // 编码音频数据没有备份
        .enable_dtx = false,                                 // 检测到没人说话时，干脆少发/不发音频包
        .enable_vbr = false,                                 // 编码器bit率固定的,不需要变化
    };

    // 2.开启opus编码器
    esp_opus_enc_open(&opus_config, sizeof(esp_opus_enc_config_t), &opus_encoder);
    // 3.获取opus编码器需要的原始PCM音频数据的字节个数，压缩完成opus音频缓冲区大小
    esp_opus_enc_get_frame_size(opus_encoder, &pcm_size, &raw_size);

    // 打印编码器需要的原始PCM音频数据的字节个数，压缩完成opus音频缓冲区大小
    // 1920   220
    ESP_LOGE(TAG, "pcm_size:%d, raw_size:%d", pcm_size, raw_size);

    // 4.开辟空间：用来储存原始PCM音频数据，用来储存压缩后的opus音频数据
    // 这个缓冲区：一次处理1920个字节->60ms语音
    pcm_buffer = heap_caps_malloc(pcm_size, MALLOC_CAP_SPIRAM);
    opus_buffer = heap_caps_malloc(raw_size, MALLOC_CAP_SPIRAM);

    // 5.创建一个freertos任务，持续音频压缩处理
    xTaskCreatePinnedToCoreWithCaps(encoder_task, "encoder_task", 32 * 1024, NULL, 5, NULL, 1, MALLOC_CAP_SPIRAM);
}

// 编码器任务回调
void encoder_task(void *arg)
{
    // 原始PCM数据
    esp_audio_enc_in_frame_t in_frame = {
        .buffer = pcm_buffer, // 用于存储原始数据PCM缓冲区，1920->存储60ms
        .len = pcm_size,      // 编码pcm数据字节个数
    };
    // 用于存储opus数据缓冲区
    esp_audio_enc_out_frame_t opus_frame = {
        .buffer = opus_buffer, // 压缩数据，放到整个来纳许空间220字节空间
        .len = raw_size,       // 缓冲区的大小
    };
    while (1)
    {
        // 环形缓冲区提取出1920原始音频数据PCM,进行压缩opus120!
        // 1.句柄 2.提取出来实际音频数据字节个数 3.超时的时间 4.期望提取字节个数
        // 提取出来实际字节个数
        size_t rec_len = 0;
        // 提取出来期望字节个数
        size_t hope_size = pcm_size;

        uint8_t *ptr_flag = pcm_buffer;
        while (hope_size > 0)
        {
            // data:每一次提取出来的部分数据
            void *pcm_data = xRingbufferReceiveUpTo(xiaozhi_data.sr_to_encoder_ringbuf_handle,
                                                    &rec_len, portMAX_DELAY, hope_size);

            memcpy(ptr_flag, pcm_data, rec_len);
            ptr_flag += rec_len;
            // 每一次都在修改期望获取数据字节个数,只要不归零,说明1920不够,继续提取!
            hope_size -= rec_len;
            // 环形缓冲区释放获取这部分数据
            vRingbufferReturnItem(xiaozhi_data.sr_to_encoder_ringbuf_handle, pcm_data);
        }

        // 能获取到完整60ms音频数据:1920

        // opus编码器只要有原始PCM,持续进行压缩编码
        esp_opus_enc_process(opus_encoder, &in_frame, &opus_frame);

        ESP_LOGI(TAG, "缓冲区大小:%" PRIu32 ",实际压缩出来opus大小:%" PRIu32,opus_frame.len, opus_frame.encoded_bytes);
        
        // 5.将压缩后的opus音频数据放置到环形缓冲区中
        //1.环形缓冲区句柄 2.opus数据 3.实际压缩完成opus音频数据字节个数 4.超时时间
        xRingbufferSend(xiaozhi_data.encoder_to_ws_ringbuf_handle, opus_frame.buffer,opus_frame.encoded_bytes, portMAX_DELAY);
    }
}
