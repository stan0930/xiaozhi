#include "xiaozhi_lcd.h"
//显示图像需要使用的双缓冲区
static uint16_t *s_lines[2];
//用于存储整张图像数据
uint8_t * image_all_data;
static char *TAG = "xiaozhi_lcd";

//句柄
esp_lcd_panel_io_handle_t io_handle = NULL;
//4.对应型号的LCD屏幕驱动配置（ST7789）
esp_lcd_panel_handle_t panel_handle = NULL;


//1.初始化LCD gpio spi lcd
void xiaozhi_LCD_init(void)
{
        //初始化一个背光灯io引脚
    gpio_config_t bk_gpio_config = {
        .mode = GPIO_MODE_OUTPUT,//工作模式为输出
        .pin_bit_mask = 1ULL << EXAMPLE_PIN_NUM_BK_LIGHT,//背光灯引脚为40
    };
    gpio_config(&bk_gpio_config);



    //初始化一个spi2
    spi_bus_config_t buscfg = {
        .sclk_io_num = EXAMPLE_PIN_NUM_PCLK,//时钟引脚为47
        .mosi_io_num = EXAMPLE_PIN_NUM_DATA0,//MOSI引脚为48
        .miso_io_num = -1,//MISO引脚不使用,因为我们的lcd是主模式,不接收数据
        .quadwp_io_num = -1,//并口引脚不使用
        .quadhd_io_num = -1,//并口引脚不使用
        .max_transfer_sz = EXAMPLE_LCD_V_RES * EXAMPLE_LCD_H_RES * 2 + 8//单次最大传输数据大小，字节 他是用两个字节16位表示rgb所以*2  正常是24位rgb正常是*3  额外+8字节缓冲
    };
    //初始化spi2
    spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO);
    /*************************显示屏********************************* */
    //LCD组件初始化

    //spi通讯其余参数
    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = EXAMPLE_PIN_NUM_DC,//D/C线引脚为45
        .cs_gpio_num = EXAMPLE_PIN_NUM_CS,//片选引脚为21
        .pclk_hz = EXAMPLE_LCD_PIXEL_CLOCK_HZ,//时钟频率为20mhz
        .lcd_cmd_bits = EXAMPLE_LCD_CMD_BITS,//命令位数为8位
        .lcd_param_bits = EXAMPLE_LCD_PARAM_BITS,//参数位数为8位
        .spi_mode = 0,//spi模式为0 spi的模式有4种 0 1 2 3
        .trans_queue_depth = 10,
    };

    esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io_handle);


    //液晶显示屏驱动配置
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = EXAMPLE_PIN_NUM_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,//屏幕上每一个像素点用16位表示rgb
    };
    //初始化液晶显示屏驱动
    esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle);

    /****************lcd初始化完毕************************************************************************ */
    //关闭背光灯
    gpio_set_level(EXAMPLE_PIN_NUM_BK_LIGHT, EXAMPLE_LCD_BK_LIGHT_OFF_LEVEL);

    //液晶显示屏复位一次
    esp_lcd_panel_reset(panel_handle);

    //初始化液晶显示屏驱动
    esp_lcd_panel_init(panel_handle);

    //开启液晶显示屏
    esp_lcd_panel_disp_on_off(panel_handle, true);
    //开启颜色倒置
    // esp_lcd_panel_invert_color(panel_handle, true);

    //交换x轴和y轴
    esp_lcd_panel_swap_xy(panel_handle, true);

    //屏幕镜像内容设置
    esp_lcd_panel_mirror(panel_handle, false,true);


    //开启背光灯
    gpio_set_level(EXAMPLE_PIN_NUM_BK_LIGHT, EXAMPLE_LCD_BK_LIGHT_ON_LEVEL);


    // //双缓冲区开辟空间 用于存储计算好的行数据 2行数据
    // for(uint8_t i = 0; i < 2; i++){
    //     s_lines[i] = heap_caps_malloc(EXAMPLE_LCD_H_RES * EXAMPLE_LCD_V_RES * sizeof(uint16_t), MALLOC_CAP_DMA);
    // }
}

//2.获取整张图像的数据
void xiaozhi_LCD_Get_Image(void){
    //1.开辟空间用于存储整张图像数据
    image_all_data = heap_caps_calloc(EXAMPLE_LCD_H_RES * EXAMPLE_LCD_V_RES,
                                      sizeof(uint16_t), MALLOC_CAP_8BIT);
    if(image_all_data == NULL){
        ESP_LOGE(TAG, "image_all_data is NULL");
        return;
    }



    //2.利用jpeg_decoder组件的方法获取图像数据
    esp_jpeg_image_cfg_t jpeg_cfg = {
        .indata = (uint8_t *)image_jpg_start,//图像数据的首地址
        .indata_size = image_jpg_end - image_jpg_start,//图像数据的大小
        .outbuf = image_all_data,//生成图像数据放在缓冲区pixels
        .outbuf_size = EXAMPLE_LCD_H_RES * EXAMPLE_LCD_V_RES * sizeof(uint16_t),
        .out_format = JPEG_IMAGE_FORMAT_RGB565,
        .out_scale = JPEG_IMAGE_SCALE_0,//不缩放
        .flags = {
            .swap_color_bytes = 1,//输出图像数据高位与低位交换
        }
    };

    //JPEG decode
    esp_jpeg_image_output_t outimg;
    //图像的数据开始转换，放到image_all_data缓冲区当中
    esp_jpeg_decode(&jpeg_cfg, &outimg);

}

//展示图像
void xiaozhi_LCD_Show_Image(void){

        //发送数据
        int sending_line = 0;
        //计算数据
        int calc_line = 0;

        uint16_t cpy_byte = EXAMPLE_LCD_H_RES * PARALLEL_LINES * sizeof(uint16_t);
        //循环语句渲染图像：一次渲染4行数据->320*4*2字节=2560字节
        for (int y = 0; y < EXAMPLE_LCD_V_RES; y += PARALLEL_LINES) {
            memcpy(s_lines[calc_line],image_all_data,cpy_byte);
            image_all_data += cpy_byte;
            sending_line = calc_line;
            calc_line = !calc_line;
            esp_lcd_panel_draw_bitmap(panel_handle, 0, y, EXAMPLE_LCD_H_RES, y + PARALLEL_LINES, s_lines[sending_line]);  
        }
}
