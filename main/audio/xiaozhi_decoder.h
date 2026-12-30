#ifndef XIAOZHI_DECODER_H
#define XIAOZHI_DECODER_H
#include "esp_opus_dec.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/idf_additions.h"
#include "xiaozhi_data.h"
#include "xiaozhi_audio.h"
//1.opus解码器初始化
void xiaozhi_opus_decoder_init(void);

#endif