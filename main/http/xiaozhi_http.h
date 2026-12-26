#ifndef XIAOZHI_HTTP_H
#define XIAOZHI_HTTP_H
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_tls.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "esp_random.h"
#include "cJSON.h"
#include "xiaozhi_lvgl.h"


//1.初始化方法[发送http请求，获取激活码信息等]
void xiaozhi_http_init(void);

#endif