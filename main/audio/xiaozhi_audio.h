#ifndef XIAOZHI_AUDIO_H
#define XIAOZHI_AUDIO_H

#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"
#include "esp_codec_dev.h"



//1.初始化音频编解码器
void xiaozhi_audio_init(void);

//2.录制音频
void xiaozhi_audio_record(uint8_t * buf,int len);
//3.播放音频
void xiaozhi_audio_play(uint8_t * buf,int len);
#endif