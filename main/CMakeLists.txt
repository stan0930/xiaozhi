idf_component_register(
                    SRCS 
                    "main.c"
                    "./button/xiaozhi_button.c"
                    "./wifi/xiaozhi_wifi_sta.c"
                    "./lcd/xiaozhi_lcd.c"
                    INCLUDE_DIRS 
                    "."
                    "./button"
                    "./wifi"
                    "./lcd"
                    EMBED_FILES image.jpg
                    )
