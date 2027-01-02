#include "xiaozhi_websocket.h"
esp_websocket_client_handle_t websocket_client;
static const char *TAG = "websocket";

extern char mac_str[18];
extern char uuid_str[37];

// websocket通信请求头携带四个参数
static void xiaozhi_websocket_client_SetHeader(void);

// 客户端发送文本方法封装
static void xiaozhi_websocket_client_SendText(const char *text, int len);

static void xiaozhi_websocket_client_SendText(const char *text, int len)
{
    esp_websocket_client_send_text(websocket_client, text, len, 1000);
}

static void log_error_if_nonzero(const char *message, int error_code)
{
    if (error_code != 0) {
        ESP_LOGE(TAG, "Last error %s: 0x%x", message, error_code);
    }
}

static void websocket_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_websocket_event_data_t *data = (esp_websocket_event_data_t *)event_data;
    switch (event_id) {
        //ws客户端与服务器发送连接请求
    case WEBSOCKET_EVENT_BEGIN:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_BEGIN");
        break;
#if WS_TRANSPORT_HEADER_CALLBACK_SUPPORT
    case WEBSOCKET_EVENT_HEADER_RECEIVED:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_HEADER_RECEIVED: %.*s", data->data_len, data->data_ptr);
        break;
#endif
    case WEBSOCKET_EVENT_CONNECTED:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_CONNECTED");
        xEventGroupSetBits(xiaozhi_data.xiaozhi_event_group_handle,CONNECT_SUCCESS);
        break;
    //ws客户端与服务端断开连接之前会执行这里
    case WEBSOCKET_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_DISCONNECTED");
        log_error_if_nonzero("HTTP status code",  data->error_handle.esp_ws_handshake_status_code);
        if (data->error_handle.error_type == WEBSOCKET_ERROR_TYPE_TCP_TRANSPORT) {
            log_error_if_nonzero("reported from esp-tls", data->error_handle.esp_tls_last_esp_err);
            log_error_if_nonzero("reported from tls stack", data->error_handle.esp_tls_stack_err);
            log_error_if_nonzero("captured as transport's socket errno",  data->error_handle.esp_transport_sock_errno);
        }
        break;
        //ws客户端接收到服务器端返回数据
    case WEBSOCKET_EVENT_DATA:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_DATA");
        // 将来虾哥服务器返回内容:文本、语音(二进制数据),进行区分处理!
        // 可以通过op_code码进行区分
        // 文本消息
        if (data->op_code == 1)
        {
            if (xiaozhi_data.text_msg_callBack != NULL)
            {

                xiaozhi_data.text_msg_callBack(data->data_ptr, data->data_len);
            }
        }

        // 音频数据
        if (data->op_code == 2)
        {
            if (xiaozhi_data.audio_msg_callBack != NULL)
            {
                xiaozhi_data.audio_msg_callBack(data->data_ptr, data->data_len);
            }
        }
        break;


    //客户端与服务端通信错误时会执行这里
    case WEBSOCKET_EVENT_ERROR:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_ERROR");
        log_error_if_nonzero("HTTP status code",  data->error_handle.esp_ws_handshake_status_code);
        if (data->error_handle.error_type == WEBSOCKET_ERROR_TYPE_TCP_TRANSPORT) {
            log_error_if_nonzero("reported from esp-tls", data->error_handle.esp_tls_last_esp_err);
            log_error_if_nonzero("reported from tls stack", data->error_handle.esp_tls_stack_err);
            log_error_if_nonzero("captured as transport's socket errno",  data->error_handle.esp_transport_sock_errno);
        }
        break;
    //ws客户端与服务器端断开连接时会执行这里
    case WEBSOCKET_EVENT_FINISH:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_FINISH");

        //清除标志
        xiaozhi_data.is_wake_flag = false;
        xiaozhi_data.server_state = SERVER_STATE_IDLE;
        break;
    }
}


void xiaozhi_websocket_client_init(){
    //1.ws客户端相关配置
    esp_websocket_client_config_t websocket_client_config = {};
    //相关参数配置
    websocket_client_config.uri = xiaozhi_data.server_url;
    //通信类型：wss要带证书
    websocket_client_config.transport = WEBSOCKET_TRANSPORT_OVER_SSL;
    //证书
    websocket_client_config.crt_bundle_attach = esp_crt_bundle_attach;
    //重连超时时间设置
    websocket_client_config.reconnect_timeout_ms = 10000;
    websocket_client_config.network_timeout_ms = 10000;
    //2.初始化客户端
    websocket_client = esp_websocket_client_init(&websocket_client_config);
    //3.注册回调
    esp_websocket_register_events(websocket_client,WEBSOCKET_EVENT_ANY,websocket_event_handler,(void *)websocket_client);
    // 请求头携带参数给服务器
    xiaozhi_websocket_client_SetHeader();
   
}

// 请求头携带参数
static void xiaozhi_websocket_client_SetHeader(void)
{

    // Protocol-Version
    esp_websocket_client_append_header(websocket_client, "Protocol-Version", "1");
    // Device-Id
    esp_websocket_client_append_header(websocket_client, "Device-Id", mac_str);
    // Client-Id
    esp_websocket_client_append_header(websocket_client, "Client-Id", uuid_str);
    // Authorization  Bearer 空格 + token

    uint32_t len = strlen("Bearer ") + strlen(xiaozhi_data.server_token) + 1;
    char *ptr = heap_caps_malloc(len, MALLOC_CAP_SPIRAM);
    sprintf(ptr, "Bearer %s", xiaozhi_data.server_token);
    esp_websocket_client_append_header(websocket_client, "Authorization", "Bearer ");


    
}
// 当ws客户端连接上服务器以后,要发送的文本消息Hello
void xiaozhi_websocket_client_send_hello(void)
{
    char *Hello = "{\"type\":\"hello\",\"version\":1,\"features\":{\"mcp\":true,\"glyph_push\":true},\"text_font\":{\"bundle\":\"noto-v1\",\"charset\":\"common\",\"size\":20,\"bpp\":4},\"transport\":\"websocket\",\"audio_params\":{\"format\":\"opus\",\"sample_rate\":16000,\"channels\":1,\"frame_duration\":60}}";
    // 发送文本方法
    xiaozhi_websocket_client_SendText(Hello, strlen(Hello));
}

// 唤醒词消息文本
void xiaozhi_websocket_client_send_wakeup(void)
{
    char *wakeup = "{\"session_id\":\"xxx\",\"type\":\"listen\",\"state\":\"detect\",\"text\":\"你好,小智\"}";
    // 发送文本
    xiaozhi_websocket_client_SendText(wakeup, strlen(wakeup));
}



//与服务器端建立连接,并且首次对话!!!!!!
void xiaozhi_websocket_client_connect(void)
{

    // 4.ws客户端向服务端发送请求,准备开始建立连接----------正常来说,应该SR检测到唤醒词,在准备与服务器建立进行通信!!!!!!!
    esp_websocket_client_start(websocket_client);

    // 等待连接成功以后,再发生Hello消息
    xEventGroupWaitBits(xiaozhi_data.xiaozhi_event_group_handle, CONNECT_SUCCESS, pdTRUE, pdFALSE, portMAX_DELAY);

    // 5.发送Hello消息
    xiaozhi_websocket_client_send_hello();

    // 等待服务器返回Hello消息,双方确认建立连接,再发唤醒词消息【第一次对话】
    xEventGroupWaitBits(xiaozhi_data.xiaozhi_event_group_handle, HELLO_BIT, pdTRUE, pdFALSE, portMAX_DELAY);

    // 6.发送唤醒词进行第一次对话
    xiaozhi_websocket_client_send_wakeup();
}


//ws客户端给小智发送开始监听命令
void xiaozhi_websocket_client_send_start_listen(void){
    char * listen = "{\"session_id\":\"xxx\",\"type\":\"listen\",\"state\":\"start\",\"mode\":\"manual\"}";
    xiaozhi_websocket_client_SendText(listen, strlen(listen));
}


//ws客户端给小智发送停止监听命令
void xiaozhi_websocket_client_send_stop_listen(void){
    char * stop = "{\"session_id\":\"xxx\",\"type\":\"listen\",\"state\":\"stop\",\"mode\":\"manual\"}";
    xiaozhi_websocket_client_SendText(stop, strlen(stop));
}

//发送音频的方法
void xiaozhi_websocket_client_send_audio_data(char *data,int len){
    //发送音频数据方法
    esp_websocket_client_send_bin(websocket_client,data,len,2000);
}

//ws客户端给小智发送终止命令，服务器不在给客户端发送文本，音频立即终止
void xiaozhi_websocket_client_send_stop(void){
    char * abort = "{\"session_id\":\"xxx\",\"type\":\"abort\",\"reason\":\"wake_word_detected\"}";
    xiaozhi_websocket_client_SendText(abort, strlen(abort));
}