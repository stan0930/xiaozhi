#include "xiaozhi_audio.h"

//编解码器句柄
static esp_codec_dev_handle_t codec_dev;
// I2C0的句柄
static i2c_master_bus_handle_t i2c_bus_handle;
// I2S收发音频数据句柄
static i2s_chan_handle_t tx_handle;
static i2s_chan_handle_t rx_handle;

// 初始化I2C0
static void xiaozhi_i2c_init(void);
// 初始化I2S0
static void xiaozhi_i2s_init(void);

// 1.初始化音频编解码器
void xiaozhi_audio_init(void)
{
    // 第一步
    xiaozhi_i2c_init();
    xiaozhi_i2s_init();

    // 第二步：为编解码器设备实现控制接口、数据接口和 GPIO 接口（使用默认提供的接口实现）
    // 指定数据接口：主控与ES8311通信i2s指明i2s收发句柄
    audio_codec_i2s_cfg_t i2s_cfg = {
        .port = I2S_NUM_0,
        .rx_handle = rx_handle,
        .tx_handle = tx_handle,
    };
    const audio_codec_data_if_t *data_if = audio_codec_new_i2s_data(&i2s_cfg);

    // 指定主控与ES8311发送命令，使用I2C
    audio_codec_i2c_cfg_t i2c_cfg = {
        .addr = ES8311_CODEC_DEFAULT_ADDR, // I2C通信ES8311从设备地址
        .bus_handle = i2c_bus_handle,      // I2C句柄，ESP_IDF版本大于5.3务必指定！
    };
    const audio_codec_ctrl_if_t *out_ctrl_if = audio_codec_new_i2c_ctrl(&i2c_cfg);

    // 指定GPIO接口
    const audio_codec_gpio_if_t *gpio_if = audio_codec_new_gpio();

    // 第三步：基于控制接口和 ES8311 特有的配置实现 audio_codec_if_t 接口
    es8311_codec_cfg_t es8311_cfg = {
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_BOTH,
        .ctrl_if = out_ctrl_if,
        .gpio_if = gpio_if,
        .pa_pin = GPIO_NUM_7,
        .use_mclk = true,
    };
    const audio_codec_if_t *out_codec_if = es8311_codec_new(&es8311_cfg);

    // 第四步：通过 API esp_codec_dev_new 获取 esp_codec_dev_handle_t 句柄，参考下面代码用获取到的句柄来进行播放和录制操作
    esp_codec_dev_cfg_t dev_cfg = {
        .codec_if = out_codec_if,
        .data_if = data_if,
        .dev_type = ESP_CODEC_DEV_TYPE_IN_OUT,
    };
    // 获取音频编解码器句柄
    codec_dev = esp_codec_dev_new(&dev_cfg);

    // 以下代码展示如何播放音频
    esp_codec_dev_set_out_vol(codec_dev, 60.0); // 设置声音大小
    esp_codec_dev_sample_info_t fs = {
        .sample_rate = 16000,
        .channel = 1,
        .bits_per_sample = 16,
    };

    esp_codec_dev_open(codec_dev, &fs);//打开音频编解码器设备
    esp_codec_dev_set_in_gain(codec_dev, 30.0);//设置输入增益为30dB
}



static void xiaozhi_i2c_init(void)
{
    i2c_master_bus_config_t i2c_bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,    // I2C外设时钟
        .i2c_port = I2C_NUM_0,                // I2C外设编号
        .scl_io_num = GPIO_NUM_1,             // I2C 时钟线
        .sda_io_num = GPIO_NUM_0,             // I2C 数据线
        .flags.enable_internal_pullup = true, // 使能内部上拉电阻
        .glitch_ignore_cnt = 7,               // 去抖计数
    };

    i2c_new_master_bus(&i2c_bus_config, &i2c_bus_handle);
}

static void xiaozhi_i2s_init(void)
{
    // 1.初始化I2S0,作为主模式
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);

    // 2.I2S相关参数配置
    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000),                            // i2s0的采样频率为16000Hz
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(16, I2S_SLOT_MODE_MONO), // 一个采样点16位
        .gpio_cfg = {
            .mclk = GPIO_NUM_3, // i2s0的时钟线
            .bclk = GPIO_NUM_2, // i2s0的时钟线
            .ws = GPIO_NUM_5,   // i2s0数据选择引线
            .dout = GPIO_NUM_6, // i2s0的数据输出线
            .din = GPIO_NUM_4,  // i2s0的数据输入线
        },
    };

    // 3.获取i2s收发相关的句柄
    int ret = i2s_new_channel(&chan_cfg, &tx_handle, &rx_handle);

    // 4.初始化I2S指定收发音频数据句柄，指定使用哪个哪些引脚通信
    i2s_channel_init_std_mode(tx_handle, &std_cfg);
    i2s_channel_init_std_mode(rx_handle, &std_cfg);

    // 5.i2s收发数据使能开启
    i2s_channel_enable(tx_handle);
    i2s_channel_enable(rx_handle);
}

//2.录制音频
void xiaozhi_audio_record(uint8_t * buf,int len){
    esp_codec_dev_read(codec_dev, buf, len);
}
//3.播放音频
void xiaozhi_audio_play(uint8_t * buf,int len){
    esp_codec_dev_write(codec_dev, buf, len);
}
