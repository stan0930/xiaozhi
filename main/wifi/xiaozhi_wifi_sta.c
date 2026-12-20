#include "xiaozhi_wifi_sta.h"


//事件标志组的句柄
static EventGroupHandle_t s_wifi_event_group;
static const char *TAG = "wifi station";
static int s_retry_num = 0;


//wifi事件回调
static void event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data)
{   
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        //wifi连接热点
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        //尝试重连热点：连接五次热点【路由器】
        if (s_retry_num < EXAMPLE_ESP_MAXIMUM_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "retry to connect to the AP");
        } else {
            //五次没有连上
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
        }
        ESP_LOGI(TAG,"connect to the AP fail");
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        //获取ip地址成功，真的联网成功
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

void wifi_init_sta(void)
{


    //1.事件标志组：用于任务间通信
    s_wifi_event_group = xEventGroupCreate();
    //2.tcp/ip栈初始化
    //tcp:底层传输层，可靠传输
    esp_netif_init();
    //创建事件循环，本质：底层创建freertos任务，实际检测，wifi连接到AP热点，当前设备是否获取ip，断开连接
    esp_event_loop_create_default();





    //3.创建默认的wifi接口
    esp_netif_create_default_wifi_sta();
    //4.初始化wifi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);
    //5.wifi注册事件处理函数
    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    //wifi事件
    esp_event_handler_instance_register(WIFI_EVENT,
                                        ESP_EVENT_ANY_ID,
                                        &event_handler,
                                        NULL,
                                        &instance_any_id);
    //ip事件
    esp_event_handler_instance_register(IP_EVENT,
                                        IP_EVENT_STA_GOT_IP,
                                        &event_handler,
                                        NULL,
                                        &instance_got_ip);

    //wifi的sta模式，连接热点相关配置
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = EXAMPLE_ESP_WIFI_SSID,//连接的路由器的名字
            .password = EXAMPLE_ESP_WIFI_PASS,//连接路由器的密码
            .threshold.authmode = ESP_WIFI_SCAN_AUTH_MODE_THRESHOLD,//认证模式
            .sae_pwe_h2e = ESP_WIFI_SAE_MODE,//sae模式
            .sae_h2e_identifier = EXAMPLE_H2E_IDENTIFIER,//sae标识符
        },
    };

    //设置wifi的station模式
    esp_wifi_set_mode(WIFI_MODE_STA);
    //wifista站点连接的热带你的信息参数
    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    //启动wifi
    esp_wifi_start();

    ESP_LOGI(TAG, "wifi_init_sta finished.");

    //事件标志组，等待esp32是否连接ap热点
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
            WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
            pdFALSE,
            pdFALSE,
            portMAX_DELAY);


    //判断是否连接成功
    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGE(TAG, "connected to ap SSID:%s password:%s",
                 EXAMPLE_ESP_WIFI_SSID, EXAMPLE_ESP_WIFI_PASS);
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGE(TAG, "Failed to connect to SSID:%s, password:%s",
                 EXAMPLE_ESP_WIFI_SSID, EXAMPLE_ESP_WIFI_PASS);
    } else {
        ESP_LOGE(TAG, "UNEXPECTED EVENT");
    }
}

void xiaozhi_wifi_sta_init(void)
{
    //1.初始化falsh->nvs分区【断电数据不丢】
    esp_err_t ret = nvs_flash_init();
    //2.初始化失败
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      nvs_flash_erase();
      //3.擦除然后重新初始化
      ret = nvs_flash_init();
    } 

    //为什么要初始化nvs分区：持久化存储wifi配置、ip地址等信息


    //初始化wifi，并设置为station模式
    wifi_init_sta();
}
