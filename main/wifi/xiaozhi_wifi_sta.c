#include "xiaozhi_wifi_sta.h"


//事件标志组的句柄
static EventGroupHandle_t s_wifi_event_group;
static const char *TAG = "wifi station";
static int s_retry_num = 0;


//wifi事件回调
static void event_handler(void* arg, esp_event_base_t event_base,int32_t event_id, void* event_data)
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

    /*****************************蓝牙配网处理的事件*********************************************** */
    if (event_base == WIFI_PROV_EVENT) {
        switch (event_id) {
            case WIFI_PROV_START:
                ESP_LOGI(TAG, "Provisioning started");
                break;
            case WIFI_PROV_CRED_RECV: {
                wifi_sta_config_t *wifi_sta_cfg = (wifi_sta_config_t *)event_data;
                ESP_LOGI(TAG, "Received Wi-Fi credentials"
                         "\n\tSSID     : %s\n\tPassword : %s",
                         (const char *) wifi_sta_cfg->ssid,
                         (const char *) wifi_sta_cfg->password);
                break;
            }
            case WIFI_PROV_CRED_FAIL: {
                wifi_prov_sta_fail_reason_t *reason = (wifi_prov_sta_fail_reason_t *)event_data;
                ESP_LOGE(TAG, "Provisioning failed!\n\tReason : %s"
                         "\n\tPlease reset to factory and retry provisioning",
                         (*reason == WIFI_PROV_STA_AUTH_ERROR) ?
                         "Wi-Fi station authentication failed" : "Wi-Fi access-point not found");
#ifdef CONFIG_EXAMPLE_RESET_PROV_MGR_ON_FAILURE
                retries++;
                if (retries >= CONFIG_EXAMPLE_PROV_MGR_MAX_RETRY_CNT) {
                    ESP_LOGI(TAG, "Failed to connect with provisioned AP, resetting provisioned credentials");
                    wifi_prov_mgr_reset_sm_state_on_failure();
                    retries = 0;
                }
#endif
                break;
            }
            //配网成功
            case WIFI_PROV_CRED_SUCCESS:

                ESP_LOGI(TAG, "Provisioning successful");
#ifdef CONFIG_EXAMPLE_RESET_PROV_MGR_ON_FAILURE
                retries = 0;
#endif
                break;
            //配网结束
            case WIFI_PROV_END:
                xiaozhi_lvgl_del_qrcode();
                //配网结束，反初始化管理器，配网结束不再需要蓝牙
                    xiaozhi_lvgl_update_title("尚硅谷AI小智");
                    xiaozhi_lvgl_update_face("angry");
                    xiaozhi_lvgl_update_dialogue("你好呀,我是小智,有什么想和我聊的吗?");
                wifi_prov_mgr_deinit();
                break;
            default:
                break;
        }
    }
    else if (event_base == PROTOCOMM_SECURITY_SESSION_EVENT) {
        switch (event_id) {
            case PROTOCOMM_SECURITY_SESSION_SETUP_OK:
                ESP_LOGI(TAG, "Secured session established!");
                break;
            case PROTOCOMM_SECURITY_SESSION_INVALID_SECURITY_PARAMS:
                ESP_LOGE(TAG, "Received invalid security parameters for establishing secure session!");
                break;
            case PROTOCOMM_SECURITY_SESSION_CREDENTIALS_MISMATCH:
                ESP_LOGE(TAG, "Received incorrect username and/or PoP for establishing secure session!");
                break;
            default:
                break;
        }
    }
}

//生成获取蓝牙的名字
static void get_device_service_name(char *service_name, size_t max)
{   
    //获取当前esp32的mac地址
    uint8_t eth_mac[6];
    esp_wifi_get_mac(WIFI_IF_STA, eth_mac);

    const char *ssid_prefix = "Stan_";

    snprintf(service_name, max, "%s%02X%02X%02X",
             ssid_prefix, eth_mac[3], eth_mac[4], eth_mac[5]);
}

//用于生成配网需要的二维码
static void wifi_prov_print_qr(const char *name, const char *username, const char *pop, const char *transport)
{
    if (!name || !transport) {
        ESP_LOGW(TAG, "Cannot generate QR code payload. Data missing.");
        return;
    }
    //生成二维码字符串
    char payload[150] = {0};
    if (pop) {
        snprintf(payload, sizeof(payload),
                 "{\"ver\":\"%s\",\"name\":\"%s\",\"pop\":\"%s\",\"transport\":\"%s\"}",
                 PROV_QR_VERSION, name, pop, transport);
    } else {
        snprintf(payload, sizeof(payload), "{\"ver\":\"%s\",\"name\":\"%s\"" \
                    ",\"transport\":\"%s\"}",
                    PROV_QR_VERSION, name, transport);
    }
    //到这里二维码需要展示的字符串已经生成

    //提示信息顶部
    xiaozhi_lvgl_update_title("请扫描二维码");

    // esp_qrcode_config_t cfg = ESP_QRCODE_CONFIG_DEFAULT();
    // esp_qrcode_generate(&cfg, payload);
    //通过液晶显示屏展示二维码
    xiaozhi_lvgl_show_qrcode(payload);
    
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

    /*****************************新增的蓝牙配网三个事件********************************* */
    esp_event_handler_register(WIFI_PROV_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL);
    esp_event_handler_register(PROTOCOMM_TRANSPORT_BLE_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL);
    esp_event_handler_register(PROTOCOMM_SECURITY_SESSION_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL);
    /*****************************新增的蓝牙配网代码************************************ */
    /**************配网过程********************************************* */
    //配网相关参数设置
    wifi_prov_mgr_config_t config = {
        //配网方式采用蓝牙
        .scheme = wifi_prov_scheme_ble,
        .scheme_event_handler = WIFI_PROV_SCHEME_BLE_EVENT_HANDLER_FREE_BTDM//当蓝牙配网，结束后关闭蓝牙功能
    };
    //初始化蓝牙配网管理器
    wifi_prov_mgr_init(config);
    //判断当前esp32是否已经配网过
    bool provisioned = false;
    wifi_prov_mgr_is_provisioned(&provisioned);

    //如果esp32没有配网过，启动配网服务
    if (!provisioned) {
        char service_name[12];
        //组装蓝牙设备的名字：Stan_XXXXXX 用mac地址的后3位节组成
        get_device_service_name(service_name, sizeof(service_name));
        //设置安全等级为1
        wifi_prov_security_t security = WIFI_PROV_SECURITY_1;
        //下面两个指针：abcd1234
        const char *pop = "abcd1234";
        wifi_prov_security1_params_t *sec_params = pop;
        //两个空指针
        const char *username  = NULL;
        const char *service_key = NULL;
        //设置自定义服务UUID
        uint8_t custom_service_uuid[] = {
            /* LSB <---------------------------------------
             * ---------------------------------------> MSB */
            0xb4, 0xdf, 0x5a, 0x1c, 0x3f, 0x6b, 0xf4, 0xbf,
            0xea, 0x4a, 0x82, 0x03, 0x04, 0x90, 0x1a, 0x02,
        };

        wifi_prov_scheme_ble_set_service_uuid(custom_service_uuid);
        //启动配网服务
        wifi_prov_mgr_start_provisioning(security, (const void *) sec_params, service_name, service_key);
        //打印二维码
        //1.传递字符串：蓝牙名字 2.null 3.adcd1234 4.ble
        wifi_prov_print_qr(service_name, username, pop, PROV_TRANSPORT_BLE);

    } else {
        //如果esp32已经配网过，直接启动wifi station

        //释放掉配网的资源：蓝牙等
        wifi_prov_mgr_deinit();

        //当前esp32指定wifi的sta模式
        esp_wifi_set_mode(WIFI_MODE_STA);
        //连接路由器
        esp_wifi_start();   
        
    }


    ESP_LOGI(TAG, "wifi_init_sta finished.");

    //事件标志组，等待esp32是否连接ap热点
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
            WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
            pdFALSE,
            pdFALSE,
            portMAX_DELAY);


    //判断是否连接成功
    wifi_config_t wifi_cfg = {0};

    if (esp_wifi_get_config(WIFI_IF_STA, &wifi_cfg) == ESP_OK) {
        ESP_LOGI(TAG, "Connected. SSID: %.*s, password: %.*s",
             (int)sizeof(wifi_cfg.sta.ssid), (const char *)wifi_cfg.sta.ssid,
             (int)sizeof(wifi_cfg.sta.password), (const char *)wifi_cfg.sta.password);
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

void xiaozhi_wifi_reset(void){
    //清除掉flash当中已有的路由器信息
    esp_wifi_restore();

    //软复位
    esp_restart();
}