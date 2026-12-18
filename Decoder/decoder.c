#include "decoder.h"
#include "../Trellis/trellis.h"

#include <math.h>
#include <stdio.h>

/* 保留 main.c 使用的硬判决译码入口。 */
void decoder(const int re_codeword[], int codeword_length, int de_message[], int info_length)
{
}

/* ============================== Viterbi 译码 ============================== */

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
    /* ==================== 参数及变量定义 ==================== */

    int T = codeword_length / 2;
    double BM[4];

    /* ==================== 幸存路径表初始化 ==================== */

    /* 第 0 行为初始状态，编码器从零状态出发，没有前驱分支；第 1~T 行将在 Trellis 遍历中逐行覆盖。 */
    for (int s = 0; s < 8; s++)
    {
        survivor_table[0][s].prev_state = -1;
        survivor_table[0][s].input = -1;
        survivor_table[0][s].PM = (s == 0) ? 0.0 : INFINITY;
    }

    /* ==================== Trellis 遍历 ==================== */

    for (int t = 0; t < T; t++)
    {
        /* 传入首地址，BM计算器内把首地址对应的两位存入对应received内 */
        if (mode == VITERBI_HARD)
            Viterbi_hard_BM_cal(&re_codeword[2 * t], BM);
        else
            Viterbi_soft_BM_cal(&rx_symbol[2 * t], BM);

        Viterbi_PM_cal(BM, survivor_table[t], survivor_table[t + 1]);
    }

    /* ==================== 幸存路径回溯 ==================== */

    Viterbi_traceback(survivor_table, info_length, de_message);
}


/* ================================== BCJR 译码 ================================== */

/* 计算当前时刻的信道似然及单步转移概率Gamma */
static void BCJR_Gamma_cal(const double received[2][2],
                           double N0, const double Pa[2],
                           double Gamma[4])
{
    /* 变量定义 */
    double Pch_u[2];  // 系统位的信道似然
    double Pch_p[2];  // 校验位的信道似然
    double x_u = received[0][0], y_u = received[0][1]; // 系统位接收符号的实部和虚部
    double x_p = received[1][0], y_p = received[1][1]; // 校验位接收符号的实部和虚部

    /* 信道似然计算，假定发送 0 和 1 时的 BPSK 符号分别为 (1, 0) 和 (-1, 0) */
    Pch_u[0] = exp(-((x_u - 1) * (x_u - 1) + y_u * y_u) / N0);
    Pch_u[1] = exp(-((x_u + 1) * (x_u + 1) + y_u * y_u) / N0);
    Pch_p[0] = exp(-((x_p - 1) * (x_p - 1) + y_p * y_p) / N0);
    Pch_p[1] = exp(-((x_p + 1) * (x_p + 1) + y_p * y_p) / N0);

    /* 单步转移概率计算，按系统位选取当前信息位的先验概率 */
    Gamma[0] = Pa[0] * Pch_u[0] * Pch_p[0];  // 转移边 output = 00
    Gamma[1] = Pa[0] * Pch_u[0] * Pch_p[1];  // 转移边 output = 01
    Gamma[2] = Pa[1] * Pch_u[1] * Pch_p[0];  // 转移边 output = 10
    Gamma[3] = Pa[1] * Pch_u[1] * Pch_p[1];  // 转移边 output = 11
}

/* 通过 backward_table 查询入边，结合 A_prev 和 Gamma 递推并归一化 A_curr。 */
static void BCJR_forward(const double Gamma[4],
                         const double A_prev[8], double A_curr[8])
{
    double sum = 0.0; // 累积概率和为归一化准备

    /* 前向递推，遍历每个目的状态的两条入边 */
    for (int i = 0; i < 8; i++)
    {
        BackwardTransition edge0 = backward_table[i][0];
        BackwardTransition edge1 = backward_table[i][1];

        A_curr[i] = A_prev[edge0.prev_state] * Gamma[edge0.output]
                  + A_prev[edge1.prev_state] * Gamma[edge1.output];

        sum += A_curr[i];
    }

    /* 对当前时刻的 8 个状态统一归一化 */
    if (sum <= 0.0 || !isfinite(sum))
    {
        fprintf(stderr, "BCJR_forward: invalid sum.\n");
        return;
    }   // 虽然归一化能够缓解下溢，但仍然需要检查 sum 是否有效，避免除以 0 或者非有限数。

    for (int i = 0; i < 8; i++)
    {
        A_curr[i] /= sum;
    }
}


/* 通过 forward_table 查询出边，结合 B_next 和 Gamma 递推并归一化 B_curr。 */
static void BCJR_backward(const double Gamma[4],
                          const double B_next[8], double B_curr[8])
{
    double sum = 0.0;

    /* 后向递推，遍历每个起始状态的两条出边 */
    for (int i = 0; i < 8; i++)
    {
        ForwardTransition edge0 = forward_table[i][0];
        ForwardTransition edge1 = forward_table[i][1];

        B_curr[i] = B_next[edge0.next_state] * Gamma[edge0.output]
                  + B_next[edge1.next_state] * Gamma[edge1.output];

        sum += B_curr[i];
    }

    /* 对当前时刻的 8 个状态统一归一化 */
    if (sum <= 0.0 || !isfinite(sum))
    {
        fprintf(stderr, "BCJR_backward: invalid sum.\n");
        return;
    }   // 虽然归一化能够缓解下溢，但仍然需要检查 sum 是否有效，避免除以 0 或者非有限数。

    for (int i = 0; i < 8; i++)
    {
        B_curr[i] /= sum;
    }
}

/* 根据分支起点的 A_curr、转移度量 Gamma 和终点的 B_next，计算并输出输入位为 0 和 1 的后验概率。 */
static void BCJR_posterior_prob_cal(const double Gamma[4],
                                    const double A_curr[8],
                                    const double B_next[8],
                                    double posterior_prob[2])
{
    /* 初始化两条后验权重（归一化前的后验“概率”）*/
    double posterior_weight0 = 0.0, posterior_weight1 = 0.0;    

    /* 遍历所有起始状态，分别累加输入为 0 和 1 的路径权重 */
    for (int i = 0; i < 8; i++)
    {
        ForwardTransition edge0 = forward_table[i][0];
        ForwardTransition edge1 = forward_table[i][1];

        posterior_weight0 += A_curr[i] * Gamma[edge0.output] * B_next[edge0.next_state];
        posterior_weight1 += A_curr[i] * Gamma[edge1.output] * B_next[edge1.next_state];
    }

    /* 后验概率归一化 */
    double sum = posterior_weight0 + posterior_weight1;

    /* 同上，归一化缓解了下溢，但仍然需要检查 sum 是否有效，避免除以 0 或者非有限数。（说实话这我真想不到） */
    if (sum <= 0.0 || !isfinite(sum))
    {
        fprintf(stderr, "BCJR_posterior_prob_cal: invalid sum.\n");
        posterior_prob[0] = NAN;
        posterior_prob[1] = NAN;
        return;
    }
    /* 正常情况，由后验权重归一化计算后验概率 */
    posterior_prob[0] = posterior_weight0 / sum;
    posterior_prob[1] = posterior_weight1 / sum;
}

/*
 * 仅在此处区分模式，两种模式共用 Gamma 计算、前后向递推及后验概率计算。
 * 独立译码用长度为 2 的局部数组暂存当前位的后验概率，Turbo 分量译码输出 Pp 供外部提取外信息。
 * 尾比特阶段统一使用等权重，不访问 Pa 和 Pp。
 */
/* 总体 BCJR 译码函数 */
void BCJR_decoder(const double rx_symbol[][2],
                  int codeword_length,
                  int de_message[],
                  int info_length,
                  double N0,
                  const double Pa[][2],
                  double Pp[][2],
                  BCJRMode mode)
{
    /* ==================== 参数及变量定义 ==================== */

    int T = codeword_length / 2;    // enum无法通过extern传递，故在此重新定义
    const double default_Pa[2] = {0.5, 0.5};  // 默认等概先验

    /* ==================== 前后向概率初始化 ==================== */

    for (int i = 0; i < 8; i++)
    {
        A[0][i] = (i == 0) ? 1.0 : 0.0;  // 零状态起始
        B[T][i] = (i == 0) ? 1.0 : 0.0;  // 零状态终止
    }

    /* ==================== 单步转移度量计算 ==================== */

    for (int t = 0; t < T; t++)
    {
        const double *current_Pa = default_Pa;

        // Turbo 迭代译码时读取外部提供的先验概率，尾比特仍使用等权先验
        if (mode == BCJR_TURBO && t < info_length)
        {
            current_Pa = Pa[t];
        }

        BCJR_Gamma_cal(&rx_symbol[2 * t], N0, current_Pa, Gamma[t]);
    }

    /* ==================== 前向递推 ==================== */

    for (int t = 0; t < T; t++)
    {
        BCJR_forward(Gamma[t], A[t], A[t + 1]);
    }

    /* ==================== 后向递推 ==================== */

    for (int t = T - 1; t >= 0; t--)
    {
        BCJR_backward(Gamma[t], B[t + 1], B[t]);
    }

    /* ==================== 后验概率计算及判决 ==================== */

    for (int t = 0; t < info_length; t++)
    {
        if (mode == BCJR_ONLY)
        {
            // 独立 BCJR 译码，直接输出硬判决结果
            double posterior_prob[2];

            BCJR_posterior_prob_cal(Gamma[t], A[t], B[t + 1], posterior_prob);

            /* 最大后验概率判决，直接比较，没有必要上LLR */
            if (!isfinite(posterior_prob[0]) || !isfinite(posterior_prob[1]))
                de_message[t] = -1;
            else
            {
                /* 有一个小细节，这里取等了，如果两个后验概率相等，理论上可以随便取，这里就取了0 */
                de_message[t] = (posterior_prob[0] >= posterior_prob[1]) ? 0 : 1;
            }
        }
        else
        {
            // Turbo 分量译码，输出后验概率供后续提取外信息
            BCJR_posterior_prob_cal(Gamma[t], A[t], B[t + 1], Pp[t]);
        }
    }
}

/* ================================== Turbo 译码 ================================== */
