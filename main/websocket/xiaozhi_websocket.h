#ifndef XIAOZHI_WEBSOCKET_H
#define XIAOZHI_WEBSOCKET_H
#include "esp_websocket_client.h"
#include "xiaozhi_data.h"
#include "esp_crt_bundle.h"
#include "esp_log.h"

#define CONNECT_SUCCESS (1<<0)
#define HELLO_BIT (1 << 1)

// 1.websocket初始化
void xiaozhi_websocket_client_init();

// 2.websocket客户端发送文本消息:Hello
void xiaozhi_websocket_client_send_hello(void);

// 3.websocket客户端接收到服务器回复Hello消息以后,发送唤醒词消息
void xiaozhi_websocket_client_send_wakeup(void);

// 4.与服务器端建立连接,并且首次对话!!!!!!
void xiaozhi_websocket_client_connect(void);

#endif