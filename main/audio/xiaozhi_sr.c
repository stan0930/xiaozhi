#include "xiaozhi_sr.h"

static const char *TAG = "xiaozhi_sr";

//声学前端句柄
static esp_afe_sr_iface_t *afe_handle = NULL;
esp_afe_sr_data_t *afe_data;

//喂数据任务回调函数
void feed_task(void *params);
//语音检测任务回调函数
void detect_task(void *params);


//SR框架是esp32提供的专门进行本地语音识别组件
//SR->AFE声学前端：检测唤醒词[wakenet算法1-10] vad->语音活动检测
void xiaozhi_sr_init(void){
    //1.初始化录音，播放声音组件
    xiaozhi_audio_init();


    // 1.SR框架(语音识别),语音识别模型初始化->唤醒词检测
    //需要本地flash空间存算法
    srmodel_list_t *model = esp_srmodel_init("model");

    // 2.SR框架当中比较重要一部分:AFE声学前端算法,可以检测唤醒词,检测语音状态变化!  说话还是没说话
    // 1.M,代表SR框架语音识别源,来自于单个麦克风  2.语音唤醒词检测模型算法  3.AFE声学前端使用场景【语音识别场景】  4.性能选择
    afe_config_t *afe_config = afe_config_init("M", model, AFE_TYPE_FD , AFE_MODE_HIGH_PERF);

    // 为了优化AFE声学前端语音识别精准度!!!!
    // 关闭一些硬件上本来就不支持的功能 免得出现反效果
    afe_config->aec_init = false; // 禁用回声消除
    afe_config->se_init = false;  // 禁用人声增强
    afe_config->ns_init = false;  // 禁用噪声消除
    afe_config->wakenet_init = true;

    // 提升了唤醒的灵敏度
    afe_config->wakenet_mode = DET_MODE_90;
    //语音活动检测灵敏度
    afe_config->vad_mode = VAD_MODE_4;

    afe_config->afe_ringbuf_size = 4 * 1024;

    // 更多的内存分配到外部的sram里去
    afe_config->memory_alloc_mode = AFE_MEMORY_ALLOC_MORE_PSRAM;

    // 3.获取AFE声学前端句柄
    afe_handle = esp_afe_handle_from_config(afe_config);

    //4.声学前端处理相关数据需要指针
    afe_data = afe_handle->create_from_config(afe_config);

    //5.声学前端对应配置释放掉!
    afe_config_free(afe_config);

    //6.创建AFE声学前端喂数据的任务：后续处理音频数据相关任务挂在内核1
    xTaskCreatePinnedToCoreWithCaps(feed_task,"feed_task",32*1024,NULL,5,NULL,1,MALLOC_CAP_SPIRAM);
    
    //7.检测结果任务
    xTaskCreatePinnedToCoreWithCaps(detect_task,"detect_task",32*1024,NULL,5,NULL,1,MALLOC_CAP_SPIRAM);
}

// 给AFE喂音频数据任务
void feed_task(void *params){
    //获取到每一次给SR喂数据的采样点的个数!每次512采样点，每一次采样点位深16 ->1024->1k
    int audio_chunksize = afe_handle->get_feed_chunksize(afe_data);
    //想获取到使用几个声道喂数据！
    int nch = afe_handle->get_feed_channel_num(afe_data);
    //准备缓冲区：1k，用于存储
    int16_t *i2s_buff = heap_caps_malloc(nch * audio_chunksize * sizeof(int16_t), MALLOC_CAP_SPIRAM);

    // 1.从I2S读取音频数据
    while (1)
    {
        //获取录制声音，喂给AFE
        xiaozhi_audio_record((uint8_t *)i2s_buff, audio_chunksize * nch*sizeof(int16_t));

        //通过声学前端句柄喂数据
        afe_handle->feed(afe_data,i2s_buff);
    }

}

//语音识别结果
void detect_task(void *params){
    while(1){
        //获取到识别结果
        afe_fetch_result_t *result = afe_handle->fetch(afe_data);
        //wakeup_state:唤醒词检测状态  0:未检测到  1:检测到  2:检测到但是唤醒词不在模型中
        //vad_state:语音活动检测状态  0:静音  1:说话
        if(result->wakeup_state==WAKENET_DETECTED){
            ESP_LOGW(TAG, "检测到唤醒词======================================");
        }
        if(result->vad_state==VAD_SPEECH){
            ESP_LOGW(TAG, "检测到语音活动======================================");
        }else{
            ESP_LOGW(TAG, "检测到静音======================================");
        }
    }
}