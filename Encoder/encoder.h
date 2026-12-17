#ifndef COURSEWORK_ENCODER_H
#define COURSEWORK_ENCODER_H

typedef struct {
    int next_state;
    int output;  /* 高位为系统位，低位为校验位，0~3 依次表示 00、01、10、11 */
} ForwardTransition; // 正向状态转移结构体，根据输入位和前驱状态确定目的状态和编码输出

ForwardTransition RSC_transition(int input, int state);

/* Read info_length bits and write 2 * (info_length + 3) bits. */
void RSC_encoder(const int message[], int info_length, int codeword[]);

#endif
