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

// websocket客户端发送文本消息:Hello
void xiaozhi_websocket_client_send_hello(void);

// 2.websocket客户端接收到服务器回复Hello消息以后,发送唤醒词消息
void xiaozhi_websocket_client_send_wakeup(void);

// 3.与服务器端建立连接,并且首次对话!!!!!!
void xiaozhi_websocket_client_connect(void);

// 4.给服务器发送文本消息，开始监听命令
void xiaozhi_websocket_client_send_start_listen(void);

// 5.给服务器发送文本消息，停止监听命令
void xiaozhi_websocket_client_send_stop_listen(void);

//6.给服务器发送音频数据的方法
void xiaozhi_websocket_client_send_audio_data(char *data,int len);

//7.给服务器发送终止命令，服务器不在给客户端发送文本，音频立即终止
void xiaozhi_websocket_client_send_stop(void);

#endif