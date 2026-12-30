#ifndef XIAOZHI_ENCODER_H
#define XIAOZHI_ENCODER_H
#include "esp_opus_enc.h"
#include "stdio.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "xiaozhi_data.h"
#include "string.h"
#include <inttypes.h>

//1.opus编码器初始化，将来对于原始的pcm数据进行压缩
void xiaozhi_opus_encoder_init(void);
#endif
