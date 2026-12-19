#ifndef COURSEWORK_DECODER_H
#define COURSEWORK_DECODER_H

#include "../Encoder/encoder.h"

/* 保留 main.c 使用的硬判决译码占位接口。 */
void decoder(const int re_codeword[], int codeword_length, int de_message[], int info_length);

typedef struct {
    int prev_state;  // 幸存分支的前驱状态
    int input;       // 幸存分支对应的输入位
    double PM;       // 到达当前节点的最小累计路径度量
} Survivor;

/* ==================== 译码器外部数组声明 ==================== */

/* Viterbi 幸存路径表 */
extern Survivor survivor_table[][8];

/* BCJR 转移度量及前后向递推表 */
extern double Gamma[][4];
extern double A[][8];
extern double B[][8];

/* Turbo 两路接收符号及迭代概率表 */
extern double rx_symbol1[][2];
extern double rx_symbol2[][2];
extern double Pa[][2];
extern double Pp[][2];
extern double Pe[][2];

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

typedef enum {
    BCJR_ONLY,   /* 独立 BCJR 译码 */
    BCJR_TURBO   /* Turbo 分量译码 */
} BCJRMode;

typedef enum {
    MAP_PROB,     /* 概率域 MAP */
    MAP_LOG,      /* 对数域 Log-MAP */
    MAP_MAX_LOG   /* 对数域 Max-Log-MAP */
} MAPMode;

/*
 * rx_symbol 包含 codeword_length 个接收符号（含尾比特），每行依次为实部和虚部。
 * info_length 为有效信息位数，N0 为信道噪声功率谱密度参数。
 * mode 选择独立译码或 Turbo 分量译码，map_mode 选择概率域、Log-MAP 或 Max-Log-MAP。
 * BCJR_ONLY 下 Pa 和 Pp 均传 NULL，使用等概先验，硬判决结果写入 de_message。
 * BCJR_TURBO 下 de_message 传 NULL，从 Pa[t] 读取先验信息，将后验信息写入 Pp[t]。
 * Pa 和 Pp 仅覆盖有效信息位，两列分别对应比特 0 和 1。
 */
void BCJR_decoder(const double rx_symbol[][2],
                  int codeword_length,
                  int de_message[],
                  int info_length,
                  double N0,
                  const double Pa[][2],
                  double Pp[][2],
                  BCJRMode mode,
                  MAPMode map_mode);

/*
 * rx_symbol 为接收到的 Turbo 码字符号序列（未打孔 3*K+12，交替打孔 2*K+12）。
 * interleave_map / deinterleave_map 分别为长度为 info_length 的交织与解交织索引表。
 * iter_num 为迭代轮次，turbo_mode 选择未打孔或交替打孔，map_mode 选择分量 BCJR 的计算域。
 */
void Turbo_decoder(const double rx_symbol[][2],
                   int info_length,
                   const int interleave_map[],
                   const int deinterleave_map[],
                   int de_message[],
                   double N0,
                   int iter_num,
                   TurboMode turbo_mode,
                   MAPMode map_mode);

#endif
