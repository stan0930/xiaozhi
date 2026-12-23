idf_component_register(
                    SRCS 
                    "main.c"
                    "./button/xiaozhi_button.c"
                    "./wifi/xiaozhi_wifi_sta.c"
                    "./lcd/xiaozhi_lcd.c"
                    "./lvgl/xiaozhi_lvgl.c"
                    "./data/xiaozhi_data.c"
                    INCLUDE_DIRS 
                    "."
                    "./button"
                    "./wifi"
                    "./lcd"
                    "./lvgl"
                    "./data"
                    EMBED_FILES image.jpg
                    )
