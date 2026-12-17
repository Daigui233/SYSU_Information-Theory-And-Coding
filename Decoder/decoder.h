#ifndef COURSEWORK_DECODER_H
#define COURSEWORK_DECODER_H

/* 保留 main.c 使用的硬判决译码占位接口。 */
void decoder(const int re_codeword[], int codeword_length, int de_message[], int info_length);

typedef struct {
    int prev_state;
    int output;  // 与 BM 下标一致，0~3 依次表示 00、01、10、11（系统位在前）
} BackwardTransition; // 根据目的状态和假定输入位确定前驱状态和编码输出

typedef struct {
    int prev_state;  // 幸存分支的前驱状态
    int input;       // 幸存分支对应的输入位
    double PM;       // 到达当前节点的最小累计路径度量
} Survivor;

typedef enum {
    VITERBI_HARD,  /* 硬判决，使用解调后的比特 re_codeword */
    VITERBI_SOFT   /* 软判决，使用接收符号 rx_symbol */
} ViterbiMode;

/*
 * mode 选择判决方式，rx_symbol 每行依次存放一个符号的实部和虚部。
 * codeword_length 是含尾比特的码字长度，de_message 只输出 info_length 个信息位。
 */
void Viterbi_decoder(const int re_codeword[], const double rx_symbol[][2],
                     int codeword_length, int de_message[], int info_length,
                     ViterbiMode mode);

#endif
