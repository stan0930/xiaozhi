#include "xiaozhi_http.h"
#include "esp_log.h"

static const char *TAG = "xiaozhi_http";
//用于存储mac地址
uint8_t mac[6];
char mac_str[18];
//用于存储uuid字符串
char uuid_str[37];
//http客户端请求头携带的参数给服务器
static void xiaozhi_http_setHeader(esp_http_client_handle_t client);
//http客户端请求体携带的参数给服务器
static void xiaozhi_http_setBody(esp_http_client_handle_t client);
//用于json数据解析
static void xiaozhi_http_JSONParse(char * json_str);

//用于判断智能体是否激活的任务回调
void xiaozhi_http_task(void *pvParameters);

//用于生成服务器端需要的uuid字符串
int esp_uuid_v4_generate(char *out_buf)
{
    if (out_buf == NULL) {
        return -1;
    }

    uint8_t uuid[16];
    esp_fill_random(uuid, sizeof(uuid));  // 填充 16 字节随机数据

    uuid[6] = (uuid[6] & 0x0F) | 0x40;    // 版本位置为 4（UUID v4）
    uuid[8] = (uuid[8] & 0x3F) | 0x80;    // 变体位置为 RFC 4122 变体

    snprintf(out_buf, 37,
             "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
             uuid[0],  uuid[1],  uuid[2],  uuid[3],
             uuid[4],  uuid[5],  uuid[6],  uuid[7],
             uuid[8],  uuid[9],  uuid[10], uuid[11],
             uuid[12], uuid[13], uuid[14], uuid[15]);

    return 0;
}

esp_err_t  _http_event_handler(esp_http_client_event_t *evt){  
    //指针用途本质想存储服务器返回数据
    static char *output_buffer = NULL;  // 将来发送http请求，服务器返回的响应数据会存储在这个缓冲区中
    static int output_len = 0;       //用于存储服务器返回的数据的长度
    switch(evt->event_id) {
        //请求失败
        case HTTP_EVENT_ERROR:
            ESP_LOGI(TAG, "HTTP_EVENT_ERROR");
            break;
        //请求成功
        case HTTP_EVENT_ON_CONNECTED:
            ESP_LOGI(TAG, "当前HTTP客户端连接上虾哥的服务器");
            break;
        //HTTP客户端发送请求时候，请求头携带的参数
        case HTTP_EVENT_HEADER_SENT:
            ESP_LOGI(TAG, "HTTP_EVENT_HEADER_SENT");
            break;
        //HTTP客户端收到服务器返回的响应头
        case HTTP_EVENT_ON_HEADER:
            ESP_LOGI(TAG, "当前HTTP客户端收到服务器返回的响应头, key=%s, value=%s", evt->header_key, evt->header_value);
            //服务器响应头包含当前这次请求响应的数据长度，给缓冲区开辟空间
            if(strcmp(evt->header_key, "Content-Length") == 0){
                //evt->header_value 不是数字，是字符串，需要转换为整数
                output_buffer = (char *) heap_caps_malloc(atoi(evt->header_value)+1,MALLOC_CAP_SPIRAM);
                if(output_buffer == NULL){
                    ESP_LOGI(TAG, "HTTP_EVENT_ON_HEADER 内存分配失败");
                    break;
                }
            }
            break;
        //HTTP客户端收到服务器返回的响应体
        case HTTP_EVENT_ON_DATA:
            ESP_LOGI(TAG, "当前HTTP客户端收到服务器返回的响应体数据data=%s, len=%d", (char *)evt->data, evt->data_len);
            //服务器响应实时数据返回，缓冲区有611空间，可以存储服务器分两次返回数据，第一次242个第二次368个
            memcpy(output_buffer + output_len,evt->data,evt->data_len);
            //output_len:累加每一次数据返回长度
            output_len += evt->data_len;
            break;
        //HTTP客户端收到服务器返回的响应体结束
        case HTTP_EVENT_ON_FINISH:

            ESP_LOGE(TAG,"%s",output_buffer);
            //解析json数据
            xiaozhi_http_JSONParse(output_buffer);

            if (output_buffer != NULL) {
                //释放内存
                heap_caps_free(output_buffer);
                output_buffer = NULL;
            }
            output_len = 0;
            break;
        //HTTP客户端与服务器断开连接
        case HTTP_EVENT_DISCONNECTED:
            ESP_LOGI(TAG, "HTTP_EVENT_DISCONNECTED");
            int mbedtls_err = 0;
            esp_err_t err = esp_tls_get_and_clear_last_error((esp_tls_error_handle_t)evt->data, &mbedtls_err, NULL);
            if (err != 0) {
                ESP_LOGI(TAG, "Last esp error code: 0x%x", err);
                ESP_LOGI(TAG, "Last mbedtls failure: 0x%x", mbedtls_err);
            }
            if (output_buffer != NULL) {
                free(output_buffer);
                output_buffer = NULL;
            }
            output_len = 0;
            break;
        //HTTP客户端重定向的时候会执行这里    
        case HTTP_EVENT_REDIRECT:
            ESP_LOGI(TAG, "HTTP_EVENT_REDIRECT");
            esp_http_client_set_header(evt->client, "From", "user@example.com");
            esp_http_client_set_header(evt->client, "Accept", "text/html");
            esp_http_client_set_redirection(evt->client);
            break;
    }
    return ESP_OK;
    }


void xiaozhi_http_init(void){
    //1.获取激活区请求-post
    //请求方式：如果没有设置 默认是GET
    esp_http_client_config_t config1 = {
        .host = "api.tenclass.net",//服务器地址,到域名尾缀结束
        .path = "/xiaozhi/ota/",//请求激活码的后缀路径
        .transport_type = HTTP_TRANSPORT_OVER_SSL, //HTTPS需要配置证书
        .crt_bundle_attach = esp_crt_bundle_attach, //使用乐鑫默认的证书库
        .method = HTTP_METHOD_POST, //请求方法, 不设置 默认是GET
        .event_handler = _http_event_handler, //设置事件处理函数
    };

    //2.初始化http客户端
    esp_http_client_handle_t http_client1 = esp_http_client_init(&config1);

    //在发送请求之前：请求头+请求体携带参数
    xiaozhi_http_setHeader(http_client1); 
    xiaozhi_http_setBody(http_client1);

    //3.发送HTTP请求[POST]
    esp_err_t err = esp_http_client_perform(http_client1);

    if(err == ESP_OK){
        ESP_LOGE(TAG,"OK");
    }else{
        ESP_LOGE(TAG,"Failed");
    }
}

//请求体携带参数
static void xiaozhi_http_setHeader(esp_http_client_handle_t client){
    // 设置请求体为JSON格式
    esp_http_client_set_header(client, "Content-Type", "application/json");
    //获取设备的mac地址
    esp_wifi_get_mac(ESP_IF_WIFI_STA, mac);
    //转换为字符串：16进制中间冒号隔开
    sprintf(mac_str, "%02x:%02x:%02x:%02x:%02x:%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    esp_http_client_set_header(client, "Device-Id", mac_str);

    //携带的uuid参数
    esp_uuid_v4_generate(uuid_str);
    esp_http_client_set_header(client, "Client-Id", uuid_str);
}

static void xiaozhi_http_setBody(esp_http_client_handle_t client){

static char body[512];

    snprintf(body, sizeof(body),
        "{"
        "\"version\":2,"
        "\"language\":\"zh-CN\","
        "\"flash_size\":8388608,"
        "\"minimum_free_heap_size\":\"65536\","
        "\"mac_address\":\"%s\","
        "\"uuid\":\"%s\","
        "\"chip_model_name\":\"esp32s3\""
        "}",
        mac_str, uuid_str);

    //请求体携带参数
    esp_http_client_set_post_field(client, body, strlen(body));
}


/*
{
	"server_time": {
		"timestamp": 1798195099849,
		"timezone_offset": 480
	},
	"firmware": {
		"version": "1.1.0",
		"url": ""
	},
	"mqtt": {
		"endpoint": "api.tenclass.net",
		"client_id": "GID_test@@@90_70_69_1d_74_68@@@af4bcc71-378b-4fc6-bec6-7cd3e34a43f2",
		"username": "eyJpcCI6IjExMy4xMDUuMTA3LjEyNiIsImMiOjB9",
		"password": "GBkV46HVkKbtzWJ5fosNEIjtO+OCe785bD/I1KzYd38=",
		"publish_topic": "device-server",
		"subscribe_topic": "null"
	},
	"websocket": {
		"url": "wss://api.tenclass.net/xiaozhi/v1/",
		"token": "90ee4315-5bfa-487a-a45d-23ad3709f90b"
	},
	"activation": {
		"code": "463183",
		"message": "xiaozhi.me\n463183",
		"challenge": "a17f1439-1b60-4717-9838-db84144751ff"
	}
}
*/
static void xiaozhi_http_JSONParse(char * json_str){
    ESP_LOGI(TAG, "json_str=%s", json_str);

    //将JSON形式字符串转换为结构体
    cJSON *root = cJSON_Parse(json_str);
    //提取激活码字段
    cJSON *activation = cJSON_GetObjectItem(root, "activation");
    cJSON *websocket = cJSON_GetObjectItem(root, "websocket");

    if(activation != NULL){
        char *code = cJSON_GetObjectItem(activation, "code")->valuestring;
        char info[100];
        sprintf(info, "请前往https://xiaozhi.me/,激活码：%s", code);
        ESP_LOGI(TAG, "%s", info);
        xiaozhi_lvgl_update_title(info);
        xiaozhi_lvgl_update_face("confident");
    }

    if(websocket != NULL){
        char *url = cJSON_GetObjectItem(websocket, "url")->valuestring;
        char *token = cJSON_GetObjectItem(websocket, "token")->valuestring;
        ESP_LOGI(TAG, "url=%s, token=%s", url, token);
        //将服务器地址 + token 保存到结构体中
        xiaozhi_data.server_url = url;
        xiaozhi_data.server_token = token;
    }

    //2.判断用户是否激活成功，我们一直向服务器发起post请求查看是否激活
    //轮询发送post请求                                         栈大小：1024字节
    xTaskCreatePinnedToCoreWithCaps(xiaozhi_http_task,"task1",8192,NULL,5,NULL,0,MALLOC_CAP_SPIRAM);


}

void xiaozhi_http_task(void *pvParameters){
    //1.获取激活区请求-post
    //请求方式：如果没有设置 默认是GET
    esp_http_client_config_t config2 = {
        .host = "api.tenclass.net",//服务器地址,到域名尾缀结束
        .path = "/xiaozhi/ota/activate",//请求激活码的后缀路径
        .transport_type = HTTP_TRANSPORT_OVER_SSL, //HTTPS需要配置证书
        .crt_bundle_attach = esp_crt_bundle_attach, //使用乐鑫默认的证书库
        .method = HTTP_METHOD_POST, //请求方法, 不设置 默认是GET
    };

    //2.初始化http客户端
    esp_http_client_handle_t http_client2 = esp_http_client_init(&config2);

    //3.判断设备是否激活成功 请求头+请求体携带参数
    xiaozhi_http_setHeader(http_client2); 
    xiaozhi_http_setBody(http_client2);

    //轮询发送post请求
    while(1){
        //3.发送HTTP请求[POST]
        esp_err_t err = esp_http_client_perform(http_client2);

        if(err==ESP_OK){
            //获取状态码
            int status_code = esp_http_client_get_status_code(http_client2);
            ESP_LOGE(TAG,"status_code=%d",status_code);
            //状态：200 表示激活 202激活失败
            if(status_code==200){
                //更新标题，标题，对话内容
                xiaozhi_lvgl_update_title("AI小智");
                xiaozhi_lvgl_update_face("happy");
                xiaozhi_lvgl_update_dialogue("你好啊，我是小智啊，你有什么想跟我聊的吗？");

                //删除任务
                vTaskDelete(NULL);
            }
        }else{
            ESP_LOGE(TAG,"Failed");
        }

        vTaskDelay(1000);

    }
}