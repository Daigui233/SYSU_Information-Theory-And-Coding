#ifndef COURSEWORK_ENCODER_H
#define COURSEWORK_ENCODER_H

typedef struct {
    int next_state;
    int parity;
} Transition; // 状态转移结构体，包含下一个状态和奇偶校验位

Transition RSC_transition(int input, int state); // 状态转移函数，返回给定输入和当前状态的下一个状态和校验位

/* Read info_length bits and write 2 * (info_length + 3) bits. */
void RSC_encoder(const int message[], int info_length, int codeword[]);

#endif
