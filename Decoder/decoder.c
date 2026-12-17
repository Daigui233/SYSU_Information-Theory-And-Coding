#include "decoder.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* 保留 main.c 使用的硬判决译码入口。 */
void decoder(const int re_codeword[], int codeword_length, int de_message[], int info_length)
{
}

/* ============================== Viterbi 译码 ============================== */

/* backward_table[目的状态][假定输入位]，每个表项为 {prev_state, output}。 */
static const BackwardTransition backward_table[8][2] = {
    /* 输入 0  输入 1    目的状态 */
    {{0, 0}, {1, 3}},  /* 000 */
    {{3, 1}, {2, 2}},  /* 001 */
    {{4, 1}, {5, 2}},  /* 010 */
    {{7, 0}, {6, 3}},  /* 011 */
    {{1, 0}, {0, 3}},  /* 100 */
    {{2, 1}, {3, 2}},  /* 101 */
    {{5, 1}, {4, 2}},  /* 110 */
    {{6, 0}, {7, 3}}   /* 111 */
};

/* 硬判决，计算接收比特对与四种编码输出的汉明距离。 */
static void Viterbi_hard_BM_cal(const int received[2], double BM[4])
{
    /* 将接收bit和假定输出bit进行^(异或)来进行硬判决 */
    BM[0] = (received[0] ^ 0) + (received[1] ^ 0);  // 假定输出为 00 的边
    BM[1] = (received[0] ^ 0) + (received[1] ^ 1);  // 假定输出为 01 的边
    BM[2] = (received[0] ^ 1) + (received[1] ^ 0);  // 假定输出为 10 的边
    BM[3] = (received[0] ^ 1) + (received[1] ^ 1);  // 假定输出为 11 的边
}

/* 软判决，计算接收符号对与四种候选 BPSK 符号对的欧氏距离平方。 */
static void Viterbi_soft_BM_cal(const double received[2][2], double BM[4])
{
    double r0 = received[0][0];  // 系统位(索引[0])，接收符号实部（索引[0]）
    double r1 = received[1][0];  // 校验位(索引[1])，接收符号实部（索引[0]）

    // 两个接收符号的虚部距离平方和
    double imag = received[0][1] * received[0][1]
                + received[1][1] * received[1][1];

    BM[0] = (r0-1)*(r0-1) + (r1-1)*(r1-1) + imag;  // 假定输出为 00 的边
    BM[1] = (r0-1)*(r0-1) + (r1+1)*(r1+1) + imag;  // 假定输出为 01 的边
    BM[2] = (r0+1)*(r0+1) + (r1-1)*(r1-1) + imag;  // 假定输出为 10 的边
    BM[3] = (r0+1)*(r0+1) + (r1+1)*(r1+1) + imag;  // 假定输出为 11 的边
}

/* 结合 prev_row 中的累计 PM 和当前 BM，将各状态的最小累计 PM、前驱状态和输入位写入 curr_row。 */
static void Viterbi_PM_cal(const double BM[4], const Survivor prev_row[8],
                           Survivor curr_row[8])
{
    for (int i = 0; i < 8; i++)
    {
        BackwardTransition edge0 = backward_table[i][0]; // 输入为 0 的入边
        BackwardTransition edge1 = backward_table[i][1]; // 输入为 1 的入边

        double PM0 = prev_row[edge0.prev_state].PM + BM[edge0.output]; //计算输入为 0 的入边的累计路径度量
        double PM1 = prev_row[edge1.prev_state].PM + BM[edge1.output]; //计算输入为 1 的入边的累计路径度量
        
        /* 更新survivor_table，即每一个当前时刻对应的PM、前驱状态、输入 */
        if (PM0 == INFINITY && PM1 == INFINITY)
        {
            curr_row[i].PM = INFINITY;
            curr_row[i].prev_state = -1;
            curr_row[i].input = -1;
        }   // 处理初始时可能存在的不可达问题
        else if (PM0 <= PM1)
        {
            curr_row[i].PM = PM0;
            curr_row[i].prev_state = edge0.prev_state;
            curr_row[i].input = 0;
        }
        else
        {
            curr_row[i].PM = PM1;
            curr_row[i].prev_state = edge1.prev_state;
            curr_row[i].input = 1;
        }
    }  
}

/* 从零终态回溯幸存路径，只恢复 info_length 个信息位。 */
static void Viterbi_traceback(const Survivor survivor_table[][8],
                              int info_length, int de_message[])
{
    int state = 0;  // 已知终止状态为 000

    /* t=0 时为初始状态时为survivor_table预留的一行，只有初始000有效，所以t=0到1的边才有信息bit */ 
    for (int t = info_length + 3; t > 0; t--) 
    {
        Survivor current = survivor_table[t][state];

        // 跳过尾比特，只保存有效信息位
        if (t <= info_length)
        {
            de_message[t - 1] = current.input;
        }

        // 更新状态，继续向前回溯
        state = current.prev_state;
    }
}

/* 总体 Viterbi 译码函数 */
void Viterbi_decoder(const int re_codeword[], const double rx_symbol[][2],
                     int codeword_length, int de_message[], int info_length,
                     ViterbiMode mode)
{
    /* ========== 参数及变量定义 =========== */

    int T = codeword_length / 2; 
    double BM[4];  

    if (codeword_length < 0 || codeword_length % 2 != 0 ||
        info_length < 0 || info_length != T - 3 ||
        (size_t)(T + 1) > SIZE_MAX / sizeof(Survivor[8]))
    {
        fprintf(stderr, "Viterbi: invalid frame length.\n");
        return;
    }   // 安全冗余

    /* ======== 幸存路径表的创建及初始化（动态调用，可以直接运行main后终端更改参数） ======== */

    /* 第 0 行为初始状态，第 1~T 行保存各时刻的幸存路径。 */
    Survivor (*survivor_table)[8] = malloc((T + 1) * sizeof(*survivor_table));
    if (survivor_table == NULL)
    {
        fprintf(stderr, "Viterbi: failed to allocate survivor table.\n");
        return;
    }

    /* 编码器从零状态出发，初始时刻没有前驱分支。 */
    for (int s = 0; s < 8; s++)
    {
        survivor_table[0][s].prev_state = -1;
        survivor_table[0][s].input = -1;
        survivor_table[0][s].PM = (s == 0) ? 0.0 : INFINITY;
    }

    /* =========== Trellis 遍历 =========== */

    for (int t = 0; t < T; t++)
    {
        /* 传入首地址，BM计算器内把首地址对应的两位存入对应received内 */
        if (mode == VITERBI_HARD)
            Viterbi_hard_BM_cal(&re_codeword[2 * t], BM); 
        else
            Viterbi_soft_BM_cal(&rx_symbol[2 * t], BM); 

        Viterbi_PM_cal(BM, survivor_table[t], survivor_table[t + 1]);
    }

    /* =========== 幸存路径回溯 =========== */

    Viterbi_traceback(survivor_table, info_length, de_message);

    /* =========== 内存释放 =========== */

    free(survivor_table);
}


/* ================================== BCJR 译码 ================================== */

/* ================================== Turbo 译码 ================================== */
