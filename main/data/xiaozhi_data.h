#ifndef XIAOZHI_DATA_H
#define XIAOZHI_DATA_H

//用一个结构体变量表示一个表情：21个
typedef struct{
    char * emotion;
    char * text;
}EMOJI_T;

extern EMOJI_T emoji_array[21];

#endif